//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_norm.cpp:ノーマルモードメイン処理				Godzy	00/2/1 - 
//

#include	<windows.h>
#include	<direct.h>

#include	"sh_inc.h"
#include	"sh_main.h"
#include	"sh_play.h"
#include	"sh_bg.h"
#include	"sh_norm.h"
#include	"sh_panel.h"
#include	"sh_msg.h"
#include	"sh_cmc.h"
#include	"sh_gcl.h"
#include	"sh_gene.h"

#include	"sh_tai.h"


////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////// 内部関数プロト
BOOL	InitData_NORMAL();			// データ読み込み
BOOL	InitScene_NORMAL();		// シーン初期化
BOOL	InitKD_NORMAL();			// 駒構造体初期化
BOOL	DestructData_NORMAL();		// 駒構造体破棄

void	TickKoma_NORMAL();			// 駒処理
void	TickEffect_NORMAL();		// エフェクト処理

BOOL	SetRev_NORMAL(int iNo, int iType);					// 補正位置設定
BOOL	SetPos_NORMAL(int iNo);							// 駒位置設定（盤データの位置）
BOOL	SetMeshPos_NORMAL(int iNo, D3DVALUE d3dX, D3DVALUE d3dY, D3DVALUE d3dZ);	// 駒位置設定（直接設定）

int		KomaMove_NORMAL(int iSX, int iSY, int iDX, int iDY);

BOOL	ScopeViewSet_NORMAL(LPCKOMALIST lpList, int iNo);				// 赤丸表示
BOOL	ScopeViewSet2_NORMAL(LPCKOMALIST lpList, int iNo, int iType);	// 赤丸表示 居食い駒２手目専用

BOOL	ScopeViewReset_NORMAL(LPCKOMALIST lpList);						// 赤丸消去
BOOL	ScopeCheck_NORMAL(LPCKOMALIST lpList, int iX, int iY);	// 移動可・不可チェック

BOOL	ArrowSet_NORMAL(LPCKOMALIST lpList, LPDIRECT3DRMFRAME3 *lpFrames, LPDIRECT3DRMMESH *lpMeshes, int iMode, int iX, int iY);
BOOL	ArrowReset_NORMAL(LPCKOMALIST lpList, LPDIRECT3DRMFRAME3 *lpFrames, LPDIRECT3DRMMESH *lpMeshes);

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 内部変数

///////////////////////////////////// ノーマルモード表示用
LPCMESHCONTAINER	lpNormalMC;				// ノーマル用メッシュコンテナ
LPKDNORM			lpKDNTable[KA_MAX];		// ノーマル用駒表示管理テーブル		※駒番号シンボルでアクセス
LPDIRECT3DRMFRAME3	frBan;					// 将棋盤フレーム
LPDIRECT3DRMFRAME3	frTatami[6];			// 畳（６畳）フレーム

///////////////////////////////////// 初期化用データ（ノーマルモード）
static D3DVALUE iRevicePos[0x20][3] = {		// 初期位置補正
	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },
	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F },	{ 0.0F, 0.0F, 0.0F }
};

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////// 初期化
BOOL	PlayInit_NORMAL()
{
	TRY(InitBG_NORMAL());		// ＢＧ初期化
	TRY(CreatePanel());			// パネル初期化

	if (cOpt.GetPlayType() == 1)	TRY(CreateMsgPanel());	// ネット対戦な時はメッセージパネル初期化

	TRY(InitData_NORMAL());			// 各種データ読み込み
	TRY(InitScene_NORMAL());			// シーン初期化
	TRY(InitKD_NORMAL());				// 駒表示構造体初期化

	gTai.cBrain.SetLevel(cOpt.GetLevel());	// オプションデータからＡＩレベルを設定
	



	D3Z_ReadyToRender(TRUE);	// レンダリング準備完了

	return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 終了処理
BOOL	PlayEnd_NORMAL()
{
	TRY(DestructData_NORMAL());		// 各種データ破棄
//	TRY(DestBanmen());			// 盤面データ破棄

	return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////// メイン処理
void	PlayMain_NORMAL()	// ノーマルモード
{
	LPCKOMALIST	lpAPly;
	LPKBASE		lpFrom, lpTo;
	int			iRet, i, iLostKoma;

	//************************************ ＡＩ思考開始
	if (!gTai.cBan.GetTeban()) {	// 手番がＡＩに移ったら思考開始

		iRet = gTai.cBrain.Think(&gTai.cBan, &lpAPly);
		if (iRet == MAX_VALUE) {			// プレイヤーの勝ち

			// 暫定処理
			MessageBox(gVal.hWin, "あんたの勝ちじゃ", "あ～よかったな♪ by花＊花", MB_OK | MB_SYSTEMMODAL);
			DestroyWindow(gVal.hWin);
			return;

		} else if (iRet == -MAX_VALUE) {	// ＡＩの勝ち

			// 暫定処理
			MessageBox(gVal.hWin, "あんたの負けじゃ", "犬犬犬犬！ by特撮", MB_OK | MB_SYSTEMMODAL);
			DestroyWindow(gVal.hWin);
			return;

		} else {	// 続行
			lpFrom = lpAPly->GetData(0);
			for (i = 1; i < lpAPly->GetCount(); i++) {
				lpTo = lpAPly->GetData(i);
				if (iLostKoma = gTai.cBan.GetNo(lpTo->iPosX, lpTo->iPosY)) {	// 取られる駒を消す。
					lpKDNTable[iLostKoma]->frBody->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_FUHYOU + (gTai.cBan.GetType(iLostKoma) & 0x1f) - 1));	// メッシュ破棄
					RELEASE(lpKDNTable[iLostKoma]->frBody);	lpKDNTable[iLostKoma]->frBody = NULL;		// フレーム破棄
					RELEASE(lpKDNTable[iLostKoma]->frBase);	lpKDNTable[iLostKoma]->frBase = NULL;		// フレーム破棄
				}
				KomaMove_NORMAL(lpFrom->iPosX, lpFrom->iPosY, lpTo->iPosX, lpTo->iPosY);
				SetPos_NORMAL(lpFrom->iNo);						// 駒位置設定（盤情報読む）
				lpFrom = lpTo;
			}
			
			gTai.cBan.AddPly();		// 手が確定したので手数＋＋
			gTai.cBan.SetTeban(TRUE);							// プレイヤーの手番
			frMCursor->AddVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_MCURSOR));	// マウスカーソル出す
		}
	}

