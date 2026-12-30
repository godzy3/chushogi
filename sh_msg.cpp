//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_msg.cpp:メッセージパネル							Godzy	00/2/13 - 
//


#include	<stdio.h>
#include	<stdlib.h>
#include	<malloc.h>
#include	<io.h>
#include	<direct.h>
#include	<fcntl.h>
#include	<mbstring.h>

#include	"resource.h"

#include	"sh_inc.h"
#include	"sh_gcl.h"
#include	"sh_gene.h"
#include	"sh_main.h"
#include	"sh_play.h"
#include	"sh_norm.h"
#include	"sh_panel.h"
#include	"sh_msg.h"

#define	MSG_TEST_TIMER	0x2001

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 大域変数

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 内部変数
//***** テキスト処理用
static	CMsgText		cmtTopText;				// テキスト先頭オブジェクト

//***** 入力関連
static	char			lpInputBuffer[1024];			// とりあえず１０２４バイト
static	int				iCursorX,iCaretX;				// カーソル論理位置、表示位置
static	int				iDispStart,iDispStart0;			// 表示開始オフセット、前回値
static	int				iDispEnd,iDispEnd0;				// 表示終了オフセット
static	int				iInputCount;					// バッファ内の文字数
static	int				iDispMax;					// 入力ウィンドウに表示可能な文字数

//***** テキストフォント関連
//static	TEXTMETRIC		tmFont;		// テキスト描画フォント（フォント０）の情報

//***** パネル画像
static	LPVOID			lpMsgBmp;
static	LPVOID			lpMsgBits;
static	LPBITMAPINFO	lpMsgBmi;
static	LPSTR	lpsMsgBmpName[2] = {
	"W_MES.BMP","S_MES.BMP"
};

//***** テスト用

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////// 内部関数プロト
LRESULT CALLBACK MsgWndProc(HWND hWnd, UINT iMsg, WPARAM wParam, LPARAM lParam);
BOOL	DrawMsgPanel(HDC hDC);
BOOL	DrawMsgText(HDC hDC, LPCMSGTEXT lpListTop, int iFontHenght);
BOOL	DrawInputPanel(HDC hDC);
void	DrawInputText(HDC hDC);
int		CheckStrZen(LPSTR lpTop, int iIndex);
int		CheckStrZenR(LPSTR lpStr, int iIndex);
BOOL	CheckStrZen2(LPSTR lpStr, int iIndex);

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////// メッセージパネル処理

//////////////////////////// 初期化
BOOL	CreateMsgPanel()
{
	static char szAppName[] = "Advanced CHUSHOGI Message Panel";
	HWND		hWnd;
	WNDCLASSEX	wndclass;
	RECT		rcRect;

	//************************************ ウィンドウ初期化
	wndclass.cbSize 	   = sizeof(wndclass);
	wndclass.style		   = CS_NOCLOSE | CS_OWNDC;
	wndclass.lpfnWndProc   = MsgWndProc;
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
				"Message Panel",		// window caption
 				WS_OVERLAPPED,			// window style
				rcRect.left + MAINWIN_W-256,	// initial x position
				rcRect.top  + 176+ 32,	// initial y position
				256,					// initial x size (←クライアント領域のサイズ:後で調整)
				176,					// initial y size (←クライアント領域のサイズ:後で調整)
				gVal.hWin,			// parent window handle
				NULL,					// window menu handle
				gVal.hAppInstance,	// program instance handle
				NULL);					// creation parameters

	if (!hWnd)	return FALSE;		// 失敗！
	gVal.hMsgWin = hWnd;

	//************************************ テスト用テキスト
	new CMsgText("SYS>先手 ６八獅子");
	new CMsgText("SYS>後手 ７五歩兵");
	new CMsgText("SYS>先手 ８八歩兵");
	new CMsgText("SYS>後手 ５五歩兵");
	new CMsgText("SYS>先手 ６七獅子");
	new CMsgText("SYS>後手 ８五歩兵");
	new CMsgText("先手>チャットもＯＫ！");
	new CMsgText("後手>おう！");

	//************************************ パネル初期化
	ShowWindow(hWnd, SW_SHOW);
	UpdateWindow(hWnd);

	//************************************ 終了
	return TRUE;
}




