//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_ai.cpp:思考ルーチン							Godzy	00/3/3 - 
//

#include	"sh_inc.h"
#include	"sh_main.h"
#include	"sh_ai.h"

// 表向きにはプレイヤーと同等の振る舞いをする。
// 指し手決定に関する処理以外の処理は一切入れない事。

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////// ＡＩクラス

/////////////////////////////////////// 序盤指し手データ
int	CBrain::iJoseki[2][256] = {
	{	// 序盤１（「実践譜」先手）
		KA_SHI		, 6, 5,
		KA_FU8		, 8, 5,
		KA_SHI		, 6, 6,
		KA_FU3		, 3, 5,
		KA_FU5		, 5, 5,
		KA_FU10		,10, 5,
		KA_UMA1		, 2, 5,
		KA_UMA2		,11, 5,
		KA_HOU		, 8, 4,
		KA_HOU		,10, 6,
		KA_RYU1		, 6, 2,
		KA_SHI		, 5, 4,
		KA_FU7		, 7, 5,
		KA_KILI		, 7, 4,
		KA_RYU2		, 7, 2,
		KA_FU7		, 7, 6,
		-1,
	},
	{	// 序盤２（「実践譜」後手）
		KA_SHI		, 6, 5,
		KA_FU8		, 8, 5,
		KA_FU5		, 5, 5,
		KA_FU3		, 3, 5,
		KA_FU7		, 7, 5,
		KA_FU10		,10, 5,
		KA_UMA1		, 2, 5,
		KA_UMA2		,11, 5,
		KA_CHU1		, 4, 6,
		KA_SHU1		, 2, 2,
		KA_FU7		, 7, 6,
		KA_SHI		, 6, 6,
		KA_HOU		, 8, 4,
		KA_RYU2		, 9, 3,
		KA_SHU2		,11, 2,
		KA_DOU2		, 9, 2,
		KA_DOU2		, 8, 3,
		KA_DOU2		, 7, 4,
		KA_HON		, 8, 3,
		KA_HON		,10, 1,
		KA_GIN1		, 4, 2,
		KA_KILI		, 6, 3,
		KA_RYU2		, 8, 3,
		KA_RYU1		, 6, 2,
		KA_RYU2		, 7, 2,
		KA_HI1		, 5, 3,
		KA_HI2		, 8, 3,
		-1,
	}
};


///////////////////////////////////////// ＡＩ初期化
CBrain::CBrain()
{
	int	i,j;

	iLevel		= 0;			// デフォルトレベル設定
	iDepthMax	= 3;			// 最大探索深さ 設定	初期値=3

	for (i = 0; i < DEPTH_MAX; i++)		// 指し手リスト生成
		for (j = 0; j < PLY_MAX; j++)
			sPly[i][j].lpPly = new CKomaList(3);

	InitTable();	// 各種テーブル初期化
}

BOOL	CBrain::InitTable()		// 各種テーブル初期化
{
	int i,j;

	//******************* 指し手テーブル初期化
	fTeban = FALSE;		// ＡＩの手番。
	iDepth = 0;			// 深さ初期化

	for (i = 0; i < DEPTH_MAX; i++) {
		for (j = 0; j < PLY_MAX; j++) {
			sPly[i][j].lpPly->Reset();
			sPly[i][j].iFlag		= 0;
			sPly[i][j].iSortScore	= 0;
			sPly[i][j].iScore		= 0;
		}
		iPlyChoice[i]	= 0;								// 選択番号（その深さで選択した指し手番号を格納）
		iPlyMax[i]		= 0;								// 指し手数（その深さで生成した指し手数）
		iAlphaBeta[i]	= (i&1) ? MAX_VALUE : -MAX_VALUE;	// αβ値 初期化
	}

	return TRUE;
}

///////////////////////////////////////// 終了処理
CBrain::~CBrain()
{
	int i,j;

	//******************* 指し手リスト破棄
	for (i = 0; i < DEPTH_MAX; i++)
		for (j = 0; j < PLY_MAX; j++)
			delete sPly[i][j].lpPly;

	//******************* 
	
	
	
	
}


////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// ＡＩ本体

///////////////////////////////////// 序・中・終盤判定
void	CBrain::UpdateStage()		// iStage更新
{
	if (cBan.GetPly() >= 20) 								iStage = 0;		// ２０手目まで序盤
	else if (cBan.GetNari(0) >= 3 || cBan.GetNari(1) >= 3)	iStage = 2;		// 敵・味方に成り駒が３個以上あるなら終盤
	else													iStage = 1;		// それ以外は中盤
}


///////////////////////////////////////// ＡＩエントリ
// 動かす駒・移動先をリスト形式で返す。
int	CBrain::Think(LPCBAN lpSrcBan, LPCKOMALIST *lplpList)
{
	InitTable();			// テーブル初期化
	cBan.GetAll(lpSrcBan);	// 現在の盤面を転送
	SearchSub(0, FALSE);	// 思考！	※必ずＡＩの手番から

//	if (iAlphaBeta[0] != MAX_VALUE && iAlphaBeta[0] != -MAX_VALUE) {	// 投了でないなら
		*lplpList = sPly[0][iPlyChoice[0]].lpPly;						// 指し手ポインタを渡す
//	}

OutputDebugString2("CreateType:%d", sPly[0][iPlyChoice[0]].iCreateType);	// 手生成ルーチン番号を表示

	return sPly[0][iPlyChoice[0]].iScore;	// 得点を返す
//	return iAlphaBeta[0];	// 得点を返す
}

///////////////////////////////////////// 探索本体
// 【中将棋心得】
// １．獅子を陣頭に出す
// ２．敵獅子を付けられないようにする
// ３．駒に足をつける
// ４．大走りを下段に置く
// ５．小駒をくり出す事

// 生成手
// １．[防御] 王手されているかチェック
// ２．[攻撃] 王手可能かチェック
// ３．[防御] タダで取られる駒があるかチェック
// ４．[攻撃] タダで取れる敵駒があるか・成れるかチェック
// ５．[防御] 成ってくる敵駒があるかチェック
// ６．[攻撃] 成れる駒があるかチェック
// ７．[防御・攻撃] 自殺手以外全部生成

int	CBrain::SearchSub(int iDP, BOOL fTB)		// 探索
{
	static int	iDefaultSearchPly[16] = { 40,20,10,5,5,5,5,5,5,5,5,5,5,5,5,5 };	// 探索数

	int		i;
	int		iScore;
//	int		iScore, iIndex;

	UpdateStage();


// 末端
// １．採点
// ２．得点を返す
// 
// 節
// １．一段下の節/末端の得点を全て得る。
// ２．最高or最低を選ぶ
// ３．選んだ節の得点がその節の得点になる。
// ４．得点を返す


	// 単純ミニマックス（テスト用）
	if (iDP == iDepthMax) {
		//***************** 末端
		return PlyScoring();											// 採点のみ
	} else if (!fTB) {
		//***************** ＡＩ節
		int		iMax, iMaxIndex;

		//***** ＡＩの手（プレイヤー手番の局面）を生成
		iPlyMax[iDP] = PlyListUpA(iDP, iDefaultSearchPly[iDP]);			// 手を生成		生成手数上限も渡す
		if (!iPlyMax[iDP])	return PlyScoring();						// 枝無しなら節を採点
//		PlyCheckA();		// ルールチェック

		//***** 一段下へ進む ＆ 最高点の枝をピックアップ
		iMax = -MAX_VALUE;		iMaxIndex = 0;
		for (i = 0; i < iPlyMax[iDP]; i++) {
			cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める
			cBan.AddPly();		UpdateStage();
			iScore = SearchSub(iDP + 1, !fTB);						// 一段下へ進む
			cBan.SubPly();		UpdateStage();
			if (iScore > iMax) {
				iMax = iScore;										// 最高点を更新
				iMaxIndex = i;										// 最高点の枝番号を記録
			}
			sPly[iDP][i].iScore = iScore;							// 得点を記録
			cBan.Pop();												// 駒を戻す
		}

		iPlyChoice[iDP] = iMaxIndex;								// 決定。
		return sPly[iDP][iMaxIndex].iScore;							// 一段上に戻る
	} else {
		//***************** プレイヤー節
		int		iMin, iMinIndex;

		//***** プレイヤーの手（ＡＩ手番の局面）を生成
		iPlyMax[iDP] = PlyListUpP(iDP, iDefaultSearchPly[iDP]);			// 手を生成		生成手数上限も渡す
		if (!iPlyMax[iDP])	return PlyScoring();
//		PlyCheckP();		// ルールチェック

		//***** 一段下へ進む ＆ 最低点の枝をピックアップ
		iMin = MAX_VALUE;	iMinIndex = 0;
		for (i = 0; i < iPlyMax[iDP]; i++) {
			cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める
			cBan.AddPly();		UpdateStage();
			iScore = SearchSub(iDP + 1, !fTB);						// 一段下へ進む
			cBan.SubPly();		UpdateStage();
			if (iScore < iMin) {
				iMin = iScore;										// 最低点を更新
				iMinIndex = i;										// 最低点の葉番号を記録
			}
			sPly[iDP][i].iScore = iScore;							// 得点を記録
			cBan.Pop();												// 駒を戻す
		}

		iPlyChoice[iDP] = iMinIndex;								// 決定。
		return sPly[iDP][iMinIndex].iScore;							// 一段上に戻る
	}







#if 0

			//***** 一段下へ進む ＆ 最高点の枝をピックアップ
			for (i = 0; i < iPlyMax[iDP]; i++) {
				cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める
				cBan.AddPly();		UpdateStage();
				iIndex = SearchSub(iDP + 1, !fTB);						// 一段下へ進む
				cBan.SubPly();		UpdateStage();

				if (iIndex == -2) {										// 枝が無い
					sPly[iDP][i].iScore = PlyScoring();
				} else {
					iScore = sPly[iDP+1][iIndex].iScore;				// 選択した枝の得点
					if (iScore > iMax) {
						iMax = iScore;									// 最高点を更新
						iMaxIndex = i;									// 最高点の枝番号を記録
					}
					sPly[iDP][i].iScore = iScore;						// 得点を記録
				}
				cBan.Pop();												// 駒を戻す
			}
			iPlyChoice[iDP] = iMaxIndex;								// 決定。
			return iMaxIndex;											// 一段上に戻る
		}
	} else {
		//***************** プレイヤーの手（ＡＩ手番の局面）を生成
		int		iMin, iMinIndex;

		iPlyMax[iDP] = PlyListUpP(iDP, iDefaultSearchPly[iDP]);			// 手を生成		生成手数上限も渡す
		if (!iPlyMax[iDP])	return -2;

//		PlyCheckP();		// ルールチェック

		iMin = MAX_VALUE;	iMinIndex = 0;

		if (iDP == iDepthMax) {
			//***************** 末端
			//***** 最低点の葉をピックアップ
			for (i = 0; i < iPlyMax[iDP]; i++) {
				cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める
				iScore = PlyScoring();									// 採点
				cBan.Pop();												// 駒を戻す
				if (iScore < iMin) {
					iMin = iScore;										// 最低点を更新
					iMinIndex = i;										// 最低点の葉番号を記録
				}
				sPly[iDP][i].iScore = iScore;							// 得点を記録
			}
			iPlyChoice[iDP] = iMinIndex;								// 決定。
			return iMinIndex;											// 一段上に戻る
		} else {
			//***************** 節
			//***** 一段下へ進む ＆ 最低点の枝をピックアップ
			for (i = 0; i < iPlyMax[iDP]; i++) {
				cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める
				cBan.AddPly();		UpdateStage();
				iIndex = SearchSub(iDP + 1, !fTB);						// 一段下へ進む
				cBan.SubPly();		UpdateStage();

				if (iIndex == -2) {										// 枝が無い
					iScore =  PlyScoring();								// 採点

					sPly[iDP][i].iScore = PlyScoring();
				} else {
					iScore = sPly[iDP+1][iIndex].iScore;				// 選択した枝の得点
					if (iScore < iMin) {
						iMin = iScore;									// 最低点を更新
						iMinIndex = i;									// 最低点の枝番号を記録
					}
					sPly[iDP][i].iScore = iScore;						// 得点を記録
				}
				cBan.Pop();												// 駒を戻す
				
			}
			iPlyChoice[iDP] = iMinIndex;								// 決定。
			return iMinIndex;											// 一段上に戻る
		}
	}


#endif