//	else {
//	}




//	//************************************ 前処理
//	PlayTimer();			// タイマー処理
//
//	//************************************ 駒処理
//	TickKoma_NORMAL();				// 駒処理
//	TickEffect_NORMAL();			// 操作関連エフェクト処理
//
//	//************************************ 後処理
//	// あれこれ
//
//	//************************************ 画面描画
//	DrawBG_NORMAL();		// 背景表示
//	RenderD3D();			// キャラレンダリング
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////// 駒処理

//////////////////////////// 駒処理
void	TickKoma_NORMAL()
{
	ODS("DUMMY");
}

//////////////////////////// 駒エフェクト処理
void	TickEffect_NORMAL()
{
	ODS("DUMMY");
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////// 駒表示

//////////////////////////// 駒・盤・背景メッシュ読み込み
BOOL	InitData_NORMAL()
{
	static	LPSTR	lpNormalList[] = {	// ノーマルモード用 Ｘファイルリスト
		"shougiban.x",	// 将棋盤	KMN_SHOUGIBAN
		"tatami.x",		// 畳		KMN_TATAMI
		"fuhyou.x",		// 歩兵		KMN_FUHYOU
		"chunin.x",		// 仲人		KMN_CHUNIN
		"dousho.x",		// 銅将		KMN_DOUSHO
		"ginsho.x",		// 銀将		KMN_GINSHO
		"kinsho.x",		// 金将		KMN_KINSHO
		"mouhyou.x",	// 猛豹		KMN_MOUHYOU
		"mouko.x",		// 盲虎		KMN_MOUKO
		"kirin.x",		// 麒麟		KMN_KIRIN
		"houou.x",		// 鳳凰		KMN_HOUOU
		"kyosha.x",		// 香車		KMN_KYOSHA
		"hensha.x",		// 反車		KMN_HENSHA
		"shugyou.x",	// 竪行		KMN_SHUGYOU
		"ougyou.x",		// 横行		KMN_OUGYOU
		"kakugyou.x",	// 角行		KMN_KAKUGYOU
		"hisha.x",		// 飛車		KMN_HISHA
		"ryouma.x",		// 龍馬		KMN_RYOUMA
		"ryuou.x",		// 龍王		KMN_RYUOU
		"honno.x",		// 奔王		KMN_HONNO
		"sisi.x",		// 獅子		KMN_SISI
		"suizou.x",		// 酔象		KMN_SUIZOU
		"oushou.x",		// 玉将		KMN_OUSHOU	KMN_MAX
		"end"
	};
	static	D3DVALUE	lpNormalScale[] = {
		1.00F,			// 将棋盤	KMN_SHOUGIBAN
		1.00F,			// 畳		KMN_TATAMI
		1.00F,			// 歩兵		KMN_FUHYOU
		1.04F,			// 仲人		KMN_CHUNIN
		1.08F,			// 銅将		KMN_DOUSHO
		1.12F,			// 銀将		KMN_GINSHO
		1.12F,			// 金将		KMN_KINSHO
		1.08F,			// 猛豹		KMN_MOUHYOU
		1.12F,			// 盲虎		KMN_MOUKO
		1.16F,			// 麒麟		KMN_KIRIN
		1.16F,			// 鳳凰		KMN_HOUOU
		1.04F,			// 香車		KMN_KYOSHA
		1.08F,			// 反車		KMN_HENSHA
		1.04F,			// 竪行		KMN_SHUGYOU
		1.04F,			// 横行		KMN_OUGYOU
		1.16F,			// 角行		KMN_KAKUGYOU
		1.16F,			// 飛車		KMN_HISHA
		1.16F,			// 龍馬		KMN_RYOUMA
		1.16F,			// 龍王		KMN_RYUOU
		1.16F,			// 奔王		KMN_HONNO
		1.16F,			// 獅子		KMN_SISI
		1.16F,			// 酔象		KMN_SUIZOU
		1.20F,			// 玉将		KMN_OUSHOU	KMN_MAX
		0.0F
	};

	static	LPSTR	lpToolList[] = {	// ツール類 Ｘファイルリスト
		"mcursor.x",	// マウスカーソル
		"cursor.x",		// 枡カーソル（青）
		"cursor2.x",	// 枡カーソル（水色）
		"cursor3.x",	// 枡カーソル（赤）
		"ball.x",		// 位置指示マーク（赤）
		"ball2.x",		// 位置指示マーク（白）
		"cone.x",		// 矢印（矢先）
		"arrow.x",		// 縦横用 矢印１
		"ar_2.x",		// 縦横用 矢印２
		"ar_3.x",		// 縦横用 矢印３
		"ar_4.x",		// 縦横用 矢印４
		"ar_5.x",		// 縦横用 矢印５
		"ar_6.x",		// 縦横用 矢印６
		"ar_7.x",		// 縦横用 矢印７
		"ar_8.x",		// 縦横用 矢印８
		"ar_9.x",		// 縦横用 矢印９
		"ar_10.x",		// 縦横用 矢印１０
		"ar_r2.x",		// 斜め用 矢印１
		"ar_2r2.x",		// 斜め用 矢印２
		"ar_3r2.x",		// 斜め用 矢印３
		"ar_4r2.x",		// 斜め用 矢印４
		"ar_5r2.x",		// 斜め用 矢印５
		"ar_6r2.x",		// 斜め用 矢印６
		"ar_7r2.x",		// 斜め用 矢印７
		"ar_8r2.x",		// 斜め用 矢印８
		"ar_9r2.x",		// 斜め用 矢印９
		"ar_10r2.x",	// 斜め用 矢印１０
		"ar_r3.x",		// ナイト移動用 矢印
		"end"
	};
	static	D3DVALUE	lpToolScale[] = {
		0.070F,			// マウスカーソル
		0.090F,			// 枡カーソル（青）
		0.089F,			// 枡カーソル（水色）
		0.089F,			// 枡カーソル（赤）
		0.050F,			// 位置指示マーク（赤）
		0.050F,			// 位置指示マーク（白）
		1.000F,			// 矢印（矢先）
		1.000F,			// 縦横用 矢印１
		1.000F,			// 縦横用 矢印２
		1.000F,			// 縦横用 矢印３
		1.000F,			// 縦横用 矢印４
		1.000F,			// 縦横用 矢印５
		1.000F,			// 縦横用 矢印６
		1.000F,			// 縦横用 矢印７
		1.000F,			// 縦横用 矢印８
		1.000F,			// 縦横用 矢印９
		1.000F,			// 縦横用 矢印１０
		1.000F,			// 斜め用 矢印１
		1.000F,			// 斜め用 矢印２
		1.000F,			// 斜め用 矢印３
		1.000F,			// 斜め用 矢印４
		1.000F,			// 斜め用 矢印５
		1.000F,			// 斜め用 矢印６
		1.000F,			// 斜め用 矢印７
		1.000F,			// 斜め用 矢印８
		1.000F,			// 斜め用 矢印９
		1.000F,			// 斜め用 矢印１０
		1.000F,			// ナイト移動用 矢印
		0.0F
	};

	int		i;

	//********** ノーマルモード用 ファイル読み込み・メッシュビルダー生成
	TRY(_chdir("NORMAL") != -1);						// ディレクトリ変更
	lpNormalMC = new CMeshContainer(lpNormalList);		// ファイル読み込み・メッシュビルダー生成
	lpNormalMC->SetScaleAll(lpNormalScale);

	//********** ツール類 ファイル読み込み・メッシュビルダー生成
	TRY(_chdir("..\\\\TOOL") != -1);						// ディレクトリ変更
	lpToolMC = new CMeshContainer(lpToolList);			// ファイル読み込み・メッシュビルダー生成
	lpToolMC->SetScaleAll(lpToolScale);
	TRY(_chdir("..\\\\") != -1);							// ディレクトリ戻す

	// 矢印のスケール調整
	lpToolMC->Scale(KMT_CONE,	0.04F, 0.02F, 0.12F);
	lpToolMC->Scale(KMT_ARROW,	0.04F, 0.02F, 0.15F);
	lpToolMC->Scale(KMT_AR_2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_3,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_4,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_5,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_6,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_7,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_8,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_9,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_10,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_R2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_2R2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_3R2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_4R2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_5R2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_6R2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_7R2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_8R2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_9R2,	0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_10R2,0.04F, 0.02F, 0.17F);
	lpToolMC->Scale(KMT_AR_R3,  0.04F, 0.02F, 0.17F);

	//********** ツール類 ファイル読み込み・メッシュビルダー生成
	iPickKoma = 0;		// つまんでいる駒は無い
	fArrow = FALSE;
	for (i = 0; i < 12*12; i++)	frScope[i] = NULL;						// ポインタ初期化（念のため）
	for (i = 0; i < 16; i++)	frFoot[i] = NULL, meFootMesh[i] = NULL;	// ポインタ初期化（念のため）

	return TRUE;
}

//////////////////////////// シーン初期化
BOOL	InitScene_NORMAL()
{
	LPDIRECT3DRMLIGHT	liAmbient		= NULL;
	LPDIRECT3DRMLIGHT	liDirectional	= NULL;
//	LPDIRECT3DRMTEXTURE3	txBack		= NULL;

	//********** シーンの生成
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(NULL, &gD3D.frScene));

	//********** カメラフレームの生成
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(gD3D.frScene, &gD3D.frCamera));
	gD3D.frCamera->SetPosition(gD3D.frScene, D3DVAL(0.0), D3DVAL(4.6), D3DVAL(-1.0));
	gD3D.frCamera->SetOrientation(gD3D.frScene,	D3DVAL(0.0), D3DVAL(-2.2), D3DVAL(0.7),
												D3DVAL(0.0), D3DVAL( 1.0), D3DVAL(0.0));

	//********** ビューポートの作成
	D3Z_CreateViewport(gD3D.frCamera);

	//********** 環境光の生成
	TRY_D3DRM(D3Z.lpD3DRM->CreateLightRGB(D3DRMLIGHT_AMBIENT, D3DVAL(0.3), D3DVAL(0.3), D3DVAL(0.3), &liAmbient));
	gD3D.frScene->AddLight(liAmbient);
	liAmbient->Release();

	//********** 平行光源の生成
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(gD3D.frScene, &gD3D.frLight));	// 光源フレームの生成
	TRY_D3DRM(D3Z.lpD3DRM->CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, D3DVAL(0.9), D3DVAL(0.9), D3DVAL(0.9), &liDirectional));
	gD3D.frLight->SetOrientation(gD3D.frScene,	D3DVAL(0.0), D3DVAL(-1.0), D3DVAL(0.4),
												D3DVAL(0.0), D3DVAL( 1.0), D3DVAL(0.0));
	gD3D.frLight->AddLight(liDirectional);
	liDirectional->Release();

	//********** 背景設定
