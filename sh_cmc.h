// ----------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
// ----------------------------------------------------------------------------
//
//	sh_cmc.h:CMeshContainer定義						Godzy	99/5/28 - 
//

#ifndef	__SH_CMC__
#define	__SH_CMC__

#include	"sh_inc.h"
#include	"sh_mfile.h"

//****************************************************************
//*********************************** Ｘファイルコンテナ基底クラス
#define	CC_FILES	96		// ファイル上限

typedef	class CXFileContainer*	LPCXFILECONTAINER;

class CXFileContainer
{
	// ------------ 非公開メンバ
	int			iMax;			// 確保数
	LPCMEMFILE	*lplpFile;		// ファイルオブジェクトポインタ列

public:
	// ------------ 公開メンバ
	// ****************** コンストラクタ・デストラクタ
	CXFileContainer();
	CXFileContainer(LPSTR* lplpFL);
	~CXFileContainer();

	// ****************** 関数
	int			GetMax()			{ return iMax;			}	// ファイル数の取得
	LPCMEMFILE	GetFile(int no)		{ return lplpFile[no];	}	// ファイルアドレスの取得
};



//****************************************************************
//********************************************* メッシュ管理クラス
typedef	class CMeshContainer*	LPCMESHCONTAINER;

class CMeshContainer : public CXFileContainer
{
	// ------------ 非公開メンバ
	LPDIRECT3DRMMESH	*lplpMesh;			// メッシュポインタ列

public:
	// ------------ 公開メンバ
	// ****************** コンストラクタ・デストラクタ
	CMeshContainer();
	CMeshContainer(LPSTR* lplpFL);
	~CMeshContainer();

	// ****************** 関数
	// メッシュ関連
	LPDIRECT3DRMMESH	GetMesh(int no) { return lplpMesh[no]; }		// 指定メッシュの取得
	BOOL	RestoreMesh(int iNo);										// ファイルクラスからの再ロード(リストア)

	// スケール
	BOOL	Scale(int no, D3DVALUE x, D3DVALUE y, D3DVALUE z) { if (lplpMesh[no]->Scale(x, y, z) == D3DRM_OK) return TRUE; else return FALSE; }
	BOOL	SetScaleAll(LPD3DVALUE lpVal);
};

//****************************************************************
//********************************************* フレーム管理クラス
typedef	class CSceneContainer*	LPCSCENECONTAINER;

class CSceneContainer : public CXFileContainer
{
	// ------------ 非公開メンバ
	LPDIRECT3DRMFRAME3	*lplpScene;			// フレームポインタ列

public:
	// ------------ 公開メンバ
	// ****************** コンストラクタ・デストラクタ
	CSceneContainer();
	CSceneContainer(LPSTR* lplpFL);
	~CSceneContainer();

	// ****************** 関数
	// フレーム関連
	LPDIRECT3DRMFRAME3	GetScene(int no) { return lplpScene[no]; }		// 指定フレームの取得
	BOOL	RestoreScene(int iNo);										// ファイルクラスからの再ロード(リストア)

	// スケール
	BOOL	Scale(int no, D3DVALUE x, D3DVALUE y, D3DVALUE z) { if (lplpScene[no]->AddScale(D3DRMCOMBINE_BEFORE, x, y, z) == D3DRM_OK) return TRUE; else return FALSE; }
};


//****************************************************************
//*************************************** アニメーション管理クラス
typedef	class CASContainer*	LPCASCONTAINER;

class CASContainer : public CXFileContainer
{
	// ------------ 非公開メンバ
	LPDIRECT3DRMANIMATIONSET2	*lplpAS;			// アニメーションセットポインタ列

public:
	// ------------ 公開メンバ
	// ****************** コンストラクタ・デストラクタ
	CASContainer();
	CASContainer(LPSTR* lplpFL);
	~CASContainer();

	// ****************** 関数
	// フレーム関連
	LPDIRECT3DRMANIMATIONSET2	GetAS(int no) { return lplpAS[no]; }	// 指定アニメーションセットの取得
	BOOL	RestoreAS(int iNo, LPDIRECT3DRMFRAME3 lpFrame);				// ファイルクラスからの再ロード(リストア)
};




#endif
