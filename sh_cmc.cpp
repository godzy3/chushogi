// ----------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
// ----------------------------------------------------------------------------
//
//	sh_cmc.cpp:メッシュ管理クラス(CMeshContainer)		Godzy	99/5/28 - 
//

#include	<stdio.h>
#include	<stdlib.h>
#include	<direct.h>
#include	<io.h>
#include	<malloc.h>

#include	"sh_inc.h"
//#include	"sh_win.h"

#include	"sh_main.h"

#include	"sh_cmc.h"


//****************************************************************
//*********************************** Ｘファイルコンテナ基底クラス
CXFileContainer::CXFileContainer() {}

CXFileContainer::CXFileContainer(LPSTR* lplpFL)		// ファイルロード
{
	int			i;

	//===================== ファイル数える
	for (i = 0; strcmp(lplpFL[i], "end"); i++) {
		if (i >= CC_FILES) {			// ファイル数が上限に達した。
			OutputDebugString("CMeshContainer::InitialLoad Too many files.");
			break;
		}
	}
	iMax = i;

	//===================== メモリ確保
	lplpFile = new LPCMEMFILE[iMax];					// メッシュファイルオブジェクト ポインタ列

	//===================== ファイルクラス生成
	for (i = 0; i < iMax; i++) {
		lplpFile[i] = new CMemFile(lplpFL[i]);								// メモリロード
		if (!lplpFile[i]->GetData()) {										// クラス生成失敗の場合は
			OutputDebugString("CMeshContainer::CMemFile create error.");	// エラーで戻る。
//			return 0;
		}
	}
}

CXFileContainer::~CXFileContainer()		// ファイルクラス破棄
{
	int	i;

	if (!iMax)	return;

	// ****************** ファイルクラス解放
	for (i = 0; i < iMax; i++)
		delete lplpFile[i];

	// ****************** ポインタ列解放
	delete [] lplpFile;
}


//****************************************************************
//********************************************* メッシュ管理クラス

//****************************************** 構築
CMeshContainer::CMeshContainer() {}

CMeshContainer::CMeshContainer(LPSTR* lplpFL) : CXFileContainer(lplpFL)		// 初期化
{
	int			i;

	//===================== メモリ確保
	lplpMesh = new LPDIRECT3DRMMESH[GetMax()];				// メッシュ ポインタ列

	//===================== メッシュ生成
	for (i = 0; i < GetMax(); i++) {
		lplpMesh[i] = NULL;								// クリア
		if (!RestoreMesh(i)) {
			OutputDebugString("CMeshContainer::InitialLoad() RestoreMesh fault.\n");
			continue;
		}
	}
}

//****************************************** 破棄
CMeshContainer::~CMeshContainer()
{
	int	i;

	if (!GetMax())	return;

	// ****************** ファイルクラス・メッシュ解放
	for (i = 0; i < GetMax(); i++)
		RELEASE(lplpMesh[i]);

	// ****************** ポインタ列解放
	delete [] lplpMesh;
}

//****************************************** まとめてスケール設定
BOOL	CMeshContainer::SetScaleAll(LPD3DVALUE lpVal)
{
	int 		i;
	D3DVALUE	fVal;

	for (i = 0; i < GetMax(); i++) {
		fVal = *lpVal++;
		Scale(i, fVal, fVal, fVal);
	}

	return TRUE;
}

//****************************************** ファイルクラスからの再ロード
BOOL	CMeshContainer::RestoreMesh(int iNo)
{
	LPDIRECT3DRMMESHBUILDER3	lpMB;
	char	lpPath[512];

	TRY(GetFile(iNo));								// lplpFileがヌルポインタになってたらスキップ
	if (lplpMesh[iNo])	RELEASE(lplpMesh[iNo]);		// すでに存在するなら破棄

	_getcwd(lpPath, 512);					// カレントパス取得
	_chdir(GetFile(iNo)->GetFilePath());	// ファイルのあるパスへ移動

	TRY_D3DRM(D3Z.lpD3DRM->CreateMeshBuilder(&lpMB));										// メッシュビルダー生成
	TRY_D3DRM(lpMB->Load(GetFile(iNo)->GetLM(), NULL, D3DRMLOAD_FROMMEMORY, NULL, NULL));	// メッシュのロード
	TRY_D3DRM(lpMB->SetPerspective(TRUE));													// パースペクティブコレクト有効化
	TRY_D3DRM(lpMB->SetQuality(D3DRMSHADE_FLAT | D3DRMLIGHT_ON | D3DRMFILL_SOLID));			// レンダリングオプション設定
	TRY_D3DRM(lpMB->CreateMesh(&lplpMesh[iNo]));											// メッシュ作成
	RELEASE(lpMB);																			// メッシュビルダー解放

	_chdir(lpPath);							// カレントパス戻す

	return TRUE;
}