#if 0
	if (!fTB) {
		//***************** ＡＩの手（プレイヤー手番の局面）を生成
		int		iMax, iMaxIndex;

		iPlyMax[iDP] = PlyListUpA(iDP, iDefaultSearchPly[iDP]);			// 手を生成		生成手数上限も渡す
		if (!iPlyMax[iDP])	return -2;

//		PlyCheckA();		// ルールチェック

		iMax = -MAX_VALUE;		iMaxIndex = -1;

		if (iDP == iDepthMax) {
			//***************** 末端
			//***** 最高点の葉をピックアップ
			for (i = 0; i < iPlyMax[iDP]; i++) {
				cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める
				
				iScore = PlyScoring();									// 採点
				cBan.Pop();												// 駒を戻す
//				if (iDP && iAlphaBeta[iDP-1] < iScore) {				// αカット（無意味な探索をカット）
////OutputDebugString("αカット(末端)\n");
//					return -1;
//				}
				if (iScore > iMax) {
					iMax = iScore;										// 最高点を更新
					iMaxIndex = i;										// 最高点の葉番号を記録
				}
				sPly[iDP][i].iScore = iScore;							// 得点を記録
			}
			iPlyChoice[iDP] = iMaxIndex;								// 決定。
			return iMaxIndex;											// 一段上に戻る
		} else {
			//***************** 節
			//***** 大きい順にソート
			for (i = 0; i < iPlyMax[iDP]; i++) {
				cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める
				sPly[iDP][i].iSortScore = PlyScoring();					// ソート用採点
				cBan.Pop();												// 駒を戻す
				
			}
			DownerSort(&sPly[iDP][0], 0, iPlyMax[iDP] - 1);				// ソート

			//***** 一段下へ進む ＆ 最高点の枝をピックアップ
			for (i = 0; i < iPlyMax[iDP]; i++) {
				cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める

//cBan.BanOut();

				cBan.AddPly();		UpdateStage();
				iIndex = SearchSub(iDP + 1, !fTB);						// 一段下へ進む
				cBan.SubPly();		UpdateStage();

				if (iIndex == -2) {										// 枝が無い
					sPly[iDP][i].iScore = sPly[iDP][i].iSortScore;		// 得点はソート用をコピー
				} else if (iIndex == -1) {								// αカットされた。
					sPly[iDP][i].iScore = -MAX_VALUE;					// 得点はダミー
				} else {
					iScore = sPly[iDP+1][iIndex].iScore;				// 選択した枝の得点
//					if (iDP && iAlphaBeta[iDP-1] < iScore) {			// αカット（無意味な探索をカット）
////OutputDebugString("αカット\n");
//						cBan.Pop();										// 駒を戻す
//						
//						return -1;
//					}
					if (iScore > iMax) {
						iMax = iAlphaBeta[iDP] = iScore;				// 最高点＆α値を更新
						iMaxIndex = i;									// 最高点の枝番号を記録
					}
					sPly[iDP][i].iScore = iScore;						// 得点を記録
				}
				cBan.Pop();												// 駒を戻す
			}
			iPlyChoice[iDP] = iMaxIndex;								// 決定。
			return iMaxIndex;											// 一段上に戻る
		}
	} else {
		//***************** プレイヤーの手（ＡＩ手番の局面）を生成
		int		iMin, iMinIndex;

		iPlyMax[iDP] = PlyListUpP(iDP, iDefaultSearchPly[iDP]);			// 手を生成		生成手数上限も渡す
		if (!iPlyMax[iDP])	return -2;

//		PlyCheckP();		// ルールチェック

		iMin = MAX_VALUE;	iMinIndex = -1;

		if (iDP == iDepthMax) {
			//***************** 末端
			//***** 最低点の葉をピックアップ
			for (i = 0; i < iPlyMax[iDP]; i++) {
				cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める
				iScore = PlyScoring();									// 採点
				cBan.Pop();												// 駒を戻す
//				if (iDP && iAlphaBeta[iDP-1] > iScore) {				// βカット（無意味な探索をカット）
////OutputDebugString("βカット(末端)\n");
//					return -1;
//				}
				if (iScore < iMin) {
					iMin = iScore;										// 最低点を更新
					iMinIndex = i;										// 最低点の葉番号を記録
				}
				sPly[iDP][i].iScore = iScore;							// 得点を記録
			}
			iPlyChoice[iDP] = iMinIndex;								// 決定。
			return iMinIndex;											// 一段上に戻る
		} else {
			//***************** 節
			//***** 小さい順にソート
			for (i = 0; i < iPlyMax[iDP]; i++) {
				cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める
				sPly[iDP][i].iSortScore = PlyScoring();					// ソート用採点
				cBan.Pop();												// 駒を戻す
				
			}	
			UpperSort(&sPly[iDP][0], 0, iPlyMax[iDP] - 1);				// ソート

			//***** 一段下へ進む ＆ 最低点の枝をピックアップ
			for (i = 0; i < iPlyMax[iDP]; i++) {
				cBan.MoveAndPush(sPly[iDP][i].lpPly);					// 駒を進める

//cBan.BanOut();

				cBan.AddPly();		UpdateStage();
				iIndex = SearchSub(iDP + 1, !fTB);						// 一段下へ進む
				cBan.SubPly();		UpdateStage();

				if (iIndex == -2) {										// 枝が無い
					sPly[iDP][i].iScore = sPly[iDP][i].iSortScore;		// 得点はソート用をコピー
				} else if (iIndex == -1) {								// βカットされた。
					sPly[iDP][i].iScore = MAX_VALUE;					// 得点はダミー
				} else {
					iScore = sPly[iDP+1][iIndex].iScore;				// 選択した枝の得点
//					if (iDP && iAlphaBeta[iDP-1] > iScore) {			// βカット（無意味な探索をカット）
////OutputDebugString("βカット\n");
//						cBan.Pop();										// 駒を戻す
//						return -1;
//					}
					if (iScore < iMin) {
						iMin = iAlphaBeta[iDP] = iScore;				// 最低点＆β値を更新
						iMinIndex = i;									// 最低点の枝番号を記録
					}
					sPly[iDP][i].iScore = iScore;						// 得点を記録
				}
				cBan.Pop();												// 駒を戻す
				
			}
			iPlyChoice[iDP] = iMinIndex;								// 決定。
			return iMinIndex;											// 一段上に戻る
		}
	}


#endif

	return 0;	// ダミー
}


//**************************************************************************
//***************** ＡＩの手（プレイヤー手番の局面）生成 *******************

// ＜成らない駒＞
// 王将・奔王・獅子
//
// ＜不成りを考慮する必要のない駒＞
// 歩兵・反車・香車・盲虎・麒麟・飛車・角行・龍馬・竜王・酔象
//
// ＜不成りを考慮する必要のある駒＞
// 仲人・横行・竪行・猛豹・銅将・銀将・金将・鳳凰

int	CBrain::PlyListUpA(int iDP, int iPlyMax)		// ＡＩ指し手生成
{
	int		i, iPlyCount = 0;

	//********** 指し手データ初期化
	for (i = 0; i < iPlyMax; i++)
		sPly[iDP][i].lpPly->Reset();

	//********** [防御] 王手されているかチェック：応手生成		※２個以上の敵利き（王手）は有り得ないという前提で処理する。
	iPlyCount = PLA_Oushu(iDP, iPlyMax, iPlyCount);
	if (iPlyCount == -1 || iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [攻撃] 王手可能かチェック：王手生成
	iPlyCount = PLA_Ohte(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [防御] タダで取られる駒があるかチェック：防ぐ手生成
	iPlyCount = PLA_Kikitsuke(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [攻撃] タダで取れる敵駒があるか・成れるかチェック：取る手生成
	iPlyCount = PLA_Tadadori(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [防御] 成ってくる敵駒があるかチェック：防ぐ手生成
	iPlyCount = PLA_Narasezu(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [攻撃] 成れる駒があるかチェック：成り手生成
	iPlyCount = PLA_Nari(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [防御・攻撃] 足がある駒の取り合い評価：取る手生成
	iPlyCount = PLA_Toriai(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** 自殺手以外を全部生成
	iPlyCount = PLA_Nokori(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** 戻り
	return iPlyCount;
}

//********** [防御] 王手されているかチェック：応手生成		※２個以上の敵利き（王手）は有り得ないという前提で処理する。
int	CBrain::PLA_Oushu(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k;
	int			iKKCount, iKKCount2, iOhte, iOhteType;
	int			iKK[96], iKK2[96];
	CKomaList	cList;
	LPKBASE		lpKoma;
	BOOL		fIgui;

	if (iKKCount = cBan.EnumKiki(KEN_PLAY1, KA_SHOU, iKK) && !cBan.CheckNioh(0)) {	// 玉が一人の時に 玉にプレイヤー駒の利きがあるか？
		iOhte = iKK[0];						// 王手駒の番号
		iOhteType = cBan.GetType(iOhte);	// 王手駒の種類

		// ==== 取れるかチェック
		if (iKKCount2 = cBan.EnumKiki(KEN_AI1, iOhte, iKK2)) {		// 王手駒に利いている味方駒を列挙

			// ---- 取る手を全部生成
			for (i = 0; i < iKKCount2; i++) {
				fIgui = FALSE;
				if (iKK2[i] != KA_SHOU) {
					// 玉以外の駒で取る場合は、玉への間接利きをチェック
					if (cBan.CheckIndirectKiki(KA_SHOU, iKK2[i]) == iOhte) {						// 動くと別の王手がある場合
						if ((cBan.GetType(iKK2[i]) & KM_IGUI) && cBan.CheckIgui(iKK2[i], iOhte)) {	// 居食い駒で、居食い可能なら
							if (cBan.CheckIndirectKiki(KA_SHOU, iOhte) >= KP_FU1)	continue;		// 居食いすると別の王手なのでＮＧ
							fIgui = TRUE;	// 居食いする手生成
						} else {
							continue;		// 取ると別の王手なのでＮＧ
						}
					}
				} else {
					// 玉で取る場合は、移動先に利きがあるかチェック
					if (cBan.CheckKiki(KEN_PLAY1, cBan.GetX(iOhte), cBan.GetY(iOhte)))	continue;	// 移動先に直接利きがある場合は移動不可
				}
				// 取る手生成
				sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK2[i]));
				sPly[iDP][iPlyCount].lpPly->AddData(cBan.GetX(iOhte), cBan.GetY(iOhte));
				if (fIgui) {
					sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK2[i]));		// 居食い（１手目に戻る）	※王手の応手として２個取りは生成しない（）。
				}
				sPly[iDP][iPlyCount].iCreateType = APT_PLA_OUSHU1;
				if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
			}
		}

		// ==== 合い駒あるかチェック
		if (iOhteType & KM_RUN) {		// 王手駒が走り駒の場合
			int	iDiffX = cBan.GetX(iOhte) - cBan.GetX(KA_SHOU);		// 王手駒の相対位置Ｘ
			int	iDiffY = cBan.GetY(iOhte) - cBan.GetY(KA_SHOU);		// 王手駒の相対位置Ｙ

			// 飛鷲・角鷹のジャンプチェック		goto使っちゃったゴメン！
			if ((iOhteType & KM_IGUI) && iDiffY == 2) {
				if (LOBYTE(iOhteType) == _KM_KAKUOH && !iDiffX)					goto nige;	// 角鷹のジャンプ先なのでスキップ
				if (LOBYTE(iOhteType) == _KM_HIJU   && absolute(iDiffX) == 2)	goto nige;	// 飛鷲のジャンプ先なのでスキップ
			}

			// 王手駒と玉の間に空きマスがあるなら、受けを生成
			if (maximum(absolute(iDiffX), absolute(iDiffY)) > 1) {
				int	iXStep = sign(iDiffX);
				int	iYStep = sign(iDiffY);

				for (i = cBan.GetX(KA_SHOU) + iXStep, j = cBan.GetY(KA_SHOU) + iYStep;
					 i != cBan.GetX(iOhte) || j != cBan.GetY(iOhte);
					 i += iXStep, j += iYStep) {
					if (!cBan.GetNo(i, j) && (iKKCount2 = cBan.EnumKiki(KEN_AI1, i, j, iKK2))) {	// 空きマスに利いている味方駒を列挙
						for (k = 0; k < iKKCount2; k++) {	// 可能な手を全て生成
							if (iKK2[k] == KA_SHOU)	continue;	// 玉は除く
							// 玉への間接利きをチェック
							if (cBan.CheckIndirectKiki(KA_SHOU, iKK2[k]) == iOhte)	continue;	// 移動すると別の王手なのでＮＧ
							// 塞ぐ手生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK2[k]));
							sPly[iDP][iPlyCount].lpPly->AddData(i, j);
							sPly[iDP][iPlyCount].iCreateType = APT_PLA_OUSHU2;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
					}
				}
			}
		}

nige:	// ==== 逃げられるかチェック
		cBan.ListUp(KLU_SCOPE, KA_SHOU, &cList);
		for (i = j = k = 0; i < cList.GetCount(); i++) {
			lpKoma = cList.GetData(i);
			// 直接利きチェック
			if (cBan.CheckKiki(KEN_PLAY1, lpKoma->iPosX, lpKoma->iPosY))	continue;	// 敵駒が利いている
			// 間接利きチェック
			if (cBan.CheckKiki(KEN_PLAY3, lpKoma->iPosX, lpKoma->iPosY))	iKK2[j++] = i;	// 敵の間接利きがある
			else															iKK [k++] = i;	// ない
		}
		// 敵の間接利きが無い手を先に生成
		for (i = 0; i < k; i++) {
			sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(KA_SHOU));
			sPly[iDP][iPlyCount].lpPly->AddData(cBan.GetX(iKK[i]), cBan.GetY(iKK[i]));
			sPly[iDP][iPlyCount].iCreateType = APT_PLA_OUSHU3;
			if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
		}
		// 敵の間接利きがある手を生成
		for (i = 0; i < j; i++) {
			sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(KA_SHOU));
			sPly[iDP][iPlyCount].lpPly->AddData(cBan.GetX(iKK2[i]), cBan.GetY(iKK2[i]));
			sPly[iDP][iPlyCount].iCreateType = APT_PLA_OUSHU4;
			if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
		}

		// ==== ここまでに１手も生成出来てない場合は受け無し。
		return -1;
	}

	return	iPlyCount;
}

//********** [攻撃] 王手可能かチェック：王手生成
int	CBrain::PLA_Ohte(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j;
	int			iPKC, iAKC, iPKC2, iAKC2, iKC;
	LPKBASE		lpKoma, lpMasu;
	CKomaList	cList, cScope;

	if (!cBan.CheckNioh(1)) {		// 敵玉が一人の時	→ 二人いる場合は王手は狙わない
		for (i = KA_FU1; i <= KA_SHOU; i++) {
			if (!cBan.LAD(i))	continue;	// 存在せず

			cList.Reset();
			cScope.Reset();

			lpKoma = &cBan.GetKoma(i);
			if (!cBan.CheckTerritory(KP_SHOU, lpKoma->iPosX, lpKoma->iPosY))	continue;	// 利き範囲簡易判定

			iKC = cBan.Kikitsuke(i, KP_SHOU, &cScope);			// 利き付けスコープ リストアップ
			for (j = 0; j < iKC; j++) {
				lpMasu = cScope.GetData(j);
				iAKC  = cBan.CountKiki(KEN_AI1,   lpMasu->iPosX, lpMasu->iPosY);
				iPKC  = cBan.CountKiki(KEN_PLAY1, lpMasu->iPosX, lpMasu->iPosY);
				iAKC2 = cBan.CountKiki(KEN_AI3  , lpMasu->iPosX, lpMasu->iPosY);
				iPKC2 = cBan.CountKiki(KEN_PLAY3, lpMasu->iPosX, lpMasu->iPosY);
				if (!iPKC || iPKC+iPKC2 < iAKC+iAKC2) {			// 敵の利きが無い、または味方の利きが多い場合	※ここの判断は大雑把です。		※現時点では駒は価値が計算に入っていない
					sPly[iDP][iPlyCount].lpPly->AddData(lpKoma);
					sPly[iDP][iPlyCount].lpPly->AddData(lpMasu->iPosX, lpMasu->iPosY);
					sPly[iDP][iPlyCount].iCreateType = APT_PLA_OHTE1;
					if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
				}
			}
		}
	}

	return	iPlyCount;
}

//********** [防御] タダで取られる駒があるかチェック：防ぐ手生成
int	CBrain::PLA_Kikitsuke(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k, l;
	int			iAKC, iKiki, iScope;
	int			iKKCount;
	int			iKK[96], iKK2[96];
	LPKBASE		lpKoma, lpMasu;
	CKomaList	cList, cScope, cKiki;
	BOOL		fChecked;

	cList.Reset();

	for (i = KA_FU1; i <= KA_ZOU; i++) {
		if (!cBan.LAD(i))	continue;	// 存在せず
		fChecked = FALSE;
		lpKoma = &cBan.GetKoma(i);

		// ***** 足の無い味方駒を抽出
		if (!cBan.CheckKiki(KEN_AI1, i)) {			// 足

			// ***** その中で敵の利きのある駒を抽出
			iKKCount = cBan.EnumKiki(KEN_PLAY1, i, iKK);	// 敵利き列挙
			for (j = 0; j < iKKCount; j++) {

				// ==== 取れるかチェック
				if (iAKC = cBan.EnumKiki(KEN_AI1, iKK[j], iKK2)) {									// 利きがあるなら
					if (cBan.LAG(iKK[j]) < 0) {		// 駒損少ないなら
						for (k = 0; k < iAKC; k++) {		// 取る手を全部生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK2[k]));
							sPly[iDP][iPlyCount].lpPly->AddData(cBan.GetX(iKK[j]), cBan.GetY(iKK[j]));
							sPly[iDP][iPlyCount].iCreateType = APT_PLA_KIKITSUKE1;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
					}
				}

				// ==== 足付けられるかチェック
				for (k = KA_FU1; k <= KA_ZOU; k++) {					// 味方駒を一通りチェック
					if (!cBan.LAD(k) || i == k || !cBan.CheckTerritory(k, lpKoma->iPosX, lpKoma->iPosY))	continue;	// 存在せず or 自分自身 or 利き範囲外

					if (iKiki = cBan.Kikitsuke(k, i, &cKiki)) {
						for (l = 0; l < iKiki; l++) {					// 足付け全部生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(k));
							sPly[iDP][iPlyCount].lpPly->AddData(cKiki.GetData(l));
							sPly[iDP][iPlyCount].iCreateType = APT_PLA_KIKITSUKE2;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
						fChecked = TRUE;
					}
				}

				// ==== 逃げられるかチェック
				cScope.Reset();
				cBan.ListUp(KLU_SCOPE, i, &cScope);			// 移動範囲
				iScope = cScope.GetCount();
				for (k = 0; k < iScope; k++) {
					lpMasu = cScope.GetData(k);
					if (!cBan.CheckKiki(KEN_PLAY1, lpMasu->iPosX, lpMasu->iPosY)) {		// 敵利きの無い場所への逃げを生成
						sPly[iDP][iPlyCount].lpPly->AddData(lpKoma);
						sPly[iDP][iPlyCount].lpPly->AddData(lpMasu->iPosX, lpMasu->iPosY);
						sPly[iDP][iPlyCount].iCreateType = APT_PLA_KIKITSUKE3;
						if (++iPlyCount == iPlyMax)	return iPlyCount;					// 手数＋＋
						fChecked = TRUE;
					}
				}

				if (fChecked)	break;
			}
		}
	}

	return	iPlyCount;
}

//********** [攻撃] タダで取れる敵駒があるか・成れるかチェック：取る手生成
int	CBrain::PLA_Tadadori(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k, iKiki, iKKCount;
	int			iKK[96];
	LPKBASE		lpKoma, lpMasu;
	CKomaList	cScope;

	for (i = KP_FU1; i <= KP_ZOU; i++) {
		if (!cBan.LAD(i))	continue;	// 存在せず
		lpKoma = &cBan.GetKoma(i);

		// ***** 足の無い敵駒を抽出
		if (!cBan.CheckKiki(KEN_PLAY1, i)) {		// 足
			if (iKKCount = cBan.EnumKiki(KEN_AI1, i, iKK)) {	// ***** 味方の利きのある場合
				// ==== 取る
				for (j = 0; j < iKKCount; j++) {
					sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK[j]));
					sPly[iDP][iPlyCount].lpPly->AddData(lpKoma->iPosX, lpKoma->iPosY);
					sPly[iDP][iPlyCount].iCreateType = APT_PLA_TADADORI1;
					if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
				}
			} else {											// ***** 味方の利きの無い場合
				// ==== 可能なら利きを付ける
				for (j = KA_FU1; j < KA_ZOU; j++) {
					if (!cBan.LAD(j) || !cBan.CheckTerritory(j, lpKoma->iPosX, lpKoma->iPosX))	continue;	// 存在せず or 利き範囲外

					cScope.Reset();
					iKiki = cBan.Kikitsuke(j, i, &cScope);
					for (k = 0; k < iKiki; k++) {
						lpMasu = cScope.GetData(k);
						if (!cBan.CheckKiki(KEN_PLAY1, lpMasu->iPosX, lpMasu->iPosY)) {		// 移動先に敵利きが無いなら利き付けを生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(j));
							sPly[iDP][iPlyCount].lpPly->AddData(lpMasu->iPosX, lpMasu->iPosY);
							sPly[iDP][iPlyCount].iCreateType = APT_PLA_TADADORI2;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
					}
				}
			}
		}
	}

	return	iPlyCount;
}

//********** [防御] 成ってくる敵駒があるかチェック：防ぐ手生成
int	CBrain::PLA_Narasezu(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k, l, iKiki;
	LPKBASE		lpMasu;
	CKomaList	cScope;

	// ***** 自陣内で敵利きがあって味方利きの無い空きマスを抽出
	for (i = 1; i <= 4; i++) {	// 一段目～四段目（ＡＩ陣地）
		for (j = 1; j <= 16; j++) {
			if (!cBan.GetNo(j, i) && !cBan.CheckKiki(KEN_AI1, j, i) && cBan.CheckKiki(KEN_PLAY1, j, i)) {		// 味方利きが無く敵が成ってくる空きマスをチェック
				// ==== 直接利きが付けられるかチェック
				for (k = KA_FU1; k < KA_ZOU; k++) {
					if (!cBan.LAD(k) || !cBan.CheckTerritory(k, j, i))	continue;	// 存在せず or 利き範囲外
					iKiki = cBan.Kikitsuke(k, j, i, &cScope);
					for (l = 0; l < iKiki; l++) {
						lpMasu = cScope.GetData(l);
						if (!cBan.CheckKiki(KEN_PLAY1, lpMasu->iPosX, lpMasu->iPosY)) {		// 移動先に敵利きが無いなら利き付けを生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(j));
							sPly[iDP][iPlyCount].lpPly->AddData(lpMasu->iPosX, lpMasu->iPosY);
							sPly[iDP][iPlyCount].iCreateType = APT_PLA_NARASEZU1;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
					}
				}
			}
		}
	}

	return	iPlyCount;
}

//********** [攻撃] 成れる駒があるかチェック：成り手生成
int	CBrain::PLA_Nari(int iDP, int iPlyMax, int iPlyCount)
{
	int		i, j, k;
	int		iKKCount;
	int		iKK[96];

	// ***** 敵陣内で味方利きがあって敵利きの無い空きマスを抽出
	for (i = 9; i <= 12; i++) {	// 九段目～十二段目（プレイヤー陣地）
		for (j = 1; j <= 16; j++) {
			if (!cBan.GetNo(j, i) && !cBan.CheckKiki(KEN_PLAY1, j, i) && cBan.CheckKiki(KEN_AI1, j, i)) {		// 敵利きが無く味方が成れる空きマスをチェック
				iKKCount = cBan.EnumKiki(KEN_AI1, i, j, iKK);
				for (k = 0; k < iKKCount; k++) {							// 成る手全部生成	※成る成らずは後で処理。
					sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(k));
					sPly[iDP][iPlyCount].lpPly->AddData(j, i);
					sPly[iDP][iPlyCount].iCreateType = APT_PLA_NARI1;
					if (++iPlyCount == iPlyMax)	return iPlyCount;			// 手数＋＋
				}
			}
		}
	}

	return	iPlyCount;
}

//********** [防御・攻撃] 足がある駒の取り合い評価：取る手生成
int	CBrain::PLA_Toriai(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j;
	int			iKKCount;
	int			iKK[96];
	LPKBASE		lpKoma;

	for (i = KP_FU1; i <= KP_ZOU; i++) {
		if (!cBan.LAD(i))	continue;	// 存在せず
		lpKoma = &cBan.GetKoma(i);

		// ***** 足のある敵駒を抽出
		if (cBan.CheckKiki(KEN_PLAY1, i)		// 両方の利きがあり、敵利きより多い・駒損が少ないなら
		&&	cBan.CheckKiki(KEN_AI1  , i)
		&&	cBan.LAG(i) < 0) {
			iKKCount = cBan.EnumKiki(KEN_AI1, i, iKK);
			for (j = 0; j < iKKCount; j++) {
				sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK[j]));
				sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(i));
				sPly[iDP][iPlyCount].iCreateType = APT_PLA_TORIAI1;
				if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
			}
		}
	}

	return	iPlyCount;
}

//********** 自殺手以外を全部生成
int	CBrain::PLA_Nokori(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k, l;
	int			iIndex, iLV1, iLV2, iLV3;
	int			iChart[3][KA_ZOU-KA_FU1+1][64][2], iChartCount[3][KA_ZOU-KA_FU1+1];
	ULONG		iMask, *lpMKiki, *lpEKiki;
	LPKBASE		lpMasu;
	CKomaList	cScope;

	for (i = KA_FU1, l = 0; i <= KA_ZOU; i++, l++) {
		if (!cBan.LAD(i)) {	// 存在せず
			iChartCount[0][l] = iChartCount[1][l] = iChartCount[2][l] = 0;	// カウンタクリア
			continue;
		}

		// ******** 移動範囲リストアップ
		cScope.Reset();
		cBan.ListUp(KLU_SCOPE, i, &cScope);		// 移動範囲

		// ******** 優先度別振り分け
		iLV1 = iLV2 = iLV3 = 0;
		if (cScope.GetCount()) {
			iMask  = cBan.GetMask(i);	// 自分の利きマスク
			iIndex = cBan.GetIndex(i);	// 自分の利きインデックス

			for (j = 0; j < cScope.GetCount(); j++) {
				lpMasu = cScope.GetData(j);											// マス情報取得


if (!lpMasu->iPosX || !lpMasu->iPosY){
	OutputDebugString("おかしかーーーー！！！\n");
}


				if (cBan.GetNo(lpMasu->iPosX, lpMasu->iPosY))	continue;			// 取る手は生成済みなのでスキップ

				lpMKiki = cBan.GetKiki(KEN_AI1,   lpMasu->iPosX, lpMasu->iPosY);	// 味方利き取得
				lpEKiki = cBan.GetKiki(KEN_PLAY1, lpMasu->iPosX, lpMasu->iPosY);	// 敵利き取得
				lpMKiki[iIndex] &= ~iMask;											// 自分の利きは消す
				if (lpMKiki[0] || lpMKiki[1]) {
					if (!lpEKiki[0] && !lpEKiki[1]) {		// 味方利き有り・敵利き無し		優先度１
						iChart[0][l][iLV1][0] = lpMasu->iPosX;
						iChart[0][l][iLV1][1] = lpMasu->iPosY;
						iLV1++;
					} else {								// 味方利き有り・敵利き有り		優先度２
						iChart[1][l][iLV2][0] = lpMasu->iPosX;
						iChart[1][l][iLV2][1] = lpMasu->iPosY;
						iLV2++;
					}
				} else if (!lpEKiki[0] && !lpEKiki[1]) {	// 味方利き無し・敵利き無し		優先度３
					iChart[2][l][iLV3][0] = lpMasu->iPosX;
					iChart[2][l][iLV3][1] = lpMasu->iPosY;
					iLV3++;
				}
				lpMKiki[iIndex] |= iMask;											// 自分の利きを戻す	これが必要！！
			}
		}

		iChartCount[0][l] = iLV1;
		iChartCount[1][l] = iLV2;
		iChartCount[2][l] = iLV3;
	}

	// ******** 優先度別生成
	for (i = 0; i < 3; i++) {								// レベルごと
		for (j = KA_FU1, l = 0; j <= KA_ZOU; j++, l++) {		// 駒ごと
			for (k = 0; k < iChartCount[i][l]; k++) {				// 各データ
				sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(j));
				sPly[iDP][iPlyCount].lpPly->AddData(iChart[i][l][k][0], iChart[i][l][k][1]);
				sPly[iDP][iPlyCount].iCreateType = APT_PLA_NOKORI1 + i;
				if (++iPlyCount == iPlyMax)	return iPlyCount;			// 手数＋＋
			}
		}
	}

	return	iPlyCount;
}

