//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_tai.cpp:対局基礎ルーチン							Godzy	00/3/17 - 
//

#include	"sh_inc.h"

#include	"sh_main.h"

#include	"sh_tai.h"
#include	"sh_ai.h"

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////// 表示処理用変数

/////////////////////////////////////////////////////////// 共通
LPCMESHCONTAINER	lpToolMC;				// ツール用メッシュコンテナ
int					iPickKoma = 0;			// つまんでいる駒番号
BOOL				fArrow = FALSE;			// 矢印表示中

int					iIguiKoma = 0;			// 居食い２手移動駒番号
int					iIguiType = 0;			// 居食いタイプ  1:獅子 2:角鷹 3:飛鷲(右) 4:飛鷲(左)
BOOL				fIgui  = FALSE;			// 居食い駒２手目フラグ

char				lpCaption[256];			// タイトルバーテキスト待避バッファ

BOOL				fSceneInitialized = FALSE;	// シーン初期化フラグ

LPDIRECT3DRMFRAME3	frCursor;				// カーソルフレーム
LPDIRECT3DRMFRAME3	frCursor2;				// カーソルフレーム（移動元）
LPDIRECT3DRMFRAME3	frCursor3;				// カーソルフレーム（獅子２手目）
LPDIRECT3DRMFRAME3	frMCursor;				// マウスカーソルフレーム

int					iCurX = 1, iCurY = 1;						// カーソル位置（１～１２）
int					iCurX0 = 1, iCurY0 = 1;						// カーソル位置（移動元）
int					iOldCurX = 1, iOldCurY = 1;					// カーソル位置（前の値）
D3DVALUE			d3vCX = D3DVAL(0.0), d3vCY = D3DVAL(0.0);	// マウスカーソル位置

CKomaList			cList;					// 移動可能範囲 駒リスト
LPDIRECT3DRMFRAME3	frScope[12*12];			// 移動可能範囲 図示用 フレーム

CKomaList			cFList;					// サポート駒 駒リスト
LPDIRECT3DRMFRAME3	frFoot[16];				// サポート駒 図示用 フレーム
LPDIRECT3DRMMESH	meFootMesh[16];			// サポート駒 図示用 メッシュ

CKomaList			cHList;					// 当たり駒 駒リスト
LPDIRECT3DRMFRAME3	frHit[16];				// 当たり駒 図示用 フレーム
LPDIRECT3DRMMESH	meHitMesh[16];			// 当たり駒 図示用 メッシュ

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////// 移動可能位置リストクラス

///////////////////////////////////// 構築
CKomaList::CKomaList()
{
	iCount  = 0;
	iMax    = KL_MAX;			// デフォルト４８個分確保。
	lpKBASE = new KBASE[iMax];
}

CKomaList::CKomaList(int iM)
{
	iCount  = 0;
	iMax    = iM;
	lpKBASE = new KBASE[iMax];
}

CKomaList::CKomaList(LPCKOMALIST lpParent)
{
	int	i;

	// メモリ確保
	iMax = iCount = lpParent->GetCount();		// iMax = iCountなので データ追加不可
	lpKBASE = new KBASE[iMax];

	// データコピー
	for (i = 0; i < iCount; i++)
		lpKBASE[i] = *lpParent->GetData(i);	
}

///////////////////////////////////// 破棄
CKomaList::~CKomaList()
{
	delete[] lpKBASE;
}

///////////////////////////////////// データ追加
BOOL	CKomaList::AddData(LPKBASE lpData)
{
	if (iCount < iMax) {
		lpKBASE[iCount++] = *lpData;
		return TRUE;
	}
	return FALSE;
}

BOOL	CKomaList::AddData(int iN, int iT, int iX, int iY)
{
if (!iX || iX > 12 || !iY || iY > 12){
	OutputDebugString("おかしかばい\n");
}

	if (iCount < iMax) {	// iCount==0 の場合はＮＧ
		lpKBASE[iCount].iNo   = iN;
		lpKBASE[iCount].iType = iT;
		lpKBASE[iCount].iPosX = iX;
		lpKBASE[iCount].iPosY = iY;
		iCount++;
		return TRUE;
	}
	return FALSE;
}

BOOL	CKomaList::AddData(int iX, int iY)
{
if (!iX || iX > 12 || !iY || iY > 12){
	OutputDebugString("おかしかばい\n");
}

	if (iCount && iCount < iMax) {	// iCount==0 の場合はＮＧ
		lpKBASE[iCount].iNo   = lpKBASE[iCount - 1].iNo;		// 駒番号と
		lpKBASE[iCount].iType = lpKBASE[iCount - 1].iType;		// 駒タイプは前のデータをコピー
		lpKBASE[iCount].iPosX = iX;
		lpKBASE[iCount].iPosY = iY;
		iCount++;
		return TRUE;
	}
	return FALSE;
}

BOOL	CKomaList::ChangeData(int iNo, LPKBASE lpData)
{
	if (iNo <= iCount) {
		lpKBASE[iNo] = *lpData;
		return TRUE;
	}
	return FALSE;
}

BOOL	CKomaList::ChangeData(int iNo, int iN, int iT, int iX, int iY)
{
if (!iX || iX > 12 || !iY || iY > 12){
	OutputDebugString("おかしかばい\n");
}

	if (iNo <= iCount) {	// iCount==0 の場合はＮＧ
		lpKBASE[iNo].iNo   = iN;
		lpKBASE[iNo].iType = iT;
		lpKBASE[iNo].iPosX = iX;
		lpKBASE[iNo].iPosY = iY;
		return TRUE;
	}
	return FALSE;
}