//	TRY_D3DRM(D3Z.lpD3DRM->LoadTexture("tatami3.bmp", &txBack));
//	gD3D.frScene->SetSceneBackgroundImage(txBack);
//	txBack->Release();

	//********** 演出フレーム生成（ノーマルモード）
	// 将棋盤 フレーム初期化
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(gD3D.frScene, &frBan));					// フレーム生成
	frBan->AddVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_SHOUGIBAN));	// メッシュを可視にする
	// 将棋盤 位置・移動ベクトル設定
	frBan->SetPosition(gD3D.frScene, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0));
	frBan->SetVelocity(gD3D.frScene, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
	frBan->SetRotation(gD3D.frScene, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
//	frBan->SetRotation(gD3D.frScene, D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0), D3DVAL(1*3.14159/180));
	frBan->SetOrientation(gD3D.frScene,	D3DVAL(0.0), D3DVAL(0.0), D3DVAL(1.0),
										D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));
	// 畳 フレーム初期化
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frBan, &frTatami[0]));						// フレーム生成
	frTatami[0]->AddVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_TATAMI));	// メッシュを可視にする
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frBan, &frTatami[1]));						// フレーム生成
	frTatami[1]->AddVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_TATAMI));	// メッシュを可視にする
	// 畳 位置・移動ベクトル設定
	frTatami[0]->SetPosition   (frBan, D3DVAL( 1.51), D3DVAL(-0.15), D3DVAL(0.0));
	frTatami[0]->SetVelocity   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
	frTatami[0]->SetRotation   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
	frTatami[0]->SetOrientation(frBan,	D3DVAL(1.0), D3DVAL(0.0), D3DVAL(0.0),
										D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));
	frTatami[1]->SetPosition   (frBan, D3DVAL(-1.51), D3DVAL(-0.15), D3DVAL(0.0));
	frTatami[1]->SetVelocity   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
	frTatami[1]->SetRotation   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
	frTatami[1]->SetOrientation(frBan,	D3DVAL(1.0), D3DVAL(0.0), D3DVAL(0.0),
										D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));

	// マウスカーソル他 初期化
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frBan, &frMCursor));							// フレーム生成
	frMCursor->AddVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_MCURSOR));		// メッシュを可視にする
	frMCursor->SetPosition   (frBan, D3DVAL(0.0), D3DVAL(2.0), D3DVAL(0.0));
	frMCursor->SetVelocity   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
	frMCursor->SetRotation   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
	frMCursor->SetOrientation(gD3D.frScene,	D3DVAL(0.0), D3DVAL(-1.0), D3DVAL(0.0),
											D3DVAL(-1.0), D3DVAL(0.0), D3DVAL(1.0));

	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frBan, &frCursor));						// フレーム生成
	frCursor->AddVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_CURSOR));		// メッシュを可視にする
	frCursor->SetPosition   (frBan, D3DVAL(0.0), D3DVAL(0.5), D3DVAL(0.0));
	frCursor->SetVelocity   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
	frCursor->SetRotation   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
	frCursor->SetOrientation(gD3D.frScene,	D3DVAL(0.0), D3DVAL(0.0), D3DVAL(1.0),
											D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));

	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frBan, &frCursor2));						// フレーム生成（非表示状態）
	frCursor2->SetVelocity   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
	frCursor2->SetRotation   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
	frCursor2->SetOrientation(gD3D.frScene,	D3DVAL(0.0), D3DVAL(0.0), D3DVAL(1.0),
											D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));

	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frBan, &frCursor3));						// フレーム生成（非表示状態）
	frCursor3->SetVelocity   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
	frCursor3->SetRotation   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
	frCursor3->SetOrientation(gD3D.frScene,	D3DVAL(0.0), D3DVAL(0.0), D3DVAL(1.0),
											D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));

	// シーン初期化完了
	fSceneInitialized = TRUE;

	return TRUE;
}

