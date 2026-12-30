//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_tai.h:対局基礎ルーチンヘッダ					Godzy	00/3/17 - 
//

#ifndef	__SH_TAI__
#define	__SH_TAI__

#include	"sh_inc.h"
#include	"sh_cmc.h"

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////// 定数

/////////////////////////////////////////////////////////// 駒種類(iType)
// LOBYTE(iType) で駒種類が取得できる

enum {
	KM_NULL		= 0x0000,					// (空き)	零・非零によるチェック個所あり。必ず0x0000の事。
	KM_OUT		= 0xffff,					// (枠外)

	// 駒属性（ビットマスク）
	KM_NARI		= 0x00000020,				// 成りフラグ	注意：駒種類に含まれるので 0x20固定！！
	KM_NARU		= 0x00000100,				// 成れる駒
	KM_SLOW		= 0x00000200,				// 周囲１マス以上動けない駒
	KM_VERT		= 0x00000400,				// 縦方向にしか動けない駒
	KM_RUN		= 0x00000800,				// 走り駒
	KM_IGUI		= 0x00001000,				// 居食いする駒
	KM_LION		= 0x00002000,				// 獅子移動する駒
	KM_PLAY		= 0x00004000,				// プレイヤーの駒
	KM_LOST		= 0x00008000,				// 取られたフラグ（指し手スタック用）
	KM_HUNARI	= 0x00010000,				// 不成フラグ（次の手で成れないフラグ）
	KM_HUOK		= 0x00020000,				// 不成が有効な駒  ※ＡＩで使用

	// 駒種類ベース
	_KM_FU		= 0x0001,					// 歩兵
	_KM_CHUNIN	= 0x0002,					// 仲人
	_KM_DOUSHO	= 0x0003,					// 銅将
	_KM_GINSHO	= 0x0004,					// 銀将
	_KM_KINSHO	= 0x0005,					// 金将
	_KM_MOUHYO	= 0x0006,					// 猛豹
	_KM_MOUKO	= 0x0007,					// 盲虎
	_KM_KILIN	= 0x0008,					// 麒麟
	_KM_HOUOU	= 0x0009,					// 鳳凰
	_KM_KYOUSHA	= 0x000a,					// 香車
	_KM_HENSHA	= 0x000b,					// 反車
	_KM_SHUGYO	= 0x000c,					// 竪行
	_KM_OUGYO	= 0x000d,					// 横行
	_KM_KAKU	= 0x000e,					// 角行
	_KM_HISHA	= 0x000f,					// 飛車
	_KM_RYUME	= 0x0010,					// 龍馬
	_KM_RYUOH	= 0x0011,					// 龍王
	_KM_HONOH	= 0x0012,					// 奔王
	_KM_SHISHI	= 0x0013,					// 獅子
	_KM_SUIZO	= 0x0014,					// 酔象
	_KM_OUSHO	= 0x0015,					// 玉将

	_KM_TOKIN	= (_KM_FU	  |KM_NARI),	// と金(成歩兵)
	_KM_NARICHU	= (_KM_CHUNIN |KM_NARI),	// 酔象(成仲人)
	_KM_NARIDO	= (_KM_DOUSHO |KM_NARI),	// 横行(成銅将)
	_KM_NARIGIN	= (_KM_GINSHO |KM_NARI),	// 竪行(成銀将)
	_KM_NARIKIN	= (_KM_KINSHO |KM_NARI),	// 飛車(成金将)
	_KM_NARIHYO	= (_KM_MOUHYO |KM_NARI),	// 角行(成猛豹)
	_KM_NARIKI	= (_KM_KILIN  |KM_NARI),	// 獅子(成麒麟)
	_KM_NARIHO	= (_KM_HOUOU  |KM_NARI),	// 奔王(成鳳凰)
	_KM_HIROKU	= (_KM_MOUKO  |KM_NARI),	// 飛鹿(成盲虎)
	_KM_TAISHI	= (_KM_SUIZO  |KM_NARI),	// 太子(成酔象)
	_KM_HAKUKU	= (_KM_KYOUSHA|KM_NARI),	// 白駒(成香車)
	_KM_KEIGEI	= (_KM_HENSHA |KM_NARI),	// 鯨鯢(成反車)
	_KM_HIGYU	= (_KM_SHUGYO |KM_NARI),	// 飛牛(成竪行)
	_KM_HONCHO	= (_KM_OUGYO  |KM_NARI),	// 奔猪(成横行)
	_KM_NARIKAKU= (_KM_KAKU   |KM_NARI),	// 龍馬(成角行)
	_KM_NARIHI	= (_KM_HISHA  |KM_NARI),	// 龍王(成飛車)
	_KM_KAKUOH	= (_KM_RYUME  |KM_NARI),	// 角鷹(成龍馬)
	_KM_HIJU 	= (_KM_RYUOH  |KM_NARI),	// 飛鷲(成龍王)