BOOL	CKomaList::ChangeData(int iNo, int iX, int iY)
{
if (!iX || iX > 12 || !iY || iY > 12){
	OutputDebugString("おかしかばい\n");
}

	if (iNo <= iCount) {	// iCount==0 の場合はＮＧ
		lpKBASE[iNo].iPosX = iX;
		lpKBASE[iNo].iPosY = iY;
		return TRUE;
	}
	return FALSE;
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////// 盤データクラス

///////////////////////////////////// 駒リストアップデータ
ULONG	CBan::iMask[2][64] = {
	{	// ******************** ＡＩ側
		0,
		KSA_MAE,													// 歩兵
		KSA_MAE | KSA_ATO,											// 仲人
		KSA_MAE | KSA_NMAE | KSA_ATO,								// 銅将
		KSA_MAE | KSA_NMAE | KSA_NATO,								// 銀将
		KSA_MAE | KSA_NMAE | KSA_YOKO | KSA_ATO,					// 金将
		KSA_MAE | KSA_NMAE | KSA_ATO | KSA_NATO,					// 猛豹
		KSA_NMAE | KSA_YOKO | KSA_ATO | KSA_NATO,					// 盲虎
		KSA_NMAE | KSA_NATO | KSA_TYT,								// 麒麟
		KSA_MAE | KSA_ATO | KSA_YOKO | KSA_NZT | KSA_NKT,			// 鳳凰
		KSA_ZB,														// 香車
		KSA_ZB | KSA_KB,											// 反車
		KSA_YOKO | KSA_ZB | KSA_KB,									// 竪行
		KSA_MAE | KSA_ATO | KSA_YB,									// 横行
		KSA_NZB | KSA_NKB,											// 角行
		KSA_ZB | KSA_KB | KSA_YB,									// 飛車
		KSA_MAE | KSA_ATO | KSA_YOKO | KSA_NZB | KSA_NKB,			// 龍馬
		KSA_NMAE | KSA_NATO | KSA_ZB | KSA_KB | KSA_YB,				// 龍王
		KSA_ZB | KSA_KB | KSA_YB | KSA_NZB | KSA_NKB,				// 奔王
		KSA_SISI,													// 獅子
		KSA_MAE | KSA_NMAE | KSA_YOKO | KSA_NATO,					// 酔象
		KSA_MAE | KSA_NMAE | KSA_YOKO | KSA_ATO | KSA_NATO,			// 玉将
		0,0,0,0,0,0,0,0,0,0,
		KSA_MAE | KSA_NMAE | KSA_YOKO | KSA_ATO,					// と金(成歩兵)
		KSA_MAE | KSA_NMAE | KSA_YOKO | KSA_NATO,					// 酔象(成仲人)
		KSA_MAE | KSA_ATO | KSA_YB,									// 横行(成銅将)
		KSA_MAE | KSA_NMAE | KSA_NATO,								// 竪行(成銀将)
		KSA_ZB | KSA_KB | KSA_YB,									// 飛車(成金将)
		KSA_NZB | KSA_NKB,											// 角行(成猛豹)
		KSA_NMAE | KSA_YOKO | KSA_NATO | KSA_ZB | KSA_KB,			// 飛鹿(成盲虎)
		KSA_SISI,													// 獅子(成麒麟)
		KSA_ZB | KSA_KB | KSA_YB | KSA_NZB | KSA_NKB,				// 奔王(成鳳凰)
		KSA_ZB | KSA_KB | KSA_NZB,									// 白駒(成香車)
		KSA_ZB | KSA_KB | KSA_NKB,									// 鯨鯢(成反車)
		KSA_ZB | KSA_KB | KSA_NZB | KSA_NKB,						// 飛牛(成竪行)
		KSA_YB | KSA_NZB | KSA_NKB,									// 奔猪(成横行)
		KSA_MAE | KSA_ATO | KSA_YOKO | KSA_NZB | KSA_NKB,			// 龍馬(成角行)
		KSA_NMAE | KSA_NATO | KSA_ZB | KSA_KB | KSA_YB,				// 龍王(成飛車)
		KSA_MAE | KSA_ZT | KSA_KB | KSA_YB | KSA_NZB | KSA_NKB,		// 角鷹(成龍馬)
		KSA_NMAE | KSA_NZT | KSA_ZB | KSA_KB | KSA_YB | KSA_NKB,	// 飛鷲(成龍王)
		0,															// (成奔王)
		0,															// (成獅子)
		KSA_MAE | KSA_NMAE | KSA_YOKO | KSA_ATO | KSA_NATO,			// 太子(成酔象)
		0,															// (成玉将)
		0,0,0,0,0,0,0,0,0,0
	},{	// ******************** プレイヤー側
		0,
		KSP_MAE,													// 歩兵
		KSP_MAE | KSP_ATO,											// 仲人
		KSP_MAE | KSP_NMAE | KSP_ATO,								// 銅将
		KSP_MAE | KSP_NMAE | KSP_NATO,								// 銀将
		KSP_MAE | KSP_NMAE | KSP_YOKO | KSP_ATO,					// 金将
		KSP_MAE | KSP_NMAE | KSP_ATO | KSP_NATO,					// 猛豹
		KSP_NMAE | KSP_YOKO | KSP_ATO | KSP_NATO,					// 盲虎
		KSP_NMAE | KSP_NATO | KSP_TYT,								// 麒麟
		KSP_MAE | KSP_ATO | KSP_YOKO | KSP_NZT | KSP_NKT,			// 鳳凰
		KSP_ZB,														// 香車
		KSP_ZB | KSP_KB,											// 反車
		KSP_YOKO | KSP_ZB | KSP_KB,									// 竪行
		KSP_MAE | KSP_ATO | KSP_YB,									// 横行
		KSP_NZB | KSP_NKB,											// 角行
		KSP_ZB | KSP_KB | KSP_YB,									// 飛車
		KSP_MAE | KSP_ATO | KSP_YOKO | KSP_NZB | KSP_NKB,			// 龍馬
		KSP_NMAE | KSP_NATO | KSP_ZB | KSP_KB | KSP_YB,				// 龍王
		KSP_ZB | KSP_KB | KSP_YB | KSP_NZB | KSP_NKB,				// 奔王
		KSP_SISI,													// 獅子
		KSP_MAE | KSP_NMAE | KSP_YOKO | KSP_NATO,					// 酔象
		KSP_MAE | KSP_NMAE | KSP_YOKO | KSP_ATO | KSP_NATO,			// 玉将
		0,0,0,0,0,0,0,0,0,0,
		KSP_MAE | KSP_NMAE | KSP_YOKO | KSP_ATO,					// と金(成歩兵)
		KSP_MAE | KSP_NMAE | KSP_YOKO | KSP_NATO,					// 酔象(成仲人)
		KSP_MAE | KSP_ATO | KSP_YB,									// 横行(成銅将)
		KSP_MAE | KSP_NMAE | KSP_NATO,								// 竪行(成銀将)
		KSP_ZB | KSP_KB | KSP_YB,									// 飛車(成金将)
		KSP_NZB | KSP_NKB,											// 角行(成猛豹)
		KSP_NMAE | KSP_YOKO | KSP_NATO | KSP_ZB | KSP_KB,			// 飛鹿(成盲虎)
		KSP_SISI,													// 獅子(成麒麟)
		KSP_ZB | KSP_KB | KSP_YB | KSP_NZB | KSP_NKB,				// 奔王(成鳳凰)
		KSP_ZB | KSP_KB | KSP_NZB,									// 白駒(成香車)
		KSP_ZB | KSP_KB | KSP_NKB,									// 鯨鯢(成反車)
		KSP_ZB | KSP_KB | KSP_NZB | KSP_NKB,						// 飛牛(成竪行)
		KSP_YB | KSP_NZB | KSP_NKB,									// 奔猪(成横行)
		KSP_MAE | KSP_ATO | KSP_YOKO | KSP_NZB | KSP_NKB,			// 龍馬(成角行)
		KSP_NMAE | KSP_NATO | KSP_ZB | KSP_KB | KSP_YB,				// 龍王(成飛車)
		KSP_MAE | KSP_ZT | KSP_KB | KSP_YB | KSP_NZB | KSP_NKB,		// 角鷹(成龍馬)
		KSP_NMAE | KSP_NZT | KSP_ZB | KSP_KB | KSP_YB | KSP_NKB,	// 飛鷲(成龍王)
		0,															// (成奔王)
		0,															// (成獅子)
		KSP_MAE | KSP_NMAE | KSP_YOKO | KSP_ATO | KSP_NATO,			// 太子(成酔象)
		0,															// (成玉将)
		0,0,0,0,0,0,0,0,0,0
	}
};

///////////////////////////////////// 初期盤面データ
int		CBan::iDefaultKomaNo[16][16] = {		// 駒番号
	KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, 

	KA_NULL, 	KA_KYO1, KA_HYO1, KA_DOU1, KA_GIN1, KA_KIN1, KA_ZOU,  KA_SHOU, KA_KIN2, KA_GIN2, KA_DOU2, KA_HYO2, KA_KYO2, 	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KA_HEN1, KA_NULL, KA_KK1,  KA_NULL, KA_MOU1, KA_HOU,  KA_KILI, KA_MOU2, KA_NULL, KA_KK2,  KA_NULL, KA_HEN2, 	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KA_OU1,  KA_SHU1, KA_HI1,  KA_UMA1, KA_RYU1, KA_HON,  KA_SHI,  KA_RYU2, KA_UMA2, KA_HI2,  KA_SHU2, KA_OU2,  	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KA_FU1,  KA_FU2,  KA_FU3,  KA_FU4,  KA_FU5,  KA_FU6,  KA_FU7,  KA_FU8,  KA_FU9,  KA_FU10, KA_FU11, KA_FU12,  	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, KA_CHU1, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_CHU2, KA_NULL, KA_NULL, KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, KP_CHU2, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KP_CHU1, KA_NULL, KA_NULL, KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KP_FU12, KP_FU11, KP_FU10, KP_FU9,  KP_FU8,  KP_FU7,  KP_FU6,  KP_FU5,  KP_FU4,  KP_FU3,  KP_FU2,  KP_FU1,  	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KP_OU2,  KP_SHU2, KP_HI2,  KP_UMA2, KP_RYU2, KP_SHI,  KP_HON,  KP_RYU1, KP_UMA1, KP_HI1,  KP_SHU1, KP_OU1,  	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KP_HEN2, KA_NULL, KP_KK2,  KA_NULL, KP_MOU2, KP_KILI, KP_HOU,  KP_MOU1, KA_NULL, KP_KK1,  KA_NULL, KP_HEN1, 	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KP_KYO2, KP_HYO2, KP_DOU2, KP_GIN2, KP_KIN2, KP_SHOU, KP_ZOU,  KP_KIN1, KP_GIN1, KP_DOU1, KP_HYO1, KP_KYO1, 	KA_NULL, KA_NULL, KA_NULL, 

	KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, 
	KA_NULL, 	KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, KA_NULL, 	KA_NULL, KA_NULL, KA_NULL
};
int		CBan::iDefaultKomaType[16][16] = {		// 駒種類
	KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,			KM_OUT,	KM_OUT,	KM_OUT,	

	KM_OUT,		KM_KYOUSHA,	KM_MOUHYO,	KM_DOUSHO,	KM_GINSHO,	KM_KINSHO,	KM_SUIZO,	KM_OUSHO,	KM_KINSHO,	KM_GINSHO,	KM_DOUSHO,	KM_MOUHYO,	KM_KYOUSHA,		KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_HENSHA,	KM_NULL,	KM_KAKU,	KM_NULL,	KM_MOUKO,	KM_HOUOU,	KM_KILIN,	KM_MOUKO,	KM_NULL,	KM_KAKU,	KM_NULL,	KM_HENSHA,		KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_OUGYO,	KM_SHUGYO,	KM_HISHA,	KM_RYUME,	KM_RYUOH,	KM_HONOH,	KM_SHISHI,	KM_RYUOH,	KM_RYUME,	KM_HISHA,	KM_SHUGYO,	KM_OUGYO,		KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,			KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_NULL,	KM_NULL,	KM_NULL,	KM_CHUNIN,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_CHUNIN,	KM_NULL,	KM_NULL,	KM_NULL,		KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,		KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,		KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_NULL,	KM_NULL,	KM_NULL,	KM_CHUNIN,	KM_NULL,	KM_NULL,	KM_NULL,	KM_NULL,	KM_CHUNIN,	KM_NULL,	KM_NULL,	KM_NULL,		KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,		KM_FU,			KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_OUGYO,	KM_SHUGYO,	KM_HISHA,	KM_RYUME,	KM_RYUOH,	KM_SHISHI,	KM_HONOH,	KM_RYUOH,	KM_RYUME,	KM_HISHA,	KM_SHUGYO,	KM_OUGYO,		KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_HENSHA,	KM_NULL,	KM_KAKU,	KM_NULL,	KM_MOUKO,	KM_KILIN,	KM_HOUOU,	KM_MOUKO,	KM_NULL,	KM_KAKU,	KM_NULL,	KM_HENSHA,		KM_OUT, KM_OUT, KM_OUT, 
	KM_OUT,		KM_KYOUSHA,	KM_MOUHYO,	KM_DOUSHO,	KM_GINSHO,	KM_KINSHO,	KM_OUSHO,	KM_SUIZO,	KM_KINSHO,	KM_GINSHO,	KM_DOUSHO,	KM_MOUHYO,	KM_KYOUSHA,		KM_OUT, KM_OUT, KM_OUT, 

	KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,			KM_OUT,	KM_OUT,	KM_OUT,	
	KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,			KM_OUT,	KM_OUT,	KM_OUT,	
	KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,		KM_OUT,			KM_OUT,	KM_OUT,	KM_OUT
};

///////////////////////////////////// 盤面利きデータ
ULONG	CBan::iBits[KA_MAX+1] = {
	0x00000000,		// KA_NULL = 0x00,	// 空き・枠外
	0x00000000,		// KA_DUMMY,		// ダミー
	0x00000000,		// KA_NARI,			// ダミー

	0x00000001,		// KA_FU1,		// 歩兵１
	0x00000002,		// KA_FU2,		// 歩兵２
	0x00000004,		// KA_FU3,		// 歩兵３
	0x00000008,		// KA_FU4,		// 歩兵４
	0x00000010,		// KA_FU5,		// 歩兵５
	0x00000020,		// KA_FU6,		// 歩兵６
	0x00000040,		// KA_FU7,		// 歩兵７
	0x00000080,		// KA_FU8,		// 歩兵８
	0x00000100,		// KA_FU9,		// 歩兵９
	0x00000200,		// KA_FU10,		// 歩兵１０
	0x00000400,		// KA_FU11,		// 歩兵１１
	0x00000800,		// KA_FU12,		// 歩兵１２
	0x00001000,		// KA_CHU1,		// 仲人１
	0x00002000,		// KA_CHU2,		// 仲人２
	0x00004000,		// KA_DOU1,		// 銅将１
	0x00008000,		// KA_DOU2,		// 銅将２
	0x00010000,		// KA_GIN1,		// 銀将１
	0x00020000,		// KA_GIN2,		// 銀将２
	0x00040000,		// KA_KIN1,		// 金将１
	0x00080000,		// KA_KIN2,		// 金将２
	0x00100000,		// KA_HYO1,		// 猛豹１
	0x00200000,		// KA_HYO2,		// 猛豹２
	0x00400000,		// KA_MOU1,		// 盲虎１
	0x00800000,		// KA_MOU2,		// 盲虎２
	0x01000000,		// KA_KYO1,		// 香車１
	0x02000000,		// KA_KYO2,		// 香車２
	0x04000000,		// KA_HEN1,		// 反車１
	0x08000000,		// KA_HEN2,		// 反車２
	0x10000000,		// KA_OU1,		// 横行１
	0x20000000,		// KA_OU2,		// 横行２
	0x40000000,		// KA_SHU1,		// 竪行１
	0x80000000,		// KA_SHU2,		// 竪行２
	0x00000001,		// KA_KK1,		// 角行１
	0x00000002,		// KA_KK2,		// 角行２
	0x00000004,		// KA_HI1,		// 飛車１
	0x00000008,		// KA_HI2,		// 飛車２
	0x00000010,		// KA_UMA1,		// 龍馬１
	0x00000020,		// KA_UMA2,		// 龍馬２
	0x00000040,		// KA_RYU1,		// 龍王１
	0x00000080,		// KA_RYU2,		// 龍王２
	0x00000100,		// KA_KILI,		// 麒麟
	0x00000200,		// KA_HOU,		// 鳳凰
	0x00000400,		// KA_SHI,		// 獅子
	0x00000800,		// KA_HON,		// 奔王
	0x00001000,		// KA_ZOU,		// 酔象
	0x00002000,		// KA_SHOU,		// 王将

	0x00000001,		// KP_FU1,		// 歩兵１
	0x00000002,		// KP_FU2,		// 歩兵２
	0x00000004,		// KP_FU3,		// 歩兵３
	0x00000008,		// KP_FU4,		// 歩兵４
	0x00000010,		// KP_FU5,		// 歩兵５
	0x00000020,		// KP_FU6,		// 歩兵６
	0x00000040,		// KP_FU7,		// 歩兵７
	0x00000080,		// KP_FU8,		// 歩兵８
	0x00000100,		// KP_FU9,		// 歩兵９
	0x00000200,		// KP_FU10,		// 歩兵１
	0x00000400,		// KP_FU11,		// 歩兵１
	0x00000800,		// KP_FU12,		// 歩兵１
	0x00001000,		// KP_CHU1,		// 仲人１
	0x00002000,		// KP_CHU2,		// 仲人２
	0x00004000,		// KP_DOU1,		// 銅将１
	0x00008000,		// KP_DOU2,		// 銅将２
	0x00010000,		// KP_GIN1,		// 銀将１
	0x00020000,		// KP_GIN2,		// 銀将２
	0x00040000,		// KP_KIN1,		// 金将１
	0x00080000,		// KP_KIN2,		// 金将２
	0x00100000,		// KP_HYO1,		// 猛豹１
	0x00200000,		// KP_HYO2,		// 猛豹２
	0x00400000,		// KP_MOU1,		// 盲虎１
	0x00800000,		// KP_MOU2,		// 盲虎２
	0x01000000,		// KP_KYO1,		// 香車１
	0x02000000,		// KP_KYO2,		// 香車２
	0x04000000,		// KP_HEN1,		// 反車１
	0x08000000,		// KP_HEN2,		// 反車２
	0x10000000,		// KP_OU1,		// 横行１
	0x20000000,		// KP_OU2,		// 横行２
	0x40000000,		// KP_SHU1,		// 竪行１
	0x80000000,		// KP_SHU2,		// 竪行２
	0x00000001,		// KP_KK1,		// 角行１
	0x00000002,		// KP_KK2,		// 角行２
	0x00000004,		// KP_HI1,		// 飛車１
	0x00000008,		// KP_HI2,		// 飛車２
	0x00000010,		// KP_UMA1,		// 龍馬１
	0x00000020,		// KP_UMA2,		// 龍馬２
	0x00000040,		// KP_RYU1,		// 龍王１
	0x00000080,		// KP_RYU2,		// 龍王２
	0x00000100,		// KP_KILI,		// 麒麟
	0x00000200,		// KP_HOU,		// 鳳凰
	0x00000400,		// KP_SHI,		// 獅子
	0x00000800,		// KP_HON,		// 奔王
	0x00001000,		// KP_ZOU,		// 酔象
	0x00002000,		// KP_SHOU,		// 王将

	0x00000000		// KA_MAX		// 最後
};

///////////////////////////////////// 盤面利きデータ
int		CBan::iPrice[64] = {		// 駒の価値（局面採点用）
	    0,		//					0x0000
	10000,		//	_KM_FU			0x0001	歩兵
	12000,		//	_KM_CHUNIN		0x0002	仲人
	14000,		//	_KM_DOUSHO		0x0003	銅将
	15000,		//	_KM_GINSHO		0x0004	銀将
	16000,		//	_KM_KINSHO		0x0005	金将
	16000,		//	_KM_MOUHYO		0x0006	猛豹
	17000,		//	_KM_MOUKO		0x0007	盲虎
	20000,		//	_KM_KILIN		0x0008	麒麟
	20000,		//	_KM_HOUOU		0x0009	鳳凰
	15000,		//	_KM_KYOUSHA		0x000a	香車
	17000,		//	_KM_HENSHA		0x000b	反車
	16000,		//	_KM_SHUGYO		0x000c	竪行
	16000,		//	_KM_OUGYO		0x000d	横行
	20000,		//	_KM_KAKU		0x000e	角行
	20000,		//	_KM_HISHA		0x000f	飛車
	25000,		//	_KM_RYUME		0x0010	龍馬
	25000,		//	_KM_RYUOH		0x0011	龍王
	25000,		//	_KM_HONOH		0x0012	奔王
	30000,		//	_KM_SHISHI		0x0013	獅子
	25000,		//	_KM_SUIZO		0x0014	酔象
	50000,		//	_KM_OUSHO		0x0015	玉将
	    0,0,0,0,0,0,0,0,0,0,
	    0,		//					0x0020
	16000,		//	_KM_TOKIN		0x0021	と金(成歩兵)
	17000,		//	_KM_NARICHU		0x0022	酔象(成仲人)
	16000,		//	_KM_NARIDO		0x0023	横行(成銅将)
	16000,		//	_KM_NARIGIN		0x0024	竪行(成銀将)
	20000,		//	_KM_NARIKIN		0x0025	飛車(成金将)
	20000,		//	_KM_NARIHYO		0x0026	角行(成猛豹)
	22000,		//	_KM_HIROKU		0x0027	飛鹿(成盲虎)
	30000,		//	_KM_NARIKI		0x0028	獅子(成麒麟)
	25000,		//	_KM_NARIHO		0x0029	奔王(成鳳凰)
	23000,		//	_KM_HAKUKU		0x002a	白駒(成香車)
	23000,		//	_KM_KEIGEI		0x002b	鯨鯢(成反車)
	24000,		//	_KM_HIGYU		0x002c	飛牛(成竪行)
	24000,		//	_KM_HONCHO		0x002d	奔猪(成横行)
	25000,		//	_KM_NARIKAKU	0x002e	龍馬(成角行)
	25000,		//	_KM_NARIHI		0x002f	龍王(成飛車)
	30000,		//	_KM_KAKUOH		0x0020	角鷹(成龍馬)
	30000,		//	_KM_HIJU 		0x0031	飛鷲(成龍王)
	    0,		//					0x0032
	    0,		//					0x0033
	50000,		//	_KM_TAISHI		0x0034	太子(成酔象)
	    0,		//					0x0035
	    0,0,0,0,0,0,0,0,0,0
};

///////////////////////////////////// 構築
CBan::CBan()
{
	TRY0(InitBanmen());
}

CBan::CBan(LPCBAN lpSrc)
{
	TRY0(InitBanmen());
	GetAll(lpSrc);
}

BOOL	CBan::InitBanmen()	// 盤面初期化
{
	// 先手後手関係なくプレイヤーが盤面下になる。

	int		i,j,a,b;

	// ***************** ダミー初期化
	sKomaTable[KA_NULL].iNo   = KA_NULL;
	sKomaTable[KA_NULL].iType = KM_NULL;

	sKomaTable[KA_DUMMY].iNo   = KA_DUMMY;
	sKomaTable[KA_DUMMY].iType = (KM_FU | KM_PLAY);

	// ***************** 初期盤面コピー
	for (i = 0; i < 16; i++) {
		for (j = 0; j < 16; j++) {
			a = iDefaultKomaNo[i][j];
			b = iDefaultKomaType[i][j];
			if (KP_FU1 <= a && a <= KP_SHOU)	b |= KM_PLAY;	// プレイヤー側フラグ
			iKomaNo[i][j]   = a;
			iKomaType[i][j] = b;
			if (a) {
				sKomaTable[a].iNo   = a;
				sKomaTable[a].iType = b;
				sKomaTable[a].iPosX = j;
				sKomaTable[a].iPosY = i;
			} else {
				sKomaTable[a].iNo   = 
				sKomaTable[a].iType = 
				sKomaTable[a].iPosX = 
				sKomaTable[a].iPosY = 0;
			}
		}
	}

	UpdateKikiAll();	// 利き情報全体更新

	return TRUE;
}


///////////////////////////////////// 破棄
CBan::~CBan()
{
	TRY0(DestBanmen());
}

BOOL	CBan::DestBanmen()		// 盤面関連デストラクト処理
{
	return TRUE;
}


///////////////////////////////////// 盤情報コピー
void	CBan::GetAll(LPCBAN lpSrcBan)							// 盤データ・テーブル転送	※ 指し手・駒情報スタックは処理しない。
{
	RFCBAN	cSrcBan = *lpSrcBan;
	int		i, j;

	// ************************************* コピー
	for (i = 0; i < KA_MAX; i++)
		sKomaTable[i] = cSrcBan.sKomaTable[i];

	for (i = 0; i < 16; i++) {
		for (j = 0; j < 16; j++) {
			iKomaNo  [i][j] = cSrcBan.iKomaNo  [i][j];
			iKomaType[i][j] = cSrcBan.iKomaType[i][j];
		}
	}

	iPly			= cSrcBan.iPly;				
	fTeban			= cSrcBan.fTeban;			
	fTaishi[0]		= cSrcBan.fTaishi[0];		
	fTaishi[1]		= cSrcBan.fTaishi[1];		
	iNariCount[0]	= cSrcBan.iNariCount[1];	
	iNariCount[1]	= cSrcBan.iNariCount[0];	
	iTimer[0]		= cSrcBan.iTimer[0];		
	iTimer[1]		= cSrcBan.iTimer[1];		


InitDebugCount(0);	// デバッグカウンタ
InitDebugCount(1);	// デバッグカウンタ

	// ************************************* 利きデータ更新
	UpdateKikiAll();	// 利き情報全体更新

}

///////////////////////////////////// 駒情報更新

//駒を置く時の利き更新手順
//１．置く位置に利いている駒をリストアップして保存後、利き情報を消す
//２．駒を置く
//３．リストアップした駒の利き情報を更新

BOOL	CBan::SetKoma(int iNo, int iType, int iX, int iY)	// 駒情報設定
{
	int	i;
	int	iAK1[96], iAKC1, iAK3[96], iAKC3;
	int	iPK1[96], iPKC1, iPK3[96], iPKC3;

	if (iAKC1 = EnumKiki(KEN_AI1, iX, iY, iAK1))
		for (i = 0; i < iAKC1; i++)	ClearKiki(iAK1[i]);
	if (iAKC3 = EnumKiki(KEN_AI3, iX, iY, iAK3))
		for (i = 0; i < iAKC3; i++)	ClearKiki(iAK3[i]);
	if (iPKC1 = EnumKiki(KEN_PLAY1, iX, iY, iPK1))
		for (i = 0; i < iPKC1; i++)	ClearKiki(iPK1[i]);
	if (iPKC3 = EnumKiki(KEN_PLAY3, iX, iY, iPK3))
		for (i = 0; i < iPKC3; i++)	ClearKiki(iPK3[i]);

	SetKiki(iNo);
	SetKoma0(iNo, iType, iX, iY);

	for (i = 0; i < iAKC1; i++)	SetKiki(iAK1[i]);
	for (i = 0; i < iAKC3; i++)	SetKiki(iAK3[i]);
	for (i = 0; i < iPKC1; i++)	SetKiki(iPK1[i]);
	for (i = 0; i < iPKC3; i++)	SetKiki(iPK3[i]);

	return TRUE;
}

BOOL	CBan::SetKoma(int iNo, int iX, int iY)				// 駒情報設定
{
	int	i;
	int	iAK1[96], iAKC1, iAK3[96], iAKC3;
	int	iPK1[96], iPKC1, iPK3[96], iPKC3;

	if (iAKC1 = EnumKiki(KEN_AI1, iX, iY, iAK1))
		for (i = 0; i < iAKC1; i++)	ClearKiki(iAK1[i]);
	if (iAKC3 = EnumKiki(KEN_AI3, iX, iY, iAK3))
		for (i = 0; i < iAKC3; i++)	ClearKiki(iAK3[i]);
	if (iPKC1 = EnumKiki(KEN_PLAY1, iX, iY, iPK1))
		for (i = 0; i < iPKC1; i++)	ClearKiki(iPK1[i]);
	if (iPKC3 = EnumKiki(KEN_PLAY3, iX, iY, iPK3))
		for (i = 0; i < iPKC3; i++)	ClearKiki(iPK3[i]);

	SetKiki(iNo);
	SetKoma0(iNo, sKomaTable[iNo].iType, iX, iY);

	for (i = 0; i < iAKC1; i++)	SetKiki(iAK1[i]);
	for (i = 0; i < iAKC3; i++)	SetKiki(iAK3[i]);
	for (i = 0; i < iPKC1; i++)	SetKiki(iPK1[i]);
	for (i = 0; i < iPKC3; i++)	SetKiki(iPK3[i]);

	return TRUE;
}

BOOL	CBan::SetKoma(RFKBASE sKoma)						// 駒情報設定
{
	int	i, iX, iY;
	int	iAK1[96], iAKC1, iAK3[96], iAKC3;
	int	iPK1[96], iPKC1, iPK3[96], iPKC3;

	iX = sKoma.iPosX;
	iY = sKoma.iPosY;

	if (iAKC1 = EnumKiki(KEN_AI1, iX, iY, iAK1))
		for (i = 0; i < iAKC1; i++)	ClearKiki(iAK1[i]);
	if (iAKC3 = EnumKiki(KEN_AI3, iX, iY, iAK3))
		for (i = 0; i < iAKC3; i++)	ClearKiki(iAK3[i]);
	if (iPKC1 = EnumKiki(KEN_PLAY1, iX, iY, iPK1))
		for (i = 0; i < iPKC1; i++)	ClearKiki(iPK1[i]);
	if (iPKC3 = EnumKiki(KEN_PLAY3, iX, iY, iPK3))
		for (i = 0; i < iPKC3; i++)	ClearKiki(iPK3[i]);

	SetKiki(sKoma.iNo);
	SetKoma0(sKoma.iNo, sKoma.iType, iX, iY);

	for (i = 0; i < iAKC1; i++)	SetKiki(iAK1[i]);
	for (i = 0; i < iAKC3; i++)	SetKiki(iAK3[i]);
	for (i = 0; i < iPKC1; i++)	SetKiki(iPK1[i]);
	for (i = 0; i < iPKC3; i++)	SetKiki(iPK3[i]);

	return TRUE;
}

BOOL	CBan::SetKoma0(int iNo, int iType, int iX, int iY)	// 駒情報設定サブ
{
	sKomaTable[iNo].iNo   = iKomaNo  [iY][iX] = iNo;
	sKomaTable[iNo].iType = iKomaType[iY][iX] = iType;
	sKomaTable[iNo].iPosX = iX;
	sKomaTable[iNo].iPosY = iY;

	return TRUE;
}



//駒を消す時の利き更新手順
//１．消す駒に利いている駒をリストアップして保存後、利き情報を消す
//２．駒を消す
//３．リストアップした駒の利き情報を更新
BOOL	CBan::ClearKoma(int iNo)							// 駒消去
{
	int	i;
	int	iAK1[96], iAKC1, iAK3[96], iAKC3;
	int	iPK1[96], iPKC1, iPK3[96], iPKC3;

	if (!LAD(iNo))	return FALSE;	// 存在せず

	if (iAKC1 = EnumKiki(KEN_AI1, iNo, iAK1))
		for (i = 0; i < iAKC1; i++)	ClearKiki(iAK1[i]);
	if (iAKC3 = EnumKiki(KEN_AI3, iNo, iAK3))
		for (i = 0; i < iAKC3; i++)	ClearKiki(iAK3[i]);
	if (iPKC1 = EnumKiki(KEN_PLAY1, iNo, iPK1))
		for (i = 0; i < iPKC1; i++)	ClearKiki(iPK1[i]);
	if (iPKC3 = EnumKiki(KEN_PLAY3, iNo, iPK3))
		for (i = 0; i < iPKC3; i++)	ClearKiki(iPK3[i]);

	ClearKiki(iNo);
	ClearKoma0(iNo);

	for (i = 0; i < iAKC1; i++)	SetKiki(iAK1[i]);
	for (i = 0; i < iAKC3; i++)	SetKiki(iAK3[i]);
	for (i = 0; i < iPKC1; i++)	SetKiki(iPK1[i]);
	for (i = 0; i < iPKC3; i++)	SetKiki(iPK3[i]);

	return TRUE;
}

BOOL	CBan::ClearKoma0(int iNo)							// 駒消去サブ
{
	if (!LAD(iNo))	return FALSE;	// 存在せず

	iKomaNo  [sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = 0;
	iKomaType[sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = 0;
	sKomaTable[iNo].iNo   = 0;
	sKomaTable[iNo].iType = 0;
	sKomaTable[iNo].iPosX = 0;
	sKomaTable[iNo].iPosY = 0;

	return TRUE;
}


BOOL	CBan::SetType(int iNo, int iType)					// 駒種類設定
{
	sKomaTable[iNo].iType = iKomaType[sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = iType;
	return TRUE;
}

BOOL	CBan::BitSetType(int iNo, int iTypeBit)					// 駒種類 ビットセット
{
	sKomaTable[iNo].iType |= iTypeBit;
	iKomaType[sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = sKomaTable[iNo].iType;
	return TRUE;
}

BOOL	CBan::BitResetType(int iNo, int iTypeBit)				// 駒種類 ビットリセット
{
	sKomaTable[iNo].iType &= ~iTypeBit;
	iKomaType[sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = sKomaTable[iNo].iType;
	return TRUE;
}

BOOL	CBan::MoveKoma(int iMover, int iX, int iY)			// 駒移動
{
	int	i, iTarget;
	int	iAK1f[96], iAKC1f, iAK3f[96], iAKC3f;
	int	iPK1f[96], iPKC1f, iPK3f[96], iPKC3f;
	int	iAK1t[96], iAKC1t, iAK3t[96], iAKC3t;
	int	iPK1t[96], iPKC1t, iPK3t[96], iPKC3t;

	// ********** チェック
	if (iX == sKomaTable[iMover].iPosX && iY == sKomaTable[iMover].iPosY)	return FALSE;	// 同じ場所ならエラー

	// ********** 利き情報取得＆利き消去
	ClearKiki(iMover);		// 移動駒本体の利き消去
	if (iAKC1f = EnumKiki(KEN_AI1  , iMover, iAK1f))		for (i = 0; i < iAKC1f; i++)	ClearKiki(iAK1f[i]);
	if (iAKC3f = EnumKiki(KEN_AI3  , iMover, iAK3f))		for (i = 0; i < iAKC3f; i++)	ClearKiki(iAK3f[i]);
	if (iPKC1f = EnumKiki(KEN_PLAY1, iMover, iPK1f))		for (i = 0; i < iPKC1f; i++)	ClearKiki(iPK1f[i]);
	if (iPKC3f = EnumKiki(KEN_PLAY3, iMover, iPK3f))		for (i = 0; i < iPKC3f; i++)	ClearKiki(iPK3f[i]);
	if (iAKC1t = EnumKiki(KEN_AI1  , iX, iY, iAK1t))		for (i = 0; i < iAKC1t; i++)	ClearKiki(iAK1t[i]);
	if (iAKC3t = EnumKiki(KEN_AI3  , iX, iY, iAK3t))		for (i = 0; i < iAKC3t; i++)	ClearKiki(iAK3t[i]);
	if (iPKC1t = EnumKiki(KEN_PLAY1, iX, iY, iPK1t))		for (i = 0; i < iPKC1t; i++)	ClearKiki(iPK1t[i]);
	if (iPKC3t = EnumKiki(KEN_PLAY3, iX, iY, iPK3t))		for (i = 0; i < iPKC3t; i++)	ClearKiki(iPK3t[i]);

	// ********** 食われる駒を消す
	if (iTarget = iKomaNo[iY][iX]) {
		if (!TM2(iMover, iTarget)) {
			return FALSE;				// 敵味方のチェック
		}
		ClearKiki(iTarget);							// 利き情報クリア
		ClearKoma(iTarget);							// 駒情報クリア
	}

	// ********** 移動元位置から消す
	iKomaNo  [sKomaTable[iMover].iPosY][sKomaTable[iMover].iPosX] = 0;
	iKomaType[sKomaTable[iMover].iPosY][sKomaTable[iMover].iPosX] = 0;

	// ********** 移動先へ駒を移す
	iKomaNo  [iY][iX] = iMover;
	iKomaType[iY][iX] = sKomaTable[iMover].iType;
	sKomaTable[iMover].iPosX = iX;
	sKomaTable[iMover].iPosY = iY;

	// ********** 利き情報設定
	SetKiki(iMover);		// 移動駒本体の利き設定
	for (i = 0; i < iAKC1f; i++)	SetKiki(iAK1f[i]);
	for (i = 0; i < iAKC3f; i++)	SetKiki(iAK3f[i]);
	for (i = 0; i < iPKC1f; i++)	SetKiki(iPK1f[i]);
	for (i = 0; i < iPKC3f; i++)	SetKiki(iPK3f[i]);
	for (i = 0; i < iAKC1t; i++)	SetKiki(iAK1t[i]);
	for (i = 0; i < iAKC3t; i++)	SetKiki(iAK3t[i]);
	for (i = 0; i < iPKC1t; i++)	SetKiki(iPK1t[i]);
	for (i = 0; i < iPKC3t; i++)	SetKiki(iPK3t[i]);

	return TRUE;
}

BOOL	CBan::MoveKoma(LPCKOMALIST lpList)			// 駒移動
{
	int		i, j, iEater, iTarget, iX, iY;
	int		iAK1[3][96], iAKC1[3], iAK3[3][96], iAKC3[3];
	int		iPK1[3][96], iPKC1[3], iPK3[3][96], iPKC3[3];
	LPKBASE	lpWork;

	// ********** チェック
	if (!lpList->GetCount() || lpList->GetCount() > 3)	return FALSE;	// データ数がおかしい
	if (lpList->GetCount() == 1)						return TRUE;	//「じっと」はそのままリターン

	// ********** 利き情報取得＆利き消去
	iEater = lpList->GetData(0)->iNo;

	for (i = 0; i < lpList->GetCount(); i++) {		// i==  0:移動元  1～:移動先
		ClearKiki(iEater);		// 移動駒本体の利き消去
		iX = lpList->GetData(i)->iPosX;
		iY = lpList->GetData(i)->iPosY;
		if (iAKC1[i] = EnumKiki(KEN_AI1  , iX, iY, iAK1[i]))
			for (j = 0; j < iAKC1[i]; j++)	ClearKiki(iAK1[i][j]);
		if (iAKC3[i] = EnumKiki(KEN_AI3  , iX, iY, iAK3[i]))
			for (j = 0; j < iAKC3[i]; j++)	ClearKiki(iAK3[i][j]);
		if (iPKC1[i] = EnumKiki(KEN_PLAY1, iX, iY, iPK1[i]))
			for (j = 0; j < iPKC1[i]; j++)	ClearKiki(iPK1[i][j]);
		if (iPKC3[i] = EnumKiki(KEN_PLAY3, iX, iY, iPK3[i]))
			for (j = 0; j < iPKC3[i]; j++)	ClearKiki(iPK3[i][j]);
	}

	// ********** 取られる駒処理
	for (i = 1; i < lpList->GetCount(); i++) {				// 獅子の二個取りに対応
		lpWork = lpList->GetData(i);							// ※lpWork:ループ外でも使うので注意
		if (iTarget = iKomaNo[lpWork->iPosY][lpWork->iPosX]) {
			if (!TM2(iEater, iTarget)) {
				return FALSE;					// 敵味方のチェック
			}
			ClearKiki(iTarget);								// 利き情報クリア
			ClearKoma(iTarget);								// 取られる駒を消す
		}
	}

	// ********** 移動元位置から消す
	iKomaNo  [sKomaTable[iEater].iPosY][sKomaTable[iEater].iPosX] = 0;
	iKomaType[sKomaTable[iEater].iPosY][sKomaTable[iEater].iPosX] = 0;

	// ********** 移動先へ駒を移す
	iKomaNo  [lpWork->iPosY][lpWork->iPosX] = iEater;
	iKomaType[lpWork->iPosY][lpWork->iPosX] = sKomaTable[iEater].iType;
	sKomaTable[iEater].iPosX = lpWork->iPosX;
	sKomaTable[iEater].iPosY = lpWork->iPosY;

	// ********** 利き情報設定
	for (i = 0; i < lpList->GetCount(); i++) {		// i==  0:移動元  1～:移動先
		SetKiki(iEater);		// 移動駒本体の利き設定
		for (j = 0; j < iAKC1[i]; j++)	SetKiki(iAK1[i][j]);
		for (j = 0; j < iAKC3[i]; j++)	SetKiki(iAK3[i][j]);
		for (j = 0; j < iPKC1[i]; j++)	SetKiki(iPK1[i][j]);
		for (j = 0; j < iPKC3[i]; j++)	SetKiki(iPK3[i][j]);
	}

	return TRUE;
}

BOOL	CBan::MoveAndPush(LPCKOMALIST lpList, BOOL fKiki)			// 指し手をスタックに積んで駒移動	ＡＩ用
{
	int		i, j, iEater, iTarget, iX, iY;
	int		iAK1[3][96], iAKC1[3], iAK3[3][96], iAKC3[3];
	int		iPK1[3][96], iPKC1[3], iPK3[3][96], iPKC3[3];
	LPKBASE	lpWork;

//	OutputDebugString("<");

	// ********** チェック
	if (!lpList->GetCount() || lpList->GetCount() > 3) {
		OutputDebugString("Push:データ数がおかしい\n");
		return FALSE;	// データ数がおかしい
	}
	if (iStackIndex >= 512) {
		OutputDebugString("Push:駒情報：５１２以上はエラー\n");
		return FALSE;							// 駒情報：５１２以上はエラー
	}

	if (iListIndex  >= 256) {
		OutputDebugString("Push:リスト：２５６以上はエラー\n");
		return FALSE;							// リスト：２５６以上はエラー
	}

	// ********** リストをスタック
	lpListStack[iListIndex++] = new CKomaList(lpList);			// コピーを生成してスタックに積む
	if (lpList->GetCount() == 1) {
		OutputDebugString("Push:じっと\n");
		return TRUE;				// 「じっと」はそのままリターン
	}

	// ********** 利き情報取得＆利き消去
	iEater = lpList->GetData(0)->iNo;

	if (fKiki) {
		ClearKiki(iEater);		// 移動駒本体の利き消去
		for (i = 0; i < lpList->GetCount(); i++) {		// i==  0:移動元  1～:移動先
			iX = lpList->GetData(i)->iPosX;
			iY = lpList->GetData(i)->iPosY;
			if (iAKC1[i] = EnumKiki(KEN_AI1  , iX, iY, iAK1[i]))
				for (j = 0; j < iAKC1[i]; j++)	ClearKiki(iAK1[i][j]);
			if (iAKC3[i] = EnumKiki(KEN_AI3  , iX, iY, iAK3[i]))
				for (j = 0; j < iAKC3[i]; j++)	ClearKiki(iAK3[i][j]);
			if (iPKC1[i] = EnumKiki(KEN_PLAY1, iX, iY, iPK1[i]))
				for (j = 0; j < iPKC1[i]; j++)	ClearKiki(iPK1[i][j]);
			if (iPKC3[i] = EnumKiki(KEN_PLAY3, iX, iY, iPK3[i]))
				for (j = 0; j < iPKC3[i]; j++)	ClearKiki(iPK3[i][j]);
		}
	}

	// ********** 取られる駒処理
	for (i = 1; i < lpList->GetCount(); i++) {					// 居食い対応の為ループで処理
		lpWork = lpList->GetData(i);								// ※lpWork:ループ外でも使うので注意
		if (iTarget = iKomaNo[lpWork->iPosY][lpWork->iPosX]) {
			if (!TM2(iEater, iTarget)) {
				OutputDebugString("Push:敵味方のチェックエラー\n");
				return FALSE;			// 敵味方のチェック
			}
			sSasiteStack[iStackIndex] = sKomaTable[iTarget];	// 取られる駒をスタックへ
			sSasiteStack[iStackIndex].iType |= KM_LOST;			// 取られたフラグ
			iStackIndex++;
			if (fKiki)	ClearKiki(iTarget);						// 利き情報クリア
			ClearKoma(iTarget);									// 取られる駒を消す
		}
	}

	// ********** 移動駒をスタックへ
	sSasiteStack[iStackIndex++] = sKomaTable[iEater];

	// ********** 移動元位置から消す
	iKomaNo  [sKomaTable[iEater].iPosY][sKomaTable[iEater].iPosX] = 0;
	iKomaType[sKomaTable[iEater].iPosY][sKomaTable[iEater].iPosX] = 0;

	// ********** 移動先へ駒を移す
	iKomaNo  [lpWork->iPosY][lpWork->iPosX] = iEater;
	iKomaType[lpWork->iPosY][lpWork->iPosX] = sKomaTable[iEater].iType;
	sKomaTable[iEater].iPosX = lpWork->iPosX;
	sKomaTable[iEater].iPosY = lpWork->iPosY;

	// ********** 利き情報設定
	if (fKiki) {
		SetKiki(iEater);		// 移動駒本体の利き設定
		for (i = 0; i < lpList->GetCount(); i++) {		// i==  0:移動元  1～:移動先
			for (j = 0; j < iAKC1[i]; j++)	SetKiki(iAK1[i][j]);
			for (j = 0; j < iAKC3[i]; j++)	SetKiki(iAK3[i][j]);
			for (j = 0; j < iPKC1[i]; j++)	SetKiki(iPK1[i][j]);
			for (j = 0; j < iPKC3[i]; j++)	SetKiki(iPK3[i][j]);
		}
	}

	return TRUE;
}

BOOL	CBan::MoveAndPush2(LPCKOMALIST lpList)	// 指し手をスタックに積んで駒移動	味方利き付けチェック用（利き処理無し）
{
	int		i, iEater, iTarget;
	LPKBASE	lpWork;

	// ********** チェック
	if (!lpList->GetCount() || lpList->GetCount() > 3) {
		OutputDebugString("Push:データ数がおかしい\n");
		return FALSE;	// データ数がおかしい
	}
	if (iStackIndex >= 512) {
		OutputDebugString("Push:駒情報：５１２以上はエラー\n");
		return FALSE;							// 駒情報：５１２以上はエラー
	}
	if (iListIndex  >= 256) {
		OutputDebugString("Push:リスト：２５６以上はエラー\n");
		return FALSE;							// リスト：２５６以上はエラー
	}

	// ********** リストをスタック
	lpListStack[iListIndex++] = new CKomaList(lpList);			// コピーを生成してスタックに積む
	if (lpList->GetCount() == 1) {
		OutputDebugString("Push:じっと\n");
		return TRUE;				// 「じっと」はそのままリターン
	}

	// ********** 取られる駒処理
	iEater = lpList->GetData(0)->iNo;

	for (i = 1; i < lpList->GetCount(); i++) {					// 居食い対応の為ループで処理
		lpWork = lpList->GetData(i);								// ※lpWork:ループ外でも使うので注意
		if (iTarget = iKomaNo[lpWork->iPosY][lpWork->iPosX]) {
			sSasiteStack[iStackIndex] = sKomaTable[iTarget];	// 取られる駒をスタックへ
			sSasiteStack[iStackIndex].iType |= KM_LOST;			// 取られたフラグ
			iStackIndex++;
			ClearKoma0(iTarget);								// 取られる駒を消す(利き処理無し)
		}
	}

	// ********** 移動駒をスタックへ
	sSasiteStack[iStackIndex++] = sKomaTable[iEater];

	// ********** 移動元位置から消す
	iKomaNo  [sKomaTable[iEater].iPosY][sKomaTable[iEater].iPosX] = 0;
	iKomaType[sKomaTable[iEater].iPosY][sKomaTable[iEater].iPosX] = 0;

	// ********** 移動先へ駒を移す
	iKomaNo  [lpWork->iPosY][lpWork->iPosX] = iEater;
	iKomaType[lpWork->iPosY][lpWork->iPosX] = sKomaTable[iEater].iType;
	sKomaTable[iEater].iPosX = lpWork->iPosX;
	sKomaTable[iEater].iPosY = lpWork->iPosY;

	return TRUE;
}

BOOL	CBan::Pop(BOOL fKiki)					// スタックから指し手を戻す			ＡＩ用
{
	int		i, j, iNo, iX, iY, iEater;
	int		iAK1[3][96], iAKC1[3], iAK3[3][96], iAKC3[3];
	int		iPK1[3][96], iPKC1[3], iPK3[3][96], iPKC3[3];
	LPCKOMALIST	lpList;

//	OutputDebugString(">");

	// ********** リストをPop
	if (!iListIndex) {
		OutputDebugString("Pop:データが無い\n");
		return FALSE;					// データが無い
	}

	lpList = lpListStack[--iListIndex];
	if (lpList->GetCount() == 1) {	// 「じっと」は何もしない

		OutputDebugString("Pop:じっと\n");

		delete lpList;
		return TRUE;
	}

	// ********** チェック
	if (!iStackIndex) {
		OutputDebugString("Pop:データが無い\n");
		return FALSE;					// データが無い
	}
	if (sSasiteStack[--iStackIndex].iType & KM_LOST) {
		OutputDebugString("Pop:取られた駒データが一番上に積まれているのはおかしい\n");
		return FALSE;		// 取られた駒データが一番上に積まれているのはおかしい
	}

	// ********** 利き情報取得＆利き消去
	iEater = lpList->GetData(0)->iNo;

	if (fKiki) {
		ClearKiki(iEater);		// 移動駒本体の利き消去
		for (i = 0; i < lpList->GetCount(); i++) {		// i==  0:移動元  1～:移動先
			iX = lpList->GetData(i)->iPosX;
			iY = lpList->GetData(i)->iPosY;
			if (iAKC1[i] = EnumKiki(KEN_AI1  , iX, iY, iAK1[i]))
				for (j = 0; j < iAKC1[i]; j++)	ClearKiki(iAK1[i][j]);
			if (iAKC3[i] = EnumKiki(KEN_AI3  , iX, iY, iAK3[i]))
				for (j = 0; j < iAKC3[i]; j++)	ClearKiki(iAK3[i][j]);
			if (iPKC1[i] = EnumKiki(KEN_PLAY1, iX, iY, iPK1[i]))
				for (j = 0; j < iPKC1[i]; j++)	ClearKiki(iPK1[i][j]);
			if (iPKC3[i] = EnumKiki(KEN_PLAY3, iX, iY, iPK3[i]))
				for (j = 0; j < iPKC3[i]; j++)	ClearKiki(iPK3[i][j]);
		}
	}

	// ********** 移動した駒を戻す
	iNo = sSasiteStack[iStackIndex].iNo;
	iKomaNo  [sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = 0;
	iKomaType[sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = 0;
	sKomaTable[iNo] = sSasiteStack[iStackIndex];						// データ戻す
	iKomaNo  [sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = iNo;
	iKomaType[sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = sKomaTable[iNo].iType;

	// ********** 取られた駒を戻す
	if (iStackIndex && (sSasiteStack[iStackIndex-1].iType & KM_LOST)) {
		for (i = 1; i < lpList->GetCount(); i++) {						// 居食い対応の為ループで処理
			iStackIndex--;
			iNo = sSasiteStack[iStackIndex].iNo;
			sKomaTable[iNo] = sSasiteStack[iStackIndex];				// データ戻す
			sKomaTable[iNo].iType &= ~KM_LOST;							// 取られたフラグ戻す
			iKomaNo  [sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = iNo;
			iKomaType[sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX] = sKomaTable[iNo].iType;
			if (fKiki)	SetKiki(iNo);								// 利き情報設定
		}
	}

	// ********** 利き情報設定
	if (fKiki) {
		SetKiki(iEater);		// 移動駒本体の利き設定
		for (i = 0; i < lpList->GetCount(); i++) {		// i==  0:移動元  1～:移動先
			for (j = 0; j < iAKC1[i]; j++)	SetKiki(iAK1[i][j]);
			for (j = 0; j < iAKC3[i]; j++)	SetKiki(iAK3[i][j]);
			for (j = 0; j < iPKC1[i]; j++)	SetKiki(iPK1[i][j]);
			for (j = 0; j < iPKC3[i]; j++)	SetKiki(iPK3[i][j]);
		}
	}

	// ********** リストを解放
	delete lpList;

	return TRUE;
}

///////////////////////////////////// 利き範囲の簡易判定
BOOL	CBan::CheckTerritory(int iNo, int iX, int iY)
{
	int	iType = GetType(iNo);

	if (iType & KM_VERT) {		// 縦専門駒はＸが違うなら範囲外
		if (GetX(iNo) != iX)	return FALSE;
	} else if (iType & KM_RUN) {
		return TRUE;			// その他の走り駒は全面
	}
	if (iType & KM_SLOW) {				// スロー駒は周囲１マス以内
		if (absolute(GetX(iNo) - iX) <= 1 && absolute(GetY(iNo) - iY) <= 1)	return TRUE;
	}
	if (iType & KM_LION) {				// 獅子は周囲２マス以内
		if (absolute(GetX(iNo) - iX) <= 2 && absolute(GetY(iNo) - iY) <= 2)	return TRUE;
	}
	return FALSE;
}

///////////////////////////////////// 駒リストアップルーチン
// iJob
// KLU_SCOPE		移動可能位置
// KLU_TARGET		取れる駒
// KLU_SUPPORT		サポート駒
// KLU_DANGER		取りにくる駒
// KLU_DUMMY		ダミー検出



//利きデータを参照するような処理へ変更する事！



void	CBan::ListUp(int iJob, int iNo, LPCKOMALIST lpList)
{
	KBASE	sKoma;
	GetKoma(iNo, &sKoma);

	switch (iJob) {
		// **************************** 移動可能位置リストアップ
		case KLU_SCOPE	 :
			ListUpSub(KLUS_SCOPE, iNo, lpList);		// リストアップ
			break;

		// **************************** 取れる敵駒リストアップ
		case KLU_TARGET	 :
			ListUpSub(KLUS_TARGET, iNo, lpList);	// リストアップ
			break;

		// **************************** つなぎ駒リストアップ
		case KLU_SUPPORT :
		{
			int			i,j,iCnt;
			int			iSHOU;
			CKomaList	cTempList;
			LPKBASE		lpData;

			if (sKoma.iType & KM_PLAY)	i = KP_FU1, iSHOU = KP_SHOU;		// プレイヤー側
			else						i = KA_FU1, iSHOU = KA_SHOU;		// ＡＩ側

			for (; i <= iSHOU; i++) {
				if (!LAD(i))										continue;	// 存在せず
				if (!CheckTerritory(i, sKoma.iPosX, sKoma.iPosY))	continue;	// 利き範囲簡易判定

				ListUpSub(KLUS_SUPPORT, i, &cTempList);			// リストアップ
				lpData = cTempList.GetData(0);					// リスト先頭
				iCnt = cTempList.GetCount();					// データ数
				for (j = 0; j < iCnt; j++) {
					if (lpData[j].iNo == iNo) {					// ターゲットリスト中に自分が含まれているか？
						lpList->AddData(&GetKoma(i));			// 含まれていたらその駒をコピーして脱出
						break;
					}
				}
				cTempList.Reset();		// リセット
			}
			break;
		}

		// **************************** 取りに来る駒リストアップ
		case KLU_DANGER :
		{
			int			i,j,iCnt;
			int			iSHOU;
			CKomaList	cTempList;
			LPKBASE		lpData;

			if (sKoma.iType & KM_PLAY)	i = KA_FU1, iSHOU = KA_SHOU;		// プレイヤー側ならＡＩ側駒をサーチ
			else						i = KP_FU1, iSHOU = KP_SHOU;		// ＡＩ側ならプレイヤー側駒をサーチ

			for (; i <= iSHOU; i++) {
				if (!LAD(i))										continue;	// 存在せず
				if (!CheckTerritory(i, sKoma.iPosX, sKoma.iPosY))	continue;	// 利き範囲簡易判定

				ListUpSub(KLUS_TARGET, i, &cTempList);			// リストアップ
				lpData = cTempList.GetData(0);					// リスト先頭
				iCnt = cTempList.GetCount();					// データ数
				for (j = 0; j < iCnt; j++) {
					if (lpData[j].iNo == iNo) {					// ターゲットリスト中に自分が含まれているか？
						lpList->AddData(&GetKoma(i));			// 含まれていたらその駒をコピーして脱出
						break;
					}
				}
				cTempList.Reset();					// リセット
			}
			break;
		}

		// **************************** ダミー検出
		case KLU_DUMMY :
		{
			int			i;
			CKomaList	cTempList;

			for (i = KA_FU1; i <= KP_SHOU; i++) {
				if (!LAD(i))										continue;	// 存在せず
				if (!CheckTerritory(i, sKoma.iPosX, sKoma.iPosY))	continue;	// 利き範囲簡易判定

				ListUpSub(KLUS_DUMMY, i, &cTempList);						// リストアップ
				if (cTempList.GetCount())	lpList->AddData(&GetKoma(i));	// ダミーを検出していたら駒をコピー
				cTempList.Reset();											// リセット
			}
			break;
		}

		// **************************** 居食い駒２手目 移動範囲
		// ＡＩ・プレイヤー側とも 同じ処理でＯＫ
		case KLU_SISI_SCOPE :		// 獅子
			CheckMAE (iNo, *lpList);	// チェック：前方
			CheckNMAE(iNo, *lpList);	// チェック：斜め前方
			CheckYOKO(iNo, *lpList);	// チェック：横
			CheckATO (iNo, *lpList);	// チェック：後方
			CheckNATO(iNo, *lpList);	// チェック：斜め後方
			break;
		case KLU_KAKUOH_SCOPE :	// 角鷹
			CheckMAE(iNo, *lpList);		// チェック：前方
			CheckATO(iNo, *lpList);		// チェック：後方
			break;
		case KLU_HIJU_R_SCOPE :	// 飛鷲（右）
			CheckRS(iNo, *lpList);		// チェック：右前・左後
			break;
		case KLU_HIJU_L_SCOPE :	// 飛鷲（左）
			CheckLS(iNo, *lpList);		// チェック：左前・右後
			break;

		// **************************** 居食い駒２手目 取れる駒
		// ＡＩ・プレイヤー側とも 同じ処理でＯＫ
		case KLU_SISI_TARGET :	// 獅子
			CheckMAE2 (iNo, *lpList);	// チェック：前方
			CheckNMAE2(iNo, *lpList);	// チェック：斜め前方
			CheckYOKO2(iNo, *lpList);	// チェック：横
			CheckATO2 (iNo, *lpList);	// チェック：後方
			CheckNATO2(iNo, *lpList);	// チェック：斜め後方
			break;
		case KLU_KAKUOH_TARGET :	// 角鷹
			CheckMAE2(iNo, *lpList);		// チェック：前方
			CheckATO2(iNo, *lpList);		// チェック：後方
			break;
		case KLU_HIJU_R_TARGET :	// 飛鷲（右）
			CheckRS2(iNo, *lpList);		// チェック：右前・左後
			break;
		case KLU_HIJU_L_TARGET :	// 飛鷲（左）
			CheckLS2(iNo, *lpList);		// チェック：左前・右後
			break;

		default :
			break;
	}
}

///////////////////////////////////// 各種リストアップ
//********** 		※成りチェックは別に行う。
void	CBan::ListUpSub(int iJob, int iNo, BOOL fSide, LPCKOMALIST lpList)
{
	ULONG		iBits;

	if (fSide)	iBits = iMask[1][LOBYTE(GetType(iNo))];	// プレイヤー側
	else		iBits = iMask[0][LOBYTE(GetType(iNo))];	// ＡＩ側

	switch (iJob) {
		case KLUS_SCOPE : // *********** 駒移動可能範囲リストアップ
			if (iBits & KSA_MAE	)	CheckMAE (iNo, *lpList);		// チェック：前方
			if (iBits & KSA_NMAE)	CheckNMAE(iNo, *lpList);		// チェック：斜め前方
			if (iBits & KSA_YOKO)	CheckYOKO(iNo, *lpList);		// チェック：横
			if (iBits & KSA_ATO	)	CheckATO (iNo, *lpList);		// チェック：後方
			if (iBits & KSA_NATO)	CheckNATO(iNo, *lpList);		// チェック：斜め後方
			if (iBits & KSA_TYT	)	CheckTYT (iNo, *lpList);		// チェック：縦横飛び
			if (iBits & KSA_ZT	)	CheckZT  (iNo, *lpList);		// チェック：前方飛び
			if (iBits & KSA_KT	)	CheckKT  (iNo, *lpList);		// チェック：後方飛び
			if (iBits & KSA_NZT	)	CheckNZT (iNo, *lpList);		// チェック：斜め前方飛び
			if (iBits & KSA_NKT	)	CheckNKT (iNo, *lpList);		// チェック：斜め後方飛び
			if (iBits & KSA_ZB	)	CheckZB  (iNo, *lpList);		// チェック：前方走り
			if (iBits & KSA_NZB	)	CheckNZB (iNo, *lpList);		// チェック：斜め前方走り
			if (iBits & KSA_YB	)	CheckYB  (iNo, *lpList);		// チェック：横走り
			if (iBits & KSA_KB	)	CheckKB  (iNo, *lpList);		// チェック：後方走り
			if (iBits & KSA_NKB	)	CheckNKB (iNo, *lpList);		// チェック：斜め後方走り
			if (iBits & KSA_SISI)	CheckSISI(iNo, *lpList);		// チェック：獅子
			break;
		case KLUS_TARGET : // *********** 取れる敵駒リストアップ
			if (iBits & KSA_MAE	)	CheckMAE2 (iNo, *lpList);		// チェック：前方
			if (iBits & KSA_NMAE)	CheckNMAE2(iNo, *lpList);		// チェック：斜め前方
			if (iBits & KSA_YOKO)	CheckYOKO2(iNo, *lpList);		// チェック：横
			if (iBits & KSA_ATO	)	CheckATO2 (iNo, *lpList);		// チェック：後方
			if (iBits & KSA_NATO)	CheckNATO2(iNo, *lpList);		// チェック：斜め後方
			if (iBits & KSA_TYT	)	CheckTYT2 (iNo, *lpList);		// チェック：縦横飛び
			if (iBits & KSA_ZT	)	CheckZT2  (iNo, *lpList);		// チェック：前方飛び
			if (iBits & KSA_KT	)	CheckKT2  (iNo, *lpList);		// チェック：後方飛び
			if (iBits & KSA_NZT	)	CheckNZT2 (iNo, *lpList);		// チェック：斜め前方飛び
			if (iBits & KSA_NKT	)	CheckNKT2 (iNo, *lpList);		// チェック：斜め後方飛び
			if (iBits & KSA_ZB	)	CheckZB2  (iNo, *lpList);		// チェック：前方走り
			if (iBits & KSA_NZB	)	CheckNZB2 (iNo, *lpList);		// チェック：斜め前方走り
			if (iBits & KSA_YB	)	CheckYB2  (iNo, *lpList);		// チェック：横走り
			if (iBits & KSA_KB	)	CheckKB2  (iNo, *lpList);		// チェック：後方走り
			if (iBits & KSA_NKB	)	CheckNKB2 (iNo, *lpList);		// チェック：斜め後方走り
			if (iBits & KSA_SISI)	CheckSISI2(iNo, *lpList);		// チェック：獅子
			break;
		case KLUS_SUPPORT : // *********** サポート(している)駒リストアップ
			if (iBits & KSA_MAE	)	CheckMAE3 (iNo, *lpList);		// チェック：前方
			if (iBits & KSA_NMAE)	CheckNMAE3(iNo, *lpList);		// チェック：斜め前方
			if (iBits & KSA_YOKO)	CheckYOKO3(iNo, *lpList);		// チェック：横
			if (iBits & KSA_ATO	)	CheckATO3 (iNo, *lpList);		// チェック：後方
			if (iBits & KSA_NATO)	CheckNATO3(iNo, *lpList);		// チェック：斜め後方
			if (iBits & KSA_TYT	)	CheckTYT3 (iNo, *lpList);		// チェック：縦横飛び
			if (iBits & KSA_ZT	)	CheckZT3  (iNo, *lpList);		// チェック：前方飛び
			if (iBits & KSA_KT	)	CheckKT3  (iNo, *lpList);		// チェック：後方飛び
			if (iBits & KSA_NZT	)	CheckNZT3 (iNo, *lpList);		// チェック：斜め前方飛び
			if (iBits & KSA_NKT	)	CheckNKT3 (iNo, *lpList);		// チェック：斜め後方飛び
			if (iBits & KSA_ZB	)	CheckZB3  (iNo, *lpList);		// チェック：前方走り
			if (iBits & KSA_NZB	)	CheckNZB3 (iNo, *lpList);		// チェック：斜め前方走り
			if (iBits & KSA_YB	)	CheckYB3  (iNo, *lpList);		// チェック：横走り
			if (iBits & KSA_KB	)	CheckKB3  (iNo, *lpList);		// チェック：後方走り
			if (iBits & KSA_NKB	)	CheckNKB3 (iNo, *lpList);		// チェック：斜め後方走り
			if (iBits & KSA_SISI)	CheckSISI3(iNo, *lpList);		// チェック：獅子
			break;
		case KLUS_DUMMY : // *********** ダミー検出
			if (iBits & KSA_MAE	)	CheckMAE4 (iNo, *lpList);		// チェック：前方
			if (iBits & KSA_NMAE)	CheckNMAE4(iNo, *lpList);		// チェック：斜め前方
			if (iBits & KSA_YOKO)	CheckYOKO4(iNo, *lpList);		// チェック：横
			if (iBits & KSA_ATO	)	CheckATO4 (iNo, *lpList);		// チェック：後方
			if (iBits & KSA_NATO)	CheckNATO4(iNo, *lpList);		// チェック：斜め後方
			if (iBits & KSA_TYT	)	CheckTYT4 (iNo, *lpList);		// チェック：縦横飛び
			if (iBits & KSA_ZT	)	CheckZT4  (iNo, *lpList);		// チェック：前方飛び
			if (iBits & KSA_KT	)	CheckKT4  (iNo, *lpList);		// チェック：後方飛び
			if (iBits & KSA_NZT	)	CheckNZT4 (iNo, *lpList);		// チェック：斜め前方飛び
			if (iBits & KSA_NKT	)	CheckNKT4 (iNo, *lpList);		// チェック：斜め後方飛び
			if (iBits & KSA_ZB	)	CheckZB4  (iNo, *lpList);		// チェック：前方走り
			if (iBits & KSA_NZB	)	CheckNZB4 (iNo, *lpList);		// チェック：斜め前方走り
			if (iBits & KSA_YB	)	CheckYB4  (iNo, *lpList);		// チェック：横走り
			if (iBits & KSA_KB	)	CheckKB4  (iNo, *lpList);		// チェック：後方走り
			if (iBits & KSA_NKB	)	CheckNKB4 (iNo, *lpList);		// チェック：斜め後方走り
			if (iBits & KSA_SISI)	CheckSISI4(iNo, *lpList);		// チェック：獅子
			break;
	}
}

///////////////////////////////////// チェック用サブ
void	CBan::CheckSubS(int iX, int iY, RFKBASE cK, RFCKOMALIST cL)		// 移動可能範囲用
{
	int		iType = GetType(iX, iY);

	if (iType == KM_NULL || TM(cK.iType, iType)) {
		cL.AddData(GetNo(iX, iY), iType, iX, iY);		// リストに追加
	}
}

void	CBan::CheckSubE(int iX, int iY, RFKBASE cK, RFCKOMALIST cL)		// 敵駒
{
	int		iType = GetType(iX, iY);

	if (iType != KM_NULL && TM(cK.iType, iType)) {
		cL.AddData(GetNo(iX, iY), iType, iX, iY);		// リストに追加
	}
}

void	CBan::CheckSubF(int iX, int iY, RFKBASE cK, RFCKOMALIST cL)		// 味方駒
{
	int		iType = GetType(iX, iY);

	if (iType != KM_NULL && !TM(cK.iType, iType)) {
		cL.AddData(GetNo(iX, iY), iType, iX, iY);		// リストに追加
	}
}

void	CBan::CheckSubD(int iX, int iY, RFKBASE cK, RFCKOMALIST cL)		// ダミー抽出
{
	int		iNo = GetNo(iX, iY);

	if (iNo == KA_DUMMY) {		// ダミーなら
		cL.AddData(iNo, GetType(iX, iY), iX, iY);		// リストに追加
	}
}

///////////////////////////////////// チェック用サブ（走り駒）
BOOL	CBan::CheckSubRS(int iX, int iY, RFKBASE cK, RFCKOMALIST cL)
{
	int		iNo,iType;

	iNo   = GetNo(iX, iY);
	iType = GetType(iX, iY);
	if (iType == KM_NULL) {								// 空きか
		cL.AddData(iNo, iType, iX, iY);					// リストに追加
	} else {
		if (TM(cK.iType, iType))	cL.AddData(iNo, iType, iX, iY);		// 敵駒ならリストに追加
		return TRUE;													// 空きじゃない場合なら終了
	}

	return FALSE;
}

BOOL	CBan::CheckSubRE(int iX, int iY, RFKBASE cK, RFCKOMALIST cL)
{
	int		iType;

	iType = GetType(iX, iY);
	if (iType != KM_NULL) {
		if (TM(cK.iType, iType))	cL.AddData(GetNo(iX, iY), iType, iX, iY);		// 敵駒ならリストに追加
		return TRUE;																// 空きじゃない場合なら終了
	}

	return FALSE;
}

BOOL	CBan::CheckSubRF(int iX, int iY, RFKBASE cK, RFCKOMALIST cL)
{
	int		iType;

	iType = GetType(iX, iY);
	if (iType != KM_NULL) {
		if (!TM(cK.iType, iType))	cL.AddData(GetNo(iX, iY), iType, iX, iY);	// 敵駒ならリストに追加
		return TRUE;															// 空きじゃない場合なら終了
	}

	return FALSE;
}

BOOL	CBan::CheckSubRD(int iX, int iY, RFKBASE cK, RFCKOMALIST cL)
{
	int		iNo,iType;

	iType = GetType(iX, iY);
	if (iType != KM_NULL) {
		iNo = GetNo(iX, iY);
		if (iNo == KA_DUMMY)	cL.AddData(iNo, iType, iX, iY);		// ダミーならリストに追加
		return TRUE;												// 空きじゃない場合なら終了
	}

	return FALSE;
}

///////////////////////////////////// チェック：前方	注：チェックはＡＩ側(向かい)が基準です。つまり前方は１段下になります。
void	CBan::CheckMAE(int iNo, RFCKOMALIST cL)	// 移動範囲
{
	RFKBASE	cK = GetKoma(iNo);
	if (cK.iPosY < 12)	CheckSubS(cK.iPosX, cK.iPosY+1, cK, cL);	// 前方チェック
}

void	CBan::CheckMAE2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);
	if (cK.iPosY < 12)	CheckSubE(cK.iPosX, cK.iPosY+1, cK, cL);	// 前方チェック
}

void	CBan::CheckMAE3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	if (cK.iPosY < 12)	CheckSubF(cK.iPosX, cK.iPosY+1, cK, cL);	// 前方チェック
}

void	CBan::CheckMAE4(int iNo, RFCKOMALIST cL)	// ダミー抽出
{
	RFKBASE	cK = GetKoma(iNo);
	if (cK.iPosY < 12)	CheckSubD(cK.iPosX, cK.iPosY+1, cK, cL);	// 前方チェック
}

///////////////////////////////////// チェック：斜め前方
void	CBan::CheckNMAE(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 12)	return;		// 最下段まで来た。
	if (cK.iPosX >  1)	CheckSubS(cK.iPosX-1, cK.iPosY+1, cK, cL);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubS(cK.iPosX+1, cK.iPosY+1, cK, cL);	// 左前方チェック
}

void	CBan::CheckNMAE2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 12)	return;		// 最下段まで来た。
	if (cK.iPosX >  1)	CheckSubE(cK.iPosX-1, cK.iPosY+1, cK, cL);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubE(cK.iPosX+1, cK.iPosY+1, cK, cL);	// 左前方チェック
}

void	CBan::CheckNMAE3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 12)	return;		// 最下段まで来た。
	if (cK.iPosX >  1)	CheckSubF(cK.iPosX-1, cK.iPosY+1, cK, cL);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubF(cK.iPosX+1, cK.iPosY+1, cK, cL);	// 左前方チェック
}

void	CBan::CheckNMAE4(int iNo, RFCKOMALIST cL)	// ダミー
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 12)	return;		// 最下段まで来た。
	if (cK.iPosX >  1)	CheckSubD(cK.iPosX-1, cK.iPosY+1, cK, cL);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubD(cK.iPosX+1, cK.iPosY+1, cK, cL);	// 左前方チェック
}

///////////////////////////////////// チェック：横
void	CBan::CheckYOKO(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1)	CheckSubS(cK.iPosX-1, cK.iPosY, cK, cL);	// 右チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubS(cK.iPosX+1, cK.iPosY, cK, cL);	// 左チェック
}