//**************************************************************************
//***************** プレイヤーの手（ＡＩ手番の局面）生成 *******************

int	CBrain::PlyListUpP(int iDP, int iPlyMax)		// プレイヤー指し手生成
{
	int		i, iPlyCount = 0;

	//********** 指し手データ初期化
	for (i = 0; i < iPlyMax; i++)
		sPly[iDP][i].lpPly->Reset();

	//********** [防御] 王手されているかチェック：応手生成		※２個以上の敵利き（王手）は有り得ないという前提で処理する。
	iPlyCount = PLP_Oushu(iDP, iPlyMax, iPlyCount);
	if (iPlyCount == -1 || iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [攻撃] 王手可能かチェック：王手生成
	iPlyCount = PLP_Ohte(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [防御] タダで取られる駒があるかチェック：防ぐ手生成
	iPlyCount = PLP_Kikitsuke(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [攻撃] タダで取れる敵駒があるか・成れるかチェック（居食い駒用）：取る手生成
//	ここさ

	//********** [攻撃] タダで取れる敵駒があるか・成れるかチェック：取る手生成
	iPlyCount = PLP_Tadadori(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [防御] 成ってくる敵駒があるかチェック：防ぐ手生成
	iPlyCount = PLP_Narasezu(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [攻撃] 成れる駒があるかチェック：成り手生成
	iPlyCount = PLP_Nari(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** [防御・攻撃] 足がある駒の取り合い評価：取る手生成
	iPlyCount = PLP_Toriai(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** 自殺手以外を全部生成
	iPlyCount = PLP_Nokori(iDP, iPlyMax, iPlyCount);
	if (iPlyCount >= iPlyMax)	return iPlyCount;

	//********** 戻り
	return iPlyCount;
}

//********** [防御] 王手されているかチェック：応手生成		※２個以上の敵利き（王手）は有り得ないという前提で処理する。
int	CBrain::PLP_Oushu(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k;
	int			iKKCount, iKKCount2, iOhte, iOhteType;
	int			iKK[96], iKK2[96];
	CKomaList	cList;
	LPKBASE		lpKoma;
	BOOL		fIgui;

	if (iKKCount = cBan.EnumKiki(KEN_AI1, KP_SHOU, iKK) && !cBan.CheckNioh(0)) {	// 玉が一人の時に 玉にＡＩ駒の利きがあるか？
		iOhte = iKK[0];						// 王手駒の番号
		iOhteType = cBan.GetType(iOhte);	// 王手駒の種類

		// ==== 取れるかチェック
		if (iKKCount2 = cBan.EnumKiki(KEN_PLAY1, iOhte, iKK2)) {		// 王手駒に利いている味方駒を列挙

			// ---- 取る手を全部生成
			for (i = 0; i < iKKCount2; i++) {
				fIgui = FALSE;
				if (iKK2[i] != KP_SHOU) {
					// 玉以外の駒で取る場合は、玉への間接利きをチェック
					if (cBan.CheckIndirectKiki(KP_SHOU, iKK2[i]) == iOhte) {						// 動くと別の王手がある場合
						if ((cBan.GetType(iKK2[i]) & KM_IGUI) && cBan.CheckIgui(iKK2[i], iOhte)) {	// 居食い駒で、居食い可能なら
							if (cBan.CheckIndirectKiki(KP_SHOU, iOhte) <= KA_SHOU)	continue;		// 居食いすると別の王手なのでＮＧ
							fIgui = TRUE;	// 居食いする手生成
						} else {
							continue;		// 取ると別の王手なのでＮＧ
						}
					}
				} else {
					// 玉で取る場合は、移動先に利きがあるかチェック
					if (cBan.CheckKiki(KEN_AI1, cBan.GetX(iOhte), cBan.GetY(iOhte)))	continue;	// 移動先に直接利きがある場合は移動不可
				}
				// 取る手生成
				sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK2[i]));
				sPly[iDP][iPlyCount].lpPly->AddData(cBan.GetX(iOhte), cBan.GetY(iOhte));
				if (fIgui) {
					sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK2[i]));		// 居食い（１手目に戻る）	※王手の応手として２個取りは生成しない。
				}
				sPly[iDP][iPlyCount].iCreateType = APT_PLP_OUSHU1;
				if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
			}
		}

		// ==== 合い駒あるかチェック
		if (iOhteType & KM_RUN) {		// 王手駒が走り駒の場合
			int	iDiffX = cBan.GetX(iOhte) - cBan.GetX(KP_SHOU);		// 王手駒の相対位置Ｘ
			int	iDiffY = cBan.GetY(iOhte) - cBan.GetY(KP_SHOU);		// 王手駒の相対位置Ｙ

			// 飛鷲・角鷹のジャンプチェック		goto使っちゃったゴメン！
			if ((iOhteType & KM_IGUI) && iDiffY == 2) {
				if (LOBYTE(iOhteType) == _KM_KAKUOH && !iDiffX)					goto nige;	// 角鷹のジャンプ先なのでスキップ
				if (LOBYTE(iOhteType) == _KM_HIJU   && absolute(iDiffX) == 2)	goto nige;	// 飛鷲のジャンプ先なのでスキップ
			}

			// 王手駒と玉の間に空きマスがあるなら、受けを生成
			if (maximum(absolute(iDiffX), absolute(iDiffY)) > 1) {
				int	iXStep = sign(iDiffX);
				int	iYStep = sign(iDiffY);

				for (i = cBan.GetX(KP_SHOU) + iXStep, j = cBan.GetY(KP_SHOU) + iYStep;
					 i != cBan.GetX(iOhte) || j != cBan.GetY(iOhte);
					 i += iXStep, j += iYStep) {
					if (!cBan.GetNo(i, j) && (iKKCount2 = cBan.EnumKiki(KEN_PLAY1, i, j, iKK2))) {	// 空きマスに利いている味方駒を列挙
						for (k = 0; k < iKKCount2; k++) {	// 可能な手を全て生成
							if (iKK2[k] == KP_SHOU)	continue;	// 玉は除く
							// 玉への間接利きをチェック
							if (cBan.CheckIndirectKiki(KP_SHOU, iKK2[k]) == iOhte)	continue;	// 移動すると別の王手なのでＮＧ
							// 塞ぐ手生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK2[k]));
							sPly[iDP][iPlyCount].lpPly->AddData(i, j);
							sPly[iDP][iPlyCount].iCreateType = APT_PLP_OUSHU2;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
					}
				}
			}
		}

nige:	// ==== 逃げられるかチェック
		cBan.ListUp(KLU_SCOPE, KP_SHOU, &cList);
		for (i = j = k = 0; i < cList.GetCount(); i++) {
			lpKoma = cList.GetData(i);
			// 直接利きチェック
			if (cBan.CheckKiki(KEN_AI1, lpKoma->iPosX, lpKoma->iPosY))	continue;	// 敵駒が利いている
			// 間接利きチェック
			if (cBan.CheckKiki(KEN_AI3, lpKoma->iPosX, lpKoma->iPosY))	iKK2[j++] = i;	// 敵の間接利きがある
			else														iKK [k++] = i;	// ない
		}
		// 敵の間接利きが無い手を先に生成
		for (i = 0; i < k; i++) {
			sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(KP_SHOU));
			sPly[iDP][iPlyCount].lpPly->AddData(cBan.GetX(iKK[i]), cBan.GetY(iKK[i]));
			sPly[iDP][iPlyCount].iCreateType = APT_PLP_OUSHU3;
			if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
		}
		// 敵の間接利きがある手を生成
		for (i = 0; i < j; i++) {
			sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(KP_SHOU));
			sPly[iDP][iPlyCount].lpPly->AddData(cBan.GetX(iKK2[i]), cBan.GetY(iKK2[i]));
			sPly[iDP][iPlyCount].iCreateType = APT_PLP_OUSHU4;
			if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
		}

		// ==== ここまでに１手も生成出来てない場合は受け無し。
		return -1;
	}

	return	iPlyCount;
}

//********** [攻撃] 王手可能かチェック：王手生成
int	CBrain::PLP_Ohte(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j;
	int			iAKC, iPKC, iAKC2, iPKC2, iKC;
	LPKBASE		lpKoma, lpMasu;
	CKomaList	cList, cScope;

	if (!cBan.CheckNioh(0)) {		// 敵玉が一人の時	→ 二人いる場合は王手は狙わない
		for (i = KP_FU1; i <= KP_SHOU; i++) {
			if (!cBan.LAD(i))	continue;	// 存在せず

			cList.Reset();
			cScope.Reset();

			lpKoma = &cBan.GetKoma(i);
			if (!cBan.CheckTerritory(KA_SHOU, lpKoma->iPosX, lpKoma->iPosY))	continue;	// 利き範囲簡易判定

			iKC = cBan.Kikitsuke(i, KA_SHOU, &cScope);			// 利き付けスコープ リストアップ
			for (j = 0; j < iKC; j++) {
				lpMasu = cScope.GetData(j);
				iPKC  = cBan.CountKiki(KEN_PLAY1, lpMasu->iPosX, lpMasu->iPosY);
				iAKC  = cBan.CountKiki(KEN_AI1  , lpMasu->iPosX, lpMasu->iPosY);
				iPKC2 = cBan.CountKiki(KEN_PLAY3, lpMasu->iPosX, lpMasu->iPosY);
				iAKC2 = cBan.CountKiki(KEN_AI3  , lpMasu->iPosX, lpMasu->iPosY);
				if (!iAKC || iAKC+iAKC2 < iPKC+iPKC2) {			// 敵の利きが無い、または味方の利きが多い場合	※ここの判断は大雑把です。		※現時点では駒は価値が計算に入っていない
					sPly[iDP][iPlyCount].lpPly->AddData(lpKoma);
					sPly[iDP][iPlyCount].lpPly->AddData(lpMasu->iPosX, lpMasu->iPosY);
					sPly[iDP][iPlyCount].iCreateType = APT_PLP_OHTE1;
					if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
				}
			}
		}
	}

	return	iPlyCount;
}

//********** [防御] タダで取られる駒があるかチェック：防ぐ手生成
int	CBrain::PLP_Kikitsuke(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k, l;
	int			iPKC, iKiki, iScope;
	int			iKKCount;
	int			iKK[96], iKK2[96];
	LPKBASE		lpKoma, lpMasu;
	CKomaList	cList, cScope, cKiki;
	BOOL		fChecked;

	cList.Reset();

	for (i = KP_FU1; i <= KP_ZOU; i++) {
		if (!cBan.LAD(i))	continue;	// 存在せず
		fChecked = FALSE;
		lpKoma = &cBan.GetKoma(i);

		// ***** 足の無い味方駒を抽出
		if (!cBan.CheckKiki(KEN_PLAY1, i)) {			// 足

			// ***** その中で敵の利きのある駒を抽出
			iKKCount = cBan.EnumKiki(KEN_AI1, i, iKK);	// 敵利き列挙
			for (j = 0; j < iKKCount; j++) {

				// ==== 取れるかチェック
				if (iPKC = cBan.EnumKiki(KEN_PLAY1, iKK[j], iKK2)) {									// 利きがあるなら
					if (cBan.LAG(iKK[j]) > 0) {		// 敵利きより多いなら・駒損少ないなら
						for (k = 0; k < iPKC; k++) {		// 取る手を全部生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK2[k]));
							sPly[iDP][iPlyCount].lpPly->AddData(cBan.GetX(iKK[j]), cBan.GetY(iKK[j]));
							sPly[iDP][iPlyCount].iCreateType = APT_PLP_KIKITSUKE1;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
					}
				}

				// ==== 足付けられるかチェック
				for (k = KP_FU1; k <= KP_ZOU; k++) {					// 味方駒を一通りチェック
					if (!cBan.LAD(k) || i == k || !cBan.CheckTerritory(k, lpKoma->iPosX, lpKoma->iPosY))	continue;	// 存在せず or 自分自身 or 利き範囲外

					if (iKiki = cBan.Kikitsuke(k, i, &cKiki)) {
						for (l = 0; l < iKiki; l++) {					// 足付け全部生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(k));
							sPly[iDP][iPlyCount].lpPly->AddData(cKiki.GetData(l));
							sPly[iDP][iPlyCount].iCreateType = APT_PLP_KIKITSUKE2;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
						fChecked = TRUE;
					}
				}

				// ==== 逃げられるかチェック
				cScope.Reset();
				cBan.ListUp(KLU_SCOPE, i, &cScope);			// 移動範囲
				iScope = cScope.GetCount();
				for (k = 0; k < iScope; k++) {
					lpMasu = cScope.GetData(k);
					if (!cBan.CheckKiki(KEN_AI1, lpMasu->iPosX, lpMasu->iPosY)) {		// 敵利きの無い場所への逃げを生成
						sPly[iDP][iPlyCount].lpPly->AddData(lpKoma);
						sPly[iDP][iPlyCount].lpPly->AddData(lpMasu->iPosX, lpMasu->iPosY);
						sPly[iDP][iPlyCount].iCreateType = APT_PLP_KIKITSUKE3;
						if (++iPlyCount == iPlyMax)	return iPlyCount;					// 手数＋＋
						fChecked = TRUE;
					}
				}

				if (fChecked)	break;
			}
		}
	}

	return	iPlyCount;
}

//********** [攻撃] タダで取れる敵駒があるか・成れるかチェック：取る手生成
int	CBrain::PLP_Tadadori(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k, iKiki, iKKCount;
	int			iKK[96];
	LPKBASE		lpKoma, lpMasu;
	CKomaList	cScope;

	for (i = KA_FU1; i <= KA_ZOU; i++) {
		if (!cBan.LAD(i))	continue;	// 存在せず
		lpKoma = &cBan.GetKoma(i);

		// ***** 足の無い敵駒を抽出
		if (!cBan.CheckKiki(KEN_AI1, i)) {		// 足
			if (iKKCount = cBan.EnumKiki(KEN_PLAY1, i, iKK)) {	// ***** 味方の利きのある場合
				// ==== 取る
				for (j = 0; j < iKKCount; j++) {
					sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK[j]));
					sPly[iDP][iPlyCount].lpPly->AddData(lpKoma->iPosX, lpKoma->iPosY);
					sPly[iDP][iPlyCount].iCreateType = APT_PLP_TADADORI1;
					if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
				}
			} else {											// ***** 味方の利きの無い場合
				// ==== 可能なら利きを付ける
				for (j = KP_FU1; j < KP_ZOU; j++) {
					if (!cBan.LAD(j) || !cBan.CheckTerritory(j, lpKoma->iPosX, lpKoma->iPosX))	continue;	// 存在せず or 利き範囲外

					cScope.Reset();
					iKiki = cBan.Kikitsuke(j, i, &cScope);
					for (k = 0; k < iKiki; k++) {
						lpMasu = cScope.GetData(k);
						if (!cBan.CheckKiki(KEN_AI1, lpMasu->iPosX, lpMasu->iPosY)) {		// 移動先に敵利きが無いなら利き付けを生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(j));
							sPly[iDP][iPlyCount].lpPly->AddData(lpMasu->iPosX, lpMasu->iPosY);
							sPly[iDP][iPlyCount].iCreateType = APT_PLP_TADADORI2;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
					}
				}
			}
		}
	}

	return	iPlyCount;
}

//********** [防御] 成ってくる敵駒があるかチェック：防ぐ手生成
int	CBrain::PLP_Narasezu(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k, l, iKiki;
	LPKBASE		lpMasu;
	CKomaList	cScope;

	// ***** 自陣内で敵利きがあって味方利きの無い空きマスを抽出
	for (i = 9; i <= 12; i++) {	//  九段目～十二段目（プレイヤー陣地）
		for (j = 1; j <= 16; j++) {
			if (!cBan.GetNo(j, i) && !cBan.CheckKiki(KEN_PLAY1, j, i) && cBan.CheckKiki(KEN_AI1, j, i)) {		// 味方利きが無く敵が成ってくる空きマスをチェック
				// ==== 直接利きが付けられるかチェック
				for (k = KP_FU1; k < KP_ZOU; k++) {
					if (!cBan.LAD(k) || !cBan.CheckTerritory(k, j, i))	continue;	// 存在せず or 利き範囲外
					iKiki = cBan.Kikitsuke(k, j, i, &cScope);
					for (l = 0; l < iKiki; l++) {
						lpMasu = cScope.GetData(l);
						if (!cBan.CheckKiki(KEN_AI1, lpMasu->iPosX, lpMasu->iPosY)) {		// 移動先に敵利きが無いなら利き付けを生成
							sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(j));
							sPly[iDP][iPlyCount].lpPly->AddData(lpMasu->iPosX, lpMasu->iPosY);
							sPly[iDP][iPlyCount].iCreateType = APT_PLP_NARASEZU1;
							if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
						}
					}
				}
			}
		}
	}

	return	iPlyCount;
}

//********** [攻撃] 成れる駒があるかチェック：成り手生成
int	CBrain::PLP_Nari(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k;
	int			iKKCount;
	int			iKK[96];

	// ***** 敵陣内で味方利きがあって敵利きの無い空きマスを抽出
	for (i = 1; i <= 4; i++) {	// 一段目～四段目（ＡＩ陣地）
		for (j = 1; j <= 16; j++) {
			if (!cBan.GetNo(j, i) && !cBan.CheckKiki(KEN_AI1, j, i) && cBan.CheckKiki(KEN_PLAY1, j, i)) {		// 敵利きが無く味方が成れる空きマスをチェック
				iKKCount = cBan.EnumKiki(KEN_PLAY1, i, j, iKK);
				for (k = 0; k < iKKCount; k++) {							// 成る手全部生成	※成る成らずは後で処理。
					sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(k));
					sPly[iDP][iPlyCount].lpPly->AddData(j, i);
					sPly[iDP][iPlyCount].iCreateType = APT_PLP_NARI1;
					if (++iPlyCount == iPlyMax)	return iPlyCount;			// 手数＋＋
				}
			}
		}
	}

	return	iPlyCount;
}

//********** [防御・攻撃] 足がある駒の取り合い評価：取る手生成
int	CBrain::PLP_Toriai(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j;
	int			iKKCount;
	int			iKK[96];
	LPKBASE		lpKoma;

	for (i = KA_FU1; i <= KA_ZOU; i++) {
		if (!cBan.LAD(i))	continue;	// 存在せず
		lpKoma = &cBan.GetKoma(i);

		// ***** 足のある敵駒を抽出
		if (cBan.CheckKiki(KEN_AI1  , i)		// 両方の利きがあり、敵利きより多い・駒損が少ないなら
		&&	cBan.CheckKiki(KEN_PLAY1, i)
		&&	cBan.LAG(i) > 0) {
			iKKCount = cBan.EnumKiki(KEN_PLAY1, i, iKK);
			for (j = 0; j < iKKCount; j++) {
				sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(iKK[j]));
				sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(i));
				sPly[iDP][iPlyCount].iCreateType = APT_PLP_TORIAI1;
				if (++iPlyCount == iPlyMax)	return iPlyCount;	// 手数＋＋
			}
		}
	}

	return	iPlyCount;
}