	// 駒定義
	KM_FU		= (_KM_FU		|KM_NARU|KM_SLOW|KM_VERT),	// 歩兵
	KM_CHUNIN	= (_KM_CHUNIN	|KM_NARU|KM_SLOW|KM_VERT),	// 仲人
	KM_DOUSHO	= (_KM_DOUSHO	|KM_NARU|KM_SLOW),			// 銅将
	KM_GINSHO	= (_KM_GINSHO	|KM_NARU|KM_SLOW),			// 銀将
	KM_KINSHO	= (_KM_KINSHO	|KM_NARU|KM_SLOW),			// 金将
	KM_MOUHYO	= (_KM_MOUHYO	|KM_NARU|KM_SLOW),			// 猛豹
	KM_MOUKO	= (_KM_MOUKO	|KM_NARU|KM_SLOW),			// 盲虎
	KM_KILIN	= (_KM_KILIN	|KM_NARU		),			// 麒麟
	KM_HOUOU	= (_KM_HOUOU	|KM_NARU		),			// 鳳凰
	KM_KYOUSHA	= (_KM_KYOUSHA	|KM_NARU|KM_RUN |KM_VERT),	// 香車
	KM_HENSHA	= (_KM_HENSHA	|KM_NARU|KM_RUN |KM_VERT),	// 反車
	KM_SHUGYO	= (_KM_SHUGYO	|KM_NARU|KM_RUN ),			// 竪行
	KM_OUGYO	= (_KM_OUGYO	|KM_NARU|KM_RUN ),			// 横行
	KM_KAKU 	= (_KM_KAKU 	|KM_NARU|KM_RUN ),			// 角行
	KM_HISHA	= (_KM_HISHA	|KM_NARU|KM_RUN ),			// 飛車
	KM_RYUME	= (_KM_RYUME	|KM_NARU|KM_RUN ),			// 龍馬
	KM_RYUOH	= (_KM_RYUOH	|KM_NARU|KM_RUN ),			// 龍王
	KM_HONOH	= (_KM_HONOH			|KM_RUN ),			// 奔王
	KM_SHISHI	= (_KM_SHISHI			|KM_IGUI|KM_LION),	// 獅子
	KM_SUIZO	= (_KM_SUIZO	|KM_NARU|KM_SLOW),			// 酔象
	KM_OUSHO	= (_KM_OUSHO			|KM_SLOW),			// 玉将
	KM_TOKIN	= (_KM_TOKIN			|KM_SLOW),			// と金(成歩兵)
	KM_NARICHU	= (_KM_NARICHU			|KM_SLOW),			// 酔象(成仲人)
	KM_NARIDO	= (_KM_NARIDO			|KM_RUN ),			// 横行(成銅将)
	KM_NARIGIN	= (_KM_NARIGIN			|KM_RUN ),			// 竪行(成銀将)
	KM_NARIKIN	= (_KM_NARIKIN			|KM_RUN ),			// 飛車(成金将)
	KM_NARIHYO	= (_KM_NARIHYO			|KM_RUN ),			// 角行(成猛豹)
	KM_NARIKI	= (_KM_NARIKI			|KM_IGUI|KM_LION),	// 獅子(成麒麟)
	KM_NARIHO	= (_KM_NARIHO			|KM_RUN ),			// 奔王(成鳳凰)
	KM_HIROKU	= (_KM_HIROKU			|KM_RUN ),			// 飛鹿(成盲虎)
	KM_TAISHI	= (_KM_TAISHI			|KM_SLOW),			// 太子(成酔象)
	KM_HAKUKU	= (_KM_HAKUKU			|KM_RUN ),			// 白駒(成香車)
	KM_KEIGEI	= (_KM_KEIGEI			|KM_RUN ),			// 鯨鯢(成反車)
	KM_HIGYU	= (_KM_HIGYU			|KM_RUN ),			// 飛牛(成竪行)
	KM_HONCHO	= (_KM_HONCHO			|KM_RUN ),			// 奔猪(成横行)
	KM_NARIKAKU = (_KM_NARIKAKU 		|KM_RUN ),			// 龍馬(成角行)
	KM_NARIHI	= (_KM_NARIHI			|KM_RUN ),			// 龍王(成飛車)
	KM_KAKUOH	= (_KM_KAKUOH			|KM_RUN |KM_IGUI),	// 角鷹(成龍馬)
	KM_HIJU 	= (_KM_HIJU 			|KM_RUN |KM_IGUI)	// 飛鷲(成龍王)
};

/////////////////////////////////////////////////////////// 駒番号(iNo)
enum {
	KA_NULL = 0x00,	// 空き・枠外
	KA_DUMMY,		// ダミー
	KA_NARI,		// ダミー（成りデータ）

	KA_AI,			// ＡＩ側駒の先頭		0x03
	KA_FU1 = KA_AI,	// 歩兵１				0x03
	KA_FU2,			// 歩兵２				0x04
	KA_FU3,			// 歩兵３				0x05
	KA_FU4,			// 歩兵４				0x06
	KA_FU5,			// 歩兵５				0x07
	KA_FU6,			// 歩兵６				0x08
	KA_FU7,			// 歩兵７				0x09
	KA_FU8,			// 歩兵８				0x0a
	KA_FU9,			// 歩兵９				0x0b
	KA_FU10,		// 歩兵１０				0x0c
	KA_FU11,		// 歩兵１１				0x0d
	KA_FU12,		// 歩兵１２				0x0e
	KA_CHU1,		// 仲人１				0x0f
	KA_CHU2,		// 仲人２				0x10
	KA_DOU1,		// 銅将１				0x11
	KA_DOU2,		// 銅将２				0x12
	KA_GIN1,		// 銀将１				0x13
	KA_GIN2,		// 銀将２				0x14
	KA_KIN1,		// 金将１				0x15
	KA_KIN2,		// 金将２				0x16
	KA_HYO1,		// 猛豹１				0x17
	KA_HYO2,		// 猛豹２				0x18
	KA_MOU1,		// 盲虎１				0x19
	KA_MOU2,		// 盲虎２				0x1a
	KA_KYO1,		// 香車１				0x1b
	KA_KYO2,		// 香車２				0x1c
	KA_HEN1,		// 反車１				0x1d
	KA_HEN2,		// 反車２				0x1e
	KA_OU1,			// 横行１				0x1f
	KA_OU2,			// 横行２				0x20
	KA_SHU1,		// 竪行１				0x21
	KA_SHU2,		// 竪行２				0x22
	KA_KK1,			// 角行１				0x23
	KA_KK2,			// 角行２				0x24
	KA_HI1,			// 飛車１				0x25
	KA_HI2,			// 飛車２				0x26
	KA_UMA1,		// 龍馬１				0x27
	KA_UMA2,		// 龍馬２				0x28
	KA_RYU1,		// 龍王１				0x29
	KA_RYU2,		// 龍王２				0x2a
	KA_KILI,		// 麒麟					0x2b
	KA_HOU,			// 鳳凰					0x2c
	KA_SHI,			// 獅子					0x2d
	KA_HON,			// 奔王					0x2e
	KA_ZOU,			// 酔象					0x2f
	KA_SHOU,		// 王将					0x30

