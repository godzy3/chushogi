//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_norm.h:ノーマルモードメイン処理ヘッダ			Godzy	00/2/2 - 
//

#ifndef	__SH_NORM__
#define	__SH_NORM__

#include	"sh_inc.h"
#include	"sh_tai.h"

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////// 定数

///////////////////////////////////////////////////// メッシュコンテナ用シンボル
enum {
	KMN_SHOUGIBAN = 0,	// "shougiban.x",	// 将棋盤
	KMN_TATAMI,			// "tatami.x",		// 畳
	KMN_FUHYOU,			// "fuhyou.x",		// 歩兵
	KMN_CHUNIN,			// "chunin.x",		// 仲人
	KMN_DOUSHO,			// "dousho.x",		// 銅将
	KMN_GINSHO,			// "ginsho.x",		// 銀将
	KMN_KINSHO,			// "kinsho.x",		// 金将
	KMN_MOUHYOU,		// "mouhyou.x",		// 猛豹
	KMN_MOUKO,			// "mouko.x",		// 盲虎
	KMN_KIRIN,			// "kirin.x",		// 麒麟
	KMN_HOUOU,			// "houou.x",		// 鳳凰
	KMN_KYOSHA,			// "kyosha.x",		// 香車
	KMN_HENSHA,			// "hensha.x",		// 反車
	KMN_SHUGYOU,		// "shugyou.x",		// 竪行
	KMN_OUGYOU,			// "ougyou.x",		// 横行
	KMN_KAKUGYOU,		// "kakugyou.x",	// 角行
	KMN_HISHA,			// "hisha.x",		// 飛車
	KMN_RYOUMA,			// "ryouma.x",		// 龍馬
	KMN_RYUOU,			// "ryuou.x",		// 龍王
	KMN_HONNO,			// "honno.x",		// 奔王
	KMN_SISI,			// "sisi.x",		// 獅子
	KMN_SUIZOU,			// "suizou.x",		// 酔象
	KMN_OUSHOU,			// "oushou.x",		// 玉将
	KMN_MAX = KMN_OUSHOU
};

///////////////////////////////////////////////////// 桝目サイズ（掛ける数）
enum {
	KMASU_VERT  = 1,
	KMASU_WIDTH = 1
};

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////// 構造体

///////////////////////////////////////////////////// 駒表示構造体（ノーマルモード）
// KBASEの構造体配列と一対一で対応する。
// キャラモード用は KDCHAR→"sh_char.h"

typedef	BOOL (*LPFKDNORM)(LPKBASE);		// 駒キャラ別表示処理関数型

typedef	struct tagKDNORM*	LPKDNORM;
typedef	struct tagKDNORM
{
	int					iFlag;				// フラグ
	int					iJob;				// 動作番号
	int					iDataNo;			// メッシュ番号
	LPDIRECT3DRMFRAME3	frParent;			// 親フレーム
	LPDIRECT3DRMFRAME3	frBase;				// 基礎フレーム
	LPDIRECT3DRMFRAME3	frBody;				// モデルフレーム
	LPFKDNORM			lpProg;				// 駒種類別処理プログラムアドレス
} KDNORM;


////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 外部関数
extern	BOOL	PlayInit_NORMAL();		// ノーマルモード初期化
extern	BOOL	PlayEnd_NORMAL();		// ノーマルモード終了処理
extern	void	PlayMain_NORMAL();		// ノーマルモードメインルーチン

extern LRESULT CALLBACK WndProcSub_NORMAL(HWND hWnd, UINT iMsg, WPARAM wParam, LPARAM lParam);		// ノーマルモード用WndProcサブ

#endif