void	CBan::CheckYOKO2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1)	CheckSubE(cK.iPosX-1, cK.iPosY, cK, cL);	// 右チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubE(cK.iPosX+1, cK.iPosY, cK, cL);	// 左チェック
}

void	CBan::CheckYOKO3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1)	CheckSubF(cK.iPosX-1, cK.iPosY, cK, cL);	// 右チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubF(cK.iPosX+1, cK.iPosY, cK, cL);	// 左チェック
}

void	CBan::CheckYOKO4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1)	CheckSubD(cK.iPosX-1, cK.iPosY, cK, cL);	// 右チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubD(cK.iPosX+1, cK.iPosY, cK, cL);	// 左チェック
}

///////////////////////////////////// チェック：後方
void	CBan::CheckATO(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 1)	CheckSubS(cK.iPosX, cK.iPosY-1, cK, cL);	// 後方チェック
}

void	CBan::CheckATO2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 1)	CheckSubE(cK.iPosX, cK.iPosY-1, cK, cL);	// 後方チェック
}

void	CBan::CheckATO3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 1)	CheckSubF(cK.iPosX, cK.iPosY-1, cK, cL);	// 後方チェック
}

void	CBan::CheckATO4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 1)	CheckSubD(cK.iPosX, cK.iPosY-1, cK, cL);	// 後方チェック
}