	KA_PLAY,		// プレイヤー側駒の先頭	0x31
	KP_FU1 = KA_PLAY,	// 歩兵１			0x31
	KP_FU2,			// 歩兵２				0x32
	KP_FU3,			// 歩兵３				0x33
	KP_FU4,			// 歩兵４				0x34
	KP_FU5,			// 歩兵５				0x35
	KP_FU6,			// 歩兵６				0x36
	KP_FU7,			// 歩兵７				0x37
	KP_FU8,			// 歩兵８				0x38
	KP_FU9,			// 歩兵９				0x39
	KP_FU10,		// 歩兵１				0x3a
	KP_FU11,		// 歩兵１				0x3b
	KP_FU12,		// 歩兵１				0x3c
	KP_CHU1,		// 仲人１				0x3d
	KP_CHU2,		// 仲人２				0x3e
	KP_DOU1,		// 銅将１				0x3f
	KP_DOU2,		// 銅将２				0x40
	KP_GIN1,		// 銀将１				0x41
	KP_GIN2,		// 銀将２				0x42
	KP_KIN1,		// 金将１				0x43
	KP_KIN2,		// 金将２				0x44
	KP_HYO1,		// 猛豹１				0x45
	KP_HYO2,		// 猛豹２				0x46
	KP_MOU1,		// 盲虎１				0x47
	KP_MOU2,		// 盲虎２				0x48
	KP_KYO1,		// 香車１				0x49
	KP_KYO2,		// 香車２				0x4a
	KP_HEN1,		// 反車１				0x4b
	KP_HEN2,		// 反車２				0x4c
	KP_OU1,			// 横行１				0x4d
	KP_OU2,			// 横行２				0x4e
	KP_SHU1,		// 竪行１				0x4f
	KP_SHU2,		// 竪行２				0x50
	KP_KK1,			// 角行１				0x51
	KP_KK2,			// 角行２				0x52
	KP_HI1,			// 飛車１				0x53
	KP_HI2,			// 飛車２				0x54
	KP_UMA1,		// 龍馬１				0x55
	KP_UMA2,		// 龍馬２				0x56
	KP_RYU1,		// 龍王１				0x57
	KP_RYU2,		// 龍王２				0x58
	KP_KILI,		// 麒麟					0x59
	KP_HOU,			// 鳳凰					0x5a
	KP_SHI,			// 獅子					0x5b
	KP_HON,			// 奔王					0x5c
	KP_ZOU,			// 酔象					0x5d
	KP_SHOU,		// 王将					0x5e

	KA_MAX			// 最後					0x5f
};

/////////////////////////////////////////////////////////// 駒利き情報用ビットマスク
enum {
	// lKomaKiki[y][x][0], lKomaKiki[y][x][2] 用
	KI_FU1  = 0x00000001,		// 歩兵１
	KI_FU2  = 0x00000002,		// 歩兵２
	KI_FU3  = 0x00000004,		// 歩兵３
	KI_FU4  = 0x00000008,		// 歩兵４
	KI_FU5  = 0x00000010,		// 歩兵５
	KI_FU6  = 0x00000020,		// 歩兵６
	KI_FU7  = 0x00000040,		// 歩兵７
	KI_FU8  = 0x00000080,		// 歩兵８
	KI_FU9  = 0x00000100,		// 歩兵９
	KI_FU10 = 0x00000200,		// 歩兵１０
	KI_FU11 = 0x00000400,		// 歩兵１１
	KI_FU12 = 0x00000800,		// 歩兵１２
	KI_CHU1 = 0x00001000,		// 仲人１
	KI_CHU2 = 0x00002000,		// 仲人２
	KI_DOU1 = 0x00004000,		// 銅将１
	KI_DOU2 = 0x00008000,		// 銅将２
	KI_GIN1 = 0x00010000,		// 銀将１
	KI_GIN2 = 0x00020000,		// 銀将２
	KI_KIN1 = 0x00040000,		// 金将１
	KI_KIN2 = 0x00080000,		// 金将２
	KI_HYO1 = 0x00100000,		// 猛豹１
	KI_HYO2 = 0x00200000,		// 猛豹２
	KI_MOU1 = 0x00400000,		// 盲虎１
	KI_MOU2 = 0x00800000,		// 盲虎２
	KI_KYO1 = 0x01000000,		// 香車１
	KI_KYO2 = 0x02000000,		// 香車２
	KI_HEN1 = 0x04000000,		// 反車１
	KI_HEN2 = 0x08000000,		// 反車２
	KI_OU1  = 0x10000000,		// 横行１
	KI_OU2  = 0x20000000,		// 横行２
	KI_SHU1 = 0x40000000,		// 竪行１
	KI_SHU2 = 0x80000000,		// 竪行２

	// lKomaKiki[y][x][1], lKomaKiki[y][x][3] 用
	KI_KK1  = 0x00000001,		// 角行１
	KI_KK2  = 0x00000002,		// 角行２
	KI_HI1  = 0x00000004,		// 飛車１
	KI_HI2  = 0x00000008,		// 飛車２
	KI_UMA1 = 0x00000010,		// 龍馬１
	KI_UMA2 = 0x00000020,		// 龍馬２
	KI_RYU1 = 0x00000040,		// 龍王１
	KI_RYU2 = 0x00000080,		// 龍王２
	KI_KILI = 0x00000100,		// 麒麟
	KI_HOU  = 0x00000200,		// 鳳凰
	KI_SHI  = 0x00000400,		// 獅子
	KI_HON  = 0x00000800,		// 奔王
	KI_ZOU  = 0x00001000,		// 酔象
	KI_SHOU = 0x00002000,		// 王将
};


/////////////////////////////////////////////////////////// 駒移動属性ビットマスク

enum {		// ＡＩ・通信相手用
	KSA_MAE		= 0x00000001,	// 前方
	KSA_NMAE	= 0x00000002,	// 斜め前方
	KSA_YOKO	= 0x00000004,	// 横
	KSA_ATO		= 0x00000008,	// 後方
	KSA_NATO	= 0x00000010,	// 斜め後方
	KSA_TYT		= 0x00000020,	// 縦横飛び
	KSA_ZT		= 0x00000040,	// 前方飛び
	KSA_KT		= 0x00000080,	// 後方飛び
	KSA_NZT		= 0x00000100,	// 斜め前方飛び
	KSA_NKT		= 0x00000200,	// 斜め後方飛び
	KSA_ZB		= 0x00000400,	// 前方走り
	KSA_NZB		= 0x00000800,	// 斜め前方走り
	KSA_YB		= 0x00001000,	// 横走り
	KSA_KB		= 0x00002000,	// 後方走り
	KSA_NKB		= 0x00004000,	// 斜め後方走り
	KSA_RS		= 0x00008000,	// 右斜め前後
	KSA_LS		= 0x00010000,	// 左斜め前後
	KSA_SISI	= 0x00020000	// 獅子
};

enum {		// プレイヤー用（上下逆転）
	KSP_MAE		= KSA_ATO,	// 前方
	KSP_NMAE	= KSA_NATO,	// 斜め前方
	KSP_YOKO	= KSA_YOKO,	// 横
	KSP_ATO		= KSA_MAE,	// 後方
	KSP_NATO	= KSA_NMAE,	// 斜め後方
	KSP_TYT		= KSA_TYT,	// 縦横飛び
	KSP_ZT		= KSA_KT,	// 前方飛び
	KSP_KT		= KSA_ZT,	// 後方飛び
	KSP_NZT		= KSA_NKT,	// 斜め前方飛び
	KSP_NKT		= KSA_NZT,	// 斜め後方飛び
	KSP_ZB		= KSA_KB,	// 前方走り
	KSP_NZB		= KSA_NKB,	// 斜め前方走り
	KSP_YB		= KSA_YB,	// 横走り
	KSP_KB		= KSA_ZB,	// 後方走り
	KSP_NKB		= KSA_NZB,  // 斜め後方走り
	KSP_RS		= KSA_LS,	// 右斜め前後
	KSP_LS		= KSA_RS,	// 左斜め前後
	KSP_SISI	= KSA_SISI	// 獅子
};