//********** 自殺手以外を全部生成
int	CBrain::PLP_Nokori(int iDP, int iPlyMax, int iPlyCount)
{
	int			i, j, k, l;
	int			iIndex, iLV1, iLV2, iLV3;
	int			iChart[3][KP_ZOU-KP_FU1+1][64][2], iChartCount[3][KP_ZOU-KP_FU1+1];
	ULONG		iMask, *lpMKiki, *lpEKiki;
	LPKBASE		lpMasu;
	CKomaList	cScope;

	for (i = KP_FU1, l = 0; i <= KP_ZOU; i++, l++) {
		if (!cBan.LAD(i)) {			// 存在せず
			iChartCount[0][l] = iChartCount[1][l] = iChartCount[2][l] = 0;	// カウンタクリア
			continue;
		}

		// ******** 移動範囲リストアップ
		cScope.Reset();
		cBan.ListUp(KLU_SCOPE, i, &cScope);		// 移動範囲

		// ******** 優先度別振り分け
		iLV1 = iLV2 = iLV3 = 0;

		if (cScope.GetCount()) {
			iMask  = cBan.GetMask(i);	// 自分の利きマスク
			iIndex = cBan.GetIndex(i);	// 自分の利きインデックス

			for (j = 0; j < cScope.GetCount(); j++) {
				lpMasu = cScope.GetData(j);											// マス情報取得
				if (cBan.GetNo(lpMasu->iPosX, lpMasu->iPosY))	continue;			// 取る手は生成済みなのでスキップ

				lpMKiki = cBan.GetKiki(KEN_PLAY1, lpMasu->iPosX, lpMasu->iPosY);	// 味方利き取得
				lpEKiki = cBan.GetKiki(KEN_AI1  , lpMasu->iPosX, lpMasu->iPosY);	// 敵利き取得
				lpMKiki[iIndex] &= ~iMask;											// 自分の利きは消す
				if (lpMKiki[0] || lpMKiki[1]) {
					if (!lpEKiki[0] && !lpEKiki[1]) {		// 味方利き有り・敵利き無し		優先度１
						iChart[0][l][iLV1][0] = lpMasu->iPosX;
						iChart[0][l][iLV1][1] = lpMasu->iPosY;
						iLV1++;
					} else {								// 味方利き有り・敵利き有り		優先度２
						iChart[1][l][iLV2][0] = lpMasu->iPosX;
						iChart[1][l][iLV2][1] = lpMasu->iPosY;
						iLV2++;
					}
				} else if (!lpEKiki[0] && !lpEKiki[1]) {	// 味方利き無し・敵利き無し		優先度３
					iChart[2][l][iLV3][0] = lpMasu->iPosX;
					iChart[2][l][iLV3][1] = lpMasu->iPosY;
					iLV3++;
				}
				lpMKiki[iIndex] |= iMask;											// 自分の利きを戻す	これが必要！！
			}
		}

		iChartCount[0][l] = iLV1;
		iChartCount[1][l] = iLV2;
		iChartCount[2][l] = iLV3;
	}

	// ******** 優先度別生成
	for (i = 0; i < 3; i++) {								// レベルごと
		for (j = KP_FU1, l = 0; j <= KP_ZOU; j++, l++) {		// 駒ごと			※大駒を先にしたほうがいいかも
			for (k = 0; k < iChartCount[i][l]; k++) {				// 各データ
				sPly[iDP][iPlyCount].lpPly->AddData(&cBan.GetKoma(j));
				sPly[iDP][iPlyCount].lpPly->AddData(iChart[i][l][k][0], iChart[i][l][k][1]);
				sPly[iDP][iPlyCount].iCreateType = APT_PLP_NOKORI1 + i;
				if (++iPlyCount == iPlyMax)	return iPlyCount;			// 手数＋＋
			}
		}
	}

	return	iPlyCount;
}

