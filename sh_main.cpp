//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_main.cpp:メインプログラム基底部					Godzy	99/12/16 - 
//

#include	<direct.h>
#include	<stdio.h>
#include	<stdarg.h>

#include	"sh_inc.h"
#include	"sh_gene.h"

#include	"sh_main.h"
#include	"sh_logo.h"
#include	"sh_title.h"
#include	"sh_opt.h"
#include	"sh_play.h"
#include	"sh_demo.h"

#include	"sh_tai.h"


////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////// 内部関数プロト
BOOL	InitFont();

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////// ゲーム起動初期化
BOOL	GameInit()	// ゲーム起動初期化
{



	return TRUE;
}

BOOL	TestInit()	// ゲーム起動初期化（テスト用設定）
{
	gVal.iGeneralJob = GJ_PLAY;		// 処理番号＝ゲーム本体

	TRY(InitFont());				// フォント初期化
	TRY(InitD3D());					// Direct3D初期化
	TRY(PlayInit());				// プレイメイン初期化

	return TRUE;
}

BOOL	InitFont()		// フォント初期化
{
	LOGFONT	lgfFont;

	// ************ メッセージテキスト用
	lgfFont.lfHeight = 12;
	lgfFont.lfWidth = 5;
	lgfFont.lfEscapement = 0;
	lgfFont.lfOrientation = 0;
	lgfFont.lfWeight = FW_NORMAL;
	lgfFont.lfItalic = FALSE;
	lgfFont.lfUnderline = FALSE;
	lgfFont.lfStrikeOut = FALSE;
	lgfFont.lfCharSet = SHIFTJIS_CHARSET;
	lgfFont.lfOutPrecision = OUT_TT_PRECIS;			// TrueType優先
	lgfFont.lfClipPrecision = CLIP_DEFAULT_PRECIS;
	lgfFont.lfQuality = DEFAULT_QUALITY;
	lgfFont.lfPitchAndFamily = FF_DONTCARE;
	lgfFont.lfFaceName[0] = NULL;
	gVal.hFont[0] = CreateFontIndirect(&lgfFont);

	// ************ タイマー用
	lgfFont.lfHeight = 16;
	lgfFont.lfWidth = 8;
	lgfFont.lfWeight = FW_BOLD;
	gVal.hFont[1] = CreateFontIndirect(&lgfFont);

	// ************ メッセージテキスト入力用
	lgfFont.lfPitchAndFamily = FF_DONTCARE | FIXED_PITCH;	// 固定ピッチ
	lgfFont.lfWeight = FW_NORMAL;
	lgfFont.lfHeight = 12;
	lgfFont.lfWidth = 6;
	gVal.hFont[2] = CreateFontIndirect(&lgfFont);

	// ************ 
	lgfFont.lfHeight = 32;
	lgfFont.lfWidth = 16;
	gVal.hFont[3] = CreateFontIndirect(&lgfFont);

	return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////// メインプログラム基底部

///////////////////////////////////////// 分岐
void GameMain()
{
	PlayMain();			// ゲーム本体(テスト)			sh_play.cpp	,sh_play.h

//	switch (gVal.iGeneralJob) {								// <処理>				<対応するソース>
//		case GJ_LOGO	:	Logo();			break;		// ロゴ					sh_logo.cpp	,sh_logo.h
//		case GJ_TITLE	:	Title();		break;		// タイトル				sh_title.cpp,sh_title.h
//		case GJ_OPTION	:	Option();		break;		// オプションモード		sh_opt.cpp	,sh_opt.h
//		case GJ_PLAY	:	PlayMain();		break;		// ゲーム本体			sh_play.cpp	,sh_play.h
//		case GJ_DEMO	:	Demo();			break;		// 各種デモ				sh_demo.cpp	,sh_demo.h
//		default			:					break;
//	}
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////// DirectDraw,Direct3D 初期化
BOOL InitD3D()
{
	// Direct3Zの初期化
	D3Z_Initialize();

	// ウィンドウモード (固定)
	TRY(D3Z_CreateDirectDrawWin(gVal.hWin));	// DD生成
	TRY(D3Z_CreateDirect3DRM());			// D3DRM生成

	return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////// ３Ｄ空間をレンダリング、表示する。
BOOL RenderD3D()
{
	if (!D3Z.bUseWindow) return FALSE;	// ウィンドウモード固定。

	if (D3Z.bInitialized) {	// アプリケーションがアクティブな場合
		// Rendering
		D3Z_IfLostThenRestore();
		TRY_D3DRM(gD3D.frScene->Move(DEFAULT_DELTA));		//
		D3Z_Render3D(gD3D.frScene);
		D3Z_FlipDD();
	}

	return TRUE;
}


////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////// テスト用初期化
BOOL	TestScene()
{
#if 0
	LPDIRECT3DRMLIGHT	liAmbient		= NULL;
	LPDIRECT3DRMLIGHT	liDirectional	= NULL;
	LPDIRECT3DRMFRAME3	frLight			= NULL;
	LPDIRECT3DRMTEXTURE3	txBack		= NULL;

	//***** ディレクトリ変更
	TRY(_chdir("KOMATEST") != -1);

	//***** シーンの生成 *****
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(NULL, &frScene));

	//***** メッシュビルダーにＸファイルを読み込む *****
	TRY_D3DRM(D3Z.lpD3DRM->CreateMeshBuilder(&mbTest));
	TRY_D3DRM(mbTest->Load("ban.x", NULL, D3DRMLOAD_FROMFILE, NULL, NULL));

	//***** メッシュ作成 *****
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frScene, &frTest));
	frTest->AddVisual((LPDIRECT3DRMVISUAL)mbTest);				// メッシュを可視にする

	// 位置・移動ベクトル設定
	frTest->SetPosition(frScene, D3DVAL(0.0), D3DVAL(-1.0), D3DVAL(0.0));
	frTest->SetVelocity(frScene, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), FALSE);
	frTest->SetRotation(frScene, D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.0), D3DVAL(0.00));
	frTest->SetOrientation(frScene,	D3DVAL(1.0), D3DVAL(0.0), D3DVAL(0.0),
									D3DVAL(0.0), D3DVAL(1.0), D3DVAL(0.0));

	//***** カメラフレームの生成 *****
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frScene, &frCamera));

	//***** カメラ位置・姿勢の設定 *****
	frCamera->SetPosition(frScene, D3DVAL(0.0), D3DVAL(2.7), D3DVAL(-1.8));