///////////////////////////////////// チェック：斜め後方
void	CBan::CheckNATO(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 1)		return;		// 最上段まで来た。
	if (cK.iPosX >  1)	CheckSubS(cK.iPosX-1, cK.iPosY-1, cK, cL);	// 右後方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubS(cK.iPosX+1, cK.iPosY-1, cK, cL);	// 左後方チェック
}

void	CBan::CheckNATO2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 1)		return;		// 最上段まで来た。
	if (cK.iPosX >  1)	CheckSubE(cK.iPosX-1, cK.iPosY-1, cK, cL);	// 右後方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubE(cK.iPosX+1, cK.iPosY-1, cK, cL);	// 左後方チェック
}

void	CBan::CheckNATO3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 1)		return;		// 最上段まで来た。
	if (cK.iPosX >  1)	CheckSubF(cK.iPosX-1, cK.iPosY-1, cK, cL);	// 右後方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubF(cK.iPosX+1, cK.iPosY-1, cK, cL);	// 左後方チェック
}

void	CBan::CheckNATO4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 1)		return;		// 最上段まで来た。
	if (cK.iPosX >  1)	CheckSubD(cK.iPosX-1, cK.iPosY-1, cK, cL);	// 右後方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CheckSubD(cK.iPosX+1, cK.iPosY-1, cK, cL);	// 左後方チェック
}

