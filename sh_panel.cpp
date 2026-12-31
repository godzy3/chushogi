//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_panel.cpp:操作パネルシステム					Godzy	99/12/16 - 
//


#include	<stdio.h>
#include	<stdlib.h>
#include	<malloc.h>
#include	<io.h>
#include	<direct.h>
#include	<fcntl.h>

#include	"resource.h"

#include	"sh_inc.h"
#include	"sh_gcl.h"
#include	"sh_gene.h"
#include	"sh_main.h"
#include	"sh_play.h"
#include	"sh_norm.h"
#include	"sh_panel.h"


////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 内部変数
//***** パネル画像
static	LPVOID			lpPanelBmp;
static	LPVOID			lpPanelBits;
static	LPBITMAPINFO	lpPanelBmi;
static	LPSTR	lpsPanelBmpName[2] = {
	"W_IMAGE.BMP","S_IMAGE.BMP"
};

//***** タイマーバー
static	LPVOID			lpTimerBmp;
static	LPVOID			lpTimerBits;
static	LPBITMAPINFO	lpTimerBmi;
static	LPSTR	lpsTimerBmpName[2] = {
	"W_TIMER.BMP","S_TIMER.BMP"
};

//***** 各ボタン
static	LPVOID			lpButtonBmp[6][2];
static	LPVOID			lpButtonBits[6][2];
static	LPBITMAPINFO	lpButtonBmi[6][2];
static	LPSTR	lpsButtonBmpName[2][6][2] = {
	// ノーマルモード用（木目）
	"W0_SAVE.BMP" ,"W1_SAVE.BMP",
	"W0_LOAD.BMP" ,"W1_LOAD.BMP",
	"W0_MATTA.BMP","W1_MATTA.BMP",
	"W0_HELP.BMP" ,"W1_HELP.BMP",
	"W0_G_UP.BMP" ,"W1_G_UP.BMP",
	"W0_EXIT.BMP" ,"W1_EXIT.BMP",
	// キャラモード用（石材）
	"S0_SAVE.BMP" ,"S1_SAVE.BMP",
	"S0_LOAD.BMP" ,"S1_LOAD.BMP",
	"S0_MATTA.BMP","S1_MATTA.BMP",
	"S0_HELP.BMP" ,"S1_HELP.BMP",
	"S0_G_UP.BMP" ,"S1_G_UP.BMP",
	"S0_EXIT.BMP" ,"S1_EXIT.BMP"
};

//***** クリックチェック＆ボタン描画用 位置データ
static	int	iButtonDIBitsPos[6][4] = {
	0*128, 0*48   , 0*128+127, 0*48+47   ,		1*128, 0*48   , 1*128+127, 0*48+47   ,
	0*128, 1*48   , 0*128+127, 1*48+47   ,		1*128, 1*48   , 1*128+127, 1*48+47   ,
	0*128, 2*48+32, 0*128+127, 2*48+47+32,		1*128, 2*48+32, 1*128+127, 2*48+47+32
};

//***** ボタン描画用 状態データ
static	int		iDownBNo = -1;


////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////// 内部関数プロト

//////////////////////////// パネル関係
LRESULT CALLBACK PanelWndProc(HWND hWnd, UINT iMsg, WPARAM wParam, LPARAM lParam);
BOOL	DrawButton(HDC hDC, int iBNo, int iMode);
BOOL	DrawTimer(HDC hDC, int iTime, int iBan);

//void	PanelFontSetup(HDC hDC); 外部関数

//////////////////////////// メッセージパネル関係



////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////// コマンドパネル処理

