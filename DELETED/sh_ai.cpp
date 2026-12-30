//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_ai.cpp:思考ルーチン							Godzy	00/3/3 - 
//

#include	"sh_inc.h"
#include	"sh_ai.h"

// 表向きにはプレイヤーと同等の振る舞いをする。
// 指し手決定に関する処理以外の処理は一切入れない事。

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////// ＡＩクラス

///////////////////////////////////////// ＡＩ初期化
CBrain::CBrain()
{
	iLevel = 0;			// デフォルトレベル設定
	TRY(InitTable());	// 各種テーブル初期化
}

BOOL	CBrain::Initialize(int iLV)		// 初期化 外部コール
{
	iLevel = iLV;		// ＡＩレベル設定
	TRY(InitTable());	// テーブル初期化
}

BOOL	CBrain::InitTable()		// 各種テーブル初期化
{
	
	
	
	
	
	
	return TRUE;
}

///////////////////////////////////////// 終了処理
CBrain::~CBrain()
{
	// 使った物をいろいろ解放
	// 
	
	
}


////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// ＡＩ本体

///////////////////////////////////////// ＡＩエントリ
// 動かす駒・移動先をリスト形式で返す。

LPCKOMALIST	CBrain::Think()
{
	
	
	
	
	
	

	return NULL;
}


///////////////////////////////////////// 探索木生成
void CBrain::CreateTree()
{
}

///////////////////////////////////////// 静的評価関数
void CBrain::Estimate()
{
}

///////////////////////////////////////// 指し手選択（ＡＩ本体）
void CBrain::Select()
{
}


///////////////////////////////////////// 盤面転送
// 転送するだけ。 

void	CBrain::Translate(APPTAI *lpTai)
{
	
	
	
}



////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////// 探索木クラス

///////////////////////////////////////// 静的メンバ
static LPCBAN	CTree::lpBan;		// 盤アドレス

///////////////////////////////////////// 構築
CTree::CTree() {}	// ダミー

CTree::CTree(LPCBAN lpB)								// 根元用
{
	// ********************** 盤アドレス設定
	lpBan = lpB;

	// ********************** 初期化
	chPlayer   = 0;				// この節はＡＩ側かプレイヤー側か
	chPly	   = FALSE;			// 手を進めたかどうか
	chDepth	   = 0;				// 探索深さ
	chChildlen = 0;				// 子の数

	lpPly	 = NULL;			// この節の手	※通常はデータは２個	獅子（飛鷲・角鷹）の場合は３個
	lpParent = lpP;				// 親アドレス	探索木用

	// ********************** 枝生成
	if (chDepth < 4)	Multiplication();	// とりあえず４手先まで読む

}

CTree::CTree(int iD, LPCTREE lpP, LPCKOMALIST lpPL)		// 枝用
{
	// ********************** 初期化
	chPlayer   = (char)(iD & 1);		// この節はＡＩ側かプレイヤー側か
	chPly	   = FALSE;					// 手を進めたかどうか
	chDepth	   = (char)iD;				// 探索深さ
	chChildlen = 0;						// 子の数

	lpPly	 = new CKomaList(lpPL);	// この節の手	※通常はデータは２個	獅子（飛鷲・角鷹）の場合は３個
	lpParent = lpP;				// 親アドレス	探索木用

	// ********************** 手を進める
	PlySet();

	// ********************** 枝生成
	if (chDepth < 4)	Multiplication();	// とりあえず４手先まで読む

	// ********************** 手を戻す
	PlyReset();
}

///////////////////////////////////////// 破棄
CTree::~CTree()
{
	int	i;

	for (i = 0; i < chChildlen; i++)
		delete lpChildlen[i];	// 子オブジェクト破棄
	delete[] lpChildlen;		// 子アドレス列破棄
	delete lpPly;				// 指し手リスト破棄
}