///////////////////////////////////// チェック：縦横飛び
void	CBan::CheckTYT(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CheckSubS(cK.iPosX  , cK.iPosY+2, cK, cL);	// 前方チェック
	if (cK.iPosY >  2)	CheckSubS(cK.iPosX  , cK.iPosY-2, cK, cL);	// 後方チェック
	if (cK.iPosX < 11)	CheckSubS(cK.iPosX+2, cK.iPosY  , cK, cL);	// 左チェック
	if (cK.iPosX >  2)	CheckSubS(cK.iPosX-2, cK.iPosY  , cK, cL);	// 右チェック		※ 進行方向↓に向かって右のこと
}

void	CBan::CheckTYT2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CheckSubE(cK.iPosX  , cK.iPosY+2, cK, cL);	// 前方チェック
	if (cK.iPosY >  2)	CheckSubE(cK.iPosX  , cK.iPosY-2, cK, cL);	// 後方チェック
	if (cK.iPosX < 11)	CheckSubE(cK.iPosX+2, cK.iPosY  , cK, cL);	// 左チェック
	if (cK.iPosX >  2)	CheckSubE(cK.iPosX-2, cK.iPosY  , cK, cL);	// 右チェック		※ 進行方向↓に向かって右のこと
}

void	CBan::CheckTYT3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CheckSubF(cK.iPosX  , cK.iPosY+2, cK, cL);	// 前方チェック
	if (cK.iPosY >  2)	CheckSubF(cK.iPosX  , cK.iPosY-2, cK, cL);	// 後方チェック
	if (cK.iPosX < 11)	CheckSubF(cK.iPosX+2, cK.iPosY  , cK, cL);	// 左チェック
	if (cK.iPosX >  2)	CheckSubF(cK.iPosX-2, cK.iPosY  , cK, cL);	// 右チェック		※ 進行方向↓に向かって右のこと
}

void	CBan::CheckTYT4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CheckSubD(cK.iPosX  , cK.iPosY+2, cK, cL);	// 前方チェック
	if (cK.iPosY >  2)	CheckSubD(cK.iPosX  , cK.iPosY-2, cK, cL);	// 後方チェック
	if (cK.iPosX < 11)	CheckSubD(cK.iPosX+2, cK.iPosY  , cK, cL);	// 左チェック
	if (cK.iPosX >  2)	CheckSubD(cK.iPosX-2, cK.iPosY  , cK, cL);	// 右チェック		※ 進行方向↓に向かって右のこと
}

///////////////////////////////////// チェック：前方飛び
void	CBan::CheckZT(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CheckSubS(cK.iPosX, cK.iPosY+2, cK, cL);	// 前方チェック
}

void	CBan::CheckZT2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CheckSubE(cK.iPosX, cK.iPosY+2, cK, cL);	// 前方チェック
}

void	CBan::CheckZT3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CheckSubF(cK.iPosX, cK.iPosY+2, cK, cL);	// 前方チェック
}

void	CBan::CheckZT4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CheckSubD(cK.iPosX, cK.iPosY+2, cK, cL);	// 前方チェック
}

///////////////////////////////////// チェック：後方飛び
void	CBan::CheckKT(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2)	CheckSubS(cK.iPosX, cK.iPosY-2, cK, cL);	// 後方チェック
}

void	CBan::CheckKT2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2)	CheckSubE(cK.iPosX, cK.iPosY-2, cK, cL);	// 後方チェック
}

void	CBan::CheckKT3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2)	CheckSubF(cK.iPosX, cK.iPosY-2, cK, cL);	// 後方チェック
}

void	CBan::CheckKT4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2)	CheckSubD(cK.iPosX, cK.iPosY-2, cK, cL);	// 後方チェック
}

///////////////////////////////////// チェック：斜め前方飛び
void	CBan::CheckNZT(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11) {
		if (cK.iPosX < 11)	CheckSubS(cK.iPosX+2, cK.iPosY+2, cK, cL);		// 左チェック
		if (cK.iPosX >  2)	CheckSubS(cK.iPosX-2, cK.iPosY+2, cK, cL);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

void	CBan::CheckNZT2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11) {
		if (cK.iPosX < 11)	CheckSubE(cK.iPosX+2, cK.iPosY+2, cK, cL);		// 左チェック
		if (cK.iPosX >  2)	CheckSubE(cK.iPosX-2, cK.iPosY+2, cK, cL);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

void	CBan::CheckNZT3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11) {
		if (cK.iPosX < 11)	CheckSubF(cK.iPosX+2, cK.iPosY+2, cK, cL);		// 左チェック
		if (cK.iPosX >  2)	CheckSubF(cK.iPosX-2, cK.iPosY+2, cK, cL);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

void	CBan::CheckNZT4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11) {
		if (cK.iPosX < 11)	CheckSubD(cK.iPosX+2, cK.iPosY+2, cK, cL);		// 左チェック
		if (cK.iPosX >  2)	CheckSubD(cK.iPosX-2, cK.iPosY+2, cK, cL);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

///////////////////////////////////// チェック：斜め後方飛び
void	CBan::CheckNKT(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2) {
		if (cK.iPosX < 11)	CheckSubS(cK.iPosX+2, cK.iPosY-2, cK, cL);		// 左チェック
		if (cK.iPosX >  2)	CheckSubS(cK.iPosX-2, cK.iPosY-2, cK, cL);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

void	CBan::CheckNKT2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2) {
		if (cK.iPosX < 11)	CheckSubE(cK.iPosX+2, cK.iPosY-2, cK, cL);		// 左チェック
		if (cK.iPosX >  2)	CheckSubE(cK.iPosX-2, cK.iPosY-2, cK, cL);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

void	CBan::CheckNKT3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2) {
		if (cK.iPosX < 11)	CheckSubF(cK.iPosX+2, cK.iPosY-2, cK, cL);		// 左チェック
		if (cK.iPosX >  2)	CheckSubF(cK.iPosX-2, cK.iPosY-2, cK, cL);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

void	CBan::CheckNKT4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2) {
		if (cK.iPosX < 11)	CheckSubD(cK.iPosX+2, cK.iPosY-2, cK, cL);		// 左チェック
		if (cK.iPosX >  2)	CheckSubD(cK.iPosX-2, cK.iPosY-2, cK, cL);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

///////////////////////////////////// チェック：前方走り
void	CBan::CheckZB(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 前方チェック
	if (cK.iPosY < 12) {
		for (i = cK.iPosY + 1; i <= 12; i++)
			if (CheckSubRS(cK.iPosX, i, cK, cL))	break;
	}
}

void	CBan::CheckZB2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 前方チェック
	if (cK.iPosY < 12) {
		for (i = cK.iPosY + 1; i <= 12; i++)
			if (CheckSubRE(cK.iPosX, i, cK, cL))	break;
	}
}

void	CBan::CheckZB3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 前方チェック
	if (cK.iPosY < 12) {
		for (i = cK.iPosY + 1; i <= 12; i++)
			if (CheckSubRF(cK.iPosX, i, cK, cL))	break;
	}
}

void	CBan::CheckZB4(int iNo, RFCKOMALIST cL)	// ダミー
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 前方チェック
	if (cK.iPosY < 12) {
		for (i = cK.iPosY + 1; i <= 12; i++)
			if (CheckSubRD(cK.iPosX, i, cK, cL))	break;
	}
}

///////////////////////////////////// チェック：斜め前方走り
void	CBan::CheckNZB(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	if (cK.iPosY < 12) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY + 1, j = cK.iPosX + 1; i <= 12 && j <= 12; i++, j++)
				if (CheckSubRS(j, i, cK, cL))	break;
		}
		// 右チェック
		if (cK.iPosX > 1) {
			for (i = cK.iPosY + 1, j = cK.iPosX - 1; i <= 12 && j >= 1; i++, j--)
				if (CheckSubRS(j, i, cK, cL))	break;
		}
	}
}

void	CBan::CheckNZB2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	if (cK.iPosY < 12) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY + 1, j = cK.iPosX + 1; i <= 12 && j <= 12; i++, j++)
				if (CheckSubRE(j, i, cK, cL))	break;
		}
		// 右チェック
		if (cK.iPosX > 1) {
			for (i = cK.iPosY + 1, j = cK.iPosX - 1; i <= 12 && j >= 1; i++, j--)
				if (CheckSubRE(j, i, cK, cL))	break;
		}
	}
}

void	CBan::CheckNZB3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	if (cK.iPosY < 12) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY + 1, j = cK.iPosX + 1; i <= 12 && j <= 12; i++, j++)
				if (CheckSubRF(j, i, cK, cL))	break;
		}
		// 右チェック
		if (cK.iPosX > 1) {
			for (i = cK.iPosY + 1, j = cK.iPosX - 1; i <= 12 && j >= 1; i++, j--)
				if (CheckSubRF(j, i, cK, cL))	break;
		}
	}
}

void	CBan::CheckNZB4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	if (cK.iPosY < 12) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY + 1, j = cK.iPosX + 1; i <= 12 && j <= 12; i++, j++)
				if (CheckSubRD(j, i, cK, cL))	break;
		}
		// 右チェック
		if (cK.iPosX > 1) {
			for (i = cK.iPosY + 1, j = cK.iPosX - 1; i <= 12 && j >= 1; i++, j--)
				if (CheckSubRD(j, i, cK, cL))	break;
		}
	}
}

///////////////////////////////////// チェック：横走り
void	CBan::CheckYB(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 左チェック
	if (cK.iPosX < 12) {
		for (i = cK.iPosX + 1; i <= 12; i++)
			if (CheckSubRS(i, cK.iPosY, cK, cL))	break;
	}
	// 右チェック
	if (cK.iPosX > 1) {
		for (i = cK.iPosX - 1; i >= 1; i--)
			if (CheckSubRS(i, cK.iPosY, cK, cL))	break;
	}
}

void	CBan::CheckYB2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 左チェック
	if (cK.iPosX < 12) {
		for (i = cK.iPosX + 1; i <= 12; i++)
			if (CheckSubRE(i, cK.iPosY, cK, cL))	break;
	}
	// 右チェック
	if (cK.iPosX > 1) {
		for (i = cK.iPosX - 1; i >= 1; i--)
			if (CheckSubRE(i, cK.iPosY, cK, cL))	break;
	}
}

void	CBan::CheckYB3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 左チェック
	if (cK.iPosX < 12) {
		for (i = cK.iPosX + 1; i <= 12; i++)
			if (CheckSubRF(i, cK.iPosY, cK, cL))	break;
	}
	// 右チェック
	if (cK.iPosX > 1) {
		for (i = cK.iPosX - 1; i >= 1; i--)
			if (CheckSubRF(i, cK.iPosY, cK, cL))	break;
	}
}

void	CBan::CheckYB4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 左チェック
	if (cK.iPosX < 12) {
		for (i = cK.iPosX + 1; i <= 12; i++)
			if (CheckSubRD(i, cK.iPosY, cK, cL))	break;
	}
	// 右チェック
	if (cK.iPosX > 1) {
		for (i = cK.iPosX - 1; i >= 1; i--)
			if (CheckSubRD(i, cK.iPosY, cK, cL))	break;
	}
}

///////////////////////////////////// チェック：後方走り
void	CBan::CheckKB(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 後方チェック
	if (cK.iPosY > 1) {
		for (i = cK.iPosY - 1; i >= 1; i--)
			if (CheckSubRS(cK.iPosX, i, cK, cL))	break;
	}
}

void	CBan::CheckKB2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 後方チェック
	if (cK.iPosY > 1) {
		for (i = cK.iPosY - 1; i >= 1; i--)
			if (CheckSubRE(cK.iPosX, i, cK, cL))	break;
	}
}

void	CBan::CheckKB3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 後方チェック
	if (cK.iPosY > 1) {
		for (i = cK.iPosY - 1; i >= 1; i--)
			if (CheckSubRF(cK.iPosX, i, cK, cL))	break;
	}
}

void	CBan::CheckKB4(int iNo, RFCKOMALIST cL)	// 
{
	RFKBASE	cK = GetKoma(iNo);
	int		i;

	// 後方チェック
	if (cK.iPosY > 1) {
		for (i = cK.iPosY - 1; i >= 1; i--)
			if (CheckSubRD(cK.iPosX, i, cK, cL))	break;
	}
}

///////////////////////////////////// チェック：斜め後方走り
void	CBan::CheckNKB(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	if (cK.iPosY > 1) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY - 1, j = cK.iPosX + 1; i >= 1 && j <= 12; i--, j++)
				if (CheckSubRS(j, i, cK, cL))	break;
		}
		// 右チェック
		if (cK.iPosX > 1) {
			for (i = cK.iPosY - 1, j = cK.iPosX - 1; i >= 1 && j >= 1; i--, j--)
				if (CheckSubRS(j, i, cK, cL))	break;
		}
	}
}

void	CBan::CheckNKB2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	if (cK.iPosY > 1) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY - 1, j = cK.iPosX + 1; i >= 1 && j <= 12; i--, j++)
				if (CheckSubRE(j, i, cK, cL))	break;
		}
		// 右チェック
		if (cK.iPosX > 1) {
			for (i = cK.iPosY - 1, j = cK.iPosX - 1; i >= 1 && j >= 1; i--, j--)
				if (CheckSubRE(j, i, cK, cL))	break;
		}
	}
}

void	CBan::CheckNKB3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	if (cK.iPosY > 1) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY - 1, j = cK.iPosX + 1; i >= 1 && j <= 12; i--, j++)
				if (CheckSubRF(j, i, cK, cL))	break;
		}
		// 右チェック
		if (cK.iPosX > 1) {
			for (i = cK.iPosY - 1, j = cK.iPosX - 1; i >= 1 && j >= 1; i--, j--)
				if (CheckSubRF(j, i, cK, cL))	break;
		}
	}
}