//////////////////////////// 駒表示構造体初期化
BOOL	InitKD_NORMAL()
{
	int	i;
	int	iType;

	//********** 初期化チェック
	TRY(lpNormalMC);		// ＮＵＬＬならエラー

	//********** 構造体生成・初期化							※ lpKDNTable[0]は未使用です。
	for (i = KA_AI; i <= KP_SHOU; i++) {
		iType = gTai.cBan.GetType(i) & 0x1f;		// 駒種類

		TRY(lpKDNTable[i] = new KDNORM);		// ＮＵＬＬならエラー
		lpKDNTable[i]->iFlag	= KDF_INIT;		// フラグ
		lpKDNTable[i]->iJob		= 0;			// 動作番号
		lpKDNTable[i]->iDataNo	= iType;		// メッシュ番号
		lpKDNTable[i]->lpProg	= NULL;			// 処理プログラム無し

		lpKDNTable[i]->frParent = frBan;		// 将棋盤が親フレーム
		TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(lpKDNTable[i]->frParent, &lpKDNTable[i]->frBase));							// ベースフレーム
		TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(lpKDNTable[i]->frBase,   &lpKDNTable[i]->frBody));							// メッシュフレーム

		TRY_D3DRM(lpKDNTable[i]->frBody->AddVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_FUHYOU + iType - 1)));	// メッシュ可視化

		TRY(SetRev_NORMAL(i, iType));					// 補正位置設定
		TRY(SetPos_NORMAL(i));							// 位置設定

		lpKDNTable[i]->frBase->SetVelocity(lpKDNTable[i]->frParent, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
		lpKDNTable[i]->frBase->SetRotation(lpKDNTable[i]->frParent, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.00));
		lpKDNTable[i]->frBase->SetOrientation(lpKDNTable[i]->frParent,	D3DVAL(0.0), D3DVAL(0.0), D3DVAL(1.0), 
																		D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));
		lpKDNTable[i]->frBody->SetVelocity(lpKDNTable[i]->frBase, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
		lpKDNTable[i]->frBody->SetRotation(lpKDNTable[i]->frBase, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.00));
		if (gTai.cBan.GetType(i) & KM_PLAY) {		// 駒の向き設定
			lpKDNTable[i]->frBody->SetOrientation(lpKDNTable[i]->frBase,	D3DVAL(0.0), D3DVAL(0.0), D3DVAL( 1.0),		// プレイヤー側
																			D3DVAL(0.0), D3DVAL(1.0), D3DVAL( 0.0));
		} else {
			lpKDNTable[i]->frBody->SetOrientation(lpKDNTable[i]->frBase,	D3DVAL(0.0), D3DVAL(0.0), D3DVAL(-1.0),		// ＡＩ側
																			D3DVAL(0.0), D3DVAL(1.0), D3DVAL( 0.0));
		}
	}

	return TRUE;
}

