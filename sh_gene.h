//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_gene.h:グローバル構造体ヘッダ			Godzy	00/9/17 - 
//

#ifndef	__SH_GENE__
#define	__SH_GENE__

#include	<windows.h>
#include	<d3drmwin.h>
#include	"dbgout.h"		// ＭＳデバッグマクロ
#include	"direct3z.h"

#include	"sh_inc.h"
#include	"sh_ai.h"
#include	"sh_tai.h"


////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////// 各種構造体

///////////////////////////////////////////// グローバル変数構造体
typedef struct tagAPPVAL
{
	// ************** ウィンドウ関連
	HWND		hWin;				// ウィンドウ
	HWND		hPanelWin;			// パネルウィンドウ
	HWND		hMsgWin;			// メッセージウィンドウ
	HINSTANCE	hAppInstance;		// アプリケーションインスタンス

	// ************** フォント関連
	TEXTMETRIC	tmSysFont;			// システムフォントの情報
	HFONT		hFont[8];			// 汎用フォント
	TEXTMETRIC	tmFont[8];			// フォント情報

	// ************** 基本処理変数
	int			iGeneralJob;		// 全体処理番号
	
	
	
	
	
} APPVAL;

///////////////////////////////////////////// DD/D3D関連構造体
// 対局専用でない物。

typedef struct tagAPPD3D
{
	// *************************** 共通フレーム
	LPDIRECT3DRMFRAME3		frScene;					// シーンフレーム
	LPDIRECT3DRMFRAME3		frCamera;					// カメラフレーム
	LPDIRECT3DRMFRAME3		frLight;					// 平行光源フレーム

	// *************************** メッシュポインタ列
	// 各ソース内でメッシュコンテナを定義する。
	
	
} APPD3D;

//	LPDIRECT3DRMFRAME3		frKoma[_KM_OUSHO-_KM_FU+1];	// 駒。		駒のフレームは駒情報のクラスへ。
//	LPDIRECT3DRMFRAME3		frChar[_KM_OUSHO-_KM_FU+1];	// 駒キャラ。		駒のフレームは駒情報のクラスへ。


///////////////////////////////////////////////////// 対局グローバルデータ構造体
// 初期化は PlayInit() で行う。

typedef	struct tagAPPTAI
{
	CBan		cBan;			// 盤データ
	CBrain		cBrain;			// ＡＩ
} APPTAI;


////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 大域変数
// 用途別に構造体にしている（クラス化はしない）。

extern	APPVAL		gVal;		// 大域変数
extern	APPD3D		gD3D;		// Direct3D関連
extern	APPTAI		gTai;		// 対局関連



#endif