void	CBan::CheckNKB4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	if (cK.iPosY > 1) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY - 1, j = cK.iPosX + 1; i >= 1 && j <= 12; i--, j++)
				if (CheckSubRD(j, i, cK, cL))	break;
		}
		// 右チェック
		if (cK.iPosX > 1) {
			for (i = cK.iPosY - 1, j = cK.iPosX - 1; i >= 1 && j >= 1; i--, j--)
				if (CheckSubRD(j, i, cK, cL))	break;
		}
	}
}

///////////////////////////////////// チェック：獅子
void	CBan::CheckSISI(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	for (i = cK.iPosY - 2; i <= cK.iPosY + 2 && i <= 12; i++) {
		if (i >= 1) {
			for (j = cK.iPosX - 2; j <= cK.iPosX + 2 && j <= 12; j++) {
				if (j >= 1 && !(j == cK.iPosX && i == cK.iPosY))	CheckSubS(j, i, cK, cL);
			}
		}
	}
}

void	CBan::CheckSISI2(int iNo, RFCKOMALIST cL)	// 取れる駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	for (i = cK.iPosY - 2; i <= cK.iPosY + 2 && i <= 12; i++) {
		if (i >= 1) {
			for (j = cK.iPosX - 2; j <= cK.iPosX + 2 && j <= 12; j++) {
				if (j >= 1 && !(j == cK.iPosX && i == cK.iPosY))	CheckSubE(j, i, cK, cL);
			}
		}
	}
}

void	CBan::CheckSISI3(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	for (i = cK.iPosY - 2; i <= cK.iPosY + 2 && i <= 12; i++) {
		if (i >= 1) {
			for (j = cK.iPosX - 2; j <= cK.iPosX + 2 && j <= 12; j++) {
				if (j >= 1 && !(j == cK.iPosX && i == cK.iPosY))	CheckSubF(j, i, cK, cL);
			}
		}
	}
}

void	CBan::CheckSISI4(int iNo, RFCKOMALIST cL)	// 味方駒
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	for (i = cK.iPosY - 2; i <= cK.iPosY + 2 && i <= 12; i++) {
		if (i >= 1) {
			for (j = cK.iPosX - 2; j <= cK.iPosX + 2 && j <= 12; j++) {
				if (j >= 1 && !(j == cK.iPosX && i == cK.iPosY))	CheckSubD(j, i, cK, cL);
			}
		}
	}
}

///////////////////////////////////// チェック：右前・左後
void	CBan::CheckRS(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1 && cK.iPosY < 12)	CheckSubS(cK.iPosX-1, cK.iPosY+1, cK, cL);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12 && cK.iPosY >  1)	CheckSubS(cK.iPosX+1, cK.iPosY-1, cK, cL);	// 左後方チェック
}

void	CBan::CheckRS2(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1 && cK.iPosY < 12)	CheckSubE(cK.iPosX-1, cK.iPosY+1, cK, cL);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12 && cK.iPosY >  1)	CheckSubE(cK.iPosX+1, cK.iPosY-1, cK, cL);	// 左後方チェック
}

///////////////////////////////////// チェック：左前・右後
void	CBan::CheckLS(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX < 12 && cK.iPosY < 12)	CheckSubS(cK.iPosX+1, cK.iPosY+1, cK, cL);	// 左前方チェック
	if (cK.iPosX >  1 && cK.iPosY >  1)	CheckSubS(cK.iPosX-1, cK.iPosY-1, cK, cL);	// 右後方チェック		※ 進行方向↓に向かって右のこと
}

void	CBan::CheckLS2(int iNo, RFCKOMALIST cL)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX < 12 && cK.iPosY < 12)	CheckSubE(cK.iPosX+1, cK.iPosY+1, cK, cL);	// 左前方チェック
	if (cK.iPosX >  1 && cK.iPosY >  1)	CheckSubE(cK.iPosX-1, cK.iPosY-1, cK, cL);	// 右後方チェック		※ 進行方向↓に向かって右のこと
}

///////////////////////////////////// 居食い可能かどうか判定
int		CBan::CheckIgui(int iIgui, int iEsa)
{
	int	iType, iDX, iDY;

	iType = GetType(iIgui);				// 駒種類
	iDX = GetX(iEsa) - GetX(iIgui);		// 食う駒の相対位置
	iDY = GetY(iEsa) - GetY(iIgui);		// 食う駒の相対位置

	switch (LOBYTE(iType)) {
		case _KM_SHISHI : // ******** 獅子
		case _KM_NARIKI :
			if (absolute(iDX) <= 1 && absolute(iDY) <= 1)	return 1;
			break;
		case _KM_KAKUOH : // ******** 角鷹
			if (!iDX) {
				if (iType & KM_PLAY)	if (iDY == -1)	return 2;
				else					if (iDY ==  1)	return 2;
			}
			break;
		case _KM_HIJU   : // ******** 飛鷲
			if (iDX == -1) {
				if (iType & KM_PLAY)	if (iDY == -1)	return 3;
				else					if (iDY ==  1)	return 3;
			} else if (iDX == 1) {
				if (iType & KM_PLAY)	if (iDY == -1)	return 4;
				else					if (iDY ==  1)	return 4;
			}
			break;
	}

	return 0;
}

///////////////////////////////////// 取り合いの簡易損得判定

#if 0

//  ０以上：ＡＩの利きが多い
//  ０以下：プレイヤーの利きが多い
int		CBan::ScrambleCheck(int iNo)		// 利きの数
{
	if (!LAD(iNo))	return 0;	// 駒存在せず

	return (CountKiki(KEN_AI1  , iNo)+CountKiki(KEN_AI3  , iNo))
		 - (CountKiki(KEN_PLAY1, iNo)+CountKiki(KEN_PLAY3, iNo));
}


//  ０以上：ＡＩの駒価値が多い＝取り合いではプレイヤーが有利
//  ０以下：プレイヤーの駒価値が多い＝取り合いではＡＩが有利
int		CBan::ScrambleAppraise(int iNo)		// 駒の損得
{
	int		iAK[96], iAKC, iAP = 0, iAMax = 0, iAMin = LONG_MAX;
	int		iPK[96], iPKC, iPP = 0, iPMax = 0, iPMin = LONG_MAX;
	int		i, iType, iMaxKoma;

	if (!LAD(iNo))	return 0;	// 駒存在せず

	// ****** ＡＩ側
	iAKC = EnumKiki(KEN_AI1, iNo, iAK);
	for (i = 0; i < iAKC; i++)
		iAP += GetPrice(iAK[i]);
	iAKC = EnumKiki(KEN_AI3, iNo, iAK);
	for (i = 0; i < iAKC; i++)
		iAP += GetPrice(iAK[i]);

	// ****** プレイヤー側
	iPKC = EnumKiki(KEN_PLAY1, iNo, iPK);
	for (i = 0; i < iPKC; i++)
		iPP += GetPrice(iPK[i]);
	iPKC = EnumKiki(KEN_PLAY3, iNo, iPK);
	for (i = 0; i < iPKC; i++)
		iPP += GetPrice(iPK[i]);

	return (iAP-iPP)/10;
}
#endif



//１．取りに行く駒を決める（価値の小さいほうが先）
//２．取って利き更新
//３．直接利きの駒がなくなるまで繰り返し

int	CBan::LAGSub_A(int iX, int iY, int iLAG)	// ＡＩ駒移動
{
	int			i, iPrice, iTarget, iMin, iMinIndex;
	int			iAK[96], iAKC;
	CKomaList	cMove(2);

	// 手筋選択
	iAKC = EnumKiki(KEN_AI1, iX, iY, iAK);
	if (!iAKC)	return iLAG;		// 利き無しなら戻る
	for (i = 0, iMin = MAX_VALUE, iMinIndex = 0; i < iAKC; i++) {
		iPrice = GetPrice(iAK[i]);
		if (iPrice < iMin)	iMin = iPrice, iMinIndex = i;
	}

	// 得点加算
	iTarget = GetNo(iX, iY);
	if (iTarget)	iLAG += GetPrice(iTarget);

	// 駒移動
	cMove.AddData(&GetKoma(iAK[iMinIndex]));
	cMove.AddData(iX, iY);
	MoveAndPush(&cMove);

//if (!cMove.GetData(0)->iNo) {	// 駒が無い
//	BanOut();
//	KikiOut(iAK[iMinIndex]);
//}

	// 再帰
	iLAG = LAGSub_P(iX, iY, iLAG);	// プレイヤー側へ

	// 戻る
	Pop();

	return iLAG;
}

int	CBan::LAGSub_P(int iX, int iY, int iLAG)	// プレイヤー駒移動
{
	int			i, iPrice, iTarget, iMin, iMinIndex;
	int			iPK[96], iPKC;
	CKomaList	cMove(2);

	// 手筋選択
	iPKC = EnumKiki(KEN_PLAY1, iX, iY, iPK);
	if (!iPKC)	return iLAG;		// 利き無しなら戻る
	for (i = 0, iMin = MAX_VALUE, iMinIndex = 0; i < iPKC; i++) {
		iPrice = GetPrice(iPK[i]);
		if (iPrice < iMin)	iMin = iPrice, iMinIndex = i;
	}

	// 得点減算
	iTarget = GetNo(iX, iY);
	if (iTarget)	iLAG -= GetPrice(iTarget);

	// 駒移動
	cMove.AddData(&GetKoma(iPK[iMinIndex]));
	cMove.AddData(iX, iY);
	MoveAndPush(&cMove);

//if (!cMove.GetData(0)->iNo) {	// 駒が無い
//	BanOut();
//	KikiOut(iPK[iMinIndex]);
//}

	// 再帰
	iLAG = LAGSub_A(iX, iY, iLAG);	// ＡＩ側へ

	// 戻る
	Pop();

	return iLAG;
}

int		CBan::LAG(int iNo)				// 位置の損得価値
{
	BOOL	fUpdate;
	int		i, iVal, iX, iY;
	ULONG	*lpKiki, *lpWork;

	// *************** 利きチェック
	if (LAD(!iNo))	return 0;	// 駒存在しない
	iX = GetX(iNo);
	iY = GetY(iNo);
	if (!CheckKiki(KEN_AI1, iX, iY) || !CheckKiki(KEN_PLAY1, iX, iY))	return 0;	// 利きなし

	// *************** 更新チェック
	fUpdate = FALSE;
	for (i = 0; i < 4; i++) {
		lpKiki = &iKomaKiki[i][iX][iY][0];
		lpWork = &iKikiWork[i][iX][iY][0];
		if (lpKiki[0] != lpWork[0] || lpKiki[1] != lpWork[1]
		||  lpKiki[2] != lpWork[2] || lpKiki[3] != lpWork[3]) {
			fUpdate = TRUE;
			break;
		}
	}
	if (!fUpdate) {
//		OutputDebugString("LAG:Skip!\n");
		return iPriceWork[iY][iX];			// 更新不要なら前の値を返す
	}

	// *************** 計算
	if (GetType(iNo) & KM_PLAY) {
		iVal = LAGSub_A(iX, iY, 0);		// その位置にプレイヤー駒があるならＡＩから
	} else {
		iVal = LAGSub_P(iX, iY, 0);		// その位置にＡＩ駒があるならプレイヤーから
	}

	// *************** 更新情報セット
	for (i = 0; i < 4; i++) {
		lpKiki = iKomaKiki[i][iX][iY];
		lpWork = iKikiWork[i][iX][iY];
		lpWork[0] = lpKiki[0];
		lpWork[1] = lpKiki[1];
		lpWork[2] = lpKiki[2];
		lpWork[3] = lpKiki[3];
	}
	iPriceWork[iY][iX] = iVal;

	return iVal;
}

int		CBan::LAG(int iX, int iY, BOOL fSide)		// 位置の損得価値（表示用） ※更新チェック無し
{
//	BOOL	fUpdate;
//	int		i;
	int		iVal;
//	ULONG	*lpKiki, *lpWork;

	// *************** 利きチェック
	if (!CheckKiki(KEN_AI1, iX, iY) || !CheckKiki(KEN_PLAY1, iX, iY))	return 0;

//	// *************** 更新チェック
//	fUpdate = FALSE;
//	for (i = 0; i < 4; i++) {
//		lpKiki = &iKomaKiki[i][iX][iY][0];
//		lpWork = &iKikiWork[i][iX][iY][0];
//		if (lpKiki[0] != lpWork[0] || lpKiki[1] != lpWork[1]
//		||  lpKiki[2] != lpWork[2] || lpKiki[3] != lpWork[3]) {
//			fUpdate = TRUE;
//			break;
//		}
//	}
//	if (!fUpdate) {
//		OutputDebugString("LAG:Skip!\n");
//		return iPriceWork[iY][iX];			// 更新不要なら前の値を返す
//	}

	// *************** 計算
	if (GetNo(iX, iY)) {
		if (fSide) {
			if (GetType(iX, iY) & KM_PLAY)	iVal = 0;
			else							iVal = LAGSub_P(iX, iY, 0);
		} else {
			if (GetType(iX, iY) & KM_PLAY)	iVal = LAGSub_A(iX, iY, 0);
			else							iVal = 0;
		}
	} else {
		if (fSide) {
			iVal = LAGSub_P(iX, iY, 0);
		} else {
			iVal = LAGSub_A(iX, iY, 0);
		}
	}

//	// *************** 更新情報セット
//	for (i = 0; i < 4; i++) {
//		lpKiki = iKomaKiki[i][iX][iY];
//		lpWork = iKikiWork[i][iX][iY];
//		lpWork[0] = lpKiki[0];
//		lpWork[1] = lpKiki[1];
//		lpWork[2] = lpKiki[2];
//		lpWork[3] = lpKiki[3];
//	}
//	iPriceWork[iY][iX] = iVal;

	return iVal;
}

///////////////////////////////////// 間接利きチェック
// 間接利き付けている駒番号を返す
int		CBan::CheckIndirectKiki(int iKoma, int iGuard)
{
	int		i, iKikiNo, iKX, iKY;
	ULONG	*lpAK1, *lpAK2, *lpPK1, *lpPK2;

	iKikiNo = 0;

	// ***************** 利き駒番号求める
	lpAK1 = GetKiki(KEN_AI3  , iKoma );		// チェック駒への間接利き(ＡＩ)
	lpAK2 = GetKiki(KEN_AI1  , iGuard);		// あいだの駒への直接利き(ＡＩ)
	lpPK1 = GetKiki(KEN_PLAY3, iKoma );		// チェック駒への間接利き(プレイヤー)
	lpPK2 = GetKiki(KEN_PLAY1, iGuard);		// あいだの駒への直接利き(プレイヤー)
	if ((lpAK1[0]&lpAK2[0]) || (lpAK1[1]&lpAK2[1]))	{
		if (lpAK1[0] &= lpAK2[0])	for (i =  0; !(lpAK1[0] & 0x01); i++)	lpAK1[0] >>= 1;
		if (lpAK1[1] &= lpAK2[1])	for (i = 32; !(lpAK1[1] & 0x01); i++)	lpAK1[1] >>= 1;
		iKikiNo = i + KA_FU1;
	} else if ((lpPK1[0]&lpPK2[0]) || (lpPK1[1]&lpPK2[1]))	{
		if (lpPK1[0] &= lpPK2[0])	for (i =  0; !(lpPK1[0] & 0x01); i++)	lpPK1[0] >>= 1;
		if (lpPK1[1] &= lpPK2[1])	for (i = 32; !(lpPK1[1] & 0x01); i++)	lpPK1[1] >>= 1;
		iKikiNo = i + KP_FU1;
	}
	if (!iKikiNo)	return 0;

	// ***************** 同一線上に並んでいるかチェック
	// ---- 縦並びチェック
	if (GetX(iKoma) == GetX(iGuard)) {
		if (GetX(iKoma) != GetX(iKikiNo))	return 0;
		else								return iKikiNo;
	}
	// ---- 横並びチェック
	if (GetY(iKoma) == GetY(iGuard)) {
		if (GetY(iKoma) != GetY(iKikiNo))	return 0;
		else								return iKikiNo;
	}
	// ---- 斜めチェック
	iKX = GetX(iKoma);
	if (iKX > GetX(iGuard)) {	if (iKX < GetX(iKikiNo)) return 0;	}
	else					{	if (iKX > GetX(iKikiNo)) return 0;	}
	iKY = GetY(iKoma);
	if (iKY > GetY(iGuard)) {	if (iKY < GetY(iKikiNo)) return 0;	}
	else					{	if (iKY > GetY(iKikiNo)) return 0;	}

	return iKikiNo;
}

///////////////////////////////////// 利き付けリストアップ
// Targetの位置にMoverを仮置きして向きを入れ替え、移動範囲をリストアップする。
// 仮置きを戻し、移動範囲リスト中にMoverの利きがあれば抜き出してリストに追加する。
// 最後にリストのデータ数を返す。
//
int		CBan::Kikitsuke(int iMover, int iX, int iY, LPCKOMALIST lpList)
{
	CKomaList	cScope, cPly;
	LPKBASE		lpMasu;
	int			i, iGKMode, iMaskIndex;
	ULONG		*lpKiki1, iBitMask;

	cPly.AddData(&GetKoma(iMover));			// 移動元
	cPly.AddData(iX, iY);					// 移動先

	MoveAndPush2(&cPly);					// 仮移動
	if (GetType(iMover) & KM_PLAY) {
		ListUpSub(KLUS_SCOPE, iMover, FALSE, &cScope);	// プレイヤー側ならＡＩ側の向きで
		iGKMode = KEN_PLAY1;
	} else {
		ListUpSub(KLUS_SCOPE, iMover, TRUE , &cScope);	// ＡＩ側ならプレイヤー側の向きで
		iGKMode = KEN_AI1;
	}
	Pop(FALSE);								// 戻す

	iBitMask   = GetMask(iMover);
	iMaskIndex = GetIndex(iMover);
	for (i = 0; i < cScope.GetCount(); i++) {
		lpMasu = cScope.GetData(i);
		lpKiki1 = GetKiki(iGKMode, lpMasu->iPosX, lpMasu->iPosY);
		if (lpKiki1[iMaskIndex] & iBitMask)	lpList->AddData(lpMasu);	// 自分の利きがあるならリストに追加
	}

	return lpList->GetCount();
}

///////////////////////////////////// 利き関連処理
BOOL	CBan::UpdateKikiAll()				// 利き情報全体更新
{
	int	i,j,k;

	// ********** 初期化
	for (i = 0; i < 4; i++) {
		for (j = 0; j < 16; j++) {
			for (k = 0; k < 16; k++) {
				iKomaKiki[i][j][k][0] = iKomaKiki[i][j][k][1] = iKomaKiki[i][j][k][2] = iKomaKiki[i][j][k][3] = 0;
				iKikiWork[i][j][k][0] = iKikiWork[i][j][k][1] = iKikiWork[i][j][k][2] = iKikiWork[i][j][k][3] = 0;
			}
		}
	}

	// ********** 全情報更新
	for (i = KA_FU1; i <= KP_SHOU; i++) {
		if (!LAD(i))	continue;	// 存在せず
		TRY(SetKiki(i));
	}

	return TRUE;
}

