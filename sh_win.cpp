//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_win.cpp:ウィンドウプロジージャ					Godzy	99/12/15 - 
//


#include	<direct.h>

#include	"sh_inc.h"
#include	"sh_gene.h"
#include	"sh_gcl.h"
#include	"sh_main.h"
#include	"sh_norm.h"
#include	"sh_char.h"

#include	"resource.h"

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////// 内部関数プロト
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////// WinMain
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
	static char szAppName[] = "Advanced CHUSHOGI";
	HWND		hWnd;
	MSG 		msg;
	WNDCLASSEX	wndclass;

	//************************************ ウィンドウ初期化
	wndclass.cbSize 	   = sizeof(wndclass);
	wndclass.style		   = CS_NOCLOSE | CS_OWNDC;
	wndclass.lpfnWndProc   = WndProc;
	wndclass.cbClsExtra    = 0; 
	wndclass.cbWndExtra    = 0;
	wndclass.hInstance	   = hInstance;
	wndclass.hIcon		   = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));
	wndclass.hIconSm	   = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));
	wndclass.hCursor	   = LoadCursor(hInstance, MAKEINTRESOURCE(IDC_NULLCURSOR));
	wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
//	wndclass.lpszMenuName  = MAKEINTRESOURCE(IDR_MENU1);
	wndclass.lpszMenuName  = NULL;
	wndclass.lpszClassName = szAppName;

	RegisterClassEx(&wndclass);

	hWnd = CreateWindow(szAppName, 		// window class name
				"Advanced中将棋（開発中）",	// window caption
// 				WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,	// window style
// 				WS_POPUP | WS_DLGFRAME,	// window style
 				WS_OVERLAPPED,			// window style
				32,						// initial x position
				32,						// initial y position
				MAINWIN_W,				// initial x size (←クライアント領域のサイズ:後で調整)
				MAINWIN_H,				// initial y size (←クライアント領域のサイズ:後で調整)
				NULL,					// parent window handle
				NULL,					// window menu handle
				hInstance,				// program instance handle
				NULL);					// creation parameters

	if (!hWnd)	return 0xffff;		// 失敗じゃ！

	gVal.hWin = hWnd;					// ウィンドウハンドルをグローバル変数へコピー
	gVal.hAppInstance = hInstance;		// インスタンスハンドルをグローバル変数へコピー

	//************************************ 起動初期化
	if (_chdir("DATA") == -1)	return 0xffff;