/////////////////////////////////////////////////////////// ListUp用シンボル
enum {
	KLU_SCOPE,		// 移動範囲
	KLU_TARGET,		// 取れる駒
	KLU_SUPPORT,	// サポート駒
	KLU_DANGER,		// 取りにくる駒
	KLU_DUMMY,		// ダミー検出
	KLU_SISI_SCOPE, 		// 移動範囲:獅子
	KLU_KAKUOH_SCOPE,		// 移動範囲:角鷹
	KLU_HIJU_R_SCOPE,		// 移動範囲:飛鷲（右）
	KLU_HIJU_L_SCOPE,		// 移動範囲:飛鷲（左）
	KLU_SISI_TARGET, 		// 取れる駒:獅子
	KLU_KAKUOH_TARGET,	 	// 取れる駒:角鷹
	KLU_HIJU_R_TARGET,	 	// 取れる駒:飛鷲（右）
	KLU_HIJU_L_TARGET	 	// 取れる駒:飛鷲（左）
};

enum {
	KLUS_SCOPE,		// 駒移動可能範囲リストアップ
	KLUS_TARGET,	// 取れる敵駒リストアップ
	KLUS_SUPPORT,	// サポート(している)駒リストアップ
	KLUS_DUMMY		// ダミー検出
};

///////////////////////////////////////////////////// メッシュコンテナ用シンボル
// ※ sh_norm.cppとsh_char.cppで共通の分

enum {
	KMT_MCURSOR,		// "mcursor.x",		// マウスカーソル
	KMT_CURSOR,			// "cursor.x",		// 枡カーソル（青）
	KMT_CURSOR2,		// "cursor2.x",		// 枡カーソル（水色）
	KMT_CURSOR3,		// "cursor3.x",		// 枡カーソル（赤）
	KMT_BALL,			// "ball.x",		// 位置指示マーク（赤）
	KMT_BALL2,			// "ball2.x",		// 位置指示マーク（白）
	KMT_CONE,			// "cone.x",		// 矢印（矢先）
	KMT_ARROW,			// "arrow.x",		// 縦横用 矢印１
	KMT_AR_2,			// "ar_2.x",		// 縦横用 矢印２
	KMT_AR_3,			// "ar_3.x",		// 縦横用 矢印３
	KMT_AR_4,			// "ar_4.x",		// 縦横用 矢印４
	KMT_AR_5,			// "ar_5.x",		// 縦横用 矢印５
	KMT_AR_6,			// "ar_6.x",		// 縦横用 矢印６
	KMT_AR_7,			// "ar_7.x",		// 縦横用 矢印７
	KMT_AR_8,			// "ar_8.x",		// 縦横用 矢印８
	KMT_AR_9,			// "ar_9.x",		// 縦横用 矢印９
	KMT_AR_10,			// "ar_10.x",		// 縦横用 矢印１０
	KMT_AR_R2,			// "ar_r2.x",		// 斜め用 矢印１
	KMT_AR_2R2,			// "ar_2r2.x",		// 斜め用 矢印２
	KMT_AR_3R2,			// "ar_3r2.x",		// 斜め用 矢印３
	KMT_AR_4R2,			// "ar_4r2.x",		// 斜め用 矢印４
	KMT_AR_5R2,			// "ar_5r2.x",		// 斜め用 矢印５
	KMT_AR_6R2,			// "ar_6r2.x",		// 斜め用 矢印６
	KMT_AR_7R2,			// "ar_7r2.x",		// 斜め用 矢印７
	KMT_AR_8R2,			// "ar_8r2.x",		// 斜め用 矢印８
	KMT_AR_9R2,			// "ar_9r2.x",		// 斜め用 矢印９
	KMT_AR_10R2,		// "ar_10r2.x",		// 斜め用 矢印１０
	KMT_AR_R3,			// "ar_r3.x",		// ナイト移動用 矢印
};

/////////////////////////////////////////////////////////// 駒表示構造体フラグ
enum {
	KDF_INIT = 0x0001,
	KDF_DISP = 0x0002
};


/////////////////////////////////////////////////////////// 利き関係(CBan::EnumKiki)(CBan::GetKiki) 処理番号
enum {
	KEN_AI1, KEN_PLAY1,	 	// そのマスへ直接利きを付けている駒情報
	KEN_AI2, KEN_PLAY2,		// そのマスの駒が直接利きを付けている駒情報
	KEN_AI3, KEN_PLAY3,		// そのマスへ間接利きを付けている駒情報
	KEN_AI4, KEN_PLAY4		// そのマスの駒が間接利きを付けている駒情報
};

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////// ポインタ定義
typedef	class CBrain*		LPCBRAIN;		// CBrain定義->sh_ai.h
typedef	class CKomaList*	LPCKOMALIST;
typedef	class CKomaList&	RFCKOMALIST;

///////////////////////////////////////////////////// 駒基礎情報
typedef	struct tagKBASE
{
	int		iNo;			// 駒番号
	int		iType;			// 駒種類
	int		iPosX;			// Ｘ位置(1-12)
	int		iPosY;			// Ｙ位置(1-12)
} KBASE, *LPKBASE, &RFKBASE;

///////////////////////////////////////////////////// 盤データクラス
// 表示用とＡＩ用で別に使うのでクラス化
typedef	class CBan*			LPCBAN;
typedef	class CBan&			RFCBAN;

class	CBan
{
	// ********************** 静的データ
	static	ULONG	iMask[2][64];				// 駒リストアップ用データ
	static	int		iDefaultKomaNo[16][16];		// 初期盤面 駒番号
	static	int		iDefaultKomaType[16][16];	// 初期盤面 駒種類
	static	ULONG	iBits[KA_MAX+1];			// 利き情報マスク
	static	int		iPrice[64];					// 駒の価値（局面採点用）