//	すでに王手なら	∞点 or －∞点
//	生きている駒に得点
//	敵・味方への利き具合に得点
//	成れる駒に得点
//	駒のポジションに得点
//	・
//	・
//	・
//	・

int	CBrain::PlyScoring()			// 局面採点（ＡＩが有利なほど高得点）
{
	int		i;
	int		iScore = 0;

	// **************** 王手チェック
	// ***** ＡＩ
	if (!cBan.CheckNioh(0) && cBan.CheckKiki(KEN_PLAY1, KA_SHOU)) return -MAX_VALUE;		// 王手されとるで！

	// ***** プレイヤー
	if (!cBan.CheckNioh(1) && cBan.CheckKiki(KEN_AI1  , KP_SHOU)) return  MAX_VALUE;		// 王手しとるで！

	// **************** 採点
	iScore = 0;

	// ***** ＡＩ
	for (i = KA_FU1; i <= KA_SHOU; i++) {
		if (!cBan.LAD(i))	continue;	// 存在せず
		RFKBASE	cKoma = cBan.GetKoma(i);		// 駒情報

		// **************** 駒／利き具合の採点
		iScore += cBan.GetPrice(i);						// 駒の存在
		iScore += cBan.CountKiki(KEN_AI2  , i) * 10;	// 味方に付けている利き		×１０
		iScore += cBan.CountKiki(KEN_PLAY2, i) * 50;	// 敵に付けている直接利き	×５０
		iScore += cBan.CountKiki(KEN_PLAY4, i) * 20;	// 敵に付けている間接利き	×２０
		if (cBan.CheckKiki(KEN_AI1, i) && cBan.CheckKiki(KEN_PLAY1, i)) {
			iScore += cBan.LAG(i);			// 取り合い評価
		}

		// **************** 駒のポジションの採点
		// 居食いされる場所は大幅減点
		if (absolute(cKoma.iPosX - cBan.GetX(KP_SHI)) <= 1
		&&  absolute(cKoma.iPosY - cBan.GetY(KP_SHI)) <= 1)	iScore -= cBan.GetPrice(i);
		// 駒別採点
		switch (iStage) {
			case 0 :	iScore += PosScoringA1(i);	break;
			case 1 :	iScore += PosScoringA2(i);	break;
			case 2 :	iScore += PosScoringA3(i);	break;
			default:	break;
		}

	}

	// ***** プレイヤー
	for (i = KP_FU1; i <= KP_SHOU; i++) {
		if (!cBan.LAD(i))	continue;	// 存在せず
		RFKBASE	cKoma = cBan.GetKoma(i);		// 駒情報

		// **************** 駒／利き具合の採点
		if (!cBan.LAD(i))	continue;	// 存在せず
		iScore -= cBan.GetPrice(i);						// 駒の存在
		iScore -= cBan.CountKiki(KEN_PLAY2, i) * 10;	// 味方に付けている利き		×１０
		iScore -= cBan.CountKiki(KEN_AI2  , i) * 50;	// 敵に付けている直接利き	×５０
		iScore -= cBan.CountKiki(KEN_AI4  , i) * 20;	// 敵に付けている間接利き	×２０
		if (cBan.CheckKiki(KEN_AI1, i) && cBan.CheckKiki(KEN_PLAY1, i)) {
			iScore += cBan.LAG(i);			// 取り合い評価
		}

		// **************** 駒のポジションの採点
		// 居食いされる場所は大幅減点
		if (absolute(cKoma.iPosX - cBan.GetX(KA_SHI)) <= 1
		&&  absolute(cKoma.iPosY - cBan.GetY(KA_SHI)) <= 1)	iScore += cBan.GetPrice(i);
		// 駒別採点
		switch (iStage) {
			case 0 :	iScore -= PosScoringA1(i);	break;
			case 1 :	iScore -= PosScoringA2(i);	break;
			case 2 :	iScore -= PosScoringA3(i);	break;
			default:	break;
		}
	}

	return iScore;
}

int	CBrain::PosScoringA1(int iNo)		// ポジション採点サブ (ＡＩ序盤)
{
	// 序盤は足を重視する。
	// 足が無い場合の減点幅は駒によって変える。

	RFKBASE	cKoma = cBan.GetKoma(iNo);			// 駒情報
	int		iType = LOBYTE(cBan.GetType(iNo));	// 駒種類
	int		iNo2;
	int		iScore = 0;

	// ********************** 駒別処理
	switch (iType) {			// 駒種類別に処理する。
		// ************* 歩兵
		// 足があるなら中段の一歩先が高得点
		// 向かいの敵歩が無いなら加点
		case _KM_FU :
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iNo2 = KA_FU12-iNo+KP_FU1;			// 向かいの敵歩番号
				if (!cBan.LAD(iNo2)) {					// 向かいの敵歩があるなら
					iScore += (3 - absolute(cBan.GetY(iNo2) - cKoma.iPosY - 2)) * 100;	// 敵歩の２つ手前が最高
				} else if (cBan.LAG(iNo) >= 100) {		// その位置が有利なら
					iScore += (cBan.GetY(iNo) - 4) * 30;
				}
			} else {
				iScore -= 100;	// 足が無いなら減点
			}
			break;
		}

		// ************* 仲人
		// 足があるなら中段の一歩先が高得点
		// 向かいの敵仲人が無いなら加点
		case _KM_CHUNIN	:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iNo2 = KA_CHU2-iNo+KP_CHU1;			// 向かいの敵仲人
				if (!cBan.LAD(iNo2)) {					// 向かいの敵仲人があるなら
					iScore += (4 - absolute(7 - cKoma.iPosY)) * 100;	// ７段目が最高
				} else if (!cBan.LAD(iNo2)) {		// 向かいの敵仲人が無いなら
					iScore += 100;					// 加点(取る手を促す)
				}
				
			} else {
				iScore -= 100;	// 足が無いなら減点
			}
			break;
		}

		// ************* 攻撃用小駒
		// 敵陣に近いほど高得点
		case _KM_DOUSHO	:
		case _KM_GINSHO	:
		case _KM_MOUHYO	:
		case _KM_KILIN	:
		case _KM_HOUOU	:
		case _KM_NARICHU:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += cKoma.iPosY  * 150;		// 前に進むほど高得点
			} else {
				iScore -= 800;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 防御用小駒
		// 玉に近いほど高得点
		case _KM_KINSHO	:
		case _KM_TOKIN	:
		case _KM_MOUKO	:
		{
			RFKBASE	cShou = cBan.GetKoma(KA_SHOU);	// 王将

			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				if (cKoma.iPosX < cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX - 1) + absolute(cKoma.iPosY - cShou.iPosY + 1)) * 8;
				} else if (cKoma.iPosX > cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX + 1) + absolute(cKoma.iPosY - cShou.iPosY + 1)) * 8;
				} else {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX    ) + absolute(cKoma.iPosY - cShou.iPosY + 1)) * 8;
				}
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* ヤリ駒
		// とくに何もせず。
		case _KM_KYOUSHA:
		case _KM_HENSHA	:
		case _KM_SHUGYO	:
		case _KM_NARIGIN:
			break;

		// ************* 横行
		// ３・４段目に近いほど高得点
		// １・１２筋に居座ったままでは減点
		case _KM_OUGYO	:
		case _KM_NARIDO	:
		{
			static int	iOugyo_X[12] = { -100, 100, 80, 70, 60, 50, 50, 60, 70, 80, 100, -100 };
			static int	iOugyo_Y[12] = {  100, 150,200,200,150,100, 50,  0,  0,  0,   0,    0 };

			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += iOugyo_X[cKoma.iPosX-1] + iOugyo_Y[cKoma.iPosY-1];
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 攻撃用大駒・走り駒
		// 序盤・中盤は下段にいるほど高得点
		// 遠い敵への利きを付けているほど高得点
		case _KM_KAKU	:
		case _KM_NARIHYO:
		case _KM_HISHA	:
		case _KM_NARIKIN:
		case _KM_RYUME	:
		case _KM_NARIKAKU:
		case _KM_RYUOH	:
		case _KM_NARIHI	:
		case _KM_KAKUOH	:
		case _KM_HIJU 	:
		case _KM_HONOH	:
		case _KM_NARIHO	:
		case _KM_HIROKU	:
		case _KM_HAKUKU	:
		case _KM_KEIGEI	:
		case _KM_HIGYU	:
		case _KM_HONCHO	:
		{
			static int	iOgoma_Y[12] = { 200, 200, 200, 150, 100, 50, 40, 30, 20, 10, 0, 0  };
			int			i, iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += iOgoma_Y[cKoma.iPosY-1];
				iKKCount = cBan.EnumKiki(KEN_PLAY2, iNo, iKK);
				for (i = 0; i < iKKCount; i++) {
					RFKBASE cTeki = cBan.GetKoma(iKK[i]);
					iScore += (absolute(cKoma.iPosX - cTeki.iPosX) + absolute(cKoma.iPosY - cTeki.iPosY)) * 10;
				}
			} else {
				iScore -= 800;		// 足が無いなら減点(大幅減点)
			}

			break;
		}

		// ************* 獅子
		// 陣頭を検出して、そこに寄るほど高得点
		// 足が無い場合は大幅減点
		// 獅子以外の足のある敵の直接利きがある場合は大幅減点
		case _KM_SHISHI	:
		case _KM_NARIKI	:
		{
			int		i;
			int		iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_AI1, iNo)) {			// 足がある場合
				iKKCount = cBan.EnumKiki(KEN_PLAY1, iNo, iKK);
				if (iKKCount) {		// 敵駒が利いている
					for (i = 0; i < iKKCount; i++) {
						if (iKK[i] == KP_SHI)				continue;	// 敵獅子
						if (!cBan.CheckKiki(KEN_PLAY1, i))	continue;	// 利き駒に足が無い
						iScore -= 5000;		// 取れない敵に利き付けられているなら減点(大幅減点)
					}
				} else {			// 敵駒が利いていないなら
					iScore += (-absolute(6 - cKoma.iPosY) + 10) * 100;	// ６段目が一番良い
				}
			} else {
				iScore -= 10000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 酔象
		// 自陣内で王から遠いほど高得点（二王狙い準備）
		case _KM_SUIZO	:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {			// 足がある場合
				if (cKoma.iPosY > 5) {
					iScore -= 200;		// 自陣外は減点
				} else {
					if (cKoma.iPosX != 1 && cKoma.iPosX != 12) {						// １・１２筋でないなら
						iScore += absolute(cBan.GetX(KA_SHOU) - cKoma.iPosX) * 100;		// 玉から遠いほど加点
					} else {
						iScore -= 200;		// １・１２筋は減点
					}
				}
			} else {
				iScore -= 500;		// 足が無いなら減点(大幅減点)
			}

			break;
		}

		// ************* 王将
		// 玉の堅さを採点
		case _KM_OUSHO	:
		{
			int		i, iKKCount, iKK[96];
			int		iDef;

//			if (!cBan.CheckNioh(0) && cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 玉が一人の時の敵利き(王手)
//				iScore = -MAX_VALUE;		// 王手されとるで。
//				break;
//			}
			// 玉の堅さを採点
			if (cKoma.iPosX >= 2) {		// 右
				iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KA_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosX <= 11) {	// 左
				iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KA_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosY <= 11) {	// 上
				iDef = cBan.GetNo(cKoma.iPosX    , cKoma.iPosY + 1);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KA_SHOU)	iScore += 50;
				}
				if (cKoma.iPosX >= 2) {		// 右上
					iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY + 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KA_SHOU)	iScore += 50;
					}
				}
				if (cKoma.iPosX <= 11) {	// 左上
					iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY + 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KA_SHOU)	iScore += 50;
					}
				}
			}

			break;
		}

		// ************* 太子
		// 序盤は計算外
		case _KM_TAISHI	:
			break;

		default	:
			break;
	}

	return iScore;
}