//////////////////////////// 各種データ破棄
BOOL	DestructData_NORMAL()
{
	int	i;
	int	iType;

	//*********** 将棋盤ほか
	frMCursor->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMT_MCURSOR));	// 
	RELEASE(frMCursor);
	frCursor2->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMT_CURSOR2));	// 
	RELEASE(frCursor2);
	frCursor3->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMT_CURSOR3));	// 
	RELEASE(frCursor3);
	frMCursor->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMT_CURSOR));	// 
	RELEASE(frCursor);
	frTatami[0]->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_TATAMI));	// 
	RELEASE(frTatami[0]);
	frTatami[1]->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_TATAMI));	// 
	RELEASE(frTatami[1]);
	frBan->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_SHOUGIBAN));	// 
	RELEASE(frBan);

	//*********** 駒
	for (i = KA_AI; i <= KP_SHOU; i++) {
		if (lpKDNTable[i]->frBody) {	// 表示中の駒メッシュ・フレームを破棄
			iType = gTai.cBan.GetType(i) & 0x1f;		// 駒種類
			lpKDNTable[i]->frBody->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_FUHYOU + iType - 1));	// メッシュ破棄
			RELEASE(lpKDNTable[i]->frBody);
			RELEASE(lpKDNTable[i]->frBase);
		}
		delete lpKDNTable[i];
	}

	//*********** メッシュコンテナ
	delete lpNormalMC;

	return TRUE;
}

//////////////////////////// 補正位置設定
BOOL	SetRev_NORMAL(int iNo, int iType)
{
	TRY(range(iNo, (int)KA_FU1, (int)KP_SHOU));		// 駒番号チェック
	TRY(range(iType, (int)_KM_FU, (int)_KM_OUSHO));	// 駒種類チェック

	lpKDNTable[iNo]->frBody->SetPosition(lpKDNTable[iNo]->frBase, iRevicePos[iType][0], iRevicePos[iType][1], iRevicePos[iType][2]);
	return TRUE;
}

//////////////////////////// 駒位置設定（盤データの位置）
BOOL	SetPos_NORMAL(int iNo)
{
	TRY(range(iNo, (int)KA_FU1, (int)KP_SHOU));	// 駒番号チェック

	lpKDNTable[iNo]->frBase->SetPosition(lpKDNTable[iNo]->frParent,
		( D3DVAL(gTai.cBan.GetX(iNo)) - 6.5F) / 5.6F + 0.01F, D3DVAL(1.82),
		(-D3DVAL(gTai.cBan.GetY(iNo)) + 6.5F) / 5.5F + 0.01F);
	return TRUE;
}

//////////////////////////// 駒位置設定（直接設定）
BOOL	SetMeshPos_NORMAL(int iNo, D3DVALUE d3dX, D3DVALUE d3dY, D3DVALUE d3dZ)
{
	TRY(range(iNo, (int)KA_FU1, (int)KP_SHOU));	// 駒番号チェック

	lpKDNTable[iNo]->frBase->SetPosition(frBan, d3dX, d3dY, d3dZ);
	return TRUE;
}