//////////////////////////// メッセージパネルWinProc

LRESULT CALLBACK MsgWndProc(HWND hWnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	HDC		hDC;

	switch (iMsg) {
		//************************************ ウィンドウ初期化
		case WM_CREATE :
		{
			int		iFileno,iLen;
			RECT	rcWin, rcCli;

			//***** ディレクトリ変更
			TRYWP(_chdir("panel") != -1);

			//******************* パネルビットマップロード
			//***** パネル画像読み込み
			TRYWP((iFileno = _open(lpsMsgBmpName[BOOLINT(cOpt.GetCharMode())], _O_RDONLY | _O_BINARY)) != -1);
			TRYWP(lpMsgBmp = malloc(iLen = _filelength(iFileno)));
			TRYWP(_read(iFileno, lpMsgBmp, iLen) != -1);
			_close(iFileno);
			lpMsgBmi = (LPBITMAPINFO)((ULONG)lpMsgBmp + sizeof(BITMAPFILEHEADER));
			lpMsgBits = (LPVOID)(&lpMsgBmi->bmiColors[0]);

			//******************* ウィンドウサイズ調整
			GetWindowRect(hWnd, &rcWin);
			GetClientRect(hWnd, &rcCli);
			SetWindowPos(hWnd, HWND_TOP, 0, 0,
				(rcWin.right - rcWin.left) * 2 - (rcCli.right - rcCli.left),
				(rcWin.bottom - rcWin.top) * 2 - (rcCli.bottom - rcCli.top),
				SWP_NOMOVE | SWP_SHOWWINDOW);

			//******************* ネットワーク初期化
			//いろいろ
			//めんどくさい

			//******************* テスト用テキストセットアップ
			iDispMax = (INPUTWIN_W-INPUTWIN_WM*2) / gVal.tmFont[2].tmAveCharWidth;	// 

			iInputCount =
			iDispStart = iDispStart0 =
			iDispEnd   = iDispEnd0	 =
			iCursorX   = iCaretX	 = 0;

			//***** ディレクトリ戻す
			TRYWP(_chdir("..\\") != -1);

			break;
		}

		//************************************ ウィンドウ描画
		case WM_PAINT :
		{
			PAINTSTRUCT		psPaint;
			COLORREF		clBack;

			TRYWP(hDC = BeginPaint(hWnd, &psPaint));	// 描画開始

			//***************** 描画色設定
			clBack = GetTextColor(hDC);
			if (cOpt.GetCharMode())	SetTextColor(hDC, 0x00f0f0f0);
			else					SetTextColor(hDC, 0x00080808);

			//******* メッセージ部
			SelectObject(hDC, gVal.hFont[0]);		// フォント０選択
			PanelFontSetup(hDC);				// フォント初期設定
			TRYWP(DrawMsgPanel(hDC));			// 背景ビットマップ
			TRYWP(SetTextAlign(hDC, TA_TOP | TA_LEFT) != GDI_ERROR);		// テキスト配置設定
			TRYWP(DrawMsgText(hDC, &cmtTopText, gVal.tmFont[0].tmHeight));		// テキスト出力

			//******* 入力部
			SelectObject(hDC, gVal.hFont[2]);		// フォント２選択
			PanelFontSetup(hDC);				// フォント初期設定
			TRYWP(DrawInputPanel(hDC));			// 背景ビットマップ
			DrawInputText(hDC);					// テキスト出力＆表示開始アドレス取得

			//***************** 描画色戻す
			SetTextColor(hDC, clBack);

			EndPaint(hWnd, &psPaint);			// 描画終了
			return 0L;
		}

		//************************************ ボタン押した
		case WM_LBUTTONDOWN :
			break;

		//************************************ ボタン離した
		case WM_LBUTTONUP :
			break;

		//************************************ タイマー処理
		case WM_TIMER :
			break;

		//************************************ キー入力処理（１）
		case WM_KEYDOWN :
		{
			int		i;
			COLORREF		clBack;

			iDispStart0	= iDispStart;
			iDispEnd0	= iDispEnd;
			switch (wParam) {
				case VK_HOME : //******************************* HOME
				case VK_UP :
					HideCaret(hWnd);
					iCursorX = iCaretX = 0;
					iDispStart = 0;
					if (iInputCount > iDispMax)	iDispEnd = iDispMax;
					else						iDispEnd = iInputCount;
					if (CheckStrZen2(lpInputBuffer, iDispEnd))	iDispEnd--;
					break;

				case VK_END : //******************************* END
				case VK_DOWN :
					HideCaret(hWnd);
					iCursorX = iInputCount;
					if (iInputCount > iDispMax) {
						iCaretX = iDispMax;
						iDispStart = iInputCount-iDispMax;
					} else {
						iCaretX = iInputCount;
						iDispStart = 0;
					}
					iDispEnd = iInputCount;
					if (CheckStrZen2(lpInputBuffer, iDispStart))	iDispStart++;
					break;

				case VK_LEFT : //******************************* ←
					HideCaret(hWnd);
					if (iCursorX) {
						if ((iCursorX <= iDispStart) && iDispStart) {
							if (CheckStrZen2(lpInputBuffer, iDispStart - 1))	iDispStart-=2;
							else												iDispStart--;
							if (iInputCount - iDispStart <= iDispMax)	iDispEnd = iInputCount;
							else										iDispEnd = CheckStrZen(lpInputBuffer, iDispStart + iDispMax);
						}
						if (CheckStrZen2(lpInputBuffer, iCursorX - 1))	iCursorX-=2;
						else											iCursorX--;
						iCaretX = iCursorX - iDispStart;
					}
					break;

				case VK_RIGHT : //******************************* →
					HideCaret(hWnd);
					if (iCursorX < iInputCount) {
						if ((iCursorX >= iDispEnd) && (iDispEnd < iInputCount)) {
							if (CheckStrZen2(lpInputBuffer, iDispEnd + 1))		iDispEnd+=2;
							else												iDispEnd++;
							iDispStart = CheckStrZenR(lpInputBuffer, iDispEnd - iDispMax);
						}
						if (CheckStrZen2(lpInputBuffer, iCursorX + 1))	iCursorX+=2;
						else											iCursorX++;
						iCaretX = iCursorX - iDispStart;
					}
					break;

				case VK_DELETE : //******************************* DEL
					if (iCursorX < iInputCount) {
						int	iCS;

						if (iInputCount > 1 && _ismbclegal((lpInputBuffer[iCursorX]<<8) + lpInputBuffer[iCursorX+1]))	iCS = 2;	// 削除する文字が全角
						else																							iCS = 1;	// 削除する文字が半角

						for (i = iCursorX; i < iInputCount - iCS; i++) {	// シフト処理
							lpInputBuffer[i] = lpInputBuffer[i + iCS];
						}
						lpInputBuffer[i] = 0;	// NULL

						iInputCount -= iCS;		// 文字数－
						if (iInputCount - iDispStart <= iDispMax)	iDispEnd = iInputCount;	// 右端調整
						else										iDispEnd = CheckStrZen(lpInputBuffer, iDispStart + iDispMax);

						iDispStart0--;			// 更新マーク
					}
					break;

				case VK_BACK : //******************************* BS
					if (iCursorX) {
						SendMessage(hWnd, WM_KEYDOWN, VK_LEFT, 1L);		// ←
						SendMessage(hWnd, WM_KEYDOWN, VK_DELETE, 1L);	// DEL
					}
					return 0L;

				case VK_RETURN : //******************************* ENTER
					if (iInputCount) {		// テキスト追加（テスト）
						//******** テキスト追加
						new CMsgText(lpInputBuffer);
						//******** ラインバッファ初期化
						lpInputBuffer[0] = NULL;
						iInputCount =
						iDispStart = iDispStart0 =
						iDispEnd   = iDispEnd0	 =
						iCursorX   = iCaretX	 = 0;
						SetCaretPos(iCaretX * gVal.tmFont[2].tmAveCharWidth + INPUTWIN_WM, MSGWIN_H + INPUTWIN_HM);
						RedrawWindow(hWnd, NULL, NULL, RDW_INTERNALPAINT | RDW_INVALIDATE);		// 描画
						return 0L;
					}
					break;

				default :
					return DefWindowProc(hWnd, iMsg, wParam, lParam);
			}

			//******* 入力部描画
			if (iDispStart != iDispStart0 || iDispEnd != iDispEnd0) {
				TRYWP(hDC = GetDC(hWnd));

				//***************** 描画色設定
				clBack = GetTextColor(hDC);
				if (cOpt.GetCharMode())	SetTextColor(hDC, 0x00f0f0f0);
				else					SetTextColor(hDC, 0x00080808);

				//***************** 描画
				SelectObject(hDC, gVal.hFont[2]);	// フォント２選択
				PanelFontSetup(hDC);				// フォント初期設定
				TRYWP(DrawInputPanel(hDC));			// 背景ビットマップ
				DrawInputText(hDC);					// テキスト出力＆表示開始アドレス取得
				ReleaseDC(hWnd, hDC);

				//***************** 描画色戻す
				SetTextColor(hDC, clBack);
			}

			//******* カーソル表示
			SetCaretPos(iCaretX * gVal.tmFont[2].tmAveCharWidth + INPUTWIN_WM, MSGWIN_H + INPUTWIN_HM);
			ShowCaret(hWnd);

			return 0L;
		}
		//************************************ キー入力処理（２）
		case WM_CHAR :
		{
			int	i, iLW;

			for (i = 0, iLW = LOWORD(lParam); i < iLW; i++) {	// リピート
				switch (wParam) {
					case '\t' : //******************************* TAB
						SendMessage(hWnd, WM_CHAR, ' ', 8L);	// スペース８つ
						break;

					default :  //******************************* 文字入力
						if (wParam >= ' ') {
							int	i;

							if (iCursorX == iInputCount) {				//************ カーソルが末端の場合
								if (iInputCount >= 1023)	return 0L;	// 末端全角チェックは今のところしていない。
								lpInputBuffer[iInputCount  ] = wParam;
								lpInputBuffer[iInputCount+1] = NULL;
								iInputCount++;
								iCursorX++;
								iDispEnd = iInputCount;
							} else if (GetKeyState(VK_INSERT) & 0x01) {	//************ 上書きモード
								lpInputBuffer[iCursorX] = wParam;
								iCursorX++;
							} else {									//************ 挿入モード
								if (iInputCount >= 1023)	return 0L;
								for (i = iInputCount + 1; i > iCursorX; i--)	lpInputBuffer[i] = lpInputBuffer[i - 1];
								lpInputBuffer[iCursorX] = wParam;
								iInputCount++;
								iCursorX++;
								if (iInputCount - iDispStart <= iDispMax)	iDispEnd = iInputCount;
							}
							if (iCursorX - iDispStart > iDispMax) {
								iDispEnd = iCursorX;
								iDispStart = CheckStrZenR(lpInputBuffer, iDispEnd - iDispMax);
							}
							iCaretX = iCursorX - iDispStart;
						}
						break;
				}
			}
			SetCaretPos(iCaretX * gVal.tmFont[2].tmAveCharWidth + INPUTWIN_WM, MSGWIN_H + INPUTWIN_HM);
			RedrawWindow(hWnd, NULL, NULL, RDW_INTERNALPAINT | RDW_INVALIDATE);		// 描画
			return 0L;
		}

		//************************************ 入力フォーカス取得
		case WM_SETFOCUS :
		{
			TRYWP(CreateCaret(hWnd, NULL, gVal.tmFont[2].tmAveCharWidth / 3, gVal.tmFont[2].tmHeight));
			SetCaretPos(iCaretX * gVal.tmFont[2].tmAveCharWidth + INPUTWIN_WM, MSGWIN_H + INPUTWIN_HM);
			ShowCaret(hWnd);
			return 0L;
		}

		//************************************ 入力フォーカス喪失
		case WM_KILLFOCUS :
		{
			HideCaret(hWnd);
			DestroyCaret();
			return 0L;
		}

		//************************************ プログラム終了
		case WM_DESTROY :		// 終了処理
			{
				LPCMSGTEXT	lpPtr;

				lpPtr = cmtTopText.GetBottom()->GetPrev();
				while (lpPtr) {
					delete lpPtr->GetNext();
					lpPtr = lpPtr->GetPrev();
				}
			}
			free(lpMsgBmp);
			PostQuitMessage(0);
			return 0L;

		//************************************ default
		default :
			break;
	}

	return DefWindowProc(hWnd, iMsg, wParam, lParam);
}