//	if (!GameInit()) return 0xffff;		// 初期化
	if (!TestInit()) return 0xffff;		// 初期化（テスト）
	ShowWindow(hWnd, iCmdShow);
	UpdateWindow(hWnd);

	//************************************ メッセージループ
	while (TRUE) {
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
			if (msg.message == WM_QUIT) break;
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		} else {
			GameMain();			// ゲームメイン処理
			RenderD3D();
		}
	}

	//************************************ 終了

	return msg.wParam;
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////// ウィンドウプロシージャ
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	HDC		hDC;

	switch (iMsg) {

		//************************************ ウィンドウ初期化
		case WM_CREATE :
		{
			int		iBits, iPlanes;
			int		iHor, iVer;
			RECT	rcWin, rcCli;

			hDC = GetDC(hWnd);

			// **** ディスプレイ表示色チェック！
			iBits = GetDeviceCaps(hDC, BITSPIXEL);
			iPlanes = GetDeviceCaps(hDC, PLANES);
			if ((iBits * iPlanes) < 15) {
				MessageBox(hWnd, "ERROR：32000色以上のディスプレイモードで起動して下さい。", "エラー", MB_OK | MB_SYSTEMMODAL);
				PostQuitMessage(0);
				return 0L;
			}

			// **** ディスプレイ表示サイズチェック！
			iHor = GetDeviceCaps(hDC, HORZRES);
			iVer = GetDeviceCaps(hDC, VERTRES);
			if (iHor < MAINWIN_W || iVer < MAINWIN_H) {
				MessageBox(hWnd, "ERROR：８００×６００ピクセル以上の画面モードで起動して下さい。", "エラー", MB_OK | MB_SYSTEMMODAL);
				PostQuitMessage(0);
				return 0L;
			}

			//******************* ウィンドウサイズ調整
			GetWindowRect(hWnd, &rcWin);
			GetClientRect(hWnd, &rcCli);
			SetWindowPos(hWnd, HWND_TOP, 0, 0,
				(rcWin.right - rcWin.left) * 2 - (rcCli.right - rcCli.left),
				(rcWin.bottom - rcWin.top) * 2 - (rcCli.bottom - rcCli.top),
				SWP_NOMOVE | SWP_SHOWWINDOW);

			//******************* デフォルトフォントTEXTMETRIC情報設定
			GetTextMetrics(hDC, &gVal.tmSysFont);	// デフォルトフォント情報

			ReleaseDC(hWnd, hDC);

			//******************* タイマー設定
			TRYWP(SetTimer(hWnd, MAIN_TIMER, 1000, NULL));	// タイマー処理用

			break;
		}

		//************************************ ウィンドウ描画
		case WM_PAINT :
			if (!D3Z.bUseWindow) break;		// フルスクリーン時はキャンセル

			if ((D3Z.bInitialized)&&(D3Z.bIsActive)) {
				D3Z_Render3D(gD3D.frScene);
				D3Z_FlipDD();
			}
			break;

		//************************************ ウィンドウアクティブ処理
		case WM_ACTIVATEAPP:
			D3Z_ActivateHandle(wParam);	// WM_ACTIVATEAPPメッセージハンドラ
			break;

		//************************************ ウィンドウ変更
		case WM_MOVE:			// ウィンドウ移動
			if (D3Z.bUseWindow)
				D3Z_MoveHandle(hWnd);
			break;

		//************************************ ALTをトラップし、アプリケーションがポーズしないようにする
		case WM_SYSCOMMAND:
			switch (wParam) {
				case SC_KEYMENU : return 0;
			}
			break;

		//************************************ ノーマル・キャラモード別処理
		case WM_MOUSEMOVE :
		case WM_LBUTTONUP :
		case WM_LBUTTONDOWN :
		case WM_RBUTTONUP :
		case WM_RBUTTONDOWN :
		case WM_SETFOCUS :
		case WM_KILLFOCUS :
		case WM_TIMER :
			if (!cOpt.GetCharMode())	return WndProcSub_NORMAL(hWnd, iMsg, wParam, lParam);	// ノーマルモード
			else						return WndProcSub_CHARA(hWnd, iMsg, wParam, lParam);	// キャラモード

		//************************************ ノーマル・キャラモード別処理
			break;

		//************************************ プログラム終了
		case WM_KEYDOWN:		// "Q"：終了	(暫定)
			if (wParam == (WPARAM)"Q" || wParam == (WPARAM)"q") {
				DestroyWindow(hWnd);
				return 0L;
			}
			return 0L;

		case WM_DESTROY :		// 終了処理
			KillTimer(hWnd, MAIN_TIMER);	// タイマー停止
			Finish();
			PostQuitMessage(0);
			return 0L;

		//************************************ default
		default :
			break;
	}

	return DefWindowProc(hWnd, iMsg, wParam, lParam);
}

//		//************************************ メニュー処理(テスト版)
//		case WM_COMMAND :
//			HMENU		hMenu;
//			hMenu = GetMenu(hWnd);
//			switch (LOWORD(wParam)) {
//				case IDM_BOUHATU	:
//					PostMessage(hWnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0);	// ウィンドウ最大化(してもらう)
//					return 0;
//				case IDM_TAIKYAKU	:
//					PostMessage(hWnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);	// ウィンドウ最小化(してもらう)
//					return 0;
//				case IDM_BAKUSI		:
//					PostQuitMessage(0);				// 終了
//					return 0;
//			}
//			break;
//		//************************************ ウィンドウ描画
//		case WM_PAINT :
//			HDC 		hdc;
//			PAINTSTRUCT ps;
//			RECT		rect;
//			hdc = BeginPaint(hWnd, &ps);
//			GetClientRect(hWnd, &rect);
//			DrawText(hdc, "アチョーーーー！！！", -1, &rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
//			EndPaint(hWnd, &ps);
//			return 0;