////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////// WndProcサブ
LRESULT CALLBACK WndProcSub_NORMAL(HWND hWnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
//	int		i;
	POINTS	sPos;

	if (!fSceneInitialized) 	return DefWindowProc(hWnd, iMsg, wParam, lParam);	// シーン初期化前は処理しない。

	if (!gTai.cBan.GetTeban())	return DefWindowProc(hWnd, iMsg, wParam, lParam);	// ＡＩ思考中は処理しない。※暫定

	switch (iMsg) {
		case WM_MOUSEMOVE :		// ********************************* マウスカーソル移動
		{
			sPos = MAKEPOINTS(lParam);

			iOldCurX = iCurX;
			iOldCurY = iCurY;
			d3vCX =  D3DVAL(sPos.x - 320) / 220;
			d3vCY = -D3DVAL(sPos.y - 240) / 200;
			iCurX = limit( (int)(d3vCX * 5.6F + 7.0F), 1, 12);		//逆変換→	( D3DVAL(iCurX) - 6.5F) / 5.6F + 0.01F,
			iCurY = limit(-(int)(d3vCY * 5.6F - 7.0F), 1, 12);		//逆変換→	(-D3DVAL(iCurY) + 6.5F) / 5.5F + 0.01F);
			frCursor->SetPosition(frBan,( D3DVAL(iCurX) - 6.5F) / 5.6F + 0.01F, D3DVAL(1.82),
										(-D3DVAL(iCurY) + 6.5F) / 5.6F + 0.00F);

			if (iPickKoma) {		// ******* 駒をつまんでいる場合
				if (wParam & MK_LBUTTON) {
					SetMeshPos_NORMAL(iPickKoma, d3vCX, D3DVAL(2.0), d3vCY);
					frMCursor->SetPosition(frBan, d3vCX, D3DVAL(2.05), d3vCY);
					if (iCurX != iOldCurX || iCurY != iOldCurY) {	// サポート表示切り替え
						ArrowReset_NORMAL(&cFList, frFoot, meFootMesh);	// 前の矢印消去
						if ((iCurX != iCurX0 || iCurY != iCurY0)
						&&  ((gTai.cBan.GetType(iCurX, iCurY) ^ gTai.cBan.GetType(iCurX0, iCurY0)) & KM_PLAY)) {
							ArrowSet_NORMAL(&cFList, frFoot, meFootMesh, KLU_SUPPORT, iCurX, iCurY);		// 矢印再表示
							iOldCurX = iCurX;
							iOldCurY = iCurY;
						}
					}
				} else {
					PostMessage(hWnd, WM_LBUTTONUP, 0, 0);	// つまんでいる筈なのに左ボタンが離されている場合は、左ボタンアップ処理する。
				}
			} else if (fArrow) {	// ******* 当たり表示中
				if (iCurX != iOldCurX || iCurY != iOldCurY || !(wParam & MK_RBUTTON)) {		// ボタンが離れているかカーソル移動した場合
					PostMessage(hWnd, WM_RBUTTONUP, 0, 0);									// 右ボタンアップ処理する。
				}
				frMCursor->SetPosition(frBan, d3vCX, D3DVAL(2.0), d3vCY);
			} else {
				frMCursor->SetPosition(frBan, d3vCX, D3DVAL(2.0), d3vCY);
			}

			return 0L;
		}

		case WM_LBUTTONUP :		// ********************************* 左ボタンアップ
			if (iPickKoma) {	// ******* 駒を置く
				int		iLostKoma = 0;

				if (ScopeCheck_NORMAL(&cList, iCurX, iCurY) && (iCurX0 != iCurX || iCurY0 != iCurY)) {
					iLostKoma = gTai.cBan.GetNo(iCurX, iCurY);

					if (iLostKoma && !gTai.cBan.GetSide(iLostKoma)) {
						// ******* 取られる駒メッシュ消去
						lpKDNTable[iLostKoma]->frBody->DeleteVisual((LPDIRECT3DRMVISUAL)lpNormalMC->GetMesh(KMN_FUHYOU + (gTai.cBan.GetType(iLostKoma) & 0x1f) - 1));	// メッシュ破棄
						RELEASE(lpKDNTable[iLostKoma]->frBody);	lpKDNTable[iLostKoma]->frBody = NULL;		// フレーム破棄
						RELEASE(lpKDNTable[iLostKoma]->frBase);	lpKDNTable[iLostKoma]->frBase = NULL;		// フレーム破棄
					}

					if (fIgui) {
						// ******* 居食い駒２手目開始終了
						SetWindowText(gVal.hWin, lpCaption);											// キャプション復帰
						frCursor3->DeleteVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_CURSOR3));	// ２手目移動元カーソル消す
						iIguiKoma = 0;
						fIgui = FALSE;
					} else if (iLostKoma && !gTai.cBan.GetSide(iLostKoma) && (iIguiType = gTai.cBan.CheckIgui(iPickKoma, iLostKoma))) {
						// ******* 居食い駒２手目開始処理
						GetWindowText(gVal.hWin, lpCaption, 256);			// キャプション取得
						SetWindowText(gVal.hWin, "【 居食い２手目 】");		// キャプション入れ替え
						frCursor3->AddVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_CURSOR3));		// ２手目移動元カーソル出す
						frCursor3->SetPosition(frBan,( D3DVAL(iCurX) - 6.5F) / 5.6F + 0.01F, D3DVAL(1.81),
													 (-D3DVAL(iCurY) + 6.5F) / 5.6F + 0.00F);
						iIguiKoma = iPickKoma;
						fIgui = TRUE;
					}
					if (!fIgui) {
						// ******* 成りチェック＆選択
						// ＜成るタイミング＞
						// １．敵陣に入った時
						// ２．敵陣内から敵駒を取った時
						// ３．敵陣内から移動した時（ただし前の手で不成りを選んだ場合は除く）
//						ここさ
//						
//						if (CurY <= 4 && (gTai.cBan.GetType(iPickKoma) & KM_NARU)) {
//							if (CurY0 <= 4) {
//							}
//							
//							
//							if (!iLostKoma && (gTai.cBan.GetType(iPickKoma) & KM_HUNARI)) {
//								BitResetType(iPickKoma, KM_HUNARI);
//							} else {
//								
//								
//							}
//							
//							
//						}

						// ******* 相手の手番へ
						gTai.cBan.AddPly();									// 手が確定したので手数＋＋
						gTai.cBan.SetTeban(FALSE);							// ＡＩの手番
						frMCursor->DeleteVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_MCURSOR));	// マウスカーソル消す
					}

					// ******* 駒移動
					KomaMove_NORMAL(iCurX0, iCurY0, iCurX, iCurY);
				}

				// ******* 表示戻す
				ScopeViewReset_NORMAL(&cList);															// 赤丸消去
				ArrowReset_NORMAL(&cFList, frFoot, meFootMesh);										// 矢印消去
				SetPos_NORMAL(iPickKoma);																// 駒戻す（盤情報読む）
				frMCursor->SetPosition(frBan, d3vCX, D3DVAL(2.0), d3vCY);						// マウスカーソルさげる
				frCursor2->DeleteVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_CURSOR2));	// 移動元カーソル消す
				iPickKoma = 0;
			}

			return 0L;

		case WM_LBUTTONDOWN :	// ********************************* 左ボタンダウン
			// ******* 駒をつまむ
			iPickKoma = gTai.cBan.GetNo(iCurX, iCurY);		// クリックした（つまんだ）駒番号
			if (iPickKoma) {
				if (!gTai.cBan.GetSide(iPickKoma)) {		// ＡＩ側の駒はつまめない
					iPickKoma = 0;
					return 0L;
				}

				if (fIgui) {
					if (iPickKoma != iIguiKoma) {		// ２手目移動中は他の駒はつまめない
						iPickKoma = 0;
						return 0L;
					}
					ScopeViewSet2_NORMAL(&cList, iPickKoma, iIguiType);	// 移動範囲取り出し＆赤丸表示
				} else {
					ScopeViewSet_NORMAL(&cList, iPickKoma);				// 移動範囲取り出し＆赤丸表示
				}

				SetMeshPos_NORMAL(iPickKoma, d3vCX, D3DVAL(2.0), d3vCY);			// 駒浮かす
				frMCursor->SetPosition(frBan, d3vCX, D3DVAL(2.05), d3vCY);	// マウスカーソル浮かす
				frCursor2->AddVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_CURSOR2));		// 移動元カーソル出す
				frCursor2->SetPosition(frBan,( D3DVAL(iCurX) - 6.5F) / 5.6F + 0.01F, D3DVAL(1.81),
											 (-D3DVAL(iCurY) + 6.5F) / 5.6F + 0.00F);
				iCurX0 = iCurX;
				iCurY0 = iCurY;
			}
			return 0L;

		case WM_RBUTTONUP :		// ********************************* 右ボタンアップ
			// ******* 当たり駒表示を消す
			ArrowReset_NORMAL(&cHList, frHit, meHitMesh);	// 矢印消去
			fArrow = FALSE;
			return 0L;

		case WM_RBUTTONDOWN :	// ********************************* 右ボタンダウン
			// ******* 当たり駒表示
			if (!fIgui) {				// 居食い２手目の時は出さない
				int	iNoBack, iTypeBack;

gTai.cBan.InfoOut(iCurX, iCurY);

				iNoBack   = gTai.cBan.GetNo(iCurX, iCurY);						// 駒情報バックアップ
				iTypeBack = gTai.cBan.GetType(iCurX, iCurY);					// 駒情報バックアップ
				gTai.cBan.SetKoma(KA_DUMMY, KM_FU | KM_PLAY, iCurX, iCurY);		// ダミーに置き換え
				ArrowSet_NORMAL(&cHList, frHit, meHitMesh, KLU_DUMMY, iCurX, iCurY);	// 矢印表示
				gTai.cBan.SetKoma(iNoBack, iTypeBack, iCurX, iCurY);			// 駒情報元に戻す
				fArrow = TRUE;	// 矢印表示中
			}
			return 0L;

		case WM_SETFOCUS :		// ********************************* フォーカス取得
			break;

		case WM_KILLFOCUS :		// ********************************* フォーカス喪失
			break;

		case WM_TIMER :			// ********************************* タイマー処理
			if (wParam == MAIN_TIMER) {			// マウスカースルが外に出た時の処理
				POINT	poPoint;

				GetCursorPos(&poPoint);
				ScreenToClient(hWnd, &poPoint);

				if (poPoint.x < 0 || poPoint.y < 0 || poPoint.x > MAINWIN_W-1 || poPoint.y > MAINWIN_H-1) {
					if (iPickKoma) {	// ******* 駒をつまんでいる場合
						ScopeViewReset_NORMAL(&cList);						// 赤丸消去
						ArrowReset_NORMAL(&cFList, frFoot, meFootMesh);	// 矢印消去
						SetPos_NORMAL(iPickKoma);							// 駒戻す（盤情報読む）
						frMCursor->SetPosition(frBan, d3vCX, D3DVAL(2.0), d3vCY);						// マウスカーソルさげる
						frCursor2->DeleteVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_CURSOR2));	// 移動元カーソル消す
						iPickKoma = 0;
					}
				}

				return 0L;
			}
			break;

		default :
			break;
	}

	return DefWindowProc(hWnd, iMsg, wParam, lParam);
}