//////////////////// メッセージパネル描画サブ
BOOL	DrawMsgPanel(HDC hDC)
{
	return (SetDIBitsToDevice(hDC, 0,   0, 256, 128, 0, 175, 127, 178, lpMsgBits, lpMsgBmi, DIB_RGB_COLORS)) ? TRUE : FALSE;
}

//////////////////// メッセージ表示サブ
// ※ SetTextAlign設定済み要。

//１．末端までのｎ行分をピックアップ
//２．横幅に入る文字数をチェック
//３．区切りを記録
//４．２・３の繰り返しで最終的に何ラインになるか調べる
//５．下からｎ行分を描画

BOOL	DrawMsgText(HDC hDC, LPCMSGTEXT lpListTop, int iFontHenght)
{
	int			i;
	int			iPosY,iLine;
	int			iIndexA,iIndexB;
	int			iDrawLines = 0;		// 最終的に何行になったか
	SIZE		szSize;

	LPCMSGTEXT	lpList;			// リストポインタ
	LPSTR		lpTxt;			// 文字列ポインタ

	LPSTR		lppTextPP[256];	// 文字列ポインタ列		いちおう２５６行分とっておく
	int			iStrLen[256];	// 出力文字数			同上

	iLine = (MSGWIN_H-MSGWIN_HM*2) / iFontHenght;
	lpList = lpListTop->GetBottom()->GetRelative(-(iLine-1));	// 末端から表示行数分さかのぼる。

	for (i = 0; i < iLine; i++) {
		lpTxt = lpList->GetText();
		if (lpTxt) {
			iIndexA = strlen(lpTxt);
			if (iIndexA) {

				// 横幅チェック
				TRY(GetTextExtentPoint32(hDC, lpTxt, iIndexA, &szSize));
				while (szSize.cx > MSGWIN_W-MSGWIN_WM*2) {
					iIndexA = 0;
					iIndexB = strlen(lpTxt);
					do {
						TRY(GetTextExtentPoint32(hDC, lpTxt, (iIndexA + iIndexB) / 2, &szSize));
						if (szSize.cx < MSGWIN_W-MSGWIN_WM*2)	iIndexA = (iIndexA + iIndexB) / 2;
						else									iIndexB = (iIndexA + iIndexB) / 2;
					} while ((iIndexB - iIndexA) > 1);
					iIndexA = CheckStrZen(lpTxt, iIndexB);		// 小さいほう	// 折り返しに全角文字がかかってないかチェック

					// 記録
					lppTextPP[iDrawLines]	= lpTxt;
					iStrLen[iDrawLines]		= iIndexA;
					iDrawLines++;

					// 再度横幅チェック
					lpTxt = &lpTxt[iIndexA];
					iIndexA = strlen(lpTxt);
					TRY(GetTextExtentPoint32(hDC, lpTxt, iIndexA, &szSize));
				}

				// 記録
				lppTextPP[iDrawLines]	= lpTxt;
				iStrLen[iDrawLines]		= iIndexA;
				iDrawLines++;
			}
		}
		lpList = lpList->GetNext();
		if (!lpList)	break;
	}

	// テキスト出力
	if (iDrawLines) {
		iPosY = MSGWIN_HM;
		if (iDrawLines < iLine)	i = 0;
		else					i = iDrawLines - iLine;
		for (; i < iDrawLines; i++) {
			TextOut(hDC, MSGWIN_WM, iPosY, lppTextPP[i], iStrLen[i]);
			iPosY += iFontHenght;
		}
	}

	return TRUE;
}


