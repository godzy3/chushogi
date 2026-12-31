//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	pz_win.cpp:ウィンドウプロジージャ					Godzy	99/12/15 - 
//

#include <windows.h>
#include "resource.h"

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////// WinMain
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
	static char szAppName[] = "project ACHOO";
	HWND		hwnd;
	MSG 		msg;
	WNDCLASSEX	wndclass;

	wndclass.cbSize 	   = sizeof(wndclass);
	wndclass.style		   = CS_HREDRAW | CS_VREDRAW;
	wndclass.lpfnWndProc   = WndProc;
	wndclass.cbClsExtra    = 0; 
	wndclass.cbWndExtra    = 0;
	wndclass.hInstance	   = hInstance;
	wndclass.hIcon		   = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));
	wndclass.hCursor	   = LoadCursor(NULL, IDC_ARROW);
	wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	wndclass.lpszMenuName  = MAKEINTRESOURCE(IDR_MENU1);
	wndclass.lpszClassName = szAppName;
	wndclass.hIconSm	   = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));

	RegisterClassEx(&wndclass);

	hwnd = CreateWindow(szAppName, 		// window class name
				"テストだ！アチョー！",	// window caption
 				WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,	// window style
				CW_USEDEFAULT,			// initial x position
				CW_USEDEFAULT,			// initial y position
				640,					// initial x size
				480,					// initial y size
				NULL,					// parent window handle
				NULL,					// window menu handle
				hInstance,				// program instance handle
				NULL);					// creation parameters

	ShowWindow(hwnd, iCmdShow);
	UpdateWindow(hwnd);

	while (TRUE) {
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
			if (msg.message == WM_QUIT) break;
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		} else {
			;			// メイン処理
		}
	}

	return msg.wParam;
}

////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////ウィンドウプロシージャ
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	HDC 		hdc;
	PAINTSTRUCT ps;
	RECT		rect;
	HMENU		hMenu;

	switch (iMsg) {
		case WM_COMMAND :
			hMenu = GetMenu(hwnd);

			switch (LOWORD(wParam)) {
				case IDM_BOUHATU	:
					PostMessage(hwnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0);	// ウィンドウ最大化(してもらう)
					return 0;
				case IDM_TAIKYAKU	:
					PostMessage(hwnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);	// ウィンドウ最小化(してもらう)
					return 0;
				case IDM_BAKUSI		:
					PostQuitMessage(0);				// 終了
					return 0;
			}
			break;
			
		case WM_PAINT :
			hdc = BeginPaint(hwnd, &ps);
			GetClientRect(hwnd, &rect);
			DrawText(hdc, "アチョーーーー！！！", -1, &rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
			EndPaint(hwnd, &ps);
			return 0;

		case WM_DESTROY :
			PostQuitMessage(0);
			return 0;
	}

	return DefWindowProc(hwnd, iMsg, wParam, lParam);
}