int	CBrain::PosScoringA2(int iNo)		// ポジション採点サブ (ＡＩ中盤)
{
	// 中盤も足を重視する。

	RFKBASE	cKoma = cBan.GetKoma(iNo);			// 駒情報
	int		iType = LOBYTE(cBan.GetType(iNo));	// 駒種類
	int		iNo2;
	int		iScore = 0;

	// ********************** 駒別処理
	switch (iType) {			// 駒種類別に処理する。
		// ************* 歩兵
		// 足があるなら中段の一歩先が高得点
		// 向かいの敵歩が無いなら加点
		case _KM_FU :
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iNo2 = KA_FU12-iNo+KP_FU1;			// 向かいの敵歩番号
				if (!cBan.LAD(iNo2)) {					// 向かいの敵歩があるなら
					iScore += (3 - absolute(cBan.GetY(iNo2) - cKoma.iPosY - 2)) * 100;	// 敵歩の２つ手前が最高
				} else if (cBan.LAG(iNo) >= 100) {		// その位置が有利なら
					iScore += (cBan.GetY(iNo) - 4) * 30;
				}
			} else {
				iScore -= 100;	// 足が無いなら減点
			}
			break;
		}

		// ************* 仲人
		// 足があるなら中段の一歩先が高得点
		// 向かいの敵仲人が無いなら加点
		case _KM_CHUNIN	:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iNo2 = KA_CHU2-iNo+KP_CHU1;			// 向かいの敵仲人
				if (!cBan.LAD(iNo2)) {					// 向かいの敵仲人があるなら
					iScore += (4 - absolute(7 - cKoma.iPosY)) * 100;	// ７段目が最高
				} else if (!cBan.LAD(iNo2)) {		// 向かいの敵仲人が無いなら
					iScore += 100;					// 加点(取る手を促す)
				}
				
			} else {
				iScore -= 100;	// 足が無いなら減点
			}
			break;
		}

		// ************* 攻撃用小駒
		// 敵陣に近いほど高得点
		// 足があるほど高得点
		case _KM_DOUSHO	:
		case _KM_GINSHO	:
		case _KM_MOUHYO	:
		case _KM_KILIN	:
		case _KM_HOUOU	:
		case _KM_NARICHU:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += cKoma.iPosY  * 100;		// 前に進むほど高得点
				iScore += (cBan.CountKiki(KEN_AI1, iNo) + cBan.CountKiki(KEN_AI3, iNo)) * 50;	// 足の数だけ加点
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 防御用小駒
		// 玉に近いほど高得点
		case _KM_KINSHO	:
		case _KM_TOKIN	:
		case _KM_MOUKO	:
		{
			RFKBASE	cShou = cBan.GetKoma(KA_SHOU);	// 王将

			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				if (cKoma.iPosX < cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX - 1) + absolute(cKoma.iPosY - cShou.iPosY + 1)) * 8;
				} else if (cKoma.iPosX > cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX + 1) + absolute(cKoma.iPosY - cShou.iPosY + 1)) * 8;
				} else {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX    ) + absolute(cKoma.iPosY - cShou.iPosY + 1)) * 8;
				}
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* ヤリ駒
		// 今のところ何もせず
		case _KM_KYOUSHA:
		case _KM_HENSHA	:
		case _KM_SHUGYO	:
		case _KM_NARIGIN:
			break;

		// ************* 横行
		// ３・４段目に近いほど高得点
		// １・１２筋に居座ったままでは減点
		case _KM_OUGYO	:
		case _KM_NARIDO	:
		{
			static int	iOugyo_X[12] = { -100, 100, 80, 70, 60, 50, 50, 60, 70, 80, 100, -100 };
			static int	iOugyo_Y[12] = {  100, 150,200,200,150,100, 50,  0,  0,  0,   0,    0 };

			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += iOugyo_X[cKoma.iPosX-1] + iOugyo_Y[cKoma.iPosY-1];
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 攻撃用大駒・走り駒
		// 序盤・中盤は下段にいるほど高得点
		// 遠い敵への利きを付けているほど高得点
		case _KM_KAKU	:
		case _KM_NARIHYO:
		case _KM_HISHA	:
		case _KM_NARIKIN:
		case _KM_RYUME	:
		case _KM_NARIKAKU:
		case _KM_RYUOH	:
		case _KM_NARIHI	:
		case _KM_KAKUOH	:
		case _KM_HIJU 	:
		case _KM_HONOH	:
		case _KM_NARIHO	:
		case _KM_HIROKU	:
		case _KM_HAKUKU	:
		case _KM_KEIGEI	:
		case _KM_HIGYU	:
		case _KM_HONCHO	:
		{
			static int	iOgoma_Y[12] = { 200, 200, 200, 150, 100, 50, 40, 30, 20, 10, 0, 0  };
			int			i, iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += iOgoma_Y[cKoma.iPosY-1];
				iKKCount = cBan.EnumKiki(KEN_PLAY2, iNo, iKK);
				for (i = 0; i < iKKCount; i++) {
					RFKBASE cTeki = cBan.GetKoma(iKK[i]);
					iScore += (absolute(cKoma.iPosX - cTeki.iPosX) + absolute(cKoma.iPosY - cTeki.iPosY)) * 10;
				}
			} else {
				iScore -= 800;		// 足が無いなら減点(大幅減点)
			}

			break;
		}

		// ************* 獅子
		// 足が無い場合は大幅減点
		// 獅子以外の足のある敵の直接利きがある場合は大幅減点
		case _KM_SHISHI	:
		case _KM_NARIKI	:
		{
			int		i;
			int		iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_AI1, iNo)) {			// 足がある場合
				iKKCount = cBan.EnumKiki(KEN_PLAY1, iNo, iKK);
				if (iKKCount) {		// 敵駒が利いている
					for (i = 0; i < iKKCount; i++) {
						if (iKK[i] == KP_SHI)				continue;	// 敵獅子
						if (!cBan.CheckKiki(KEN_PLAY1, i))	continue;	// 利き駒に足が無い
						iScore -= 5000;		// 取れない敵に利き付けられているなら減点(大幅減点)
					}
				} else {			// 敵駒が利いていないなら
					iScore += (-absolute(6 - cKoma.iPosY) + 10) * 100;	// ６段目が一番良い
				}
			} else {
				iScore -= 10000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 酔象
		// 
		case _KM_SUIZO	:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += cKoma.iPosY  * 100;		// 前に進むほど高得点
				iScore += (cBan.CountKiki(KEN_AI1, iNo) + cBan.CountKiki(KEN_AI3, iNo)) * 150;	// 足の数だけ加点
			} else {
				iScore -= 1000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 王将
		// 玉の堅さを採点
		// 敵の間接利きの数だけ減点
		case _KM_OUSHO	:
		{
			int		i, iKKCount, iKK[96];
			int		iDef;

//			if (!cBan.CheckNioh(0) && cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 玉が一人の時の敵利き(王手)
//				iScore = -MAX_VALUE;		// 王手されとるで。
//				break;
//			}

			iScore -= cBan.CheckKiki(KEN_PLAY3, iNo) * 100;		// 敵の間接利きの数だけ減点

			// 玉の堅さを採点
			if (cKoma.iPosX >= 2) {		// 右
				iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KA_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosX <= 11) {	// 左
				iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KA_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosY <= 11) {	// 上
				iDef = cBan.GetNo(cKoma.iPosX    , cKoma.iPosY + 1);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KA_SHOU)	iScore += 50;
				}
				if (cKoma.iPosX >= 2) {		// 右上
					iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY + 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KA_SHOU)	iScore += 50;
					}
				}
				if (cKoma.iPosX <= 11) {	// 左上
					iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY + 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KA_SHOU)	iScore += 50;
					}
				}
			}
			break;
		}

		// ************* 太子
		// 安全な場所へとどまる
		case _KM_TAISHI	:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += cBan.CountKiki(KEN_AI1, iNo) * 200;	// 足の数だけ加点
				iScore += cBan.CountKiki(KEN_AI3, iNo) *  50;	// 足の数だけ加点
			} else {
				iScore -= 1500;			// 足が無いなら減点(大幅減点)
			}
			break;
		}

		default	:
			break;
	}


	return iScore;
}

int	CBrain::PosScoringA3(int iNo)		// ポジション採点サブ (ＡＩ終盤)
{
	// 終盤は攻撃駒の足は重視しない
	// 玉を自陣内の駒でできるだけ固める

	RFKBASE	cKoma = cBan.GetKoma(iNo);			// 駒情報
	int		iType = LOBYTE(cBan.GetType(iNo));	// 駒種類
	int		iScore = 0;

	// ********************** 駒別処理
	switch (iType) {			// 駒種類別に処理する。
		// ************* 歩兵・仲人
		// 防御と関係無いなら前進させる
		case _KM_FU :
		case _KM_CHUNIN	:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				if (!cBan.CheckKiki(KEN_PLAY1, iNo) && !cBan.CheckKiki(KEN_PLAY1, cKoma.iPosX, cKoma.iPosY - 1)) {	// 元の位置にも現在位置にも敵利きが無い場合
					iScore += cKoma.iPosY  * 50;		// 前に進むほど高得点
				}
			}
			break;
		}

		// ************* 攻撃用小駒
		// 敵玉に近づくほど高得点
		// 足があるほど高得点
		case _KM_DOUSHO	:
		case _KM_GINSHO	:
		case _KM_MOUHYO	:
		case _KM_KILIN	:
		case _KM_HOUOU	:
		case _KM_NARICHU:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += cKoma.iPosY  * 100;		// 前に進むほど高得点
				iScore += (cBan.CountKiki(KEN_AI1, iNo) + cBan.CountKiki(KEN_AI3, iNo)) * 50;	// 足の数だけ加点
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 防御用小駒
		// 玉に近いほど高得点
		case _KM_KINSHO	:
		case _KM_TOKIN	:
		case _KM_MOUKO	:
		{
			RFKBASE	cShou = cBan.GetKoma(KA_SHOU);	// 王将

			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				if (cKoma.iPosX < cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX - 1) + absolute(cKoma.iPosY - cShou.iPosY + 1)) * 8;
				} else if (cKoma.iPosX > cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX + 1) + absolute(cKoma.iPosY - cShou.iPosY + 1)) * 8;
				} else {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX    ) + absolute(cKoma.iPosY - cShou.iPosY + 1)) * 8;
				}
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* ヤリ駒
		// 今のところ何もせず
		case _KM_KYOUSHA:
		case _KM_HENSHA	:
		case _KM_SHUGYO	:
		case _KM_NARIGIN:
			break;

		// ************* 横行
		// ３・４段目に近いほど高得点
		// １・１２筋に居座ったままでは減点
		case _KM_OUGYO	:
		case _KM_NARIDO	:
		{
			static int	iOugyo_X[12] = { -100, 100, 80, 70, 60, 50, 50, 60, 70, 80, 100, -100 };
			static int	iOugyo_Y[12] = {  100, 150,200,200,150,100, 50,  0,  0,  0,   0,    0 };

			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += iOugyo_X[cKoma.iPosX-1] + iOugyo_Y[cKoma.iPosY-1];
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 防御用大駒・走り駒
		// 自陣に防衛線を張る
		case _KM_HISHA	:
		case _KM_KAKU	:
		case _KM_NARIHYO:
		case _KM_NARIKIN:
		{
			RFKBASE	cShou = cBan.GetKoma(KA_SHOU);	// 王将

			// 自陣に近く、足を多くつけている場所へ
			if (cBan.CheckKiki(KEN_AI1, iNo) && cKoma.iPosY <= 4) {
				iScore += (5 - absolute(cKoma.iPosY - cShou.iPosY)) * 50;						// 玉に寄る (Ｙのみ)
				iScore += (cBan.CountKiki(KEN_AI2, iNo) + cBan.CountKiki(KEN_AI4, iNo)) * 100;	// 足をつけている数に加点
			} else {
				iScore -= 1000;		// 足が無い場合は減点
			}

			break;
		}

		// ************* 攻撃用大駒・走り駒
		// 終盤は前線へ出る
		// 可能なら王手する
		// 敵玉へ間接利きをつける
		case _KM_RYUME	:
		case _KM_NARIKAKU:
		case _KM_RYUOH	:
		case _KM_NARIHI	:
		case _KM_KAKUOH	:
		case _KM_HIJU 	:
		case _KM_HONOH	:
		case _KM_NARIHO	:
		case _KM_HIROKU	:
		case _KM_HAKUKU	:
		case _KM_KEIGEI	:
		case _KM_HIGYU	:
		case _KM_HONCHO	:
		{
			static int	iOgoma_Y[12] = { 200, 200, 200, 150, 100, 50, 40, 30, 20, 10, 0, 0  };
//			int			iKKCount, iKK[96];

			RFKBASE	cShou = cBan.GetKoma(KP_SHOU);	// 敵王将

			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += (25 - absolute(cKoma.iPosX - cShou.iPosX) + absolute(cKoma.iPosY - cShou.iPosY)) * 50;	// 敵王に寄る
				iScore += cBan.CountKiki(KEN_AI1, KP_SHOU) * 1000;	// 王手すれば高得点
				iScore += cBan.CountKiki(KEN_AI3, KP_SHOU) * 300;	// 間接利きに加点
			} else {
				iScore -= 800;		// 足が無いなら減点(大幅減点)
			}

			break;
		}

		// ************* 獅子
		// 足が無い場合は大幅減点
		// 獅子以外の足のある敵の直接利きがある場合は大幅減点
		case _KM_SHISHI	:
		case _KM_NARIKI	:
		{
			int		i;
			int		iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_AI1, iNo)) {			// 足がある場合
				iKKCount = cBan.EnumKiki(KEN_PLAY1, iNo, iKK);
				if (iKKCount) {		// 敵駒が利いている
					for (i = 0; i < iKKCount; i++) {
						if (iKK[i] == KP_SHI)				continue;	// 敵獅子
						if (!cBan.CheckKiki(KEN_PLAY1, i))	continue;	// 利き駒に足が無い
						iScore -= 5000;		// 取れない敵に利き付けられているなら減点(大幅減点)
					}
				} else {			// 敵駒が利いていないなら
					iScore += (-absolute(6 - cKoma.iPosY) + 10) * 100;	// ６段目が一番良い
				}
			} else {
				iScore -= 10000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 酔象
		// 
		case _KM_SUIZO	:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += cKoma.iPosY  * 100;		// 前に進むほど高得点
				iScore += (cBan.CountKiki(KEN_AI1, iNo) + cBan.CountKiki(KEN_AI3, iNo)) * 150;	// 足の数だけ加点
			} else {
				iScore -= 1000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 王将
		// 玉の堅さを採点
		// 敵の間接利きの数だけ減点
		case _KM_OUSHO	:
		{
			int		i, iKKCount, iKK[96];
			int		iDef;

//			if (!cBan.CheckNioh(0) && cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 玉が一人の時の敵利き(王手)
//				iScore = -MAX_VALUE;		// 王手されとるで。
//				break;
//			}

			iScore -= cBan.CheckKiki(KEN_PLAY3, iNo) * 100;		// 敵の間接利きの数だけ減点

			// 玉の堅さを採点
			if (cKoma.iPosX >= 2) {		// 右
				iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KA_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosX <= 11) {	// 左
				iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KA_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosY <= 11) {	// 上
				iDef = cBan.GetNo(cKoma.iPosX    , cKoma.iPosY + 1);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KA_SHOU)	iScore += 50;
				}
				if (cKoma.iPosX >= 2) {		// 右上
					iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY + 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KA_SHOU)	iScore += 50;
					}
				}
				if (cKoma.iPosX <= 11) {	// 左上
					iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY + 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_AI1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KA_SHOU)	iScore += 50;
					}
				}
			}
			break;
		}

		// ************* 太子
		// 安全な場所へとどまる
		case _KM_TAISHI	:
		{
			if (cBan.CheckKiki(KEN_AI1, iNo)) {		// 足がある場合
				iScore += cBan.CountKiki(KEN_AI1, iNo) * 200;	// 足の数だけ加点
				iScore += cBan.CountKiki(KEN_AI3, iNo) *  50;	// 足の数だけ加点
			} else {
				iScore -= 1500;			// 足が無いなら減点(大幅減点)
			}
			break;
		}

		default	:
			break;
	}

	return iScore;
}