//////////////////// 入力パネル描画サブ
BOOL	DrawInputPanel(HDC hDC)
{
	return (SetDIBitsToDevice(hDC, 0, 128, 256,  48, 0, 175, 175,  48, lpMsgBits, lpMsgBmi, DIB_RGB_COLORS)) ? TRUE : FALSE;
}

//////////////////// 入力メッセージ表示サブ
void	DrawInputText(HDC hDC)
{
	TextOut(hDC, INPUTWIN_WM, MSGWIN_H+INPUTWIN_HM, &lpInputBuffer[iDispStart], iDispEnd - iDispStart);
}

//////////////////// 全角文字境界チェック
int	CheckStrZen(LPSTR lpStr, int iIndex)
{
	int	i,b;

	for (i = 0; i < iIndex;) {
		b = i;
		if (_ismbclegal((lpStr[i]<<8) + lpStr[i+1]))	i += 2;
		else											i++;
	}
	if (i > iIndex)	iIndex = b;	// かかっているなら１文字戻る

	return iIndex;
}

int	CheckStrZenR(LPSTR lpStr, int iIndex)	// 逆バージョン
{
	int	i,b,l;

	l = strlen(lpStr) - 1;
	for (i = l; i > iIndex;) {
		b = i;
		if (_ismbclegal((lpStr[i]<<8) + lpStr[i+1]))	i -= 2;
		else											i--;
	}
	if (i < iIndex)	iIndex = b;	// かかっているなら１文字戻る

	return iIndex;
}