//////////////////////////// 初期化
BOOL	CreatePanel()
{
	static char szAppName[] = "Advanced CHUSHOGI Control Panel";
	HWND		hWnd;
	WNDCLASSEX	wndclass;
	RECT		rcRect;

	//************************************ ウィンドウ初期化
	wndclass.cbSize 	   = sizeof(wndclass);
	wndclass.style		   = CS_NOCLOSE | CS_OWNDC;
	wndclass.lpfnWndProc   = PanelWndProc;
	wndclass.cbClsExtra    = 0; 
	wndclass.cbWndExtra    = 0;
	wndclass.hInstance	   = gVal.hAppInstance;
	wndclass.hIcon		   = LoadIcon(gVal.hAppInstance, MAKEINTRESOURCE(IDI_ICON1));
	wndclass.hIconSm	   = LoadIcon(gVal.hAppInstance, MAKEINTRESOURCE(IDI_ICON1));
	wndclass.hCursor	   = LoadCursor(NULL, IDC_ARROW);
	wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	wndclass.lpszMenuName  = NULL;
	wndclass.lpszClassName = szAppName;
	RegisterClassEx(&wndclass);

	GetWindowRect(gVal.hWin, &rcRect);	// メインウィンドウの位置取得

	hWnd = CreateWindow(szAppName, 		// window class name
				"Control Panel",		// window caption
 				WS_OVERLAPPED,			// window style
				rcRect.left + MAINWIN_W-256,	// initial x position
				rcRect.top,				// initial y position
				256,					// initial x size (←クライアント領域のサイズ:後で調整)
				176,					// initial y size (←クライアント領域のサイズ:後で調整)
				gVal.hWin,			// parent window handle
				NULL,					// window menu handle
				gVal.hAppInstance,	// program instance handle
				NULL);					// creation parameters

	if (!hWnd)	return FALSE;		// 失敗！
	gVal.hPanelWin = hWnd;

	//************************************ パネル初期化
	ShowWindow(hWnd, SW_SHOW);
	UpdateWindow(hWnd);

	//************************************ 終了
	return TRUE;
}