//****************************************************************
//********************************************* フレーム管理クラス

//****************************************** 構築
CSceneContainer::CSceneContainer() {}

CSceneContainer::CSceneContainer(LPSTR* lplpFL) : CXFileContainer(lplpFL)		// 初期化
{
	int			i;

	//===================== メモリ確保
	lplpScene = new LPDIRECT3DRMFRAME3[GetMax()];	// フレーム ポインタ列

	//===================== メッシュ生成
	for (i = 0; i < GetMax(); i++) {
		lplpScene[i] = NULL;								// クリア
		if (!RestoreScene(i)) {
			OutputDebugString("CSceneContainer::InitialLoad() RestoreScene fault.\n");
			continue;
		}
	}
}

//****************************************** 破棄
CSceneContainer::~CSceneContainer()
{
	int	i;

	if (!GetMax())	return;

	// ****************** ファイルクラス・メッシュ解放
	for (i = 0; i < GetMax(); i++)
		RELEASE(lplpScene[i]);

	// ****************** ポインタ列解放
	delete [] lplpScene;
}

//****************************************** まとめてスケール設定
//BOOL	CSceneContainer::SetScaleAll(LPD3DVALUE lpVal)
//{
//	int 		i;
//	D3DVALUE	fVal;
//
//	for (i = 0; i < GetMax(); i++) {
//		fVal = *lpVal++;
//		Scale(i, fVal, fVal, fVal);
//	}
//
//	return TRUE;
//}

//****************************************** ファイルクラスからの再ロード
BOOL	CSceneContainer::RestoreScene(int iNo)
{
	char	lpPath[512];

	TRY(GetFile(iNo));								// lplpFileがヌルポインタになってたらスキップ
	if (lplpScene[iNo])	RELEASE(lplpScene[iNo]);	// すでに存在するなら破棄

	_getcwd(lpPath, 512);					// カレントパス取得
	_chdir(GetFile(iNo)->GetFilePath());	// ファイルのあるパスへ移動

	TRY_D3DRM(D3Z.lpD3DRM->CreateFrame(NULL, &lplpScene[iNo]));												// フレーム生成
	TRY_D3DRM(lplpScene[iNo]->Load(GetFile(iNo)->GetLM(), NULL, D3DRMLOAD_FROMMEMORY, NULL, NULL));		// シーンのロード

	_chdir(lpPath);							// カレントパス戻す

	return TRUE;
}


//****************************************************************
//*************************************** アニメーション管理クラス

//****************************************** 構築
CASContainer::CASContainer() {}

CASContainer::CASContainer(LPSTR* lplpFL) : CXFileContainer(lplpFL) 		// 初期化
{
	int			i;

	//===================== メモリ確保
	lplpAS = new LPDIRECT3DRMANIMATIONSET2[GetMax()];	// アニメーション ポインタ列

	//===================== メッシュ生成
	for (i = 0; i < GetMax(); i++) {
		lplpAS[i] = NULL;								// クリア
//		if (!RestoreAS(i)) {	// フレーム指定が必要なのでコンストラクタでは処理しない
//			OutputDebugString("CASContainer::InitialLoad() RestoreAS fault.\n");
//			continue;
//		}
	}
}

//****************************************** 破棄
CASContainer::~CASContainer()
{
	int	i;

	if (!GetMax())	return;

	// ****************** ファイルクラス・メッシュ解放
	for (i = 0; i < GetMax(); i++)
		if (lplpAS[i]) RELEASE(lplpAS[i]);

	// ****************** ポインタ列解放
	delete [] lplpAS;
}

//****************************************** ファイルクラスからの再ロード
BOOL	CASContainer::RestoreAS(int iNo, LPDIRECT3DRMFRAME3 lpFrame)
{
	char	lpPath[512];

	TRY(GetFile(iNo));								// lplpFileがヌルポインタになってたらスキップ
	if (lplpAS[iNo])	RELEASE(lplpAS[iNo]);		// すでに存在するなら破棄

	_getcwd(lpPath, 512);					// カレントパス取得
	_chdir(GetFile(iNo)->GetFilePath());	// ファイルのあるパスへ移動

	TRY_D3DRM(D3Z.lpD3DRM->CreateAnimationSet(&lplpAS[iNo]));												// アニメーションセット生成
	TRY_D3DRM(lplpAS[iNo]->Load(GetFile(iNo)->GetLM(), NULL, D3DRMLOAD_FROMMEMORY, NULL, NULL, lpFrame));	// アニメーションのロード

	_chdir(lpPath);							// カレントパス戻す

	return TRUE;
}