	// ********************** 内部データ
	KBASE		sKomaTable[KA_MAX+1];			// 駒情報テーブル		※駒番号シンボルでアクセス
	int			iKomaNo[16][16];				// 盤面（駒番号）
	int			iKomaType[16][16];				// 盤面（駒種類）

//	ULONG		iKomaKiki [16][16][4];			// 駒の利き情報（利いている駒情報）			[0][1]:ＡＩ  [2][3]:プレイヤー
//	ULONG		iKomaKiki2[16][16][4];			// 駒の利き情報（利きをつけている駒情報）	[0][1]:ＡＩ  [2][3]:プレイヤー
//	ULONG		iKomaKiki3[16][16][4];			// 間接利き情報（利いている駒情報）			[0][1]:ＡＩ  [2][3]:プレイヤー
//	ULONG		iKomaKiki4[16][16][4];			// 間接利き情報（利きをつけている駒情報）	[0][1]:ＡＩ  [2][3]:プレイヤー
//まとめた↓

	ULONG		iKomaKiki[4][16][16][4];		// 駒の利き情報			[0][1]:ＡＩ  [2][3]:プレイヤー
	ULONG		iKikiWork[4][16][16][4];		// 前の駒の利き情報（取り合い評価用）
	int			iPriceWork[16][16];				// 取り合い評価値

	int			iStackIndex;					// 駒情報スタックインデックス
	KBASE		sSasiteStack[512];				// 駒情報スタック（最大５１２個）

	int			iListIndex;						// 指し手スタックインデックス
	LPCKOMALIST	lpListStack[256];				// 指し手スタック（最大２５６手）

	// ********************** 内部データ(２)
	int			iPly;							// 手数  １～
	BOOL		fTeban;							// 手番  FALSE:ＡＩ  TRUE:プレイヤー
	BOOL		fTaishi[2];						// 王と太子   FALSE:１個  TRUE:２個   [0]:ＡＩ側  [1]:プレイヤー側
	int			iNariCount[2];					// 成り駒の数   [0]:ＡＩ側  [1]:プレイヤー側
	int			iTimer[2];						// 先手／後手 残り時間

	// ********************** 内部データ(debug)
	int			iDebugCount[16];

	// ********************** 内部関数
	int			TM(int iType1, int iType2)	{ return ((iType1)^(iType2)) & KM_PLAY; }				// 敵駒判別マクロ
	int			TM2(int iNo1, int iNo2)		{ return (GetType(iNo1)^GetType(iNo2)) & KM_PLAY; }		// 敵駒判別マクロ

	BOOL		InitBanmen();					// 盤面初期化
	BOOL		DestBanmen();					// 盤面関連デストラクト処理

	BOOL		SetKoma0(int iNo, int iType, int iX, int iY);		// 駒情報設定サブ
	BOOL		ClearKoma0(int iNo);								// 駒消去サブ

	// リストアップ関連
	void		CheckSubS(int iX, int iY, RFKBASE cK, RFCKOMALIST cL);		// 移動範囲
	void		CheckSubE(int iX, int iY, RFKBASE cK, RFCKOMALIST cL);		// 敵駒
	void		CheckSubF(int iX, int iY, RFKBASE cK, RFCKOMALIST cL);		// 味方駒
	void		CheckSubD(int iX, int iY, RFKBASE cK, RFCKOMALIST cL);		// ダミー抽出
	BOOL		CheckSubRS(int iX, int iY, RFKBASE cK, RFCKOMALIST cL);		// 移動範囲（走り駒）
	BOOL		CheckSubRE(int iX, int iY, RFKBASE cK, RFCKOMALIST cL);		// 敵駒（走り駒）
	BOOL		CheckSubRF(int iX, int iY, RFKBASE cK, RFCKOMALIST cL);		// 味方駒（走り駒）
	BOOL		CheckSubRD(int iX, int iY, RFKBASE cK, RFCKOMALIST cL);		// ダミー抽出（走り駒）

	void		CheckMAE  (int iNo, RFCKOMALIST cL);
	void		CheckMAE2 (int iNo, RFCKOMALIST cL);
	void		CheckMAE3 (int iNo, RFCKOMALIST cL);
	void		CheckMAE4 (int iNo, RFCKOMALIST cL);
	void		CheckNMAE (int iNo, RFCKOMALIST cL);
	void		CheckNMAE2(int iNo, RFCKOMALIST cL);
	void		CheckNMAE3(int iNo, RFCKOMALIST cL);
	void		CheckNMAE4(int iNo, RFCKOMALIST cL);
	void		CheckYOKO (int iNo, RFCKOMALIST cL);
	void		CheckYOKO2(int iNo, RFCKOMALIST cL);
	void		CheckYOKO3(int iNo, RFCKOMALIST cL);
	void		CheckYOKO4(int iNo, RFCKOMALIST cL);
	void		CheckATO  (int iNo, RFCKOMALIST cL);
	void		CheckATO2 (int iNo, RFCKOMALIST cL);
	void		CheckATO3 (int iNo, RFCKOMALIST cL);
	void		CheckATO4 (int iNo, RFCKOMALIST cL);
	void		CheckNATO (int iNo, RFCKOMALIST cL);
	void		CheckNATO2(int iNo, RFCKOMALIST cL);
	void		CheckNATO3(int iNo, RFCKOMALIST cL);
	void		CheckNATO4(int iNo, RFCKOMALIST cL);
	void		CheckTYT  (int iNo, RFCKOMALIST cL);
	void		CheckTYT2 (int iNo, RFCKOMALIST cL);
	void		CheckTYT3 (int iNo, RFCKOMALIST cL);
	void		CheckTYT4 (int iNo, RFCKOMALIST cL);
	void		CheckZT   (int iNo, RFCKOMALIST cL);
	void		CheckZT2  (int iNo, RFCKOMALIST cL);
	void		CheckZT3  (int iNo, RFCKOMALIST cL);
	void		CheckZT4  (int iNo, RFCKOMALIST cL);
	void		CheckKT   (int iNo, RFCKOMALIST cL);
	void		CheckKT2  (int iNo, RFCKOMALIST cL);
	void		CheckKT3  (int iNo, RFCKOMALIST cL);
	void		CheckKT4  (int iNo, RFCKOMALIST cL);
	void		CheckNZT  (int iNo, RFCKOMALIST cL);
	void		CheckNZT2 (int iNo, RFCKOMALIST cL);
	void		CheckNZT3 (int iNo, RFCKOMALIST cL);
	void		CheckNZT4 (int iNo, RFCKOMALIST cL);
	void		CheckNKT  (int iNo, RFCKOMALIST cL);
	void		CheckNKT2 (int iNo, RFCKOMALIST cL);
	void		CheckNKT3 (int iNo, RFCKOMALIST cL);
	void		CheckNKT4 (int iNo, RFCKOMALIST cL);
	void		CheckZB   (int iNo, RFCKOMALIST cL);
	void		CheckZB2  (int iNo, RFCKOMALIST cL);
	void		CheckZB3  (int iNo, RFCKOMALIST cL);
	void		CheckZB4  (int iNo, RFCKOMALIST cL);
	void		CheckNZB  (int iNo, RFCKOMALIST cL);
	void		CheckNZB2 (int iNo, RFCKOMALIST cL);
	void		CheckNZB3 (int iNo, RFCKOMALIST cL);
	void		CheckNZB4 (int iNo, RFCKOMALIST cL);
	void		CheckYB   (int iNo, RFCKOMALIST cL);
	void		CheckYB2  (int iNo, RFCKOMALIST cL);
	void		CheckYB3  (int iNo, RFCKOMALIST cL);
	void		CheckYB4  (int iNo, RFCKOMALIST cL);
	void		CheckKB   (int iNo, RFCKOMALIST cL);
	void		CheckKB2  (int iNo, RFCKOMALIST cL);
	void		CheckKB3  (int iNo, RFCKOMALIST cL);
	void		CheckKB4  (int iNo, RFCKOMALIST cL);
	void		CheckNKB  (int iNo, RFCKOMALIST cL);
	void		CheckNKB2 (int iNo, RFCKOMALIST cL);
	void		CheckNKB3 (int iNo, RFCKOMALIST cL);
	void		CheckNKB4 (int iNo, RFCKOMALIST cL);
	void		CheckSISI (int iNo, RFCKOMALIST cL);
	void		CheckSISI2(int iNo, RFCKOMALIST cL);
	void		CheckSISI3(int iNo, RFCKOMALIST cL);
	void		CheckSISI4(int iNo, RFCKOMALIST cL);
	void		CheckRS   (int iNo, RFCKOMALIST cL);
	void		CheckRS2  (int iNo, RFCKOMALIST cL);
	void		CheckLS   (int iNo, RFCKOMALIST cL);
	void		CheckLS2  (int iNo, RFCKOMALIST cL);

