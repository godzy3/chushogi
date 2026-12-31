//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_char.h:キャラモードメイン処理ヘッダ			Godzy	00/2/2 - 
//

#ifndef	__SH_CHAR__
#define	__SH_CHAR__

#include	"sh_inc.h"
#include	"sh_tai.h"

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////// 定数

///////////////////////////////////////////////////////////////// 駒キャラＹ位置
#define		CHARA_YPOS	0.50F

///////////////////////////////////////////////////// メッシュコンテナ用シンボル
enum {
	KMC_MAP = 0,	// "map\map.x" // マップ
	KMC_HUH,		// "huh\huh.x" // 歩兵
	KMC_CHU,		// "chu\chu.x" // 仲人
	KMC_DOU,		// "dou\dou.x" // 銅将
	KMC_GIN,		// "gin\gin.x" // 銀将
	KMC_KIN,		// "kin\kin.x" // 金将
	KMC_HYO,		// "hyo\hyo.x" // 猛豹
	KMC_MOU,		// "mou\mou.x" // 盲虎
	KMC_KIL,		// "kil\kil.x" // 麒麟
	KMC_HOU,		// "hou\hou.x" // 鳳凰
	KMC_KYO,		// "kyo\kyo.x" // 香車
	KMC_HEN,		// "hen\hen.x" // 反車
	KMC_SHU,		// "shu\shu.x" // 竪行
	KMC_OUG,		// "oug\oug.x" // 横行
	KMC_KAK,		// "kak\kak.x" // 角行
	KMC_HIS,		// "his\his.x" // 飛車
	KMC_UMA,		// "uma\uma.x" // 龍馬
	KMC_RYU,		// "ryu\ryu.x" // 龍王
	KMC_HON,		// "hon\hon.x" // 奔王
	KMC_LIO,		// "lio\lio.x" // 獅子
	KMC_ZOU,		// "zou\zou.x" // 酔象
	KMC_SHO,		// "sho\sho.x" // 王将

	KMC_HAK,		// "hak\hak.x" // 白駒
	KMC_KEI,		// "kei\kei.x" // 鯨鯢
	KMC_SIK,		// "sik\sik.x" // 飛鹿
	KMC_USI,		// "usi\usi.x" // 飛牛
	KMC_INO,		// "ino\ino.x" // 奔猪
	KMC_WAS,		// "was\was.x" // 飛鷲
	KMC_TAK,		// "tak\tak.x" // 角鷹
	KMC_TAI,		// "tai\tai.x" // 太子
	KMC_MAX = KMC_SHO
};

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////// 構造体

///////////////////////////////////////////////////// 駒表示構造体（ノーマルモード）
// KBASEの構造体配列と一対一で対応する。
// ノーマルモード用は KDNORM→"sh_norm.h"

typedef	BOOL (*LPFKDCHAR)(LPKBASE);		// 駒キャラ別表示処理関数型

typedef	struct tagKDCHAR*	LPKDCHAR;
typedef	struct tagKDCHAR
{
	int						iFlag;				// フラグ
	int						iJob;				// 動作番号
	int						iDataNo;			// データ番号
	LPDIRECT3DRMFRAME3		frParent;			// 親フレーム
	LPDIRECT3DRMFRAME3		frBase;				// 基礎フレーム
	LPDIRECT3DRMFRAME3		frBody;				// モデルフレーム
	LPCASCONTAINER			lpAnim;				// アニメーションデータコンテナ
	LPFKDCHAR				lpProg;				// 駒種類別処理プログラムアドレス
} KDCHAR;


extern	BOOL	PlayInit_CHARA();
extern	void	PlayMain_CHARA();
extern	BOOL	PlayEnd_CHARA();		// ノーマルモード終了処理

extern LRESULT CALLBACK WndProcSub_CHARA(HWND hWnd, UINT iMsg, WPARAM wParam, LPARAM lParam);		// ノーマルモード用WndProcサブ

#endif