//////////////////////////// 駒移動サブ
int		KomaMove_NORMAL(int iSX, int iSY, int iDX, int iDY)
{
	int	iMove, iLost;

	if (iSX == iDX && iSY == iDY)	return 0;	// おかしか

	iMove = gTai.cBan.GetNo(iSX, iSY);
	iLost = gTai.cBan.GetNo(iDX, iDY);
	gTai.cBan.MoveKoma(iMove, iDX, iDY);
	gTai.cBan.UpdateKikiAll();				// 利き情報全体更新

	return iLost;	// 食われた駒番号を返す
}

//////////////////////////// 赤丸表示サブ
BOOL	ScopeViewSet_NORMAL(LPCKOMALIST lpList, int iNo)
{
	int		i;
	LPKBASE	lpKoma;

	lpList->Reset();	// ねんのため
	gTai.cBan.ListUp(KLU_SCOPE, iNo, lpList);
	for (i = 0; i < lpList->GetCount(); i++) {
		lpKoma = lpList->GetData(i);									// 駒情報取得
		TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frBan, &frScope[i]));	// フレーム生成
		if (lpKoma->iNo)	frScope[i]->AddVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_BALL));		// メッシュを可視にする
		else				frScope[i]->AddVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_BALL2));	// メッシュを可視にする
		frScope[i]->SetVelocity   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
		frScope[i]->SetRotation   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
		frScope[i]->SetOrientation(frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(1.0),
										  D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));
		frScope[i]->SetPosition(frBan,	( D3DVAL(lpKoma->iPosX) - 6.5F) / 5.6F + 0.01F, D3DVAL(1.82),
										(-D3DVAL(lpKoma->iPosY) + 6.5F) / 5.6F + 0.00F);
	}

	return TRUE;
}

BOOL	ScopeViewSet2_NORMAL(LPCKOMALIST lpList, int iNo, int iType)	// 居食い駒２手目専用
{
	int		i;
	LPKBASE	lpKoma;

	if (!(gTai.cBan.GetType(iNo) & KM_IGUI))	return FALSE;	// 居食い駒以外は処理せず
	lpList->Reset();	// ねんのため
	switch (iType) {
		case 1	: gTai.cBan.ListUp(KLU_SISI_SCOPE  , iNo, lpList);	break;	// 獅子
		case 2	: gTai.cBan.ListUp(KLU_KAKUOH_SCOPE, iNo, lpList);	break;	// 角鷹
		case 3	: gTai.cBan.ListUp(KLU_HIJU_R_SCOPE, iNo, lpList);	break;	// 飛鷲（右）
		case 4	: gTai.cBan.ListUp(KLU_HIJU_L_SCOPE, iNo, lpList);	break;	// 飛鷲（左）
		default	: return FALSE;
	}

	for (i = 0; i < lpList->GetCount(); i++) {
		lpKoma = lpList->GetData(i);								// 駒情報取得
		TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frBan, &frScope[i]));	// フレーム生成
		if (lpKoma->iNo)	frScope[i]->AddVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_BALL));		// メッシュを可視にする
		else				frScope[i]->AddVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_BALL2));	// メッシュを可視にする
		frScope[i]->SetVelocity   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
		frScope[i]->SetRotation   (frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
		frScope[i]->SetOrientation(frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(1.0),
										  D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));
		frScope[i]->SetPosition(frBan,	( D3DVAL(lpKoma->iPosX) - 6.5F) / 5.6F + 0.01F, D3DVAL(1.82),
										(-D3DVAL(lpKoma->iPosY) + 6.5F) / 5.6F + 0.00F);
	}

	return TRUE;
}