	// 利きデータ関連
	int			IndexGen(int iNo)	{ if (iNo <= KA_SHU2) return 0; else if (iNo <= KA_SHOU) return 1; else if (iNo <= KP_SHU2) return 2; return 3; }
	ULONG		MaskGen(int iNo)	{ return iBits[iNo]; }

	void		SKiki (int iX, int iY, int iIndex, ULONG iMask)	{ iKomaKiki[0][iY][iX][iIndex] |= iMask; }
	void		CKiki (int iX, int iY, int iIndex, ULONG iMask)	{ iKomaKiki[0][iY][iX][iIndex] &= iMask; }
	void		SKiki2(int iX, int iY, int iIndex, ULONG iMask)	{ iKomaKiki[1][iY][iX][iIndex] |= iMask; }
	void		CKiki2(int iX, int iY, int iIndex, ULONG iMask)	{ iKomaKiki[1][iY][iX][iIndex] &= iMask; }
	void		SKiki3(int iX, int iY, int iIndex, ULONG iMask)	{ iKomaKiki[2][iY][iX][iIndex] |= iMask; }
	void		CKiki3(int iX, int iY, int iIndex, ULONG iMask)	{ iKomaKiki[2][iY][iX][iIndex] &= iMask; }
	void		SKiki4(int iX, int iY, int iIndex, ULONG iMask)	{ iKomaKiki[3][iY][iX][iIndex] |= iMask; }
	void		CKiki4(int iX, int iY, int iIndex, ULONG iMask)	{ iKomaKiki[3][iY][iX][iIndex] &= iMask; }

	void		SKikiSub(int iX, int iY, RFKBASE cK, int iIndex, ULONG iMask);				// 利き設定サブ
	void		CKikiSub(int iX, int iY, RFKBASE cK, int iIndex, ULONG iMask);				// 利きクリアサブ
	int			SKikiSubR(int iX, int iY, RFKBASE cK, int iIndex, ULONG iMask, int iMode);	// 利き設定サブ（走り駒用）
	int			CKikiSubR(int iX, int iY, RFKBASE cK, int iIndex, ULONG iMask, int iMode);	// 利きクリアサブ（走り駒用）

	void		SKikiMAE (int iNo, int iIndex, ULONG iMask);
	void		SKikiNMAE(int iNo, int iIndex, ULONG iMask);
	void		SKikiYOKO(int iNo, int iIndex, ULONG iMask);
	void		SKikiATO (int iNo, int iIndex, ULONG iMask);
	void		SKikiNATO(int iNo, int iIndex, ULONG iMask);
	void		SKikiTYT (int iNo, int iIndex, ULONG iMask);
	void		SKikiZT  (int iNo, int iIndex, ULONG iMask);
	void		SKikiKT  (int iNo, int iIndex, ULONG iMask);
	void		SKikiNZT (int iNo, int iIndex, ULONG iMask);
	void		SKikiNKT (int iNo, int iIndex, ULONG iMask);
	void		SKikiZB  (int iNo, int iIndex, ULONG iMask);
	void		SKikiNZB (int iNo, int iIndex, ULONG iMask);
	void		SKikiYB  (int iNo, int iIndex, ULONG iMask);
	void		SKikiKB  (int iNo, int iIndex, ULONG iMask);
	void		SKikiNKB (int iNo, int iIndex, ULONG iMask);
	void		SKikiSISI(int iNo, int iIndex, ULONG iMask);
	void		SKikiRS  (int iNo, int iIndex, ULONG iMask);
	void		SKikiLS  (int iNo, int iIndex, ULONG iMask);
	void		CKikiMAE (int iNo, int iIndex, ULONG iMask);
	void		CKikiNMAE(int iNo, int iIndex, ULONG iMask);
	void		CKikiYOKO(int iNo, int iIndex, ULONG iMask);
	void		CKikiATO (int iNo, int iIndex, ULONG iMask);
	void		CKikiNATO(int iNo, int iIndex, ULONG iMask);
	void		CKikiTYT (int iNo, int iIndex, ULONG iMask);
	void		CKikiZT  (int iNo, int iIndex, ULONG iMask);
	void		CKikiKT  (int iNo, int iIndex, ULONG iMask);
	void		CKikiNZT (int iNo, int iIndex, ULONG iMask);
	void		CKikiNKT (int iNo, int iIndex, ULONG iMask);
	void		CKikiZB  (int iNo, int iIndex, ULONG iMask);
	void		CKikiNZB (int iNo, int iIndex, ULONG iMask);
	void		CKikiYB  (int iNo, int iIndex, ULONG iMask);
	void		CKikiKB  (int iNo, int iIndex, ULONG iMask);
	void		CKikiNKB (int iNo, int iIndex, ULONG iMask);
	void		CKikiSISI(int iNo, int iIndex, ULONG iMask);
	void		CKikiRS  (int iNo, int iIndex, ULONG iMask);
	void		CKikiLS  (int iNo, int iIndex, ULONG iMask);