BOOL	CheckStrZen2(LPSTR lpStr, int iIndex)	// ＢＯＯＬで返す版
{
	int	i,b;

	for (i = 0; i < iIndex;) {
		b = i;
		if (_ismbclegal((lpStr[i]<<8) + lpStr[i+1]))	i += 2;
		else											i++;
	}
	if (i > iIndex)	return TRUE;	// かかっているならＴＲＵＥ
	else			return FALSE;	// かかってないならＦＡＬＳＥ
}

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////// テキストリストクラス

///////////////////////// 静的メンバ初期化
LPCMSGTEXT	CMsgText::lpTop		= NULL;		// 常に基底オブジェクトアドレス
LPCMSGTEXT	CMsgText::lpBottom	= NULL;		// 末端オブジェクトアドレス
int			CMsgText::iDataCount = 0;		// データカウンタ

///////////////////////// コンストラクタ（テキスト無し）
CMsgText::CMsgText()
{
	InitPtr();
	lpText = NULL;			// テキスト無し
	iDataCount++;
}

///////////////////////// コンストラクタ（テキスト有り）
CMsgText::CMsgText(LPSTR lpNewText)
{
	InitPtr();
	lpText = NULL;			// テキスト無し
	if (lpNewText) NewText(lpNewText);		// ポインタがNULLの時は無視
	iDataCount++;
}