//////////////////////////// 赤丸消去サブ
BOOL	ScopeViewReset_NORMAL(LPCKOMALIST lpList)
{
	int		i;
	LPKBASE	lpKoma;

	if (lpList->GetCount()) {
		for (i = 0; i < lpList->GetCount(); i++) {
			lpKoma = lpList->GetData(i);				// 駒情報取得
			if (lpKoma->iNo)	frScope[i]->DeleteVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_BALL));	// メッシュを不可視にする
			else				frScope[i]->DeleteVisual((LPDIRECT3DRMVISUAL)lpToolMC->GetMesh(KMT_BALL2));	// メッシュを不可視にする
			frScope[i]->Release();
		}
		lpList->Reset();
	}

	return TRUE;
}

//////////////////////////// 移動可能チェック
BOOL	ScopeCheck_NORMAL(LPCKOMALIST lpList, int iX, int iY)
{
	int		i;
	LPKBASE	lpKoma;

	for (i = 0; i < lpList->GetCount(); i++) {
		lpKoma = lpList->GetData(i);									// 駒情報取得
		if (lpKoma->iPosX == iX && lpKoma->iPosY == iY)	return TRUE;	// 移動可能！
	}

	return FALSE;	// 移動不可！
}

//////////////////////////// 矢印表示サブ
BOOL	ArrowSet_NORMAL(LPCKOMALIST lpList, LPDIRECT3DRMFRAME3 *lpFrames, LPDIRECT3DRMMESH *lpMeshes, int iMode, int iX, int iY)
{
	int			i, iTX, iTY;
	int			iMax, iDir, iLen, iKomaNo;
	LPKBASE		lpKoma, lpTargetKoma;
	D3DVECTOR	vVec;

	lpList->Reset();	// ねんのため

	if (!(iKomaNo = gTai.cBan.GetNo(iX, iY)))	return TRUE;	// ターゲット駒番号
	lpTargetKoma = &gTai.cBan.GetKoma(iKomaNo);					// ターゲット駒情報

	gTai.cBan.ListUp(iMode, iKomaNo, lpList);				// リストアップ

	if (iMax = lpList->GetCount()) {
		if (iMax > 16)	iMax = 16;
		for (i = 0; i < iMax; i++) {
			lpKoma = lpList->GetData(i);			// 駒情報取得
			TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frBan, &lpFrames[i]));		// フレーム生成
			iTX = absolute(lpKoma->iPosX - lpTargetKoma->iPosX);
			iTY = absolute(lpKoma->iPosY - lpTargetKoma->iPosY);
			if ((iTX == 1 && iTY == 2) || (iTX == 2 && iTY == 1)) {		// knight move
				lpMeshes[i] = lpToolMC->GetMesh(KMT_AR_R2);			// メッシュアドレス記憶（削除用）
			} else {													// ０１２	＼↑／
				iDir = 0;												// ３４５	←  →
				if		(iTX > 0)	iDir = 2;							// ６７８	／↓＼
				else if	(!iTX)		iDir = 1;
				if		(iTY > 0)	iDir += 6;
				else if	(!iTY)		iDir += 3;
				switch (iDir) {
					case 1: case 3: case 5: case 7: //********* 縦横 ┼
						if (!iTX)	iLen = absolute(iTY);
						else		iLen = absolute(iTX);
						lpMeshes[i] = lpToolMC->GetMesh(KMT_CONE + iLen - 1);	// メッシュアドレス記憶（削除用）
						break;
					case 0: case 2: case 6: case 8: //********* 斜め Ｘ
						iLen = absolute(iTX);
						if (iLen == 1)	lpMeshes[i] = lpToolMC->GetMesh(KMT_CONE);				// メッシュアドレス記憶（削除用）
						else			lpMeshes[i] = lpToolMC->GetMesh(KMT_AR_R2 + iLen - 2);	// メッシュアドレス記憶（削除用）
						break;
					default :
						return FALSE;
				}
			}
			lpFrames[i]->AddVisual((LPDIRECT3DRMVISUAL)lpMeshes[i]);	// メッシュを可視にする
			lpFrames[i]->SetVelocity(frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
			lpFrames[i]->SetRotation(frBan, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0));
			lpFrames[i]->SetPosition(frBan,( D3DVAL(lpKoma->iPosX) - 6.5F) / 5.6F + 0.01F, D3DVAL(2.0),
										   (-D3DVAL(lpKoma->iPosY) + 6.5F) / 5.6F + 0.00F);

			frCursor->GetPosition(lpFrames[i], &vVec);
			lpFrames[i]->SetOrientation(frBan, vVec.x, D3DVAL(0.0), vVec.z, D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));
		}
	}

	return TRUE;
}

//////////////////////////// 矢印消去サブ
BOOL	ArrowReset_NORMAL(LPCKOMALIST lpList, LPDIRECT3DRMFRAME3 *lpFrames, LPDIRECT3DRMMESH *lpMeshes)
{
	int		i, iMax;
	LPKBASE	lpKoma;

	if (iMax = lpList->GetCount()) {
		if (iMax > 16)	iMax = 16;
		for (i = 0; i < iMax; i++) {
			lpKoma = lpList->GetData(i);								// 駒情報取得
			lpFrames[i]->DeleteVisual((LPDIRECT3DRMVISUAL)lpMeshes[i]);	// メッシュを不可視にする
			lpFrames[i]->Release();										// フレーム解放
		}
		lpList->Reset();	// リスト初期化
	}

	return TRUE;
}