BOOL	CBan::SetKiki(int iNo)			// 利き情報設定
{
	int		iUpdate;
	ULONG	iBits, iOrMask;

	// ********** 設定
	iOrMask = MaskGen(iNo);			// OR マスク
	iUpdate = IndexGen(iNo);
	if (GetType(iNo) & KM_PLAY)	iBits = iMask[1][LOBYTE(GetType(iNo))];		// プレイヤー側
	else						iBits = iMask[0][LOBYTE(GetType(iNo))];		// ＡＩ側
	if (iBits & KSA_MAE	)	SKikiMAE (iNo, iUpdate, iOrMask);		// 前方
	if (iBits & KSA_NMAE)	SKikiNMAE(iNo, iUpdate, iOrMask);		// 斜め前方
	if (iBits & KSA_YOKO)	SKikiYOKO(iNo, iUpdate, iOrMask);		// 横
	if (iBits & KSA_ATO	)	SKikiATO (iNo, iUpdate, iOrMask);		// 後方
	if (iBits & KSA_NATO)	SKikiNATO(iNo, iUpdate, iOrMask);		// 斜め後方
	if (iBits & KSA_TYT	)	SKikiTYT (iNo, iUpdate, iOrMask);		// 縦横飛び
	if (iBits & KSA_ZT	)	SKikiZT  (iNo, iUpdate, iOrMask);		// 前方飛び
	if (iBits & KSA_KT	)	SKikiKT  (iNo, iUpdate, iOrMask);		// 後方飛び
	if (iBits & KSA_NZT	)	SKikiNZT (iNo, iUpdate, iOrMask);		// 斜め前方飛び
	if (iBits & KSA_NKT	)	SKikiNKT (iNo, iUpdate, iOrMask);		// 斜め後方飛び
	if (iBits & KSA_ZB	)	SKikiZB  (iNo, iUpdate, iOrMask);		// 前方走り
	if (iBits & KSA_NZB	)	SKikiNZB (iNo, iUpdate, iOrMask);		// 斜め前方走り
	if (iBits & KSA_YB	)	SKikiYB  (iNo, iUpdate, iOrMask);		// 横走り
	if (iBits & KSA_KB	)	SKikiKB  (iNo, iUpdate, iOrMask);		// 後方走り
	if (iBits & KSA_NKB	)	SKikiNKB (iNo, iUpdate, iOrMask);		// 斜め後方走り
	if (iBits & KSA_SISI)	SKikiSISI(iNo, iUpdate, iOrMask);		// 獅子

//if (iNo == KP_UMA1) {
//	OutputDebugString2("KP_UMA1 SetKiki:%d\n", GetDebugCount(0));
//
//	if (GetDebugCount(0) == 0) {
//		BanOut();
//		KikiOut(iNo);
//	}
//
//	AddDebugCount(0);
//}

	return TRUE;
}

BOOL	CBan::ClearKiki(int iNo)		// 利き情報消去
{
	int		iUpdate;
	ULONG	iBits, iOrMask;

	// ********** 消去
	iOrMask = MaskGen(iNo);		// マスク
	iUpdate = IndexGen(iNo);
	if (GetType(iNo) & KM_PLAY)	iBits = iMask[1][LOBYTE(GetType(iNo))];		// プレイヤー側
	else						iBits = iMask[0][LOBYTE(GetType(iNo))];		// ＡＩ側
	if (iBits & KSA_MAE	)	CKikiMAE (iNo, iUpdate, iOrMask);		// 前方
	if (iBits & KSA_NMAE)	CKikiNMAE(iNo, iUpdate, iOrMask);		// 斜め前方
	if (iBits & KSA_YOKO)	CKikiYOKO(iNo, iUpdate, iOrMask);		// 横
	if (iBits & KSA_ATO	)	CKikiATO (iNo, iUpdate, iOrMask);		// 後方
	if (iBits & KSA_NATO)	CKikiNATO(iNo, iUpdate, iOrMask);		// 斜め後方
	if (iBits & KSA_TYT	)	CKikiTYT (iNo, iUpdate, iOrMask);		// 縦横飛び
	if (iBits & KSA_ZT	)	CKikiZT  (iNo, iUpdate, iOrMask);		// 前方飛び
	if (iBits & KSA_KT	)	CKikiKT  (iNo, iUpdate, iOrMask);		// 後方飛び
	if (iBits & KSA_NZT	)	CKikiNZT (iNo, iUpdate, iOrMask);		// 斜め前方飛び
	if (iBits & KSA_NKT	)	CKikiNKT (iNo, iUpdate, iOrMask);		// 斜め後方飛び
	if (iBits & KSA_ZB	)	CKikiZB  (iNo, iUpdate, iOrMask);		// 前方走り
	if (iBits & KSA_NZB	)	CKikiNZB (iNo, iUpdate, iOrMask);		// 斜め前方走り
	if (iBits & KSA_YB	)	CKikiYB  (iNo, iUpdate, iOrMask);		// 横走り
	if (iBits & KSA_KB	)	CKikiKB  (iNo, iUpdate, iOrMask);		// 後方走り
	if (iBits & KSA_NKB	)	CKikiNKB (iNo, iUpdate, iOrMask);		// 斜め後方走り
	if (iBits & KSA_SISI)	CKikiSISI(iNo, iUpdate, iOrMask);		// 獅子

//if (iNo == KP_UMA1) {
//	OutputDebugString2("KP_UMA1 ClearKiki:%d\n", GetDebugCount(1));
//
//	if (GetDebugCount(1) == 0) {
//		BanOut();
//		KikiOut(iNo);
//	}
//
//	AddDebugCount(1);
//}

if (KikiDBG(iNo)) {
	OutputDebugString("KikiError\n");
	KikiOut(iNo);
}

	return TRUE;
}

ULONG*	CBan::GetKiki(int iMode, int iNo)			// 利きデータアドレス取得
{
	switch (iMode) {
		case KEN_AI1	: return &iKomaKiki[0][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0];
		case KEN_PLAY1	: return &iKomaKiki[0][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2];
		case KEN_AI2	: return &iKomaKiki[1][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0];
		case KEN_PLAY2	: return &iKomaKiki[1][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2];
		case KEN_AI3	: return &iKomaKiki[2][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0];
		case KEN_PLAY3	: return &iKomaKiki[2][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2];
		case KEN_AI4	: return &iKomaKiki[3][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0];
		case KEN_PLAY4	: return &iKomaKiki[3][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2];
		default			: return &iKomaKiki[0][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0];
	}

	return NULL;
}

ULONG*	CBan::GetKiki(int iMode, int iX, int iY)	// 利きデータアドレス取得
{
	switch (iMode) {
		case KEN_AI1	: return &iKomaKiki[0][iY][iX][0];
		case KEN_PLAY1	: return &iKomaKiki[0][iY][iX][2];
		case KEN_AI2	: return &iKomaKiki[1][iY][iX][0];
		case KEN_PLAY2	: return &iKomaKiki[1][iY][iX][2];
		case KEN_AI3	: return &iKomaKiki[2][iY][iX][0];
		case KEN_PLAY3	: return &iKomaKiki[2][iY][iX][2];
		case KEN_AI4	: return &iKomaKiki[3][iY][iX][0];
		case KEN_PLAY4	: return &iKomaKiki[3][iY][iX][2];
		default			: return &iKomaKiki[0][iY][iX][0];
	}

	return NULL;
}

BOOL	CBan::CheckKiki(int iMode, int iNo)			// 利きチェック
{
	ULONG	*lpKiki = GetKiki(iMode, iNo);
	return (lpKiki[0] || lpKiki[1])	? TRUE : FALSE;
}

BOOL	CBan::CheckKiki(int iMode, int iX, int iY)	// 利きチェック
{
	ULONG	*lpKiki = GetKiki(iMode, iX, iY);
	return (lpKiki[0] || lpKiki[1])	? TRUE : FALSE;
}

///////////////////////////////////// 利き駒番号リストアップ
int		CBan::EnumKiki(int iMode, int iNo, int *iBuff)
{
	int		i, iKNo, iCount = 0;
	ULONG	iAnd, *iBits;

	switch (iMode) {
		case KEN_AI1	: iBits = &iKomaKiki[0][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0], iKNo = KA_FU1;	break;
		case KEN_PLAY1	: iBits = &iKomaKiki[0][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2], iKNo = KP_FU1;	break;
		case KEN_AI2	: iBits = &iKomaKiki[1][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0], iKNo = KA_FU1;	break;
		case KEN_PLAY2	: iBits = &iKomaKiki[1][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2], iKNo = KP_FU1;	break;
		case KEN_AI3	: iBits = &iKomaKiki[2][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0], iKNo = KA_FU1;	break;
		case KEN_PLAY3	: iBits = &iKomaKiki[2][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2], iKNo = KP_FU1;	break;
		case KEN_AI4	: iBits = &iKomaKiki[3][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0], iKNo = KA_FU1;	break;
		case KEN_PLAY4	: iBits = &iKomaKiki[3][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2], iKNo = KP_FU1;	break;
		default			: *iBuff = -1; return 0;	// 利き無し！
	}

	if (!iBits[0] && !iBits[1]) {
		*iBuff = -1;			// おわり
		return 0;				// 利き無し！
	}

	for (i = 0, iAnd = 1; i <= 31; i++, iAnd <<= 1, iKNo++) {	// 歩兵１～竪行２
		if (iBits[0] & iAnd) {
			*iBuff++ = iKNo;
			iCount++;
		}
	}
	for (i = 0, iAnd = 1; i <= 14; i++, iAnd <<= 1, iKNo++) {	// 角行１～王将
		if (iBits[1] & iAnd) {
			*iBuff++ = iKNo;
			iCount++;
		}
	}

	*iBuff = -1;	// おわり

	return iCount;
}

int		CBan::EnumKiki(int iMode, int iX, int iY, int *iBuff)
{
	int		i, iKNo, iCount = 0;
	ULONG	iAnd, *iBits;

	switch (iMode) {
		case KEN_AI1	: iBits = &iKomaKiki[0][iY][iX][0], iKNo = KA_FU1;	break;
		case KEN_PLAY1	: iBits = &iKomaKiki[0][iY][iX][2], iKNo = KP_FU1;	break;
		case KEN_AI2	: iBits = &iKomaKiki[1][iY][iX][0], iKNo = KA_FU1;	break;
		case KEN_PLAY2	: iBits = &iKomaKiki[1][iY][iX][2], iKNo = KP_FU1;	break;
		case KEN_AI3	: iBits = &iKomaKiki[2][iY][iX][0], iKNo = KA_FU1;	break;
		case KEN_PLAY3	: iBits = &iKomaKiki[2][iY][iX][2], iKNo = KP_FU1;	break;
		case KEN_AI4	: iBits = &iKomaKiki[3][iY][iX][0], iKNo = KA_FU1;	break;
		case KEN_PLAY4	: iBits = &iKomaKiki[3][iY][iX][2], iKNo = KP_FU1;	break;
		default			: *iBuff = -1; return 0;	// 利き無し！
	}

	if (!iBits[0] && !iBits[1]) {
		*iBuff = -1;			// おわり
		return 0;				// 利き無し！
	}

	for (i = 0, iAnd = 1; i <= 31; i++, iAnd <<= 1, iKNo++) {		// 歩兵１～竪行２
		if (iBits[0] & iAnd) {
			*iBuff++ = iKNo;
			iCount++;
		}
	}
	for (i = 0, iAnd = 1; i <= 14; i++, iAnd <<= 1, iKNo++) {		// 角行１～王将
		if (iBits[1] & iAnd) {
			*iBuff++ = iKNo;
			iCount++;
		}
	}

	*iBuff = -1;	// おわり

	return iCount;
}

// 利きを数えるだけ
int		CBan::CountKiki(int iMode, int iNo)
{
	int		i, iCount = 0;;
	ULONG	iAnd, *iBits;

	switch (iMode) {
		case KEN_AI1	: iBits = &iKomaKiki[0][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0];	break;
		case KEN_PLAY1	: iBits = &iKomaKiki[0][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2];	break;
		case KEN_AI2	: iBits = &iKomaKiki[1][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0];	break;
		case KEN_PLAY2	: iBits = &iKomaKiki[1][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2];	break;
		case KEN_AI3	: iBits = &iKomaKiki[2][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0];	break;
		case KEN_PLAY3	: iBits = &iKomaKiki[2][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2];	break;
		case KEN_AI4	: iBits = &iKomaKiki[3][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][0];	break;
		case KEN_PLAY4	: iBits = &iKomaKiki[3][sKomaTable[iNo].iPosY][sKomaTable[iNo].iPosX][2];	break;
		default			: return 0;		// 利き無し！
	}

	if (!iBits[0] && !iBits[1])		return 0;				// 利き無し！

	for (i = 0, iAnd = 1; i <= 31; i++, iAnd <<= 1)				// 歩兵１～竪行２
		if (iBits[0] & iAnd)	iCount++;
	for (i = 0, iAnd = 1; i <= 14; i++, iAnd <<= 1)				// 角行１～王将
		if (iBits[1] & iAnd)	iCount++;

	return iCount;
}

// 利きを数えるだけ
int		CBan::CountKiki(int iMode, int iX, int iY)
{
	int		i, iCount = 0;;
	ULONG	iAnd, *iBits;

	switch (iMode) {
		case KEN_AI1	: iBits = &iKomaKiki[0][iY][iX][0];	break;
		case KEN_PLAY1	: iBits = &iKomaKiki[0][iY][iX][2];	break;
		case KEN_AI2	: iBits = &iKomaKiki[1][iY][iX][0];	break;
		case KEN_PLAY2	: iBits = &iKomaKiki[1][iY][iX][2];	break;
		case KEN_AI3	: iBits = &iKomaKiki[2][iY][iX][0];	break;
		case KEN_PLAY3	: iBits = &iKomaKiki[2][iY][iX][2];	break;
		case KEN_AI4	: iBits = &iKomaKiki[3][iY][iX][0];	break;
		case KEN_PLAY4	: iBits = &iKomaKiki[3][iY][iX][2];	break;
		default			: return 0;		// 利き無し！
	}

	if (!iBits[0] && !iBits[1])		return 0;				// 利き無し！

	for (i = 0, iAnd = 1; i <= 31; i++, iAnd <<= 1)				// 歩兵１～竪行２
		if (iBits[0] & iAnd)	iCount++;
	for (i = 0, iAnd = 1; i <= 14; i++, iAnd <<= 1)				// 角行１～王将
		if (iBits[1] & iAnd)	iCount++;

	return iCount;
}

///////////////////////////////////// 利き設定用サブ

//********************************* 利き設定サブ
void	CBan::SKikiSub(int iX, int iY, RFKBASE cK, int iIndex, ULONG iBitMask)
{
	int		iTarget, iType;

	iType = GetType(iX, iY);
	if (iType == KM_NULL) {							// 空きなら
		SKiki(iX, iY, iIndex, iBitMask);
	} else {										// 味方駒・敵駒
		iTarget = GetNo(iX, iY);
		SKiki(iX, iY, iIndex, iBitMask);
		SKiki2(cK.iPosX, cK.iPosY, IndexGen(iTarget), MaskGen(iTarget));
	}
}

//********************************* 利きクリアサブ
void	CBan::CKikiSub(int iX, int iY, RFKBASE cK, int iIndex, ULONG iBitMask)
{
	int		iTarget, iType;

	iType = GetType(iX, iY);
	if (iType == KM_NULL) {							// 空きなら
		CKiki(iX, iY, iIndex, ~iBitMask);
	} else {										// 味方駒・敵駒
		iTarget = GetNo(iX, iY);
		CKiki(iX, iY, iIndex, ~iBitMask);
		CKiki2(cK.iPosX, cK.iPosY, IndexGen(iTarget), ~MaskGen(iTarget));
	}
}


//********************************* 利き設定サブ（走り駒用）
int		CBan::SKikiSubR(int iX, int iY, RFKBASE cK, int iIndex, ULONG iBitMask, int iMode)		// ※ iMode -> 突き抜き(間接利き)カウンタ
{
	int		iTarget, iType;

	iType = GetType(iX, iY);
	if (iType == KM_NULL) {										// 空きなら
		if (iMode)	SKiki3(iX, iY, iIndex, iBitMask);			// 間接利き設定
		else		SKiki(iX, iY, iIndex, iBitMask);			// 直接利き設定
	} else {													// 味方駒・敵駒
		iTarget = GetNo(iX, iY);
		if (iMode) {
			SKiki3(iX, iY, iIndex, iBitMask);										// 間接利き設定
			SKiki4(cK.iPosX, cK.iPosY, IndexGen(iTarget), MaskGen(iTarget));		// 間接利き設定
		} else {
			SKiki(iX, iY, iIndex, iBitMask);										// 直接利き設定
			SKiki2(cK.iPosX, cK.iPosY, IndexGen(iTarget), MaskGen(iTarget));		// 直接利き設定
		}
		iMode++;
	}

	return iMode;
}

//********************************* 利きクリアサブ（走り駒用）
int		CBan::CKikiSubR(int iX, int iY, RFKBASE cK, int iIndex, ULONG iBitMask, int iMode)
{
	int		iTarget, iType;

	iType = GetType(iX, iY);
	if (iType == KM_NULL) {									// 空きなら
		if (iMode)	CKiki3(iX, iY, iIndex, ~iBitMask);		// 間接利き設定
		else		CKiki(iX, iY, iIndex, ~iBitMask);		// 直接利き設定
	} else {												// 味方駒・敵駒
		iTarget = GetNo(iX, iY);
		if (iMode) {
			CKiki3(iX, iY, iIndex, ~iBitMask);										// 間接利き設定
			CKiki4(cK.iPosX, cK.iPosY, IndexGen(iTarget), ~MaskGen(iTarget));		// 間接利き設定
		} else {
			CKiki(iX, iY, iIndex, ~iBitMask);										// 直接利き設定
			CKiki2(cK.iPosX, cK.iPosY, IndexGen(iTarget), ~MaskGen(iTarget));		// 直接利き設定
		}
		iMode++;
	}

	return iMode;
}

///////////////////////////////////// チェック：前方	注：チェックはＡＩ側(向かい)が基準です。つまり前方は１段下になります。
void	CBan::SKikiMAE(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 12)	SKikiSub(cK.iPosX, cK.iPosY+1, cK, iIndex, iBitMask);		// 前方チェック
}

///////////////////////////////////// チェック：斜め前方
void	CBan::SKikiNMAE(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 12)			return;		// 最下段まで来た。
	if (cK.iPosX >  1)	SKikiSub(cK.iPosX-1, cK.iPosY+1, cK, iIndex, iBitMask);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	SKikiSub(cK.iPosX+1, cK.iPosY+1, cK, iIndex, iBitMask);	// 左前方チェック
}