int	CBrain::PosScoringP1(int iNo)		// ポジション採点サブ (プレイヤー序盤)
{
	// 序盤は足を重視する。
	// 足が無い場合の減点幅は駒によって変える。

	RFKBASE	cKoma = cBan.GetKoma(iNo);			// 駒情報
	int		iType = LOBYTE(cBan.GetType(iNo));	// 駒種類
	int		iNo2;
	int		iScore = 0;

	// ********************** 駒別処理
	switch (iType) {			// 駒種類別に処理する。
		// ************* 歩兵
		// 足があるなら中段の一歩先が高得点
		// 向かいの敵歩が無いなら加点
		case _KM_FU :
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iNo2 = KP_FU12-iNo+KA_FU1;			// 向かいの敵歩番号
				if (!cBan.LAD(iNo2)) {					// 向かいの敵歩があるなら
					iScore += (3 - absolute(cBan.GetY(iNo2) - cKoma.iPosY + 2)) * 100;	// 敵歩の２つ手前が最高
				} else if (cBan.LAG(iNo) >= 100) {		// その位置が有利なら
					iScore += (9 - cBan.GetY(iNo)) * 30;
				}
			} else {
				iScore -= 100;	// 足が無いなら減点
			}
			break;
		}

		// ************* 仲人
		// 足があるなら中段の一歩先が高得点
		// 向かいの敵仲人が無いなら加点
		case _KM_CHUNIN	:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iNo2 = KP_CHU2-iNo+KA_CHU1;			// 向かいの敵仲人
				if (!cBan.LAD(iNo2)) {					// 向かいの敵仲人があるなら
					iScore += (4 - absolute(6 - cKoma.iPosY)) * 100;	// ６段目が最高
				} else if (!cBan.LAD(iNo2)) {		// 向かいの敵仲人が無いなら
					iScore += 100;					// 加点(取る手を促す)
				}
				
			} else {
				iScore -= 100;	// 足が無いなら減点
			}
			break;
		}

		// ************* 攻撃用小駒
		// 敵陣に近いほど高得点
		case _KM_DOUSHO	:
		case _KM_GINSHO	:
		case _KM_MOUHYO	:
		case _KM_KILIN	:
		case _KM_HOUOU	:
		case _KM_NARICHU:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += (13 - cKoma.iPosY)  * 150;	// 前に進むほど高得点
			} else {
				iScore -= 800;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 防御用小駒
		// 玉に近いほど高得点
		case _KM_KINSHO	:
		case _KM_TOKIN	:
		case _KM_MOUKO	:
		{
			RFKBASE	cShou = cBan.GetKoma(KP_SHOU);	// 王将

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				if (cKoma.iPosX < cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX - 1) + absolute(cKoma.iPosY - cShou.iPosY - 1)) * 8;
				} else if (cKoma.iPosX > cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX + 1) + absolute(cKoma.iPosY - cShou.iPosY - 1)) * 8;
				} else {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX    ) + absolute(cKoma.iPosY - cShou.iPosY - 1)) * 8;
				}
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* ヤリ駒
		// とくに何もせず。
		case _KM_KYOUSHA:
		case _KM_HENSHA	:
		case _KM_SHUGYO	:
		case _KM_NARIGIN:
			break;

		// ************* 横行
		// ３・４段目に近いほど高得点
		// １・１２筋に居座ったままでは減点
		case _KM_OUGYO	:
		case _KM_NARIDO	:
		{
			static int	iOugyo_X[12] = { -100, 100, 80, 70, 60, 50, 50, 60, 70, 80, 100, -100 };
			static int	iOugyo_Y[12] = {  100, 150,200,200,150,100, 50,  0,  0,  0,   0,    0 };

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += iOugyo_X[cKoma.iPosX-1] + iOugyo_Y[cKoma.iPosY-1];
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 攻撃用大駒・走り駒
		// 序盤・中盤は下段にいるほど高得点
		// 遠い敵への利きを付けているほど高得点
		case _KM_KAKU	:
		case _KM_NARIHYO:
		case _KM_HISHA	:
		case _KM_NARIKIN:
		case _KM_RYUME	:
		case _KM_NARIKAKU:
		case _KM_RYUOH	:
		case _KM_NARIHI	:
		case _KM_KAKUOH	:
		case _KM_HIJU 	:
		case _KM_HONOH	:
		case _KM_NARIHO	:
		case _KM_HIROKU	:
		case _KM_HAKUKU	:
		case _KM_KEIGEI	:
		case _KM_HIGYU	:
		case _KM_HONCHO	:
		{
			static int	iOgoma_Y[12] = { 200, 200, 200, 150, 100, 50, 40, 30, 20, 10, 0, 0  };
			int			i, iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += iOgoma_Y[cKoma.iPosY-1];
				iKKCount = cBan.EnumKiki(KEN_AI2, iNo, iKK);
				for (i = 0; i < iKKCount; i++) {
					RFKBASE cTeki = cBan.GetKoma(iKK[i]);
					iScore += (absolute(cKoma.iPosX - cTeki.iPosX) + absolute(cKoma.iPosY - cTeki.iPosY)) * 10;
				}
			} else {
				iScore -= 800;		// 足が無いなら減点(大幅減点)
			}

			break;
		}

		// ************* 獅子
		// 陣頭を検出して、そこに寄るほど高得点
		// 足が無い場合は大幅減点
		// 獅子以外の足のある敵の直接利きがある場合は大幅減点
		case _KM_SHISHI	:
		case _KM_NARIKI	:
		{
			int		i;
			int		iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {			// 足がある場合
				iKKCount = cBan.EnumKiki(KEN_AI1, iNo, iKK);
				if (iKKCount) {		// 敵駒が利いている
					for (i = 0; i < iKKCount; i++) {
						if (iKK[i] == KA_SHI)				continue;	// 敵獅子
						if (!cBan.CheckKiki(KEN_AI1, i))	continue;	// 利き駒に足が無い
						iScore -= 5000;		// 取れない敵に利き付けられているなら減点(大幅減点)
					}
				} else {			// 敵駒が利いていないなら
					iScore += (-absolute(7 - cKoma.iPosY) + 10) * 100;	// ７段目が一番良い
				}
			} else {
				iScore -= 10000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 酔象
		// 自陣内で王から遠いほど高得点（二王狙い準備）
		case _KM_SUIZO	:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {			// 足がある場合
				if (cKoma.iPosY < 8) {
					iScore -= 200;		// 自陣外は減点
				} else {
					if (cKoma.iPosX != 1 && cKoma.iPosX != 12) {						// １・１２筋でないなら
						iScore += absolute(cBan.GetX(KP_SHOU) - cKoma.iPosX) * 100;		// 玉から遠いほど加点
					} else {
						iScore -= 200;		// １・１２筋は減点
					}
				}
			} else {
				iScore -= 500;		// 足が無いなら減点(大幅減点)
			}

			break;
		}

		// ************* 王将
		// 玉の堅さを採点
		case _KM_OUSHO	:
		{
			int		i, iKKCount, iKK[96];
			int		iDef;

//			if (!cBan.CheckNioh(1) && cBan.CheckKiki(KEN_AI1, iNo)) {		// 玉が一人の時の敵利き(王手)
//				iScore = -MAX_VALUE;		// 王手されとるで。
//				break;
//			}
			// 玉の堅さを採点
			if (cKoma.iPosX >= 2) {		// 右
				iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KP_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosX <= 11) {	// 左
				iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KP_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosY <= 11) {	// 上
				iDef = cBan.GetNo(cKoma.iPosX    , cKoma.iPosY - 1);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KP_SHOU)	iScore += 50;
				}
				if (cKoma.iPosX >= 2) {		// 右上
					iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY - 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KP_SHOU)	iScore += 50;
					}
				}
				if (cKoma.iPosX <= 11) {	// 左上
					iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY - 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KP_SHOU)	iScore += 50;
					}
				}
			}

			break;
		}

		// ************* 太子
		// 序盤は計算外
		case _KM_TAISHI	:
			break;

		default	:
			break;
	}

	return iScore;
}

int	CBrain::PosScoringP2(int iNo)		// ポジション採点サブ (プレイヤー中盤)
{
	// 中盤も足を重視する。
	RFKBASE	cKoma = cBan.GetKoma(iNo);			// 駒情報
	int		iType = LOBYTE(cBan.GetType(iNo));	// 駒種類
	int		iNo2;
	int		iScore = 0;

	// ********************** 駒別処理
	switch (iType) {			// 駒種類別に処理する。
		// ************* 歩兵
		// 足があるなら中段の一歩先が高得点
		// 向かいの敵歩が無いなら加点
		case _KM_FU :
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iNo2 = KP_FU12-iNo+KA_FU1;			// 向かいの敵歩番号
				if (!cBan.LAD(iNo2)) {					// 向かいの敵歩があるなら
					iScore += (3 - absolute(cBan.GetY(iNo2) - cKoma.iPosY + 2)) * 100;	// 敵歩の２つ手前が最高
				} else if (cBan.LAG(iNo) >= 100) {		// その位置が有利なら
					iScore += (9 - cBan.GetY(iNo)) * 30;
				}
			} else {
				iScore -= 100;	// 足が無いなら減点
			}
			break;
		}

		// ************* 仲人
		// 足があるなら中段の一歩先が高得点
		// 向かいの敵仲人が無いなら加点
		case _KM_CHUNIN	:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iNo2 = KP_CHU2-iNo+KA_CHU1;			// 向かいの敵仲人
				if (!cBan.LAD(iNo2)) {					// 向かいの敵仲人があるなら
					iScore += (4 - absolute(6 - cKoma.iPosY)) * 100;	// ６段目が最高
				} else if (!cBan.LAD(iNo2)) {		// 向かいの敵仲人が無いなら
					iScore += 100;					// 加点(取る手を促す)
				}
				
			} else {
				iScore -= 100;	// 足が無いなら減点
			}
			break;
		}

		// ************* 攻撃用小駒
		// 敵陣に近いほど高得点
		// 足があるほど高得点
		case _KM_DOUSHO	:
		case _KM_GINSHO	:
		case _KM_MOUHYO	:
		case _KM_KILIN	:
		case _KM_HOUOU	:
		case _KM_NARICHU:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += (13 - cKoma.iPosY) * 100;		// 前に進むほど高得点
				iScore += (cBan.CountKiki(KEN_PLAY1, iNo) + cBan.CountKiki(KEN_PLAY3, iNo)) * 50;	// 足の数だけ加点
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 防御用小駒
		// 玉に近いほど高得点
		case _KM_KINSHO	:
		case _KM_TOKIN	:
		case _KM_MOUKO	:
		{
			RFKBASE	cShou = cBan.GetKoma(KP_SHOU);	// 王将

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				if (cKoma.iPosX < cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX - 1) + absolute(cKoma.iPosY - cShou.iPosY - 1)) * 8;
				} else if (cKoma.iPosX > cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX + 1) + absolute(cKoma.iPosY - cShou.iPosY - 1)) * 8;
				} else {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX    ) + absolute(cKoma.iPosY - cShou.iPosY - 1)) * 8;
				}
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* ヤリ駒
		// 今のところ何もせず
		case _KM_KYOUSHA:
		case _KM_HENSHA	:
		case _KM_SHUGYO	:
		case _KM_NARIGIN:
			break;

		// ************* 横行
		// ３・４段目に近いほど高得点
		// １・１２筋に居座ったままでは減点
		case _KM_OUGYO	:
		case _KM_NARIDO	:
		{
			static int	iOugyo_X[12] = { -100, 100, 80, 70, 60, 50, 50, 60, 70, 80, 100, -100 };
			static int	iOugyo_Y[12] = {  100, 150,200,200,150,100, 50,  0,  0,  0,   0,    0 };

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += iOugyo_X[cKoma.iPosX-1] + iOugyo_Y[cKoma.iPosY-1];
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 攻撃用大駒・走り駒
		// 序盤・中盤は下段にいるほど高得点
		// 遠い敵への利きを付けているほど高得点
		case _KM_KAKU	:
		case _KM_NARIHYO:
		case _KM_HISHA	:
		case _KM_NARIKIN:
		case _KM_RYUME	:
		case _KM_NARIKAKU:
		case _KM_RYUOH	:
		case _KM_NARIHI	:
		case _KM_KAKUOH	:
		case _KM_HIJU 	:
		case _KM_HONOH	:
		case _KM_NARIHO	:
		case _KM_HIROKU	:
		case _KM_HAKUKU	:
		case _KM_KEIGEI	:
		case _KM_HIGYU	:
		case _KM_HONCHO	:
		{
			static int	iOgoma_Y[12] = { 200, 200, 200, 150, 100, 50, 40, 30, 20, 10, 0, 0  };
			int			i, iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += iOgoma_Y[cKoma.iPosY-1];
				iKKCount = cBan.EnumKiki(KEN_AI2, iNo, iKK);
				for (i = 0; i < iKKCount; i++) {
					RFKBASE cTeki = cBan.GetKoma(iKK[i]);
					iScore += (absolute(cKoma.iPosX - cTeki.iPosX) + absolute(cKoma.iPosY - cTeki.iPosY)) * 10;
				}
			} else {
				iScore -= 800;		// 足が無いなら減点(大幅減点)
			}

			break;
		}

		// ************* 獅子
		// 足が無い場合は大幅減点
		// 獅子以外の足のある敵の直接利きがある場合は大幅減点
		case _KM_SHISHI	:
		case _KM_NARIKI	:
		{
			int		i;
			int		iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {			// 足がある場合
				iKKCount = cBan.EnumKiki(KEN_AI1, iNo, iKK);
				if (iKKCount) {		// 敵駒が利いている
					for (i = 0; i < iKKCount; i++) {
						if (iKK[i] == KA_SHI)				continue;	// 敵獅子
						if (!cBan.CheckKiki(KEN_AI1, i))	continue;	// 利き駒に足が無い
						iScore -= 5000;		// 取れない敵に利き付けられているなら減点(大幅減点)
					}
				} else {			// 敵駒が利いていないなら
					iScore += (-absolute(7 - cKoma.iPosY) + 10) * 100;	// ７段目が一番良い
				}
			} else {
				iScore -= 10000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 酔象
		// 
		case _KM_SUIZO	:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += (13 - cKoma.iPosY) * 100;		// 前に進むほど高得点
				iScore += (cBan.CountKiki(KEN_PLAY1, iNo) + cBan.CountKiki(KEN_PLAY3, iNo)) * 150;	// 足の数だけ加点
			} else {
				iScore -= 1000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 王将
		// 玉の堅さを採点
		// 敵の間接利きの数だけ減点
		case _KM_OUSHO	:
		{
			int		i, iKKCount, iKK[96];
			int		iDef;

//			if (!cBan.CheckNioh(1) && cBan.CheckKiki(KEN_AI1, iNo)) {		// 玉が一人の時の敵利き(王手)
//				iScore = -MAX_VALUE;		// 王手されとるで。
//				break;
//			}

			iScore -= cBan.CheckKiki(KEN_AI3, iNo) * 100;		// 敵の間接利きの数だけ減点

			// 玉の堅さを採点
			if (cKoma.iPosX >= 2) {		// 右
				iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KP_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosX <= 11) {	// 左
				iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KP_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosY <= 11) {	// 上
				iDef = cBan.GetNo(cKoma.iPosX    , cKoma.iPosY - 1);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KP_SHOU)	iScore += 50;
				}
				if (cKoma.iPosX >= 2) {		// 右上
					iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY - 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KP_SHOU)	iScore += 50;
					}
				}
				if (cKoma.iPosX <= 11) {	// 左上
					iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY - 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KP_SHOU)	iScore += 50;
					}
				}
			}
			break;
		}

		// ************* 太子
		// 安全な場所へとどまる
		case _KM_TAISHI	:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += cBan.CountKiki(KEN_PLAY1, iNo) * 200;	// 足の数だけ加点
				iScore += cBan.CountKiki(KEN_PLAY3, iNo) *  50;	// 足の数だけ加点
			} else {
				iScore -= 1500;			// 足が無いなら減点(大幅減点)
			}
			break;
		}

		default	:
			break;
	}

	return iScore;
}