	int			LAGSub_A(int iX, int iY, int iLAG);						// ＡＩ駒移動
	int			LAGSub_P(int iX, int iY, int iLAG);						// プレイヤー駒移動

public:
	// ********************** 構築・破棄
	CBan();
	CBan(LPCBAN lpSrc);
	~CBan();

	// ********************** 盤アクセス関数
	void		GetAll(LPCBAN lpSrcBan);								// 盤データ・テーブルコピー

	BOOL		SetKoma(int iNo, int iType, int iX, int iY);			// 駒情報設定（ＸＹ，Ｔｙｐｅ）
	BOOL		SetKoma(int iNo, int iX, int iY);						// 駒情報設定（ＸＹ）
	BOOL		SetKoma(RFKBASE sKoma);									// 駒情報設定（構造体参照）
	BOOL		SetType(int iNo, int iType);							// 駒種類設定
	BOOL		BitSetType(int iNo, int iTypeBit);						// 駒種類 ビットセット
	BOOL		BitResetType(int iNo, int iTypeBit);					// 駒種類 ビットリセット

	BOOL		MoveKoma(int iEater, int iX, int iY);					// 駒移動（削除）下に置き換える事
	BOOL		MoveKoma(LPCKOMALIST lpList);							// 駒移動

	BOOL		MoveAndPush(LPCKOMALIST lpList, BOOL fKiki);			// 指し手をスタックに積んで駒移動	ＡＩ用
	BOOL		Pop(BOOL fKiki);										// スタックから指し手を戻す			ＡＩ用
	BOOL		MoveAndPush(LPCKOMALIST lpList)	{ return MoveAndPush(lpList, TRUE); }	// 指し手をスタックに積んで駒移動	ＡＩ用
	BOOL		Pop()							{ return Pop(TRUE); }					// スタックから指し手を戻す			ＡＩ用

	BOOL		MoveAndPush2(LPCKOMALIST lpList);						// 指し手をスタックに積んで駒移動	味方利き付けチェック用

	BOOL		LAD(int iNo)			{ return sKomaTable[iNo].iNo ? TRUE : FALSE; }	// 生存チェック

	RFKBASE		GetKoma(int iNo)		{ return sKomaTable[iNo]; }				// 駒情報取得
	BOOL		GetKoma(int iNo, LPKBASE lpKoma) { *lpKoma = sKomaTable[iNo]; return TRUE; }		// 駒情報取得（コピー）
	int			GetNo(int iX, int iY)	{ return iKomaNo[iY][iX];		}		// 駒番号取得
	int			GetType(int iX, int iY)	{ return iKomaType[iY][iX];		}		// 駒種類取得
	int			GetType(int iNo)		{ return sKomaTable[iNo].iType;	}		// 駒種類取得
	int			GetX(int iNo)			{ return sKomaTable[iNo].iPosX;	}		// Ｘ位置取得
	int			GetY(int iNo)			{ return sKomaTable[iNo].iPosY;	}		// Ｙ位置取得
	BOOL		GetSide(int iNo)		{ if (GetType(iNo) & KM_PLAY) return TRUE; return FALSE; }	// ＡＩ／プレイヤー 

	BOOL		ClearKoma(int iNo);										// 駒消去

	BOOL		CheckTerritory(int iNo, int iX, int iY);				// 利き範囲の簡易判定（小駒／獅子／走り）
	void		ListUp(int iJob, int iNo, LPCKOMALIST lpList);			// 駒リストアップルーチン
	void		ListUpSub(int iJob, int iNo, BOOL fSide, LPCKOMALIST lpList);	// 各種リストアップ
	void		ListUpSub(int iJob, int iNo, LPCKOMALIST lpList) { ListUpSub(iJob, iNo, (GetType(iNo) & KM_PLAY) ? TRUE : FALSE, lpList); }	// 各種リストアップ

//	BOOL		TsumiCheck(int iNo);									// 詰みかどうかチェックする。
//	BOOL		OhteCheck(int iNo);										// 王手がかかっているかチェックする。
//	BOOL		NariCheck(int iNo, int iDX, int iDY);					// 成りチェック

	int			CheckIgui(int iIgui, int iEsa);							// 居食い可能かチェック
	int			CheckIndirectKiki(int iKoma, int iGuard);				// 間接利きチェック

	int			Kikitsuke(int iMover, int iX, int iY, LPCKOMALIST lpList);			// 利き付けリストアップ
	int			Kikitsuke(int iMover, int iTarget, LPCKOMALIST lpList)	{ return Kikitsuke(iMover, GetX(iTarget), GetY(iTarget), lpList); }		// 利き付けリストアップ

	void		SetNioh(int iSide, BOOL fFlag)	{ if (!iSide || iSide==1) fTaishi[iSide] = fFlag; }				// 王の人数フラグ設定
	BOOL		CheckNioh(int iSide)	{ if (!iSide || iSide==1) return fTaishi[iSide]; else return FALSE; }	// 王の人数フラグチェック
	int			GetNari(int iSide)		{ if (!iSide || iSide==1) return iNariCount[iSide]; else return 0; }	// 成り駒数返す
	void		AddNari(int iSide)	{ if (!iSide || iSide==1) iNariCount[iSide]++; }	// 成り駒数＋１

	void		AddPly()			{ iPly++; }							// 手数＋１
	void		SubPly()			{ iPly--; }							// 手数－１	※ＡＩ用
	int			GetPly()			{ return iPly; }					// 何手目か？
	void		SetTeban(BOOL fTe)	{ fTeban = fTe; }					// 手番設定
	BOOL		GetTeban()			{ return fTeban; }					// 手番確認

	void		SetTimer(int iSide, int iTime)	{ if (!iSide || iSide==1) iTimer[iSide] = iTime; }					// タイマー設定
	int			GetTimer(int iSide)				{ if (!iSide || iSide==1) return iTimer[iSide]; else return 0; }	// タイマー取得
	void		TimerJob()						{ if (iTimer[fTeban]) iTimer[fTeban]--; }		// タイマー処理