///////////////////////////////////////// 子オブジェクト生成サブ
BOOL	CTree::Multiplication()
{
	int			i, j, k, iStart, iEnd;
	CKomaList	cScopeList, cScopeList2;
	CKomaList	cPly(3);			// 指し手リストは最大３つ
	BOOL		fJitto = FALSE;		// 「じっと」子オブジェクト		FALSE:未生成   TRUE:生成済
	LPCTREE		lpChld[128];		// 子アドレスバッファ

	if (chPlayer)	iStart = KA_FU1, iEnd = KA_SHOU;	// プレイヤー手番の場合は次はＡＩ
	else			iStart = KP_FU1, iEnd = KP_SHOU;	// ＡＩ手番の場合は次はプレイヤー

		// ********************** 居食い駒
	for (i = iStart; i <= iEnd; i++) {
		if (!lpBan->GetNo(i))	continue;		// 取られた駒はスキップ

		cPly.Reset();							// 指し手リスト初期化
		cPly.AddData(lpBan->GetKoma(i));		// 移動元 追加

		if (lpBan->GetType(i) & KM_IGUI) {
			// ********************** 居食い駒
			if (!fJitto) {		// じっと生成			※じっとは居食い駒があれば、どんな状況でも可能。
				lpChld[chChildlen++] = new CTree(chDepth + 1, lpBan, this, &cPly);	// 子生み出し（じっと）
				fJitto = TRUE;
			}

			cScopeList.Reset();								// リスト初期化
			ListUp(KLU_SCOPE, i, lpBan, &cScopeList);		// 一手目リストアップ
			for (j = 0; j < cScopeList.GetCount(); j++) {
				int			iKLU;
				CKomaList	cScopeList2;
				LPKBASE		lpKoma;

				cPly.AddData(lpKoma = cScopeList.GetData(j));							// 一手目追加
				lpChld[chChildlen++] = new CTree(chDepth + 1, lpBan, this, &cPly);	// 子生み出し（一手移動）

				if (iKLU = OneStep(i, lpKoma)) {										// 一手分しか進んでないなら
					if (lpBan->GetNo(lpKoma->iPosX, lpKoma->iPosY) != KA_NULL) {		// 一手目で駒を取る場合		※一手目で駒を取らない場合は、一手で二手分進む場合と同じなので二手目の処理は不要
						lpBan->MoveAndPush(i, lpKoma->iPosX, lpKoma->iPosY):			// 駒移動
						cScopeList2.Reset();											// リスト初期化
						ListUp(iKLU, i, lpBan, &cScopeList2);							// 二手目リストアップ
						for (k = 0; k < cScopeList2.GetCount(); k++) {
							cPly.AddData(cScopeList2.GetData(k));						// 二手目追加
							lpChld[chChildlen++] = new CTree(chDepth + 1, lpBan, this, &cPly);	// 子生み出し（二手移動）
							cPly.SubData();												// 二手目戻す
						}
						lpBan->Pop();													// 駒移動取り消し
					}
				}
				cPly.SubData();															// 一手目戻す
			}
		} else {
			// ********************** 通常駒
			cScopeList.Reset();								// リスト初期化
			ListUp(KLU_SCOPE, i, lpBan, &cScopeList);		// リストアップ
			for (j = 0; j < cScopeList.GetCount(); j++) {
				cPly.AddData(cScopeList.GetData(j));									// 一手目追加
				lpChld[chChildlen++] = new CTree(chDepth + 1, lpBan, this, &cPly);		// 子生み出し
				cPly.SubData();															// 一手目戻す
			}
		}
	}

//	if (chChildlen > 128)	ODS("CTree::chChildlen over 128. ");

	// 子アドレス列コピー
	lpChildlen = new LPCTREE[chChildlen];
	for (i = 0; i < chChildlen; i++)
		lpChildlen[i] = lpChld[i];

	return TRUE;
}

///////////////////////////////////////// 居食い駒が一手分進んだか二手分進んだかのチェック
// KLU_????を返す
int		CTree::OneStep(int iNo, LPKBASE lpKoma)
{
	LPKBASE	lpSrc = lpBan->GetKoma(i);

	switch (LOBYTE(lpSrc->iType)) {
		case _KM_SHISHI :	// 獅子＆成麒麟
		case _KM_NARIKI :
			if (absolute(lpSrc->iPosX - lpKoma->iPosX) <= 1
			&&  absolute(lpSrc->iPosY - lpKoma->iPosY) <= 1)	return KLU_SISI;
			break;
		case _KM_KAKUOH :	// 角鷹
			if (lpSrc->iPosX == lpKoma->iPosX) {
				if (lpSrc->iType & KM_PLAY) {
					if (lpSrc->iPosY == lpKoma->iPosY - 1)	return KLU_KAKUOH;
				} else {
					if (lpSrc->iPosY == lpKoma->iPosY + 1)	return KLU_KAKUOH;
				}
			}
			break;
		case _KM_HIJU :		// 飛鷲
			if (( (lpSrc->iType & KM_PLAY) && (lpSrc->iPosY == lpKoma->iPosY - 1))
			||  (!(lpSrc->iType & KM_PLAY) && (lpSrc->iPosY == lpKoma->iPosY + 1))) {
				if		(lpSrc->iPosX == lpKoma->iPosX - 1)	return KLU_HIJU_R;
				else if (lpSrc->iPosX == lpKoma->iPosX + 1)	return KLU_HIJU_L;
			}
			break;
		default :
			break;
	}
	return 0;
}

///////////////////////////////////////// 手を進める・戻す
BOOL	CTree::PlySet()		// 手を進める
{
	int		iCount;
	LPKBASE	lpSrc, lpDst1, lpDst2;

	if (!(iCount = lpPly->GetCount()))	return FALSE;

	if (iCount > 1) {	// iCountが１の場合は「じっと」
		lpSrc  = lpPly->GetData(0);		// 移動元
		lpDst1 = lpPly->GetData(1);		// 移動先１
		lpBan->MoveAndPush(lpSrc->iNo, lpDst1->iPosX, lpDst1->iPosY):		// 駒移動（一手目）
		if (iCount == 3) {
			lpDst2 = lpPly->GetData(1);		// 移動先２
			lpBan->MoveAndPush(lpSrc->iNo, lpDst2->iPosX, lpDst2->iPosY):	// 駒移動（二手目）
		}
	}

	chPly = TRUE;	// 進めたよフラグ

	return TRUE;
}

BOOL	CTree::PlyReset()	// 手を戻す
{
	switch (lpPly->GetCount()) {
		case 2 :	// 一手戻す
			lpBan->Pop();
			break;
		case 3 :	// 二手戻す
			lpBan->Pop();
			lpBan->Pop();
			break;
		default :
			break;
	}
	chPly = FALSE;	// 進めたよフラグ リセット

	return TRUE;
}