///////////////////////////////////// チェック：横
void	CBan::SKikiYOKO(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1)	SKikiSub(cK.iPosX-1, cK.iPosY, cK, iIndex, iBitMask);		// 右チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	SKikiSub(cK.iPosX+1, cK.iPosY, cK, iIndex, iBitMask);		// 左チェック
}

///////////////////////////////////// チェック：後方
void	CBan::SKikiATO(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 1)	SKikiSub(cK.iPosX, cK.iPosY-1, cK, iIndex, iBitMask);		// 後方チェック
}

///////////////////////////////////// チェック：斜め後方
void	CBan::SKikiNATO(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 1)	return;		// 最上段まで来た。
	if (cK.iPosX >  1)	SKikiSub(cK.iPosX-1, cK.iPosY-1, cK, iIndex, iBitMask);	// 右後方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	SKikiSub(cK.iPosX+1, cK.iPosY-1, cK, iIndex, iBitMask);	// 左後方チェック
}

///////////////////////////////////// チェック：縦横飛び
void	CBan::SKikiTYT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	SKikiSub(cK.iPosX  , cK.iPosY+2, cK, iIndex, iBitMask);	// 前方チェック
	if (cK.iPosY >  2)	SKikiSub(cK.iPosX  , cK.iPosY-2, cK, iIndex, iBitMask);	// 後方チェック
	if (cK.iPosX < 11)	SKikiSub(cK.iPosX+2, cK.iPosY  , cK, iIndex, iBitMask);	// 左チェック
	if (cK.iPosX >  2)	SKikiSub(cK.iPosX-2, cK.iPosY  , cK, iIndex, iBitMask);	// 右チェック		※ 進行方向↓に向かって右のこと
}

///////////////////////////////////// チェック：前方飛び
void	CBan::SKikiZT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	SKikiSub(cK.iPosX, cK.iPosY+2, cK, iIndex, iBitMask);	// 前方チェック
}

///////////////////////////////////// チェック：後方飛び
void	CBan::SKikiKT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2)	SKikiSub(cK.iPosX, cK.iPosY-2, cK, iIndex, iBitMask);	// 後方チェック
}

///////////////////////////////////// チェック：斜め前方飛び
void	CBan::SKikiNZT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11) {
		if (cK.iPosX < 11)	SKikiSub(cK.iPosX+2, cK.iPosY+2, cK, iIndex, iBitMask);	// 左チェック
		if (cK.iPosX >  2)	SKikiSub(cK.iPosX-2, cK.iPosY+2, cK, iIndex, iBitMask);	// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

///////////////////////////////////// チェック：斜め後方飛び
void	CBan::SKikiNKT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2) {
		if (cK.iPosX < 11)	SKikiSub(cK.iPosX+2, cK.iPosY-2, cK, iIndex, iBitMask);	// 左チェック
		if (cK.iPosX >  2)	SKikiSub(cK.iPosX-2, cK.iPosY-2, cK, iIndex, iBitMask);	// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

///////////////////////////////////// チェック：前方走り
void	CBan::SKikiZB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i, iMode = 0;

	// 前方チェック
	if (cK.iPosY < 12) {
		for (i = cK.iPosY + 1; i <= 12; i++) {
			iMode = SKikiSubR(cK.iPosX, i, cK, iIndex, iBitMask, iMode);
			if (iMode == 2)		break;
		}
	}
}

///////////////////////////////////// チェック：斜め前方走り
void	CBan::SKikiNZB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i, j, iMode = 0;

	if (cK.iPosY < 12) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY + 1, j = cK.iPosX + 1; i <= 12 && j <= 12; i++, j++) {
				iMode = SKikiSubR(j, i, cK, iIndex, iBitMask, iMode);
				if (iMode == 2)		break;
			}
		}

		// 右チェック
		if (cK.iPosX > 1) {
			iMode = 0;
			for (i = cK.iPosY + 1, j = cK.iPosX - 1; i <= 12 && j >= 1; i++, j--) {
				iMode = SKikiSubR(j, i, cK, iIndex, iBitMask, iMode);
				if (iMode == 2)		break;
			}
		}
	}
}

///////////////////////////////////// チェック：横走り
void	CBan::SKikiYB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i, iMode = 0;

	// 左チェック
	if (cK.iPosX < 12) {
		for (i = cK.iPosX + 1; i <= 12; i++) {
			iMode = SKikiSubR(i, cK.iPosY, cK, iIndex, iBitMask, iMode);
			if (iMode == 2)		break;
		}
	}

	// 右チェック
	if (cK.iPosX > 1) {
		iMode = 0;
		for (i = cK.iPosX - 1; i >= 1; i--) {
			iMode = SKikiSubR(i, cK.iPosY, cK, iIndex, iBitMask, iMode);
			if (iMode == 2)		break;
		}
	}
}

///////////////////////////////////// チェック：後方走り
void	CBan::SKikiKB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i, iMode = 0;


	// 後方チェック
	if (cK.iPosY > 1) {
		for (i = cK.iPosY - 1; i >= 1; i--) {
			iMode = SKikiSubR(cK.iPosX, i, cK, iIndex, iBitMask, iMode);
			if (iMode == 2)		break;
		}
	}
}

///////////////////////////////////// チェック：斜め後方走り
void	CBan::SKikiNKB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i, j, iMode = 0;

	if (cK.iPosY > 1) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY - 1, j = cK.iPosX + 1; i >= 1 && j <= 12; i--, j++) {
				iMode = SKikiSubR(j, i, cK, iIndex, iBitMask, iMode);
				if (iMode == 2)		break;
			}
		}

		// 右チェック
		if (cK.iPosX > 1) {
			iMode = 0;
			for (i = cK.iPosY - 1, j = cK.iPosX - 1; i >= 1 && j >= 1; i--, j--) {
				iMode = SKikiSubR(j, i, cK, iIndex, iBitMask, iMode);
				if (iMode == 2)		break;
			}
		}
	}
}

///////////////////////////////////// チェック：獅子
void	CBan::SKikiSISI(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	for (i = cK.iPosY - 2; i <= cK.iPosY + 2 && i <= 12; i++) {
		if (i >= 1) {
			for (j = cK.iPosX - 2; j <= cK.iPosX + 2 && j <= 12; j++) {
				if (j >= 1 && !(j == cK.iPosX && i == cK.iPosY)) {
					SKikiSub(j, i, cK, iIndex, iBitMask);
				}
			}
		}
	}
}

///////////////////////////////////// チェック：右前・左後
void	CBan::SKikiRS(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1 && cK.iPosY < 12)	SKikiSub(cK.iPosX-1, cK.iPosY+1, cK, iIndex, iBitMask);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12 && cK.iPosY >  1)	SKikiSub(cK.iPosX+1, cK.iPosY-1, cK, iIndex, iBitMask);	// 左後方チェック
}

///////////////////////////////////// チェック：左前・右後
void	CBan::SKikiLS(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX < 12 && cK.iPosY < 12)	SKikiSub(cK.iPosX+1, cK.iPosY+1, cK, iIndex, iBitMask);	// 左前方チェック
	if (cK.iPosX >  1 && cK.iPosY >  1)	SKikiSub(cK.iPosX-1, cK.iPosY-1, cK, iIndex, iBitMask);	// 右後方チェック		※ 進行方向↓に向かって右のこと
}


///////////////////////////////////// チェック：前方	注：チェックはＡＩ側(向かい)が基準です。つまり前方は１段下になります。
void	CBan::CKikiMAE(int iNo, int iIndex, ULONG iBitMask)	// 移動範囲
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 12)	CKikiSub(cK.iPosX, cK.iPosY+1, cK, iIndex, iBitMask);	// 前方チェック
}

///////////////////////////////////// チェック：斜め前方
void	CBan::CKikiNMAE(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 12)			return;		// 最下段まで来た。
	if (cK.iPosX >  1)	CKikiSub(cK.iPosX-1, cK.iPosY+1, cK, iIndex, iBitMask);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CKikiSub(cK.iPosX+1, cK.iPosY+1, cK, iIndex, iBitMask);	// 左前方チェック
}

///////////////////////////////////// チェック：横
void	CBan::CKikiYOKO(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1)	CKikiSub(cK.iPosX-1, cK.iPosY, cK, iIndex, iBitMask);	// 右チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CKikiSub(cK.iPosX+1, cK.iPosY, cK, iIndex, iBitMask);	// 左チェック
}

///////////////////////////////////// チェック：後方
void	CBan::CKikiATO(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 1)	CKikiSub(cK.iPosX, cK.iPosY-1, cK, iIndex, iBitMask);	// 後方チェック
}

///////////////////////////////////// チェック：斜め後方
void	CBan::CKikiNATO(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY == 1)		return;		// 最上段まで来た。

	if (cK.iPosX >  1)	CKikiSub(cK.iPosX-1, cK.iPosY-1, cK, iIndex, iBitMask);	// 右後方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12)	CKikiSub(cK.iPosX+1, cK.iPosY-1, cK, iIndex, iBitMask);	// 左後方チェック
}

///////////////////////////////////// チェック：縦横飛び
void	CBan::CKikiTYT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CKikiSub(cK.iPosX  , cK.iPosY+2, cK, iIndex, iBitMask);	// 前方チェック
	if (cK.iPosY >  2)	CKikiSub(cK.iPosX  , cK.iPosY-2, cK, iIndex, iBitMask);	// 後方チェック
	if (cK.iPosX < 11)	CKikiSub(cK.iPosX+2, cK.iPosY  , cK, iIndex, iBitMask);	// 左チェック
	if (cK.iPosX >  2)	CKikiSub(cK.iPosX-2, cK.iPosY  , cK, iIndex, iBitMask);	// 右チェック		※ 進行方向↓に向かって右のこと
}

///////////////////////////////////// チェック：前方飛び
void	CBan::CKikiZT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11)	CKikiSub(cK.iPosX, cK.iPosY+2, cK, iIndex, iBitMask);	// 前方チェック
}

///////////////////////////////////// チェック：後方飛び
void	CBan::CKikiKT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2)	CKikiSub(cK.iPosX, cK.iPosY-2, cK, iIndex, iBitMask);	// 後方チェック
}

///////////////////////////////////// チェック：斜め前方飛び
void	CBan::CKikiNZT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY < 11) {
		if (cK.iPosX < 11)	CKikiSub(cK.iPosX+2, cK.iPosY+2, cK, iIndex, iBitMask);		// 左チェック
		if (cK.iPosX >  2)	CKikiSub(cK.iPosX-2, cK.iPosY+2, cK, iIndex, iBitMask);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

///////////////////////////////////// チェック：斜め後方飛び
void	CBan::CKikiNKT(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosY > 2) {
		if (cK.iPosX < 11)	CKikiSub(cK.iPosX+2, cK.iPosY-2, cK, iIndex, iBitMask);		// 左チェック
		if (cK.iPosX >  2)	CKikiSub(cK.iPosX-2, cK.iPosY-2, cK, iIndex, iBitMask);		// 右チェック		※ 進行方向↓に向かって右のこと
	}
}

///////////////////////////////////// チェック：前方走り
void	CBan::CKikiZB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i, iMode = 0;

	// 前方チェック
	if (cK.iPosY < 12) {
		for (i = cK.iPosY + 1; i <= 12; i++) {
			iMode = CKikiSubR(cK.iPosX, i, cK, iIndex, iBitMask, iMode);		// 設定
			if (iMode == 2)		break;
		}
	}
}

///////////////////////////////////// チェック：斜め前方走り
void	CBan::CKikiNZB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j, iMode = 0;

	if (cK.iPosY < 12) {

		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY + 1, j = cK.iPosX + 1; i <= 12 && j <= 12; i++, j++) {
				iMode = CKikiSubR(j, i, cK, iIndex, iBitMask, iMode);		// 設定
				if (iMode == 2)		break;
			}
		}

		// 右チェック
		if (cK.iPosX > 1) {
			iMode = 0;
			for (i = cK.iPosY + 1, j = cK.iPosX - 1; i <= 12 && j >= 1; i++, j--) {
				iMode = CKikiSubR(j, i, cK, iIndex, iBitMask, iMode);		// 設定
				if (iMode == 2)		break;
			}
		}
	}
}

///////////////////////////////////// チェック：横走り
void	CBan::CKikiYB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i, iMode = 0;

	// 左チェック
	if (cK.iPosX < 12) {
		for (i = cK.iPosX + 1; i <= 12; i++) {
			iMode = CKikiSubR(i, cK.iPosY, cK, iIndex, iBitMask, iMode);		// 設定
			if (iMode == 2)		break;
		}
	}

	// 右チェック
	if (cK.iPosX > 1) {
		iMode = 0;
		for (i = cK.iPosX - 1; i >= 1; i--) {
			iMode = CKikiSubR(i, cK.iPosY, cK, iIndex, iBitMask, iMode);		// 設定
			if (iMode == 2)		break;
		}
	}
}

///////////////////////////////////// チェック：後方走り
void	CBan::CKikiKB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i, iMode = 0;

	// 後方チェック
	if (cK.iPosY > 1) {
		for (i = cK.iPosY - 1; i >= 1; i--) {
			iMode = CKikiSubR(cK.iPosX, i, cK, iIndex, iBitMask, iMode);		// 設定
			if (iMode == 2)		break;
		}
	}
}

///////////////////////////////////// チェック：斜め後方走り
void	CBan::CKikiNKB(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j, iMode = 0;

	if (cK.iPosY > 1) {
		// 左チェック
		if (cK.iPosX < 12) {
			for (i = cK.iPosY - 1, j = cK.iPosX + 1; i >= 1 && j <= 12; i--, j++) {
				iMode = CKikiSubR(j, i, cK, iIndex, iBitMask, iMode);		// 設定
				if (iMode == 2)		break;
			}
		}

		// 右チェック
		if (cK.iPosX > 1) {
			iMode = 0;
			for (i = cK.iPosY - 1, j = cK.iPosX - 1; i >= 1 && j >= 1; i--, j--) {
				iMode = CKikiSubR(j, i, cK, iIndex, iBitMask, iMode);		// 設定
				if (iMode == 2)		break;
			}
		}
	}
}

///////////////////////////////////// チェック：獅子
void	CBan::CKikiSISI(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);
	int		i,j;

	for (i = cK.iPosY - 2; i <= cK.iPosY + 2 && i <= 12; i++) {
		if (i >= 1) {
			for (j = cK.iPosX - 2; j <= cK.iPosX + 2 && j <= 12; j++) {
				if (j >= 1 && !(j == cK.iPosX && i == cK.iPosY)) {
					CKikiSub(j, i, cK, iIndex, iBitMask);
				}
			}
		}
	}
}

///////////////////////////////////// チェック：右前・左後
void	CBan::CKikiRS(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX >  1 && cK.iPosY < 12)	CKikiSub(cK.iPosX-1, cK.iPosY+1, cK, iIndex, iBitMask);	// 右前方チェック		※ 進行方向↓に向かって右のこと
	if (cK.iPosX < 12 && cK.iPosY >  1)	CKikiSub(cK.iPosX+1, cK.iPosY-1, cK, iIndex, iBitMask);	// 左後方チェック
}

///////////////////////////////////// チェック：左前・右後
void	CBan::CKikiLS(int iNo, int iIndex, ULONG iBitMask)
{
	RFKBASE	cK = GetKoma(iNo);

	if (cK.iPosX < 12 && cK.iPosY < 12)	CKikiSub(cK.iPosX+1, cK.iPosY+1, cK, iIndex, iBitMask);	// 左前方チェック
	if (cK.iPosX >  1 && cK.iPosY >  1)	CKikiSub(cK.iPosX-1, cK.iPosY-1, cK, iIndex, iBitMask);	// 右後方チェック
}


///////////////////////////////////// デバッグ用各種データ出力
void	CBan::BanOut()
{
	int		i, j, iType;
	char	lpsWork[16*2], *lpsPtr;
	char	lpsKomaChar[] = "□歩仲銅銀金豹虎麒鳳香反竪横角飛馬龍奔獅象玉？？？？？？？？？？と象横竪飛角飛獅奔白鯨飛奔馬龍角飛？？子";

	for (i = 1; i <= 12; i++) {
		lpsPtr = lpsWork;
		for (j = 1; j <= 12; j++) {
//			iType = LOBYTE(iKomaType[i][j]);
			iType = LOBYTE(sKomaTable[iKomaNo[i][j]].iType);
			*lpsPtr++ = lpsKomaChar[iType*2  ];
			*lpsPtr++ = lpsKomaChar[iType*2+1];
		}
		*lpsPtr++ = '\n';
		*lpsPtr++ = NULL;
		OutputDebugString(lpsWork);		// 出力
	}
	OutputDebugString("\n\n");		// 改行
}

BOOL	CBan::KikiOut(int iNo)
{
	int		i, j, iType;
	int		iMaskIndex;
	ULONG	iBitMask, iDK, iIK;
	char	lpsWork[16*2], *lpsPtr;
	char	lpsKomaChar[] = "□歩仲銅銀金豹虎麒鳳香反竪横角飛馬龍奔獅象玉●・NG？？？？？？？と象横竪飛角飛獅奔白鯨飛奔馬龍角飛？？子";
	BOOL	fKiki = FALSE;

	iBitMask   = MaskGen(iNo);
	iMaskIndex = IndexGen(iNo);

	for (i = 1; i <= 12; i++) {
		lpsPtr = lpsWork;
		for (j = 1; j <= 12; j++) {
			iDK = iKomaKiki[0][i][j][iMaskIndex] & iBitMask;
			iIK = iKomaKiki[2][i][j][iMaskIndex] & iBitMask;
			if (sKomaTable[iNo].iNo && sKomaTable[iNo].iPosX == j && sKomaTable[iNo].iPosY == i) {
				iType = LOBYTE(sKomaTable[iNo].iType);
			} else if (iDK & iIK) {
				fKiki = TRUE;
				iType = 24;
			} else if (iDK) {
				fKiki = TRUE;
				iType = 22;
			} else if (iIK) {
				fKiki = TRUE;
				iType = 23;
			} else {
				iType = 0;
			}
			*lpsPtr++ = lpsKomaChar[iType*2  ];
			*lpsPtr++ = lpsKomaChar[iType*2+1];
		}
		*lpsPtr++ = '\n';
		*lpsPtr++ = NULL;
		OutputDebugString(lpsWork);		// 出力
	}
	OutputDebugString("\n\n");		// 改行

	return fKiki;
}

BOOL	CBan::KikiDBG(int iNo)	// 利きビットが存在するかチェック
{
	int		i, j;
	int		iMaskIndex;
	ULONG	iBitMask;

	iBitMask   = MaskGen(iNo);
	iMaskIndex = IndexGen(iNo);

	for (i = 1; i <= 12; i++) {
		for (j = 1; j <= 12; j++) {
			if ((iKomaKiki[0][i][j][iMaskIndex] | iKomaKiki[2][i][j][iMaskIndex]) & iBitMask) {
				return TRUE;
			}
		}
	}

	return FALSE;
}

void	CBan::InfoOut(int iX, int iY)
{
	OutputDebugString2(" LAG(A):%d\n",  LAG(iX, iY, FALSE));
	OutputDebugString2("-LAG(P):%d\n", -LAG(iX, iY, TRUE));
}