///////////////////////// コンストラクタ（挿入・テキスト有り）
CMsgText::CMsgText(LPSTR lpNewText, LPCMSGTEXT lpIns)
{
	if (!lpIns)	lpIns = lpBottom;		// NULLは末端と見なす。

	if (lpIns == lpBottom) {			// 挿入先が末端の場合は通常の末端追加処理
		InitPtr();
	} else {							// 
		if (!lpTop) {					// 挿入先が無い（オブジェクトが最初の１個目）の場合
			lpPrev = lpNext = NULL;
			lpTop  = lpBottom = this;	// 先頭＝末端＝基底オブジェクト
		} else {						// 挿入処理
			lpIns->lpNext->lpPrev = this;	lpNext = lpIns->lpNext;		// 次オブジェクトと繋ぐ
			lpIns->lpNext		  = this;	lpPrev = lpIns;				// 前オブジェクトと繋ぐ
		}
	}
	lpText = NULL;			// テキスト無し
	NewText(lpNewText);
	iDataCount++;
}

///////////////////////// コンストラクタ用初期化サブ
void	CMsgText::InitPtr()		// ******* ポンタ初期化サブ
{
	if (!lpTop) {					// 基底オブジェクト（最初の一個目）のみの処理
		lpPrev   = NULL;			// 前のオブジェクトは無い
		lpTop    = lpBottom = this;	// 先頭＝末端＝基底オブジェクト
	} else {						// 基底オブジェクト以外
		lpPrev   = lpBottom;		// それまでの末端が前のオブジェクトに
		lpBottom->lpNext = this;	// 前のオブジェクトの次ポインタ設定
		lpBottom = this;			// 末端に設定。
	}
	lpNext = NULL;					// 次は無い
}