//	frCamera->LookAt(frTest, frScene, D3DRMCONSTRAIN_Z);
	frCamera->SetOrientation(frScene,
		D3DVAL(0.0), D3DVAL(-1.2), D3DVAL(0.7),
		D3DVAL(0.0), D3DVAL( 1.0), D3DVAL(0.0));

	//***** ビューポートの作成 *****
	D3Z_CreateViewport(frCamera);

	//***** 環境光の生成 *****
	TRY_D3DRM(D3Z.lpD3DRM->CreateLightRGB(D3DRMLIGHT_AMBIENT, D3DVAL(0.01), D3DVAL(0.01), D3DVAL(0.01), &liAmbient));
	frScene->AddLight(liAmbient);
	liAmbient->Release();

	//***** 平行光源の生成 *****
	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(frScene, &frLight));	// 光源フレームの生成
	TRY_D3DRM(D3Z.lpD3DRM->CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, D3DVAL(0.5), D3DVAL(0.5), D3DVAL(0.5), &liDirectional));
	frLight->SetOrientation(frScene,
		D3DVAL(0.0), D3DVAL(-1.0), D3DVAL(0.4),
		D3DVAL(0.0), D3DVAL( 1.0), D3DVAL(0.0));
	frLight->AddLight(liDirectional);
	liDirectional->Release();
	frLight->Release();

	//***** 背景設定 *****
	TRY_D3DRM(D3Z.lpD3DRM->LoadTexture("tatami3.bmp", &txBack));
	frScene->SetSceneBackgroundImage(txBack);
	txBack->Release();

	//***** レンダリング準備完了 *****
	D3Z_ReadyToRender(TRUE);

	//***** ディレクトリ戻す
	TRY(_chdir("..\\") != -1);

#endif
	return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 終了処理
void	Finish()
{
	//////////////////// テスト用終了処理
	DeleteObject(gVal.hFont[0]);
	DeleteObject(gVal.hFont[1]);
	DeleteObject(gVal.hFont[2]);
	DeleteObject(gVal.hFont[3]);

//	frTest->DeleteVisual((LPDIRECT3DRMVISUAL)mbTest);	// メッシュを不可視にする
//	RELEASE(frTest);
//	RELEASE(mbTest);
	RELEASE(gD3D.frScene);
	RELEASE(gD3D.frCamera);

	//////////////////// Ｄ３Ｚ終了処理
	D3Z_Cleanup();
}

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////// デバッグ大域関数

//******************************************
//  OutputDebugString2
//  引数付きデバッグ表示
//******************************************
#define	ODS2_BUFSIZE	512			// 文字列バッファのサイズ

void	OutputDebugString2(char *lpszMsg, ...)
{
	LPSTR	lpbuf;	// 文字列バッファポインタ
	va_list	ap;		// 引数ポインタ

	lpbuf = new char[ODS2_BUFSIZE];					// 文字列バッファ確保

	va_start(ap, lpszMsg);							// 引数ポインタ初期化
	_vsnprintf(lpbuf, ODS2_BUFSIZE, lpszMsg, ap);	// lpbufへ書式付き出力
	va_end(ap);										// 引数ポインタクリーンアップ

	OutputDebugString(lpbuf);						// lpbufをデバッグ出力

	delete lpbuf;									// バッファ解放
}