	int			GetIndex(int iNo)	{ return IndexGen(iNo) & 1; }
	ULONG		GetMask(int iNo)	{ return iBits[iNo]; }

	BOOL		UpdateKikiAll();										// 利き情報全体更新
	BOOL		SetKiki(int iNo);										// 利き情報設定
	BOOL		ClearKiki(int iNo);										// 利き情報消去
	BOOL		SetKikiIndirect(int iNo);								// 利き情報設定(利いている駒)
	BOOL		ClearKikiIndirect(int iNo);								// 利き情報消去(利いている駒)
	ULONG*		GetKiki(int iMode, int iNo);							// 利きデータアドレス取得
	ULONG*		GetKiki(int iMode, int iX, int iY);						// 利きデータアドレス取得
	BOOL		CheckKiki(int iMode, int iNo);							// 利きチェック
	BOOL		CheckKiki(int iMode, int iX, int iY);					// 利きチェック
	int			EnumKiki(int iMode, int iNo, int *iBuff);				// 利き駒番号リストアップ
	int			EnumKiki(int iMode, int iX, int iY, int *iBuff);		// 利き駒番号リストアップ
	int			CountKiki(int iMode, int iNo);							// 利き数カウント
	int			CountKiki(int iMode, int iX, int iY);					// 利き数カウント

	int			GetPrice(int iNo) { return iPrice[LOBYTE(GetType(iNo))]; }	// 駒価値取得

//	int			ScrambleCheck(int iNo);									// 利きの数
//	int			ScrambleAppraise(int iNo);								// 駒の損得 簡易判定

	int			LAG(int iNo);											// 位置の損得価値
	int			LAG(int iX, int iY, BOOL fSide);						// 位置の損得価値

	// ******************* デバッグルーチン
	void		BanOut();												// 盤のデバッグ出力
	void		InfoOut(int iX, int iY);								// 盤の情報出力
	BOOL		KikiOut(int iNo);										// 利きのデバッグ出力
	BOOL		KikiDBG(int iNo);										// 利きビットが存在するかチェック

	void		InitDebugCount(int iNo)	{ if (iNo < 16) iDebugCount[iNo] = 0; }					// デバッグカウンタ初期化
	void		AddDebugCount(int iNo)	{ if (iNo < 16) iDebugCount[iNo]++; }					// デバッグカウンタ＋＋
	int			GetDebugCount(int iNo)	{ if (iNo < 16) return iDebugCount[iNo]; return 0; }	// デバッグカウンタ取得
};

///////////////////////////////////////////////////// 移動可能位置リストクラス
// 特定の駒集合をリストアップする為に使う。
#define	KL_MAX	48		// デフォルトは４８個分

class	CKomaList
{
	// ********************** 内部変数
	int			iCount;
	int			iMax;
	LPKBASE		lpKBASE;

	// ********************** 内部関数
	int			GetMax()			{ return iMax; }

public:
	// ********************** 構築・破棄
	CKomaList();
	CKomaList(int iM);
	CKomaList(LPCKOMALIST lpParent);
	~CKomaList();

	// ********************** 関数
	void		Reset()				{ iCount = 0; }												// カウンタ初期化
	int			GetCount()			{ return iCount; }											// オブジェクト数取得
	LPKBASE		GetData(int iNo)	{ if (iNo < iMax) return lpKBASE + iNo; else return NULL; }	// オブジェクトアドレス取得
	BOOL		SubData()			{ if (iCount) iCount--; return TRUE; }						// 最後に追加したデータを削除

	BOOL		AddData(LPKBASE lpData);						// データ追加
	BOOL		AddData(int iN, int iT, int iX, int iY);		// データ追加
	BOOL		AddData(int iX, int iY);						// データ追加

	BOOL		ChangeData(int iNo, LPKBASE lpData);					// データ変更
	BOOL		ChangeData(int iNo, int iN, int iT, int iX, int iY);	// データ変更
	BOOL		ChangeData(int iNo, int iX, int iY);					// データ変更
};

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////// 変数

/////////////////////////////////////////////////////////// 共通
extern LPCMESHCONTAINER		lpToolMC;				// ツール用メッシュコンテナ
extern int					iPickKoma;				// つまんでいる駒番号
extern BOOL					fArrow;					// 矢印表示中

extern int					iIguiKoma;				// 居食い２手移動駒番号
extern int					iIguiType;				// 居食いタイプ  1:獅子 2:角鷹 3:飛鷲(右) 4:飛鷲(左)
extern BOOL					fIgui;					// 居食い駒２手目フラグ

extern char					lpCaption[256];			// タイトルバーテキスト待避バッファ

extern BOOL					fSceneInitialized;		// シーン初期化フラグ

extern LPDIRECT3DRMFRAME3	frCursor;				// カーソルフレーム
extern LPDIRECT3DRMFRAME3	frCursor2;				// カーソルフレーム（移動元）
extern LPDIRECT3DRMFRAME3	frCursor3;				// カーソルフレーム（獅子２手目）
extern LPDIRECT3DRMFRAME3	frMCursor;				// マウスカーソルフレーム

extern int					iCurX, iCurY;			// カーソル位置（１～１２）
extern int					iCurX0, iCurY0;			// カーソル位置（移動元）
extern int					iOldCurX, iOldCurY;		// カーソル位置（前の値）
extern D3DVALUE				d3vCX, d3vCY;			// マウスカーソル位置

extern CKomaList			cList;					// 移動可能範囲 駒リスト
extern LPDIRECT3DRMFRAME3	frScope[12*12];			// 移動可能範囲 図示用 フレーム

extern CKomaList			cFList;					// サポート駒 駒リスト
extern LPDIRECT3DRMFRAME3	frFoot[16];				// サポート駒 図示用 フレーム
extern LPDIRECT3DRMMESH		meFootMesh[16];			// サポート駒 図示用 メッシュ

extern CKomaList			cHList;					// 当たり駒 駒リスト
extern LPDIRECT3DRMFRAME3	frHit[16];				// 当たり駒 図示用 フレーム
extern LPDIRECT3DRMMESH		meHitMesh[16];			// 当たり駒 図示用 メッシュ

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////// 関数プロト
//extern	BOOL	InitBanmen();
//extern	BOOL	DestBanmen();

extern	BOOL	TsumiCheck(int iNo);
extern	BOOL	OhteCheck(int iNo);

extern	void	ListUp(int iJob, int iNo, LPCBAN lpBan, LPCKOMALIST lpList);
extern	void	ListUpSub(int iJob, int iNo, LPCBAN lpBan, LPCKOMALIST lpList);




#endif