int	CBrain::PosScoringP3(int iNo)		// ポジション採点サブ (プレイヤー終盤)
{
	// 終盤は攻撃駒の足は重視しない
	// 玉を自陣内の駒でできるだけ固める
	RFKBASE	cKoma = cBan.GetKoma(iNo);			// 駒情報
	int		iType = LOBYTE(cBan.GetType(iNo));	// 駒種類
	int		iScore = 0;

	// ********************** 駒別処理
	switch (iType) {			// 駒種類別に処理する。
		// ************* 歩兵・仲人
		// 防御と関係無いなら前進させる
		case _KM_FU :
		case _KM_CHUNIN	:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				if (!cBan.CheckKiki(KEN_AI1, iNo) && !cBan.CheckKiki(KEN_AI1, cKoma.iPosX, cKoma.iPosY + 1)) {	// 元の位置にも現在位置にも敵利きが無い場合
					iScore += (13 - cKoma.iPosY) * 50;		// 前に進むほど高得点
				}
			}
			break;
		}

		// ************* 攻撃用小駒
		// 敵玉に近づくほど高得点
		// 足があるほど高得点
		case _KM_DOUSHO	:
		case _KM_GINSHO	:
		case _KM_MOUHYO	:
		case _KM_KILIN	:
		case _KM_HOUOU	:
		case _KM_NARICHU:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += (13 - cKoma.iPosY) * 100;		// 前に進むほど高得点
				iScore += (cBan.CountKiki(KEN_PLAY1, iNo) + cBan.CountKiki(KEN_PLAY3, iNo)) * 50;	// 足の数だけ加点
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 防御用小駒
		// 玉に近いほど高得点
		case _KM_KINSHO	:
		case _KM_TOKIN	:
		case _KM_MOUKO	:
		{
			RFKBASE	cShou = cBan.GetKoma(KP_SHOU);	// 王将

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				if (cKoma.iPosX < cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX - 1) + absolute(cKoma.iPosY - cShou.iPosY - 1)) * 8;
				} else if (cKoma.iPosX > cShou.iPosX) {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX + 1) + absolute(cKoma.iPosY - cShou.iPosY - 1)) * 8;
				} else {
					iScore += 200 - (absolute(cKoma.iPosX - cShou.iPosX    ) + absolute(cKoma.iPosY - cShou.iPosY - 1)) * 8;
				}
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* ヤリ駒
		// 今のところ何もせず
		case _KM_KYOUSHA:
		case _KM_HENSHA	:
		case _KM_SHUGYO	:
		case _KM_NARIGIN:
			break;

		// ************* 横行
		// ３・４段目に近いほど高得点
		// １・１２筋に居座ったままでは減点
		case _KM_OUGYO	:
		case _KM_NARIDO	:
		{
			static int	iOugyo_X[12] = { -100, 100, 80, 70, 60, 50, 50, 60, 70, 80, 100, -100 };
			static int	iOugyo_Y[12] = {  100, 150,200,200,150,100, 50,  0,  0,  0,   0,    0 };

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += iOugyo_X[cKoma.iPosX-1] + iOugyo_Y[cKoma.iPosY-1];
			} else {
				iScore -= 200;		// 足が無いなら減点
			}
			break;
		}

		// ************* 防御用大駒・走り駒
		// 自陣に防衛線を張る
		case _KM_HISHA	:
		case _KM_KAKU	:
		case _KM_NARIHYO:
		case _KM_NARIKIN:
		{
			RFKBASE	cShou = cBan.GetKoma(KP_SHOU);	// 王将

			// 自陣に近く、足を多くつけている場所へ
			if (cBan.CheckKiki(KEN_PLAY1, iNo) && cKoma.iPosY >= 9) {
				iScore += (5 - absolute(cKoma.iPosY - cShou.iPosY)) * 50;						// 玉に寄る (Ｙのみ)
				iScore += (cBan.CountKiki(KEN_PLAY2, iNo) + cBan.CountKiki(KEN_PLAY4, iNo)) * 100;	// 足をつけている数に加点
			} else {
				iScore -= 1000;		// 足が無い場合は減点
			}

			break;
		}

		// ************* 攻撃用大駒・走り駒
		// 終盤は前線へ出る
		// 可能なら王手する
		// 敵玉へ間接利きをつける
		case _KM_RYUME	:
		case _KM_NARIKAKU:
		case _KM_RYUOH	:
		case _KM_NARIHI	:
		case _KM_KAKUOH	:
		case _KM_HIJU 	:
		case _KM_HONOH	:
		case _KM_NARIHO	:
		case _KM_HIROKU	:
		case _KM_HAKUKU	:
		case _KM_KEIGEI	:
		case _KM_HIGYU	:
		case _KM_HONCHO	:
		{
			static int	iOgoma_Y[12] = { 200, 200, 200, 150, 100, 50, 40, 30, 20, 10, 0, 0  };

			RFKBASE	cShou = cBan.GetKoma(KA_SHOU);	// 敵王将

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += (25 - absolute(cKoma.iPosX - cShou.iPosX) + absolute(cKoma.iPosY - cShou.iPosY)) * 50;	// 敵王に寄る
				iScore += cBan.CountKiki(KEN_PLAY1, KA_SHOU) * 1000;	// 王手すれば高得点
				iScore += cBan.CountKiki(KEN_PLAY3, KA_SHOU) * 300;	// 間接利きに加点
			} else {
				iScore -= 800;		// 足が無いなら減点(大幅減点)
			}

			break;
		}

		// ************* 獅子
		// 足が無い場合は大幅減点
		// 獅子以外の足のある敵の直接利きがある場合は大幅減点
		case _KM_SHISHI	:
		case _KM_NARIKI	:
		{
			int		i;
			int		iKKCount, iKK[96];

			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {			// 足がある場合
				iKKCount = cBan.EnumKiki(KEN_AI1, iNo, iKK);
				if (iKKCount) {		// 敵駒が利いている
					for (i = 0; i < iKKCount; i++) {
						if (iKK[i] == KA_SHI)				continue;	// 敵獅子
						if (!cBan.CheckKiki(KEN_AI1, i))	continue;	// 利き駒に足が無い
						iScore -= 5000;		// 取れない敵に利き付けられているなら減点(大幅減点)
					}
				} else {			// 敵駒が利いていないなら
					iScore += (-absolute(7 - cKoma.iPosY) + 10) * 100;	// ７段目が一番良い
				}
			} else {
				iScore -= 10000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 酔象
		// 
		case _KM_SUIZO	:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += (13 - cKoma.iPosY) * 100;		// 前に進むほど高得点
				iScore += (cBan.CountKiki(KEN_PLAY1, iNo) + cBan.CountKiki(KEN_PLAY3, iNo)) * 150;	// 足の数だけ加点
			} else {
				iScore -= 1000;		// 足が無いなら減点(大幅減点)
			}
			break;
		}

		// ************* 王将
		// 玉の堅さを採点
		// 敵の間接利きの数だけ減点
		case _KM_OUSHO	:
		{
			int		i, iKKCount, iKK[96];
			int		iDef;

//			if (!cBan.CheckNioh(1) && cBan.CheckKiki(KEN_AI1, iNo)) {		// 玉が一人の時の敵利き(王手)
//				iScore = -MAX_VALUE;		// 王手されとるで。
//				break;
//			}

			iScore -= cBan.CheckKiki(KEN_AI3, iNo) * 100;		// 敵の間接利きの数だけ減点

			// 玉の堅さを採点
			if (cKoma.iPosX >= 2) {		// 右
				iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KP_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosX <= 11) {	// 左
				iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KP_SHOU)	iScore += 50;
				}
			}
			if (cKoma.iPosY <= 11) {	// 上
				iDef = cBan.GetNo(cKoma.iPosX    , cKoma.iPosY - 1);
				if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
					iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
					for (i = 0; i < iKKCount; i++)
						if (iKK[i] != KP_SHOU)	iScore += 50;
				}
				if (cKoma.iPosX >= 2) {		// 右上
					iDef = cBan.GetNo(cKoma.iPosX - 1, cKoma.iPosY - 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KP_SHOU)	iScore += 50;
					}
				}
				if (cKoma.iPosX <= 11) {	// 左上
					iDef = cBan.GetNo(cKoma.iPosX + 1, cKoma.iPosY - 1);
					if (iDef && !(cBan.GetType(iDef) & KM_PLAY)) {
						iKKCount = cBan.EnumKiki(KEN_PLAY1, iDef, iKK);
						for (i = 0; i < iKKCount; i++)
							if (iKK[i] != KP_SHOU)	iScore += 50;
					}
				}
			}
			break;
		}

		// ************* 太子
		// 安全な場所へとどまる
		case _KM_TAISHI	:
		{
			if (cBan.CheckKiki(KEN_PLAY1, iNo)) {		// 足がある場合
				iScore += cBan.CountKiki(KEN_PLAY1, iNo) * 200;	// 足の数だけ加点
				iScore += cBan.CountKiki(KEN_PLAY3, iNo) *  50;	// 足の数だけ加点
			} else {
				iScore -= 1500;			// 足が無いなら減点(大幅減点)
			}
			break;
		}

		default	:
			break;
	}

	return iScore;
}

void	CBrain::UpperSort(LPPLYBASE lpPly, int iFirst, int iLast)		// 手ソート（昇順）
{
	// sPly[DEPTH_MAX][PLY_MAX].iSortScoreでクイックソートする。

	PLYBASE	sTemp;
	int		i, j, iScore;

	iScore = lpPly[(iFirst + iLast) / 2].iSortScore;
	for (i = iFirst, j = iLast;; i++, j--) {
		while (lpPly[i].iSortScore < iScore)	i++;	// Firstより小さい物を探す
		while (iScore < lpPly[j].iSortScore)	j--;	// Lastより大きい物を探す
		if (i >= j)		break;							// 交差したら終了
		sTemp = lpPly[i]; lpPly[i] = lpPly[j]; lpPly[j] = sTemp;	// 入れ替え
	}

	if (iFirst < i - 1)	UpperSort(lpPly, iFirst, i - 1);	// 交差点より前をソート
	if (j + 1  < iLast)	UpperSort(lpPly, j + 1, iLast);		// 交差点より後をソート
}

void	CBrain::DownerSort(LPPLYBASE lpPly, int iFirst, int iLast)	// 手ソート（降順）
{
	// sPly[DEPTH_MAX][PLY_MAX].iSortScoreでクイックソートする。

	PLYBASE	sTemp;
	int		i, j, iScore;

	iScore = lpPly[(iFirst + iLast) / 2].iSortScore;
	for (i = iFirst, j = iLast;; i++, j--) {
		while (lpPly[i].iSortScore > iScore)	i++;	// Firstより大きい物を探す
		while (iScore > lpPly[j].iSortScore)	j--;	// Lastより小さい物を探す
		if (i >= j)		break;							// 交差したら終了
		sTemp = lpPly[i]; lpPly[i] = lpPly[j]; lpPly[j] = sTemp;	// 入れ替え
	}

	if (iFirst < i - 1)	DownerSort(lpPly, iFirst, i - 1);	// 交差点より前をソート
	if (j + 1  < iLast)	DownerSort(lpPly, j + 1, iLast);		// 交差点より後をソート
}


///////////////////////////////////////// 居食い駒が一手分進んだか二手分進んだかのチェック
// KLU_????を返す
//int		CBrain::OneStep(LPKBASE lpSrc, LPKBASE lpKoma)
//{
//	switch (LOBYTE(lpSrc->iType)) {
//		case _KM_SHISHI :	// 獅子＆成麒麟
//		case _KM_NARIKI :
//			if (absolute(lpSrc->iPosX - lpKoma->iPosX) <= 1
//			&&  absolute(lpSrc->iPosY - lpKoma->iPosY) <= 1)	return KLU_SISI;
//			break;
//		case _KM_KAKUOH :	// 角鷹
//			if (lpSrc->iPosX == lpKoma->iPosX) {
//				if (lpSrc->iType & KM_PLAY) {
//					if (lpSrc->iPosY == lpKoma->iPosY - 1)	return KLU_KAKUOH;
//				} else {
//					if (lpSrc->iPosY == lpKoma->iPosY + 1)	return KLU_KAKUOH;
//				}
//			}
//			break;
//		case _KM_HIJU :		// 飛鷲
//			if (( (lpSrc->iType & KM_PLAY) && (lpSrc->iPosY == lpKoma->iPosY - 1))
//			||  (!(lpSrc->iType & KM_PLAY) && (lpSrc->iPosY == lpKoma->iPosY + 1))) {
//				if		(lpSrc->iPosX == lpKoma->iPosX - 1)	return KLU_HIJU_R;
//				else if (lpSrc->iPosX == lpKoma->iPosX + 1)	return KLU_HIJU_L;
//			}
//			break;
//		default :
//			break;
//	}
//	return 0;
//}