//////////////////////////// パネルWinProc
LRESULT CALLBACK PanelWndProc(HWND hWnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	int		i,j;
	HDC		hDC;

	switch (iMsg) {
		//************************************ ウィンドウ初期化
		case WM_CREATE :
		{
			int		iFileno,iLen;
			RECT	rcWin, rcCli;

			//******************* パネルビットマップロード
			//***** ディレクトリ変更
			TRYWP(_chdir("PANEL") != -1);

			//***** パネル画像読み込み
			TRYWP((iFileno = _open(lpsPanelBmpName[BOOLINT(cOpt.GetCharMode())], _O_RDONLY | _O_BINARY)) != -1);
			TRYWP(lpPanelBmp = malloc(iLen = _filelength(iFileno)));
			TRYWP(_read(iFileno, lpPanelBmp, iLen) != -1);
			_close(iFileno);
			lpPanelBmi = (LPBITMAPINFO)((ULONG)lpPanelBmp + sizeof(BITMAPFILEHEADER));
			lpPanelBits = (LPVOID)(&lpPanelBmi->bmiColors[0]);

			//***** タイマーバー読み込み
			TRYWP((iFileno = _open(lpsTimerBmpName[BOOLINT(cOpt.GetCharMode())], _O_RDONLY | _O_BINARY)) != -1);
			TRYWP(lpTimerBmp = malloc(iLen = _filelength(iFileno)));
			TRYWP(_read(iFileno, lpTimerBmp, iLen) != -1);
			_close(iFileno);
			lpTimerBmi = (LPBITMAPINFO)((ULONG)lpTimerBmp + sizeof(BITMAPFILEHEADER));
			lpTimerBits = (LPVOID)(&lpTimerBmi->bmiColors[0]);

			//***** ボタン読み込み
			for (i = 0; i < 6; i++) {
				for (j = 0; j < 2; j++) {
					TRYWP((iFileno = _open(lpsButtonBmpName[BOOLINT(cOpt.GetCharMode())][i][j], _O_RDONLY | _O_BINARY)) != -1);
					TRYWP(lpButtonBmp[i][j] = malloc(iLen = _filelength(iFileno)));
					TRYWP(_read(iFileno, lpButtonBmp[i][j], iLen) != -1);
					_close(iFileno);
					lpButtonBmi[i][j] = (LPBITMAPINFO)((ULONG)lpButtonBmp[i][j] + sizeof(BITMAPFILEHEADER));
					lpButtonBits[i][j] = (LPVOID)(&lpButtonBmi[i][j]->bmiColors[0]);
				}
			}

			//******************* ウィンドウサイズ調整
			GetWindowRect(hWnd, &rcWin);
			GetClientRect(hWnd, &rcCli);
			SetWindowPos(hWnd, HWND_TOP, 0, 0,
				(rcWin.right - rcWin.left) * 2 - (rcCli.right - rcCli.left),
				(rcWin.bottom - rcWin.top) * 2 - (rcCli.bottom - rcCli.top),
				SWP_NOMOVE | SWP_SHOWWINDOW);

			//******************* タイマー生成
			TRYWP(SetTimer(hWnd, PLAY_TIMER_0,  300, NULL));	// パネル処理用
			TRYWP(SetTimer(hWnd, PLAY_TIMER_1, 1000, NULL));	// タイマー処理用

			//******************* フォント情報取得
			TRYWP(hDC = GetDC(hWnd));
			SelectObject(hDC, gVal.hFont[0]);	GetTextMetrics(hDC, &gVal.tmFont[0]);
			SelectObject(hDC, gVal.hFont[1]);	GetTextMetrics(hDC, &gVal.tmFont[1]);
			SelectObject(hDC, gVal.hFont[2]);	GetTextMetrics(hDC, &gVal.tmFont[2]);
			SelectObject(hDC, gVal.hFont[3]);	GetTextMetrics(hDC, &gVal.tmFont[3]);
			ReleaseDC(hWnd, hDC);

			//***** ディレクトリ戻す
			TRYWP(_chdir("..\\") != -1);

			break;
		}

		//************************************ ウィンドウ描画
		case WM_PAINT :
		{
			int	n;
			PAINTSTRUCT		psPaint;
			COLORREF		clBack;

			TRYWP(hDC = BeginPaint(hWnd, &psPaint));
			SelectObject(hDC, gVal.hFont[1]);	// フォント１選択
			PanelFontSetup(hDC);

			//***************** 描画色設定
			clBack = GetTextColor(hDC);
			if (cOpt.GetCharMode())	SetTextColor(hDC, 0x00f0f0f0);
			else					SetTextColor(hDC, 0x00080808);

			//******* タイマーバー
			DrawTimer(hDC, gTai.cBan.GetTimer(0), 0);
			DrawTimer(hDC, gTai.cBan.GetTimer(1), 1);

			//***************** 描画色戻す
			SetTextColor(hDC, clBack);

			//******* ボタン
			for (i = 0; i < 6; i++) {
				n = (i == iDownBNo)	? 1 : 0;
				DrawButton(hDC, i, n);
			}

			EndPaint(hWnd, &psPaint);
			return 0L;
		}

		//************************************ ボタン押した
		case WM_LBUTTONDOWN :
		{
			WORD	wPosx,wPosy;

			wPosx = LOWORD(lParam); // カーソルの水平方向の位置
			wPosy = HIWORD(lParam); // カーソルの垂直方向の位置

			for (i = 0; i < 6; i++) {
				if (wPosx > iButtonDIBitsPos[i][0] && wPosx <= iButtonDIBitsPos[i][2]
				&&  wPosy > iButtonDIBitsPos[i][1] && wPosy <= iButtonDIBitsPos[i][3]) {
					iDownBNo = i;
					TRYWP(hDC = GetDC(hWnd));
					DrawButton(hDC, iDownBNo, 1);
					ReleaseDC(hWnd, hDC);
					return 0L;
				}
			}

			break;
		}
		//************************************ ボタン離した
		case WM_LBUTTONUP :
		{
			int	iJob = iDownBNo;	// コール処理番号

			TRYWP(hDC = GetDC(hWnd));
			DrawButton(hDC, iDownBNo, 0);
			ReleaseDC(hWnd, hDC);
			iDownBNo = -1;

			// 押されたボタンの処理をコール
			
			
			
			
			break;
		}

		//************************************ タイマー処理
		case WM_TIMER :
			switch (wParam) {
				case PLAY_TIMER_0 :	//***************** ボタン離しチェック
					if (iDownBNo != -1) {
						POINT	poPoint;

						GetCursorPos(&poPoint);
						ScreenToClient(hWnd, &poPoint);
						if (poPoint.x < iButtonDIBitsPos[iDownBNo][0] || poPoint.y < iButtonDIBitsPos[iDownBNo][1]
						||  poPoint.x > iButtonDIBitsPos[iDownBNo][2] || poPoint.y > iButtonDIBitsPos[iDownBNo][3]) {
							TRYWP(hDC = GetDC(hWnd));
							DrawButton(hDC, iDownBNo, 0);
							iDownBNo = -1;
							ReleaseDC(hWnd, hDC);

							return 0L;
						}
					}
					return 0L;
				case PLAY_TIMER_1 :	//***************** タイマー処理
				{
					COLORREF		clBack;
					WINDOWPLACEMENT	wpcWin;							// ウィンドウ状態
					int				iTeban = gTai.cBan.GetTeban();	// 手番

					//***************** 開始
					TRYWP(hDC = GetDC(hWnd));

					//***************** カウントダウン
					gTai.cBan.TimerJob();		// カウントダウン処理

					//***************** 最小化チェック
					wpcWin.length = sizeof(WINDOWPLACEMENT);
					GetWindowPlacement(hWnd, &wpcWin);
					if (wpcWin.showCmd == SW_SHOWMINIMIZED)	return 0L;

					//***************** 描画色設定
					clBack = GetTextColor(hDC);
					if (cOpt.GetCharMode())	SetTextColor(hDC, 0x00f0f0f0);
					else					SetTextColor(hDC, 0x00080808);

					//***************** タイマーバー描画
					SelectObject(hDC, gVal.hFont[1]);	// フォント１選択
					PanelFontSetup(hDC);

					DrawTimer(hDC, gTai.cBan.GetTimer(iTeban), iTeban);	// 手番の時間描画

					//***************** 描画色戻す
					SetTextColor(hDC, clBack);

					//***************** 終了
					ReleaseDC(hWnd, hDC);
					return 0L;
				}
				default :
					break;
			}
			return 0L;

		//************************************ メインウィンドウに終了指示
		case WM_KEYDOWN :		// "Q"：終了	(暫定)
			if (wParam == (WPARAM)"Q" || wParam == (WPARAM)"q") {
				DestroyWindow(gVal.hWin);
				return 0L;
			}

		//************************************ プログラム終了
		case WM_DESTROY :		// 終了処理
		{
			free(lpPanelBmp);
			free(lpTimerBmp);
			for (i = 0; i < 6; i++) {
				for (j = 0; j < 2; j++)
					free(lpButtonBmp[i][j]);
			}

			KillTimer(hWnd, PLAY_TIMER_0);		// タイマー停止
			KillTimer(hWnd, PLAY_TIMER_1);		// タイマー停止
			PostQuitMessage(0);
			return 0L;
		}
		//************************************ default
		default :
			break;
	}

	return DefWindowProc(hWnd, iMsg, wParam, lParam);
}

