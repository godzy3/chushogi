//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_ai.h:思考ルーチンヘッダ							Godzy	00/3/3 - 
//

#ifndef	__SH_AI__
#define	__SH_AI__

#include	<limits.h>
//#include	"sh_gene.h"
#include	"sh_tai.h"

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////// ＡＩクラス
enum {
	// ＡＩ側
	AIF_JITTO   = 0x0001,					// じっと可能
	AIF_TAISHI  = 0x0002,					// 太子いる
	AIF_OTEOK   = 0x0004,					// 王手可能
	AIF_OTEING  = 0x0008					// 王手かけている
};

enum {	 // 手生成ルーチン番号
	APT_PLA_OUSHU1		= 0x0000,
	APT_PLA_OUSHU2		= 0x0001,
	APT_PLA_OUSHU3		= 0x0002,
	APT_PLA_OUSHU4		= 0x0003,
	APT_PLA_OHTE1		= 0x0010,
	APT_PLA_OHTE2		= 0x0011,
	APT_PLA_OHTE3		= 0x0012,
	APT_PLA_OHTE4		= 0x0013,
	APT_PLA_KIKITSUKE1	= 0x0020,
	APT_PLA_KIKITSUKE2	= 0x0021,
	APT_PLA_KIKITSUKE3	= 0x0022,
	APT_PLA_KIKITSUKE4	= 0x0023,
	APT_PLA_TADADORI1	= 0x0030,
	APT_PLA_TADADORI2	= 0x0031,
	APT_PLA_TADADORI3	= 0x0032,
	APT_PLA_TADADORI4	= 0x0033,
	APT_PLA_NARASEZU1	= 0x0040,
	APT_PLA_NARASEZU2	= 0x0041,
	APT_PLA_NARASEZU3	= 0x0042,
	APT_PLA_NARASEZU4	= 0x0043,
	APT_PLA_NARI1		= 0x0050,
	APT_PLA_NARI2		= 0x0051,
	APT_PLA_NARI3		= 0x0052,
	APT_PLA_NARI4		= 0x0053,
	APT_PLA_TORIAI1		= 0x0060,
	APT_PLA_TORIAI2		= 0x0061,
	APT_PLA_TORIAI3		= 0x0062,
	APT_PLA_TORIAI4		= 0x0063,
	APT_PLA_NOKORI1		= 0x0070,
	APT_PLA_NOKORI2		= 0x0071,
	APT_PLA_NOKORI3		= 0x0072,
	APT_PLA_NOKORI4		= 0x0073,

	APT_PLP_OUSHU1		= 0x0080,
	APT_PLP_OUSHU2		= 0x0081,
	APT_PLP_OUSHU3		= 0x0082,
	APT_PLP_OUSHU4		= 0x0083,
	APT_PLP_OHTE1		= 0x0090,
	APT_PLP_OHTE2		= 0x0091,
	APT_PLP_OHTE3		= 0x0092,
	APT_PLP_OHTE4		= 0x0093,
	APT_PLP_KIKITSUKE1	= 0x00a0,
	APT_PLP_KIKITSUKE2	= 0x00a1,
	APT_PLP_KIKITSUKE3	= 0x00a2,
	APT_PLP_KIKITSUKE4	= 0x00a3,
	APT_PLP_TADADORI1	= 0x00b0,
	APT_PLP_TADADORI2	= 0x00b1,
	APT_PLP_TADADORI3	= 0x00b2,
	APT_PLP_TADADORI4	= 0x00b3,
	APT_PLP_NARASEZU1	= 0x00c0,
	APT_PLP_NARASEZU2	= 0x00c1,
	APT_PLP_NARASEZU3	= 0x00c2,
	APT_PLP_NARASEZU4	= 0x00c3,
	APT_PLP_NARI1		= 0x00d0,
	APT_PLP_NARI2		= 0x00d1,
	APT_PLP_NARI3		= 0x00d2,
	APT_PLP_NARI4		= 0x00d3,
	APT_PLP_TORIAI1		= 0x00e0,
	APT_PLP_TORIAI2		= 0x00e1,
	APT_PLP_TORIAI3		= 0x00e2,
	APT_PLP_TORIAI4		= 0x00e3,
	APT_PLP_NOKORI1		= 0x00f0,
	APT_PLP_NOKORI2		= 0x00f1,
	APT_PLP_NOKORI3		= 0x00f2,
	APT_PLP_NOKORI4		= 0x00f3
};

#define	MAX_VALUE	LONG_MAX				// 評価最大値（詰み評価）
#define	PLY_MAX		128						// 最大指し手数		最大１２８手生成
#define	DEPTH_MAX	64						// 最大探索深さ		最大６４手読み

typedef	struct tagPLYBASE
{
	LPCKOMALIST	lpPly;						// 指し手駒情報
	int			iFlag;						// フラグ
	int			iSortScore;					// その局面での評価(ソート用)
	int			iScore;						// 探索で得た評価(末端では０)

	int			iCreateType;				// 手生成したルーチンの番号(デバッグ用)
} PLYBASE, *LPPLYBASE;

class	CBrain
{
	// ********************** 静的データ
	static int	iJoseki[2][256];			// 序盤指し手データ

	// ********************** 内部変数
	CBan		cBan;						// ＡＩ用 盤データ
	int			iLevel;						// 思考レベル	0:赤ちゃん  1:園児  2:児童