///////////////////////// デストラクタ
CMsgText::~CMsgText()
{
	if (lpNext)	lpNext->lpPrev = lpPrev;	// 次オブジェクトから前オブジェクトへ繋ぐ
	else		lpBottom = lpPrev;			// 次が無い場合は前オブジェクトが末端になる
	if (lpPrev)	lpPrev->lpNext = lpNext;	// 前オブジェクトから次オブジェクトへ繋ぐ（次が無い場合はNULL）

	if (lpText)	delete[] lpText;	// テキスト破棄

	iDataCount--;
}

///////////////////////// 新規テキスト登録
void	CMsgText::NewText(LPSTR lpNewText)
{
	if (lpText) delete[] lpText;			// すでに存在するテキストは破棄
	lpText = new char[strlen(lpNewText)+1];	// テキストのメモリ確保
	if (lpText)	strcpy(lpText, lpNewText);	// テキストをコピー
	else		ODS("CMsgText::NewText Memory allocaton error.");	// メモリ確保エラー
}

///////////////////////// テキスト破棄
void	CMsgText::ClearText()
{
	if (lpText) {
		delete[] lpText;			// テキスト破棄
		lpText = NULL;
	}
}

///////////////////////// 相対アドレス取得
LPCMSGTEXT	CMsgText::GetRelative(int iNo)
{
	int			i;
	LPCMSGTEXT	lpPtr;

	if (!iNo) return this;		// ０なら本体。

	lpPtr = this;
	if (iNo > 0) {				// ＞０なら進める
		if (lpPtr == lpBottom) return lpBottom;
		for (i = 0; i < iNo; i++) {
			if (lpPtr == lpBottom) return lpBottom;
			lpPtr = lpPtr->lpNext;
		}
	} else {					// ＜０なら溯る
		if (lpPtr == lpTop) return lpTop;
		iNo = -iNo;
		for (i = 0; i < iNo; i++) {
			if (lpPtr == lpTop) return lpTop;
			lpPtr = lpPtr->lpPrev;
		}
	}
	return lpPtr;
}