//////////////////// テキスト描画セットアップサブ
//HDC	hDC			デバイスコンテキスト
//
void	PanelFontSetup(HDC hDC)
{
	SetBkMode(hDC, TRANSPARENT);	// 透過設定
	if (!cOpt.GetCharMode())	SetROP2(hDC, R2_BLACK);	// ノーマルモードの場合はフォント色＝黒
	else						SetROP2(hDC, R2_WHITE);	// キャラモードの場合はフォント色＝白
}


//////////////////// ボタン描画サブ
//HDC	hDC			デバイスコンテキスト
//int	iBNo		ボタン番号
//int	iMode		0:通常 1:押下
//戻り	TRUE:成功  FALSE:失敗
//
BOOL	DrawButton(HDC hDC, int iBNo, int iMode)
{
	return (SetDIBitsToDevice(hDC, iButtonDIBitsPos[iBNo][0], iButtonDIBitsPos[iBNo][1], 128, 48, 0, 47, 47, 48, lpButtonBits[iBNo][iMode], lpButtonBmi[iBNo][iMode], DIB_RGB_COLORS)) ? TRUE : FALSE;
}

//////////////////// タイマー描画サブ
//HDC	hDC			デバイスコンテキスト
//int	iTime		時間
//int	iBan		手番
//戻り	TRUE:成功  FALSE:失敗
//
BOOL	DrawTimer(HDC hDC, int iTime, int iBan)
{
	char	lpsTime[40];	// タイマー文字列
	RECT	rcTime;			// タイマー描画領域
	int		iTm0 = gTai.cBan.GetTimer(0);	// 先手時間
	int		iTm1 = gTai.cBan.GetTimer(1);	// 後手時間

	rcTime.top		=  96;
	rcTime.bottom	= 128;
	if (!iBan) {	// 先手
		if (!SetDIBitsToDevice(hDC,   0, 96, 128, 32,   0, 31, 31, 32, lpTimerBits, lpTimerBmi, DIB_RGB_COLORS)) return FALSE;
		sprintf(lpsTime, "先手 %2.2d:%2.2d:%2.2d",iTm0/3600, (iTm0/60)%60, iTm0%60);	// タイマー文字列をバッファへ
		rcTime.left		=   0+8;
		rcTime.right	= 128;
	} else {		// 後手
		if (!SetDIBitsToDevice(hDC, 128, 96, 128, 32, 128, 31, 31, 32, lpTimerBits, lpTimerBmi, DIB_RGB_COLORS)) return FALSE;
		sprintf(lpsTime, "後手 %2.2d:%2.2d:%2.2d",iTm1/3600, (iTm1/60)%60, iTm1%60);	// タイマー文字列をバッファへ
		rcTime.left		= 128;
		rcTime.right	= 256-8;
	}
	DrawText(hDC, lpsTime, 13, &rcTime, DT_CENTER | DT_VCENTER | DT_NOPREFIX | DT_SINGLELINE);

	return TRUE;
}