	int			iFlags;						// 各種フラグ
	int			iStage;						// 局面  0:序盤  1:中盤  2:終盤

	int			iDepthMax;					// 最大探索深さ 設定	初期値＝４

	BOOL		fTeban;						// 手番  FALSE:ＡＩ  TRUE:プレイヤー
	int			iDepth;						// 現在の探索深さ

	PLYBASE		sPly[DEPTH_MAX][PLY_MAX];	// 指し手情報
	int			iPlyChoice[DEPTH_MAX];		// 選択番号（その深さで選択した指し手番号を格納）
	int			iPlyMax[DEPTH_MAX];			// 指し手数（その深さで生成した指し手数）
	int			iAlphaBeta[DEPTH_MAX];		// αβ値

	// ********************** 内部関数
	int		SearchSub(int iDP, BOOL fTB);	// 探索

	// ＡＩ側生成
	int		PlyListUpA(int iDP, int iPlyMax);					// ＡＩ指し手生成
	int		PLA_Oushu(int iDP, int iPlyMax, int iPlyCount);		// [防御] 王手されているかチェック：応手生成
	int		PLA_Ohte(int iDP, int iPlyMax, int iPlyCount);		// [攻撃] 王手可能かチェック：王手生成
	int		PLA_Kikitsuke(int iDP, int iPlyMax, int iPlyCount);	// [防御] タダで取られる駒があるかチェック：防ぐ手生成
	int		PLA_Tadadori(int iDP, int iPlyMax, int iPlyCount);	// [攻撃] タダで取れる敵駒があるか・成れるかチェック：取る手生成
	int		PLA_Narasezu(int iDP, int iPlyMax, int iPlyCount);	// [防御] 成ってくる敵駒があるかチェック：防ぐ手生成
	int		PLA_Nari(int iDP, int iPlyMax, int iPlyCount);		// [攻撃] 成れる駒があるかチェック：成り手生成
	int		PLA_Toriai(int iDP, int iPlyMax, int iPlyCount);	// [防御・攻撃] 足がある駒の取り合い評価：取る手生成
	int		PLA_Nokori(int iDP, int iPlyMax, int iPlyCount);	// 自殺手以外を全部生成

	// プレイヤー側生成
	int		PlyListUpP(int iDP, int iPlyMax);					// プレイヤー指し手生成
	int		PLP_Oushu(int iDP, int iPlyMax, int iPlyCount);		// [防御] 王手されているかチェック：応手生成
	int		PLP_Ohte(int iDP, int iPlyMax, int iPlyCount);		// [攻撃] 王手可能かチェック：王手生成
	int		PLP_Kikitsuke(int iDP, int iPlyMax, int iPlyCount);	// [防御] タダで取られる駒があるかチェック：防ぐ手生成
	int		PLP_Tadadori(int iDP, int iPlyMax, int iPlyCount);	// [攻撃] タダで取れる敵駒があるか・成れるかチェック：取る手生成
	int		PLP_Narasezu(int iDP, int iPlyMax, int iPlyCount);	// [防御] 成ってくる敵駒があるかチェック：防ぐ手生成
	int		PLP_Nari(int iDP, int iPlyMax, int iPlyCount);		// [攻撃] 成れる駒があるかチェック：成り手生成
	int		PLP_Toriai(int iDP, int iPlyMax, int iPlyCount);	// [防御・攻撃] 足がある駒の取り合い評価：取る手生成
	int		PLP_Nokori(int iDP, int iPlyMax, int iPlyCount);	// 自殺手以外を全部生成

	// 採点
	int		PlyScoring();				// 局面採点（ＡＩが有利なほど高得点）

	// ＡＩ側採点
	int		PosScoringA1(int iNo);		// ポジション採点サブ (ＡＩ序盤)
	int		PosScoringA2(int iNo);		// ポジション採点サブ (ＡＩ中盤)
	int		PosScoringA3(int iNo);		// ポジション採点サブ (ＡＩ終盤)

	// プレイヤー側採点
	int		PosScoringP1(int iNo);		// ポジション採点サブ (プレイヤー序盤)
	int		PosScoringP2(int iNo);		// ポジション採点サブ (プレイヤー中盤)
	int		PosScoringP3(int iNo);		// ポジション採点サブ (プレイヤー終盤)

	// 序・中・終盤判定
	void	UpdateStage();

//	// 盤面を内部処理盤面へコピー
//	void	Translate(APPTAI *lpTai)	{ cBan.GetAll(&lpTai->cBan); }

	void	UpperSort(LPPLYBASE lpPly, int iFirst, int iLast);		// 手ソート（昇順）
	void	DownerSort(LPPLYBASE lpPly, int iFirst, int iLast);		// 手ソート（降順）
//	int		OneStep(LPKBASE lpSrc, LPKBASE lpKoma);

public:
	// ********************** 構築・破棄
	CBrain();							// 初期化
	~CBrain();							// 終了処理

	// ********************** ＡＩ
	BOOL	InitTable();														// 各種テーブル初期化
	int		Think(LPCBAN lpSrcBan, LPCKOMALIST *lplpList);						// ＡＩ起動
	int		GetStage()			{ return iStage; }								// 序・中・終盤情報取得
	void	SetLevel(int iLev)	{ if (0 <= iLev && iLev <= 2) iLevel = iLev; }	// レベル設定

};





#endif
