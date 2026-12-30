/*//////////////////////////////////////////////////////////////////////
	Direct3Z	a nucleus of DirectDraw and Direct3D programing
				極めていい加減なDirectDraw/3D用御助けルーチんズ
					Copryright 1997 Ryo Shi-3z
//////////////////////////////////////////////////////////////////////*/



// Project ACHOO
// 適当に修正中。
// ---------------------
// D3DRM3に対応(00.4.23)


#define D3Z_CODE

// includes
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ddraw.h>
#include <d3d.h>
#include <d3drmwin.h>
#include "direct3z.h"
#include "dbgout.h"
#include <windows.h>
#include <windowsx.h>
#include <winuser.h>
#define MAGICBYTES 2

// Macros....

#undef ATTEMPT
#define ATTEMPT(x) if (!(x)) goto exit_with_error
#undef MAX
#define MAX(x, y) ((x) > (y)) ? (x) : (y)
#undef MIN
#define MIN(x, y) ((x) > (y)) ? (y) : (x)
#undef ZEROMEM
#define ZEROMEM(x) memset(&x, 0, sizeof(x))


// Globals....

D3Zvars	D3Z; // D3Z構造体

static LPDIRECTDRAWSURFACE lpTextureSurf;
static D3DTEXTUREHANDLE	TextureHandle;
static LPDIRECT3DTEXTURE	lpTexture;


static BOOL bFoundHardwareDevice = FALSE; // ハードウェアデバイスが見つかったか？

// ありそうなスクリーンモードのデータ配列
static struct{
	int	x,y;
	int	bpp;
} TryMode[] = { {320,240,16},{320,240,8},{320,240,24},{640,480,16},{640,480,8},{640,480,24}};
static int numTryMode = 6;


///////////////////
// 関数プロトタイプ

	//内部処理系関数

static BOOL FAR PASCAL D3Z_DDEnumCallback(GUID FAR* lpGUID, 
			LPSTR lpDriverDesc, LPSTR lpDriverName, LPVOID lpContext);
static HRESULT WINAPI D3Z_D3DEnumDeviceCallBack(
	LPGUID lpGuid, LPSTR lpDeviceDescription, LPSTR lpDeviceName, 
	LPD3DDEVICEDESC lpHWDesc, LPD3DDEVICEDESC lpHELDesc, LPVOID lpContext) ;
static LPGUID D3Z_FindD3DDevice(D3DCOLORMODEL cm) ;
static DWORD bppToddbd(int bpp);

static BOOL ppm_getbyte(FILE *fp, char *newByte);
static BOOL ppm_getint(FILE *fp, int *newInt);
static BOOL loadPPMHeader(FILE *fp, DWORD *width, DWORD *height, int *maxgrey);

static HRESULT CALLBACK EnumTextureFormatsCallback(LPDDSURFACEDESC lpDDSD, LPVOID lpContext);
static HRESULT D3Z_ICreateSurface(LPDDSURFACEDESC , LPDIRECTDRAWSURFACE FAR *) ;
static HRESULT D3Z_IGetSurfDesc(LPDDSURFACEDESC,LPDIRECTDRAWSURFACE);
static BOOL D3Z_AddTexture(const char* imagefile);
static BOOL D3Z_ILoadTextureSurf(const char *imagefile, BOOL* bInVideo);
static BOOL D3Z_IGetTextureHandle(D3DTEXTUREHANDLE *);
static LPDIRECTDRAWSURFACE D3Z_ILoadSurface(LPDIRECTDRAW lpDD, LPCSTR lpName,
                   LPDDSURFACEDESC lpFormat, DWORD memoryflag);
    
static void D3Z_IReleaseTexture();
static void D3Z_IReleaseAllTextures(void);






//////////////////////////////////////////////////
//
//	Direct3Z ライブラリの初期化
//
//////////////////////////////////////////////////
BOOL D3Z_Initialize()
{
	OutputDebugString("D3Z:Direct3Z Initialize\n");

	ZeroMemory( &D3Z, sizeof( D3Z ) );
	
	// デフォルト値を設定
	
	// Z-buffer capabilities
	D3Z.dwZBufferBitDepth = 16;
	D3Z.dwZBufferMemType = DDSCAPS_SYSTEMMEMORY;		//	D3Z.dwZBufferMemType = DDSCAPS_VIDEOMEMORY;
	
	// Boolians
//	D3Z.bHardware3D = FALSE;		// De we have any 3D-accelaration hardware?
//	D3Z.bUseHEL = TRUE;				// Do the user want to use 'HEL'?
//	D3Z.bUseRGB = FALSE;			// Do the user want to use 'RGB-model'?
	D3Z.bHardware3D = TRUE;			// De we have any 3D-accelaration hardware?
	D3Z.bUseHEL = FALSE;			// Do the user want to use 'HEL'?
	D3Z.bUseRGB = TRUE;				// Do the user want to use 'RGB-model'?
	D3Z.g_bErrorOccured = FALSE;	// Do we have a error?
	D3Z.bInitialized = FALSE;		// Have we finished to initialize?
	D3Z.bUseWindow = TRUE;			// Window mode?
	D3Z.bIsActive = TRUE;			// Is Active?

	bFoundHardwareDevice = FALSE;	// Internal variable

	// Screen mode
	D3Z.ScreenW = 320;
	D3Z.ScreenH = 240;
	D3Z.BPP = 16;
	
	return TRUE;
}
//////////////////////////////////////////////////
//
//	Direct3Zへの解像度設定
//
//	この関数は、Direct3Zの内部変数に対してのみ作用する。
//　したがって、一度初期化したDirectDrawのモードを切り替えるわけではない。
//////////////////////////////////////////////////
BOOL D3Z_InitScreenMode(int w,int h,int bpp)
{
	D3Z.ScreenW = w;
	D3Z.ScreenH = h;
	D3Z.BPP = bpp;
	D3Z.bCustomScreenMode = TRUE; // ユーザがスクリーンモードを設定したというフラグ
	return TRUE;
}

//////////////////////////////////////////////////
//
//	Direct3ZへのHEL強制使用設定
//
//	この関数は、Direct3Zの内部変数に対してのみ作用する。
//　したがって、一度初期化したDirectDrawのモードを切り替えるわけではない。
//////////////////////////////////////////////////
BOOL D3Z_InitUseHEL(BOOL m)
{
	D3Z.bUseHEL = m; // TRUEのとき、HEL強制使用モード
	return TRUE;
}
//////////////////////////////////////////////////
//
//	Direct3ZへのRGBモデル強制使用設定
//
//	この関数は、Direct3Zの内部変数に対してのみ作用する。
//　したがって、一度初期化したDirectDrawのモードを切り替えるわけではない。
//////////////////////////////////////////////////
BOOL D3Z_InitUseRGB(BOOL m)
{
	D3Z.bUseRGB = m; // TRUEのとき、RGBモデル強制使用モード
	return TRUE;
}

//////////////////////////////////////////////////
//
//	Direct3Z オブジェクトのクリーンアップ
//
//////////////////////////////////////////////////
BOOL D3Z_Cleanup()
{
	OutputDebugString("D3Z:Direct3Z Cleanup\n");

	RELEASE(D3Z.lpD3DRM);
	RELEASE(D3Z.lpD3D);
	RELEASE(D3Z.lpZBuffer);
	RELEASE(D3Z.lpPrimary);
	RELEASE(D3Z.lpDD);
	D3Z.bInitialized = FALSE;
	return TRUE;
}

//////////////////////////////////////////////////
//
//	DirectDraw デバイスの列挙と選定
//
//////////////////////////////////////////////////

static BOOL FAR PASCAL D3Z_DDEnumCallback(GUID FAR* lpGUID, LPSTR lpDriverDesc, LPSTR lpDriverName, LPVOID lpContext)
{
	LPDIRECTDRAW lpDD;
	DDCAPS DriverCaps, HELCaps;
	
	ODSsz("Enumlate driver:%s", lpDriverName);
	
	if (lpGUID) {
		// DirectDraw オブジェクトを試験的に生成する
		if ( DirectDrawCreate(lpGUID, &lpDD, NULL) != DD_OK ) return FALSE;
    
		// DirectDrawの能力を取得
		memset(&DriverCaps, 0, sizeof(DDCAPS));
		DriverCaps.dwSize = sizeof(DDCAPS);
    
		memset(&HELCaps, 0, sizeof(DDCAPS));
		HELCaps.dwSize = sizeof(DDCAPS);
    
		if ( lpDD->GetCaps(&DriverCaps, &HELCaps) != DD_OK ) return FALSE;

		if (DriverCaps.dwCaps & DDCAPS_3D) {								// ハードウェア3D支援が期待できる場合
			if ( DriverCaps.ddsCaps.dwCaps & DDSCAPS_TEXTURE ) {			// なおかつテクスチャが使用できる場合、それを使う
				*(LPDIRECTDRAW*)lpContext = lpDD;
				D3Z.bHardware3D = TRUE;

				D3Z.lpDriverName = (LPSTR)malloc(sizeof(lpDriverName));
				memcpy(D3Z.lpDriverName,lpDriverName,sizeof(lpDriverName));

				ODSsz("Selected driver:%s", lpDriverName);

				return DDENUMRET_CANCEL;
			}
		}
		// このドライバじゃ駄目なので次をためそう
		*(LPDIRECTDRAW*)lpContext = NULL;
		lpDD->Release();
	}

	return DDENUMRET_OK;
}

//////////////////////////////////////////////////
//
//	DirectDrawオブジェクトを作成する(フルスクリーン)
//
//////////////////////////////////////////////////
BOOL D3Z_CreateDirectDraw(HWND hwnd)
{
	HRESULT	ddrval;
    DDCAPS DriverCaps, HELCaps;

	D3Z.hwnd = hwnd;

	// 既に lpDD が確保してある場合、関連するオブジェクトを破棄
	D3Z_Cleanup();
	
	// DirectDrawドライバを列挙する
	if(!D3Z.bUseHEL)
		ddrval = DirectDrawEnumerate(D3Z_DDEnumCallback, &D3Z.lpDD);
	
	// 列挙によってDirectDrawドライバが決定しなかった場合、HELを用いる
	if (!D3Z.lpDD)
		TRY_DD(DirectDrawCreate(NULL, &D3Z.lpDD, NULL));

	// DirectDrawハードウェア能力を取得
	
	memset(&DriverCaps, 0, sizeof(DDCAPS));
	DriverCaps.dwSize = sizeof(DDCAPS);

	memset(&HELCaps, 0, sizeof(DDCAPS));
	HELCaps.dwSize = sizeof(DDCAPS);

	D3Z.lpDD->GetCaps(&DriverCaps, &HELCaps);
	
	// カラーモデル決定
	if(!D3Z.bUseRGB)
		D3Z.model = D3DCOLOR_MONO; // デフォルトでは高速なMONO(RAMP)モデル
	else
		D3Z.model = D3DCOLOR_RGB; // RGBモデルの選択も可能
	if(!D3Z.bUseHEL){
		if (DriverCaps.dwCaps & DDCAPS_3D && 
			DriverCaps.ddsCaps.dwCaps & DDSCAPS_TEXTURE ) {
			// 3Dハードウェア支援＋テクスチャ能力有りの場合のみ、RGBモデルに
			D3Z.model = D3DCOLOR_RGB;
		}
	}

	// 画面占有モード
	// full screen
	if(D3Z.lpDD->SetCooperativeLevel( hwnd, 
			DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWMODEX )!=DD_OK){
		if(D3Z.lpDD->SetCooperativeLevel( hwnd, 
			DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN )!=DD_OK){
			OutputDebugString("D3Z:Error: failed to Set Cooperative Level!");
			return FALSE;
		}
	}


	// ディスプレイモード設定
	if(D3Z.lpDD->SetDisplayMode( D3Z.ScreenW, D3Z.ScreenH, D3Z.BPP ) != DD_OK){
		if(!D3Z.bCustomScreenMode){
			// デフォルトの解像度で初期化できなかった場合、典型的なディスプレイモードを
			// 順次試していく。
			for(int i=0; i < numTryMode ; i++){
				char str[200];
				sprintf(str,"D3Z:Try %d %d %d\n",TryMode[i].x,TryMode[i].y,TryMode[i].bpp);
				OutputDebugString(str);

				if(D3Z.lpDD->SetDisplayMode( TryMode[i].x,TryMode[i].y,TryMode[i].bpp )!=DD_OK)
					continue;

				D3Z.ScreenW = TryMode[i].x;
				D3Z.ScreenH = TryMode[i].y;
				D3Z.BPP = TryMode[i].bpp;
				
				break;

			}
			if(i == numTryMode){
				OutputDebugString("D3Z:Error: failed to Set Display Mode!\n");
				OutputDebugString("D3Z:I'll try to run at Window mode");

				// 全ての解像度に失敗した場合、仕方ないのでWindowモードでの実行を試みる。
				D3Z_Cleanup();
				return D3Z_CreateDirectDrawWin(hwnd);
			}
		}else{//ユーザ指定の解像度で初期化できなかった場合、Windowモードでの実行を試みる。
			OutputDebugString("D3Z:Error: failed to Set Display Mode!\n");
			OutputDebugString("D3Z:custom display mode can not use!\n");
			OutputDebugString("D3Z:I'll try to run at Window mode");

			// 全ての解像度に失敗した場合、仕方ないのでWindowモードでの実行を試みる。
			D3Z_Cleanup();
//			return D3Z_CreateDirectDrawWin(hwnd);
		}
	}

	char str[200];
	sprintf(str,"D3Z:screen mode decided %d %d %d\n",D3Z.ScreenW,D3Z.ScreenH,D3Z.BPP);
	OutputDebugString(str);

	
	
	// サーフェス生成
	DDSURFACEDESC ddsd;	//サーフェス記述子
	
	ZeroMemory( &ddsd, sizeof( ddsd ) );
	ddsd.dwSize = sizeof( ddsd );
	ddsd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
	ddsd.ddsCaps.dwCaps =	DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | 
							DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE;
	ddsd.dwBackBufferCount = 1;

	// プライマリサーフェスを生成
	TRY_DD(D3Z.lpDD->CreateSurface( &ddsd, &D3Z.lpPrimary, NULL ));
	
	// バックバッファへのインターフェースを取得
	DDSCAPS ddscaps;
	
	ddscaps.dwCaps = DDSCAPS_BACKBUFFER;
	ddrval = D3Z.lpPrimary->GetAttachedSurface( &ddscaps, &D3Z.lpBackBuffer );
	
	// 初期化済みフラグを立てる
	D3Z.bInitialized = TRUE;
	
	return TRUE;
}
//////////////////////////////////////////////////
//
//	DirectDrawオブジェクトを作成する(ウィンドウ)
//
//////////////////////////////////////////////////
BOOL D3Z_CreateDirectDrawWin(HWND hwnd)
{
    DDCAPS DriverCaps, HELCaps;
	HDC	dc;
	POINT pAdj;

	D3Z.hwnd = hwnd;

	OutputDebugString("D3Z:CreateDirectDrawWin\n");

	// 既に lpDD が確保してある場合、関連するオブジェクトを破棄
	D3Z_Cleanup();

	// BPPを取得
	dc = GetDC(hwnd);
	D3Z.BPP = GetDeviceCaps(dc, BITSPIXEL);
    ReleaseDC(hwnd, dc);

	GetClientRect(hwnd,&D3Z.rcClient);
	pAdj.x = pAdj.y =0 ;
	ClientToScreen(hwnd,&pAdj);
	D3Z.rcClient.left += pAdj.x;D3Z.rcClient.top += pAdj.y;
	D3Z.rcClient.right += pAdj.x;D3Z.rcClient.bottom += pAdj.y;
	D3Z.ScreenW = D3Z.rcClient.right - D3Z.rcClient.left;
	D3Z.ScreenH = D3Z.rcClient.bottom - D3Z.rcClient.top;


	// DirectDrawドライバを生成する

	// ウィンドウ・モードではプライマリドライバ(NULLによるデフォルト）を使う	→ウィンドウモードではプライマリドライバ以外は使用不可。
	TRY_DD(DirectDrawCreate(NULL, &D3Z.lpDD, NULL));

//	// DirectDrawドライバを列挙する
//	if (!D3Z.bUseHEL)		TRY_DD(DirectDrawEnumerate(D3Z_DDEnumCallback, &D3Z.lpDD));
//
//	// 列挙によってDirectDrawドライバが決定しなかった場合、HELを用いる
//	if (!D3Z.lpDD) {
//		TRY_DD(DirectDrawCreate(NULL, &D3Z.lpDD, NULL));
////		D3Z.bUseHEL = TRUE;			// ＨＥＬ使う
////		D3Z.bHardware3D = FALSE;	// ハードウェア使わない
//	}

	// DirectDrawハードウェア能力を取得
	memset(&DriverCaps, 0, sizeof(DDCAPS));
	DriverCaps.dwSize = sizeof(DDCAPS);
	memset(&HELCaps, 0, sizeof(DDCAPS));
	HELCaps.dwSize = sizeof(DDCAPS);
	D3Z.lpDD->GetCaps(&DriverCaps, &HELCaps);
	if (DriverCaps.dwCaps & DDCAPS_NOHARDWARE) {	// ハードウェアが無いようだな。
		D3Z.bUseHEL = TRUE;			// ＨＥＬ使う
		D3Z.bHardware3D = FALSE;	// ハードウェア使わない
		D3Z.bUseRGB = FALSE;		// ＭＯＮＯモデル
	}

	// カラーモデル決定
	if(!D3Z.bUseRGB)	D3Z.model = D3DCOLOR_MONO;	// デフォルトでは高速なMONO(RAMP)モデル
	else				D3Z.model = D3DCOLOR_RGB;	// RGBモデルの選択も可能

	if(!D3Z.bUseHEL){
		if (DriverCaps.dwCaps & DDCAPS_3D && 
			DriverCaps.ddsCaps.dwCaps & DDSCAPS_TEXTURE ) {
			// 3Dハードウェア支援＋テクスチャ能力有りの場合のみ、RGBモデルに
			D3Z.model = D3DCOLOR_RGB;
		}
	}

	// 協調レベル設定
	TRY_DD(D3Z.lpDD->SetCooperativeLevel( hwnd, DDSCL_NORMAL));

	// サーフェス生成
	DDSURFACEDESC ddsd;	//サーフェス記述子

	ZeroMemory( &ddsd, sizeof( ddsd ) );
	ddsd.dwSize = sizeof( ddsd );
	ddsd.dwFlags = DDSD_CAPS;
	ddsd.ddsCaps.dwCaps =	DDSCAPS_PRIMARYSURFACE;		// プライマリサーフェスを生成
	TRY_DD(D3Z.lpDD->CreateSurface( &ddsd, &D3Z.lpPrimary, NULL ));

	// バックバッファをつくる
    ddsd.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_CAPS;
    ddsd.dwWidth = D3Z.ScreenW;
    ddsd.dwHeight = D3Z.ScreenH;
    ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE;

    if (D3Z.bHardware3D)	ddsd.ddsCaps.dwCaps |= DDSCAPS_VIDEOMEMORY;
    else			        ddsd.ddsCaps.dwCaps |= DDSCAPS_SYSTEMMEMORY;

	TRY_DD(D3Z.lpDD->CreateSurface( &ddsd, &D3Z.lpBackBuffer, NULL ));

	// クリッパーを初期化・アタッチ
	TRY_DD(D3Z.lpDD->CreateClipper(0,&D3Z.lpClipper,NULL));
	TRY_DD(D3Z.lpClipper->SetHWnd(0,hwnd));
    TRY_DD(D3Z.lpPrimary->SetClipper(D3Z.lpClipper));


	D3Z.bUseWindow = TRUE;

	return TRUE;
}

//////////////////////////////////////////////////
//
//	Direct3Dデバイス列挙コールバック
//
//////////////////////////////////////////////////
struct D3DDeviceInfo {
	D3DCOLORMODEL cm;
	LPGUID        lpHWGuid;
	D3DDEVICEDESC HWDeviceDesc;
	LPGUID        lpSWGuid;
	D3DDEVICEDESC SWDeviceDesc;
} ;
static HRESULT WINAPI D3Z_D3DEnumDeviceCallBack(
	LPGUID lpGuid, LPSTR lpDeviceDescription, LPSTR lpDeviceName, 
	LPD3DDEVICEDESC lpHWDesc, LPD3DDEVICEDESC lpHELDesc, LPVOID lpContext) 
{
	if (bFoundHardwareDevice) return D3DENUMRET_OK;		// すでに見つかっているなら探す必要はない /

	ODSsz("Enumlate device:%s ", lpDeviceName);

	D3DDeviceInfo* pInfo = (D3DDeviceInfo *)lpContext;
	if ( !D3Z.bUseHEL ) {								// ハードウェア仕様に指定カラーモデルがあるなら /
		if (lpHWDesc->dcmColorModel & pInfo->cm) {		// Zバッファが使えるかどうか確認する /
			if ((lpHWDesc->dwDeviceZBufferBitDepth & DDBD_16) ||
				(lpHWDesc->dwDeviceZBufferBitDepth & DDBD_24) ||
				(lpHWDesc->dwDeviceZBufferBitDepth & DDBD_32)) {

				// OK, あとで使うためにHALの仕様を記録する /
				memcpy(&pInfo->HWDeviceDesc, lpHWDesc, sizeof(D3DDEVICEDESC));
				D3Z.lpDeviceName = (LPSTR)malloc(sizeof(lpDeviceName));
				memcpy(D3Z.lpDeviceName,lpDeviceName,sizeof(lpDeviceName));

				// GUIDも記録 /
				pInfo->lpHWGuid = lpGuid;

				// 見つかったのでもう探す必要はない /
				bFoundHardwareDevice = TRUE;
				D3Z.bHardware3D = TRUE;

				ODSsz("Selected device:%s ", lpDeviceName);
			}
			return D3DENUMRET_OK;
		}
	}

	// ソフトウェア仕様に指定カラーモデルがあるなら /
	if (lpHELDesc->dcmColorModel & pInfo->cm) {
		if ( !pInfo->lpSWGuid ) {
			// HELの仕様を記録する /
			memcpy(&pInfo->SWDeviceDesc, lpHELDesc, sizeof(D3DDEVICEDESC));

			// GUIDも記録 /
			pInfo->lpSWGuid = lpGuid;

			ODSsz("Selected device:%s ", lpDeviceName);
		}
	}
	return D3DENUMRET_OK;
}

// Conversion to the DDraw specific bitdepth #defines(from viewer.cpp)
static DWORD bppToddbd(int bpp)
{
    switch(bpp) {
    case 1:
        return DDBD_1;
    case 2:
        return DDBD_2;
    case 4:
        return DDBD_4;
    case 8:
        return DDBD_8;
    case 16:
        return DDBD_16;
    case 24:
        return DDBD_24;
    case 32:
        return DDBD_32;
    }
    return 0;
}


//////////////////////////////////////////////////
//
//	カラーモデルに合致したデバイスを検索する
//
//////////////////////////////////////////////////
static LPGUID D3Z_FindD3DDevice(D3DCOLORMODEL cm) 
{
	static D3DFINDDEVICERESULT result;
	static GUID guidOk;
	HRESULT error;
	DWORD dwZBufferMemType, dwZBufferBitDepth;
	D3DDeviceInfo deviceInfo;      // 3D device情報
	LPGUID lpD3DDeviceGuid = NULL; // 3D deviceのGUID
	memset(&deviceInfo, 0, sizeof(D3DDeviceInfo));
	deviceInfo.cm = cm;

	if (FAILED(D3Z.lpDD->QueryInterface(IID_IDirect3D2, (void**) &D3Z.lpD3D) )) {
		OutputDebugString("D3Z:Error:Failed to QI Direct3D2 from DirectDraw\n");
		D3Z.lpDD->Release();
		D3Z.lpDD = 0;
		return NULL;
	}

	// Enumerate the drivers
	bFoundHardwareDevice = FALSE; // フラグをリセット
	error = D3Z.lpD3D->EnumDevices(D3Z_D3DEnumDeviceCallBack, &deviceInfo);

	// ハードウェアデバイスが見つかったかどうか /
//	if (  (deviceInfo.lpHWGuid) && (!D3Z.bUseWindow)) {
	if (  (deviceInfo.lpHWGuid) ) {
		// あるので、Zバッファはビデオメモリに置く /
		dwZBufferMemType = DDSCAPS_VIDEOMEMORY;

		// 16bitから順に可能なZバッファの深さを調べ、設定する /
		if (deviceInfo.HWDeviceDesc.dwDeviceZBufferBitDepth & DDBD_16) {
			dwZBufferBitDepth = 16;
		} else if (deviceInfo.HWDeviceDesc.dwDeviceZBufferBitDepth & DDBD_24) {
			dwZBufferBitDepth = 24;
		} else if (deviceInfo.HWDeviceDesc.dwDeviceZBufferBitDepth & DDBD_32) {
			dwZBufferBitDepth = 32;
		} else {
			dwZBufferBitDepth = 0;
		}
    
		// ハードウェアデバイスのGUIDを設定 /
		guidOk = *deviceInfo.lpHWGuid;
		lpD3DDeviceGuid = &guidOk;
		OutputDebugString("D3Z:I'll use HAL\n");
	} else {
		// ハードウェアデバイスがないので、Zバッファはシステムメモリへ /
		dwZBufferMemType = DDSCAPS_SYSTEMMEMORY;

		// Zバッファの深さは16ビット /
		dwZBufferBitDepth = 16;

		// ソフトウェアデバイスのGUIDを指定 /
		guidOk = *deviceInfo.lpSWGuid;
		lpD3DDeviceGuid = &guidOk;
		OutputDebugString("D3Z:I'll use HEL\n");
	}

	char str[200];
	sprintf(str,"D3Z:DeviceGuid %x\n",((DWORD*)&guidOk)[0]);
	OutputDebugString(str);


	// Zバッファの作成 /
	if ( dwZBufferBitDepth ) {
		DDSURFACEDESC ddsd;
		ZeroMemory( &ddsd, sizeof( ddsd ) );
		ddsd.dwSize = sizeof( ddsd );
		D3Z.lpBackBuffer->GetSurfaceDesc( &ddsd );
		ddsd.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_CAPS 
						| DDSD_ZBUFFERBITDEPTH;
		ddsd.ddsCaps.dwCaps = DDSCAPS_ZBUFFER | dwZBufferMemType;
		ddsd.dwZBufferBitDepth = dwZBufferBitDepth;
		D3Z.lpDD->CreateSurface(&ddsd, &D3Z.lpZBuffer, NULL);
		if ( D3Z.lpBackBuffer->AddAttachedSurface(D3Z.lpZBuffer) != DD_OK )
			return 0;
	}


	return lpD3DDeviceGuid;
}

//////////////////////////////////////////////////
//
//	Direct3D RMのセットアップ
//
//////////////////////////////////////////////////
BOOL D3Z_SetupDirect3DRM()
{
	
	OutputDebugString("D3Z:CreateD3DRM\n");

	// Direct3DRMオブジェクト生成
	if(D3Z.lpD3DRM == 0){
		if(Direct3DRMCreate(&D3Z.lpOldD3DRM) != D3DRM_OK){
			D3Z_Cleanup();
			return FALSE;
		
		}
		// 新しいDirect3DRMオブジェクトへのインターフェースを取得
		if( D3Z.lpOldD3DRM->QueryInterface(IID_IDirect3DRM3, 
											(void **)&D3Z.lpD3DRM) != D3DRM_OK)
		{
			RELEASE(D3Z.lpOldD3DRM);
			D3Z_Cleanup();return FALSE;
		}
		RELEASE(D3Z.lpOldD3DRM);
		

	}
	
	if(D3Z.BPP == 8){

		OutputDebugString("D3Z:palettized \n");

		// 256色モードの場合、パレットを生成し、割り当てる
        /*
         * Get the current palette.
         */
        HDC hdc = GetDC(NULL);
        GetSystemPaletteEntries(hdc, 0, (1 << 8), D3Z.rPal);
        ReleaseDC(NULL, hdc);

		int i;
		if(D3Z.bUseWindow){
            for (i = 0; i < 10; i++) D3Z.rPal[i].peFlags = D3DPAL_READONLY;
            for (i = 10; i < 256 - 10; i++) D3Z.rPal[i].peFlags = D3DPAL_FREE | PC_RESERVED;
            for (i = 256 - 10; i < 256; i++) D3Z.rPal[i].peFlags = D3DPAL_READONLY;
		}else{
	  		for (int i = 0; i < 255; i++) {
				D3Z.rPal[i].peFlags = D3DPAL_FREE | PC_RESERVED;
			}
		}
		D3Z.lpDD->CreatePalette(DDPCAPS_8BIT | DDPCAPS_INITIALIZE, 
								D3Z.rPal, &D3Z.lpPalette, NULL);
		D3Z.lpBackBuffer->SetPalette(D3Z.lpPalette);
		D3Z.lpPrimary->SetPalette(D3Z.lpPalette);

	}
	
	if( D3Z.lpD3DDevice == 0 ){
		// Direct3Dデバイスを生成する
		
		LPGUID guid ;

		guid = FALSE;
		guid = D3Z_FindD3DDevice(D3Z.model); //デバイスを探す
		if(!guid){ D3Z_Cleanup(); OutputDebugString("D3Z:Error:Fail to Direct3D create \n ");return FALSE;}

		if( D3Z.lpD3D->CreateDevice(*(LPGUID)guid,D3Z.lpBackBuffer, &D3Z.lpD3DDevice) != D3D_OK) {
			OutputDebugString("D3Z:Can't Create Direct3DDevice2 from Direct3D2\n");
			D3Z_Cleanup();return FALSE;
		}

		// D3D-RMデバイス生成
		TRY_D3DRM(D3Z.lpD3DRM->CreateDeviceFromD3D(D3Z.lpD3D, D3Z.lpD3DDevice,&D3Z.lpD3DRMDevice));
		D3Z.lpD3DRMDevice->SetBufferCount(2);

		D3Z.lpD3DRMDevice->SetStateChangeOptions(D3DRMSTATECHANGE_RENDER, 0, D3DRMSTATECHANGE_NONVOLATILE);		// レンダリング状態変更チェックＯＮ
		D3Z.lpD3DRMDevice->SetStateChangeOptions(D3DRMSTATECHANGE_LIGHT,  0, D3DRMSTATECHANGE_NONVOLATILE);		// ライティング状態変更チェックＯＮ

		if(D3Z.BPP == 8){
			D3Z.lpD3DRMDevice->SetDither(FALSE);
			D3Z.lpD3DRMDevice->SetQuality(D3DRMRENDER_FLAT);
			D3Z.lpD3DRMDevice->SetTextureQuality(D3DRMTEXTURE_NEAREST);
			D3Z.lpD3DRMDevice->SetShades(8);
		}else{
			D3Z.lpD3DRM->SetDefaultTextureColors(64);
			D3Z.lpD3DRM->SetDefaultTextureShades(32);
			D3Z.lpD3DRMDevice->SetDither(FALSE);
			D3Z.lpD3DRMDevice->SetQuality(D3DRMRENDER_GOURAUD);
			D3Z.lpD3DRMDevice->SetTextureQuality(D3DRMTEXTURE_LINEAR);
			D3Z.lpD3DRMDevice->SetShades(32);
		}
	}
	return TRUE;
}


//////////////////////////////////////////////////
//
//	Direct3D RMのセットアップ(外部呼出用)
//
//////////////////////////////////////////////////
BOOL D3Z_CreateDirect3DRM()
{
	return D3Z_SetupDirect3DRM();
}

//////////////////////////////////////////////////
//
//	実行時にフルスクリーン/ウィンドウモードを切り替える
//
//////////////////////////////////////////////////
BOOL D3Z_ChangeDisplayMode(int t)
{
    DDCAPS DriverCaps, HELCaps;
	HDC	dc;
	POINT pAdj;
	BOOL Is3D;
	HWND	hwnd;
	DDSURFACEDESC ddsd;	//サーフェス記述子

	hwnd = D3Z.hwnd;

	OutputDebugString("D3Z:Change Display Mode\n");

	Is3D = FALSE;
	if(D3Z.lpD3DRM)Is3D = TRUE;

	RELEASE(D3Z.viewport);
	RELEASE(D3Z.lpD3DRMDevice);
	RELEASE(D3Z.lpD3DDevice);
	RELEASE(D3Z.lpD3D);
	RELEASE(D3Z.lpPalette);
	RELEASE(D3Z.lpZBuffer);
	RELEASE(D3Z.lpBackBuffer);
	RELEASE(D3Z.lpClipper);
	RELEASE(D3Z.lpPrimary);
	RELEASE(D3Z.lpDD);
	
	if(t == 0){// Default
		if(D3Z.bUseWindow)t = 1; else t = 2;
		
	}
	D3Z.bDisableFlip = TRUE;

	switch(t){
		case 1: // Change to Fullscreen mode
			// DirectDrawドライバを列挙する
			if(!D3Z.bUseHEL)
				DirectDrawEnumerate(D3Z_DDEnumCallback, &D3Z.lpDD);
			
			// 列挙によってDirectDrawドライバが決定しなかった場合、HELを用いる
			if (!D3Z.lpDD)
				TRY_DD(DirectDrawCreate(NULL, &D3Z.lpDD, NULL));
			
			// DirectDrawハードウェア能力を取得
			
			memset(&DriverCaps, 0, sizeof(DDCAPS));
			DriverCaps.dwSize = sizeof(DDCAPS);

			memset(&HELCaps, 0, sizeof(DDCAPS));
			HELCaps.dwSize = sizeof(DDCAPS);

			D3Z.lpDD->GetCaps(&DriverCaps, &HELCaps);
			
			// カラーモデル決定
			if(!D3Z.bUseRGB)
				D3Z.model = D3DCOLOR_MONO; // デフォルトでは高速なMONO(RAMP)モデル
			else
				D3Z.model = D3DCOLOR_RGB; // RGBモデルの選択も可能
			if(!D3Z.bUseHEL){
				if (DriverCaps.dwCaps & DDCAPS_3D && 
					DriverCaps.ddsCaps.dwCaps & DDSCAPS_TEXTURE ) {
					// 3Dハードウェア支援＋テクスチャ能力有りの場合のみ、RGBモデルに
					D3Z.model = D3DCOLOR_RGB;
				}
			}

			// 画面占有モード
			// full screen
			if(D3Z.lpDD->SetCooperativeLevel( hwnd, 
					DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWMODEX )!=DD_OK){
				if(D3Z.lpDD->SetCooperativeLevel( hwnd, 
					DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN )!=DD_OK){
					OutputDebugString("D3Z:Error: failed to Set Cooperative Level!");
					return FALSE;
				}
			}


			// ディスプレイモード設定
			if(D3Z.lpDD->SetDisplayMode( D3Z.ScreenW, D3Z.ScreenH, D3Z.BPP ) != DD_OK){
				if(!D3Z.bCustomScreenMode){
					// デフォルトの解像度で初期化できなかった場合、典型的なディスプレイモードを
					// 順次試していく。
					for(int i=0; i < numTryMode ; i++){
						char str[200];
						sprintf(str,"D3Z:Try %d %d %d\n",TryMode[i].x,TryMode[i].y,TryMode[i].bpp);
						OutputDebugString(str);

						if(D3Z.lpDD->SetDisplayMode( TryMode[i].x,TryMode[i].y,TryMode[i].bpp )!=DD_OK)
							continue;

						D3Z.ScreenW = TryMode[i].x;
						D3Z.ScreenH = TryMode[i].y;
						D3Z.BPP = TryMode[i].bpp;
						
						break;

					}
					if(i == numTryMode){
						OutputDebugString("D3Z:Error: failed to Set Display Mode!\n");
						OutputDebugString("D3Z:I'll try to run at Window mode");

						// 全ての解像度に失敗した場合、仕方ないのでWindowモードでの実行を試みる。
						D3Z_Cleanup();
						return D3Z_CreateDirectDrawWin(hwnd);
					}
				}else{//ユーザ指定の解像度で初期化できなかった場合、Windowモードでの実行を試みる。
					OutputDebugString("D3Z:Error: failed to Set Display Mode!\n");
					OutputDebugString("D3Z:custom display mode can not use!\n");
					OutputDebugString("D3Z:I'll try to run at Window mode");

					// 全ての解像度に失敗した場合、仕方ないのでWindowモードでの実行を試みる。
					D3Z_Cleanup();
					return D3Z_CreateDirectDrawWin(hwnd);
				}
			}

			char str[200];
			sprintf(str,"D3Z:screen mode decided %d %d %d\n",D3Z.ScreenW,D3Z.ScreenH,D3Z.BPP);
			OutputDebugString(str);

			
			
			// サーフェス生成
			
			ZeroMemory( &ddsd, sizeof( ddsd ) );
			ddsd.dwSize = sizeof( ddsd );
			ddsd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
			ddsd.ddsCaps.dwCaps =	DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | 
									DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE;
			ddsd.dwBackBufferCount = 1;

			// プライマリサーフェスを生成
			TRY_DD(D3Z.lpDD->CreateSurface( &ddsd, &D3Z.lpPrimary, NULL ));
			
			// バックバッファへのインターフェースを取得
			DDSCAPS ddscaps;
			
			ddscaps.dwCaps = DDSCAPS_BACKBUFFER;
			D3Z.lpPrimary->GetAttachedSurface( &ddscaps, &D3Z.lpBackBuffer );
			
			// 初期化済みフラグを立てる
			D3Z.bInitialized = TRUE;
			D3Z.bUseWindow = FALSE;
			
			break;
		case 2: // Change to Window mode

			dc = GetDC(hwnd);
			D3Z.BPP = GetDeviceCaps(dc, BITSPIXEL);
			ReleaseDC(hwnd, dc);

			GetClientRect(hwnd,&D3Z.rcClient);
			pAdj.x = pAdj.y =0 ;
			ClientToScreen(hwnd,&pAdj);
			D3Z.rcClient.left += pAdj.x;D3Z.rcClient.top += pAdj.y;
			D3Z.rcClient.right += pAdj.x;D3Z.rcClient.bottom += pAdj.y;
			D3Z.ScreenW = D3Z.rcClient.right - D3Z.rcClient.left;
			D3Z.ScreenH = D3Z.rcClient.bottom - D3Z.rcClient.top;


			// DirectDrawドライバを生成する
			// ウィンドウ・モードではプライマリドライバ(NULLによるデフォルト）を使う
			TRY_DD(DirectDrawCreate(NULL, &D3Z.lpDD, NULL));

			// DirectDrawハードウェア能力を取得

			memset(&DriverCaps, 0, sizeof(DDCAPS));
			DriverCaps.dwSize = sizeof(DDCAPS);

			memset(&HELCaps, 0, sizeof(DDCAPS));
			HELCaps.dwSize = sizeof(DDCAPS);

			D3Z.lpDD->GetCaps(&DriverCaps, &HELCaps);


			// カラーモデル決定
			D3Z.model = D3DCOLOR_MONO; // デフォルトでは高速なMONO(RAMP)モデル
			if(!D3Z.bUseHEL){		// ← コメント化解除
				if (DriverCaps.dwCaps & DDCAPS_3D && 
					DriverCaps.ddsCaps.dwCaps & DDSCAPS_TEXTURE ) {
					// 3Dハードウェア支援＋テクスチャ能力有りの場合のみ、RGBモデルに
					D3Z.model = D3DCOLOR_RGB;
				}
			}

			// 協調レベル設定
			TRY_DD(D3Z.lpDD->SetCooperativeLevel( hwnd, DDSCL_NORMAL));

			// サーフェス生成

			ZeroMemory( &ddsd, sizeof( ddsd ) );
			ddsd.dwSize = sizeof( ddsd );
			ddsd.dwFlags = DDSD_CAPS;
			ddsd.ddsCaps.dwCaps =	DDSCAPS_PRIMARYSURFACE ;
			// プライマリサーフェスを生成
			TRY_DD(D3Z.lpDD->CreateSurface( &ddsd, &D3Z.lpPrimary, NULL ));

			// バックバッファをつくる

			ddsd.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_CAPS;
			ddsd.dwWidth = D3Z.ScreenW;
			ddsd.dwHeight = D3Z.ScreenH;
			ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE;

			if (D3Z.bHardware3D)
			ddsd.ddsCaps.dwCaps |= DDSCAPS_VIDEOMEMORY;
			else
			ddsd.ddsCaps.dwCaps |= DDSCAPS_SYSTEMMEMORY;

			TRY_DD(D3Z.lpDD->CreateSurface( &ddsd, &D3Z.lpBackBuffer, NULL ));

			// クリッパーを初期化・アタッチ

			TRY_DD(D3Z.lpDD->CreateClipper(0,&D3Z.lpClipper,NULL));
			TRY_DD(D3Z.lpClipper->SetHWnd(0,hwnd));
			TRY_DD(D3Z.lpPrimary->SetClipper(D3Z.lpClipper));


			D3Z.bUseWindow = TRUE;
			


			break;
	}

	if(Is3D){
		D3Z_SetupDirect3DRM();
	}
	D3Z.bDisableFlip = FALSE;
	return TRUE;
}

//////////////////////////////////////////////////
//
//	実行時にウィンドウモードをリサイズする
//
//////////////////////////////////////////////////
// 注１：viewport初期化される
// 注２：MONOモデル固定
BOOL D3Z_ResizeWindow(HWND hwnd,int w,int h)
{
    DDCAPS DriverCaps, HELCaps;
	HDC	dc;
	POINT pAdj;
	BOOL Is3D;
	DDSURFACEDESC ddsd;	//サーフェス記述子

	D3Z.hwnd = hwnd;

	OutputDebugString("D3Z:Resize Window\n");
	if(!D3Z.bUseWindow)return FALSE;

	Is3D = FALSE;
	if(D3Z.lpD3DRM)Is3D = TRUE;

	RELEASE(D3Z.viewport);
	RELEASE(D3Z.lpD3DRMDevice);
	RELEASE(D3Z.lpD3DDevice);
	RELEASE(D3Z.lpD3D);
	RELEASE(D3Z.lpPalette);
	RELEASE(D3Z.lpZBuffer);
	RELEASE(D3Z.lpBackBuffer);
	RELEASE(D3Z.lpClipper);
	RELEASE(D3Z.lpPrimary);
	RELEASE(D3Z.lpDD);
	
	D3Z.bDisableFlip = TRUE;

	dc = GetDC(hwnd);
	D3Z.BPP = GetDeviceCaps(dc, BITSPIXEL);
	ReleaseDC(hwnd, dc);

	GetClientRect(hwnd,&D3Z.rcClient);
	pAdj.x = pAdj.y =0 ;
	ClientToScreen(hwnd,&pAdj);
	D3Z.rcClient.left += pAdj.x;D3Z.rcClient.top += pAdj.y;
	D3Z.rcClient.right += pAdj.x;D3Z.rcClient.bottom += pAdj.y;
	D3Z.ScreenW = D3Z.rcClient.right - D3Z.rcClient.left;
	D3Z.ScreenH = D3Z.rcClient.bottom - D3Z.rcClient.top;

	char str[345];
	sprintf(str," D3z:%d,%d - param %d,%d \n",D3Z.ScreenW,D3Z.ScreenH,
												w,h);
	OutputDebugString(str);


	// DirectDrawドライバを生成する
	// ウィンドウ・モードではプライマリドライバ(NULLによるデフォルト）を使う
	TRY_DD(DirectDrawCreate(NULL, &D3Z.lpDD, NULL));

	// DirectDrawハードウェア能力を取得

	memset(&DriverCaps, 0, sizeof(DDCAPS));
	DriverCaps.dwSize = sizeof(DDCAPS);

	memset(&HELCaps, 0, sizeof(DDCAPS));
	HELCaps.dwSize = sizeof(DDCAPS);

	D3Z.lpDD->GetCaps(&DriverCaps, &HELCaps);


	// カラーモデル決定
	D3Z.model = D3DCOLOR_MONO; // デフォルトでは高速なMONO(RAMP)モデル
	if(!D3Z.bUseHEL){
	}

	// 協調レベル設定
	TRY_DD(D3Z.lpDD->SetCooperativeLevel( hwnd, DDSCL_NORMAL));

	// サーフェス生成

	ZeroMemory( &ddsd, sizeof( ddsd ) );
	ddsd.dwSize = sizeof( ddsd );
	ddsd.dwFlags = DDSD_CAPS;
	ddsd.ddsCaps.dwCaps =	DDSCAPS_PRIMARYSURFACE ;
	// プライマリサーフェスを生成
	TRY_DD(D3Z.lpDD->CreateSurface( &ddsd, &D3Z.lpPrimary, NULL ));

	// バックバッファをつくる

	ddsd.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_CAPS;
	ddsd.dwWidth = D3Z.ScreenW;
	ddsd.dwHeight = D3Z.ScreenH;
	ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE;


	TRY_DD(D3Z.lpDD->CreateSurface( &ddsd, &D3Z.lpBackBuffer, NULL ));

	// クリッパーを初期化・アタッチ

	TRY_DD(D3Z.lpDD->CreateClipper(0,&D3Z.lpClipper,NULL));
	TRY_DD(D3Z.lpClipper->SetHWnd(0,hwnd));
	TRY_DD(D3Z.lpPrimary->SetClipper(D3Z.lpClipper));


	D3Z.bUseWindow = TRUE;


	if(Is3D){
		D3Z_SetupDirect3DRM();
	}
	D3Z.bDisableFlip = FALSE;
	return TRUE;
}


//////////////////////////////////////////////////
//
//	Direct3D RM をフリップする
//
//////////////////////////////////////////////////
BOOL D3Z_Flip3D(LPDIRECT3DRMFRAME3 scene)
{
	if(D3Z.bDisableFlip)return FALSE;
	if(!D3Z.bInitialized)return FALSE;
	if(scene == NULL)return FALSE;

	if(D3Z.bUseWindow){// ウィンドウモードの場合

		RECT	src;

		src.top = src.left = 0;
		src.bottom = D3Z.ScreenH;
		src.right = D3Z.ScreenW;	

		TRY_D3DRM(D3Z.viewport->Clear(D3DRMCLEAR_ALL));
		TRY_D3DRM(D3Z.viewport->Render(scene));
		TRY_D3DRM(D3Z.lpD3DRMDevice->Update());
		TRY_DD(D3Z.lpPrimary->Blt(&D3Z.rcClient, D3Z.lpBackBuffer,&src,  DDBLT_WAIT,NULL));

	}else{	// フルスクリーンモードの場合

		TRY_D3DRM(D3Z.viewport->Clear(D3DRMCLEAR_ALL));
		TRY_D3DRM(D3Z.viewport->Render(scene));
		TRY_D3DRM(D3Z.lpD3DRMDevice->Update());
		TRY_DD(D3Z.lpPrimary->Flip(D3Z.lpBackBuffer,DDFLIP_WAIT));
	}
	return TRUE;
}

//////////////////////////////////////////////////
//
//	DirectDraw をフリップする
//
//////////////////////////////////////////////////
BOOL D3Z_FlipDD()
{
	if(D3Z.bDisableFlip)return FALSE;
	if(!D3Z.bInitialized)return FALSE;

	if(D3Z.bUseWindow){// ウィンドウモードの場合

		RECT	src;

		src.top = src.left = 0;
		src.bottom = D3Z.ScreenH;
		src.right = D3Z.ScreenW;	

		TRY_DD(D3Z.lpPrimary->Blt(&D3Z.rcClient, D3Z.lpBackBuffer,&src,  DDBLT_WAIT,NULL));

	}else{	// フルスクリーンモードの場合

		TRY_DD(D3Z.lpPrimary->Flip(D3Z.lpBackBuffer,DDFLIP_WAIT));
	}
	return TRUE;
}
//////////////////////////////////////////////////
//
//	画面を描画する(Direct3DRM)
//
//	この関数は、D3Z_FlipDDと組み合わせて使う。
//	複数のsceneを描画したいときに、D3Z_Flip3Dを使わずに、これら組み合わせを使うと、
//  うまくできる。
//////////////////////////////////////////////////
BOOL D3Z_Render3D(LPDIRECT3DRMFRAME3 scene)
{
	if(D3Z.bDisableFlip)return FALSE;
	if(!D3Z.bInitialized)return FALSE;
	if(scene == NULL)return FALSE;

	TRY_D3DRM(D3Z.viewport->Clear(D3DRMCLEAR_ALL));
	TRY_D3DRM(D3Z.viewport->Render(scene));
	TRY_D3DRM(D3Z.lpD3DRMDevice->Update());

	return TRUE;
}


//////////////////////////////////////////////////
//
//	Direct3D RM viewportを準備する
//
//////////////////////////////////////////////////
BOOL D3Z_CreateViewport(LPDIRECT3DRMFRAME3 camera)
{
	// Viewport生成

	OutputDebugString("D3Z:D3ZViewport\n");
	char str[200];
	sprintf(str,"D3Z:Viewport width:%d height:%d\n",D3Z.ScreenW,D3Z.ScreenH);
	OutputDebugString(str);


	TRY_D3DRM(D3Z.lpD3DRM->CreateViewport(D3Z.lpD3DRMDevice,
											camera,
											0,0,
											D3Z.ScreenW,
											D3Z.ScreenH,
											&D3Z.viewport));
	OutputDebugString("phase 3\n");

											
    TRY_D3DRM(D3Z.viewport->SetBack(D3DVAL(5000.0)));
	OutputDebugString("phase 4\n");

	return TRUE;
}
//////////////////////////////////////////////////
//
//	レンダリング準備完了フラグを設定する
//
//////////////////////////////////////////////////
BOOL D3Z_ReadyToRender(BOOL ready)
{
	switch(ready){
		case TRUE:
			D3Z.bInitialized = TRUE;
			break;
		case FALSE:
			D3Z.bInitialized = FALSE;
			break;
	}
	return TRUE;
}
//////////////////////////////////////////////////
//
//	WM_MOVEメッセージ用ハンドラ
//
//////////////////////////////////////////////////
BOOL D3Z_MoveHandle(HWND win)
{
	POINT	pAdj;

	GetClientRect(win,&D3Z.rcClient);
	pAdj.x = pAdj.y =0 ;
	ClientToScreen(win,&pAdj);
	D3Z.rcClient.left += pAdj.x;D3Z.rcClient.top += pAdj.y;
	D3Z.rcClient.right += pAdj.x;D3Z.rcClient.bottom += pAdj.y;
	D3Z.ScreenW = D3Z.rcClient.right - D3Z.rcClient.left;
	D3Z.ScreenH = D3Z.rcClient.bottom - D3Z.rcClient.top;
	return TRUE;
}

//////////////////////////////////////////////////
//
//	WM_ACTIVATEAPPメッセージ用ハンドラ
//
//////////////////////////////////////////////////
BOOL D3Z_ActivateHandle(WPARAM wparam)
{
    LPDIRECT3DRMWINDEVICE lpD3DRMWinDev;

	OutputDebugString("D3Z:ActivateHandle ");
	D3Z.bIsActive = (BOOL)wparam ? TRUE : FALSE;
	if(D3Z.bIsActive)OutputDebugString("Active\n");
	else OutputDebugString("Non Active\n");

    if(!D3Z.bInitialized) // 初期化されてなければリターン
        return FALSE;

	if(D3Z.bDisableFlip)return FALSE;

	if(D3Z.bUseWindow){// ウィンドウモードの場合のみ
		D3Z.lpD3DRMDevice->QueryInterface(IID_IDirect3DRMWinDevice, (void **) &lpD3DRMWinDev);
		lpD3DRMWinDev->HandleActivate((WORD) wparam);
		lpD3DRMWinDev->Release();
	}
	D3Z.lpPrimary->SetPalette(D3Z.lpPalette); // パレットを戻す
	

	return TRUE;
}
//////////////////////////////////////////////////
//
//	WM_SIZEメッセージ用ハンドラ
//
//////////////////////////////////////////////////
BOOL D3Z_SizeHandle(HWND win,WORD wparam,LPARAM lparam)
{
	if(D3Z.bDisableFlip)return TRUE;
	OutputDebugString("D3Z:SizeHandle\n");
	switch(wparam){
		case SIZE_MINIMIZED:D3Z.bDisableFlip = TRUE;break;
		case SIZE_MAXIMIZED:D3Z.bDisableFlip = TRUE;return TRUE;
		case SIZE_RESTORED:D3Z.bDisableFlip = FALSE;
			OutputDebugString("D3Z:SizeHandle   restored\n");
			if(D3Z.bInitialized)D3Z.lpPrimary->SetPalette(D3Z.lpPalette); // パレットを戻す
/*			break;
		default:*/
			OutputDebugString("D3Z:SizeHandle   default\n");
			if(D3Z.bUseWindow)	D3Z_ResizeWindow(win,LOWORD(lparam) , HIWORD(lparam) );
			return FALSE;
	}
	return TRUE;
}

//////////////////////////////////////////////////
//
//	WM_PAINTメッセージ用ハンドラ
//
//////////////////////////////////////////////////
BOOL D3Z_PaintHandle(HWND win)
{
    LPDIRECT3DRMWINDEVICE lpD3DRMWinDev;
	RECT	r;
	PAINTSTRUCT	ps;

    if(!D3Z.bInitialized) // 初期化されていなければリターン
        return FALSE;

	if(!D3Z.bUseWindow) // ウィンドウ・モードでなければリターン
		return FALSE;

	if(D3Z.bDisableFlip)return FALSE;

    if (GetUpdateRect(win, &r, FALSE)) {
        BeginPaint(win, &ps);
		D3Z.lpD3DRMDevice->QueryInterface(IID_IDirect3DRMWinDevice, 
											(void **) &lpD3DRMWinDev);
		lpD3DRMWinDev->HandlePaint(ps.hdc);
		lpD3DRMWinDev->Release();
		EndPaint(win, &ps);
	}
	return TRUE;
}


//////////////////////////////////////////////////
//
//	DirectDraw surfaceを復元する
//
////////////////////////////////////////////////////
BOOL D3Z_IfLostThenRestore()
{
	if((D3Z.bInitialized)&&(D3Z.bIsActive)){
		if(D3Z.lpPrimary != NULL){
			if(D3Z.lpPrimary->IsLost()){//プライマリサーフェスを復元
				D3Z.lpPrimary->Restore();
				D3Z.viewport->ForceUpdate(0, 0, D3Z.ScreenW, D3Z.ScreenH);
			}
			if(D3Z.lpZBuffer->IsLost()){//Ｚバッファを復元
				D3Z.lpZBuffer->Restore();
				D3Z.viewport->ForceUpdate(0, 0, D3Z.ScreenW, D3Z.ScreenH);
			}
		}
	}
	return TRUE;
}

//------------------------------------------------------------------
// 
// Function     : RegError()
//
// Purpose      : Registers an error
//
//--------------------------------------------------------------

void D3Z_RegError(char *sErr)
{
    sprintf(D3Z.g_sError, "%s\n", sErr);
    D3Z.g_bErrorOccured = TRUE;
	OutputDebugString(D3Z.g_sError);
}

//----------------------------------------------------------------------
// 
// Function     : D3Z_TraceErrorDD()
//
// Purpose      : Traces an error (DirectDraw)
//
//----------------------------------------------------------------------

static void D3Z_TraceErrorDD(HRESULT hErr, char *sFile, int nLine)
{       
    char dderr[256];
    char err[1024];

    switch (hErr)
    {
        case DDERR_ALREADYINITIALIZED : sprintf(dderr, "DDERR_ALREADYINITIALIZED"); break;
        case DDERR_CANNOTATTACHSURFACE : sprintf(dderr, "DDERR_CANNOTATTACHSURFACE"); break;
        case DDERR_CANNOTDETACHSURFACE : sprintf(dderr, "DDERR_CANNOTDETACHSURFACE"); break;
        case DDERR_CURRENTLYNOTAVAIL : sprintf(dderr, "DDERR_CURRENTLYNOTAVAIL"); break;
        case DDERR_EXCEPTION : sprintf(dderr, "DDERR_EXCEPTION"); break;
        case DDERR_GENERIC : sprintf(dderr, "DDERR_GENERIC"); break;
        case DDERR_HEIGHTALIGN : sprintf(dderr, "DDERR_HEIGHTALIGN"); break;
        case DDERR_INCOMPATIBLEPRIMARY : sprintf(dderr, "DDERR_INCOMPATIBLEPRIMARY"); break;
        case DDERR_INVALIDCAPS : sprintf(dderr, "DDERR_INVALIDCAPS"); break;
        case DDERR_INVALIDCLIPLIST : sprintf(dderr, "DDERR_INVALIDCLIPLIST"); break;
        case DDERR_INVALIDMODE : sprintf(dderr, "DDERR_INVALIDMODE"); break;
        case DDERR_INVALIDOBJECT : sprintf(dderr, "DDERR_INVALIDOBJECT"); break;
        case DDERR_INVALIDPARAMS : sprintf(dderr, "DDERR_INVALIDPARAMS"); break;
        case DDERR_INVALIDPIXELFORMAT : sprintf(dderr, "DDERR_INVALIDPIXELFORMAT"); break;
        case DDERR_INVALIDRECT : sprintf(dderr, "DDERR_INVALIDRECT"); break;
        case DDERR_LOCKEDSURFACES : sprintf(dderr, "DDERR_LOCKEDSURFACES"); break;
        case DDERR_NO3D : sprintf(dderr, "DDERR_NO3D"); break;
        case DDERR_NOALPHAHW : sprintf(dderr, "DDERR_NOALPHAHW"); break;
        case DDERR_NOCLIPLIST : sprintf(dderr, "DDERR_NOCLIPLIST"); break;
        case DDERR_NOCOLORCONVHW : sprintf(dderr, "DDERR_NOCOLORCONVHW"); break;
        case DDERR_NOCOOPERATIVELEVELSET : sprintf(dderr, "DDERR_NOCOOPERATIVELEVELSET"); break;
        case DDERR_NOCOLORKEY : sprintf(dderr, "DDERR_NOCOLORKEY"); break;
        case DDERR_NOCOLORKEYHW : sprintf(dderr, "DDERR_NOCOLORKEYHW"); break;
        case DDERR_NODIRECTDRAWSUPPORT : sprintf(dderr, "DDERR_NODIRECTDRAWSUPPORT"); break;
        case DDERR_NOEXCLUSIVEMODE : sprintf(dderr, "DDERR_NOEXCLUSIVEMODE"); break;
        case DDERR_NOFLIPHW : sprintf(dderr, "DDERR_NOFLIPHW"); break;
        case DDERR_NOGDI : sprintf(dderr, "DDERR_NOGDI"); break;
        case DDERR_NOMIRRORHW : sprintf(dderr, "DDERR_NOMIRRORHW"); break;
        case DDERR_NOTFOUND : sprintf(dderr, "DDERR_NOTFOUND"); break;
        case DDERR_NOOVERLAYHW : sprintf(dderr, "DDERR_NOOVERLAYHW"); break;
        case DDERR_NORASTEROPHW : sprintf(dderr, "DDERR_NORASTEROPHW"); break;
        case DDERR_NOROTATIONHW : sprintf(dderr, "DDERR_NOROTATIONHW"); break;
        case DDERR_NOSTRETCHHW : sprintf(dderr, "DDERR_NOSTRETCHHW"); break;
        case DDERR_NOT4BITCOLOR : sprintf(dderr, "DDERR_NOT4BITCOLOR"); break;
        case DDERR_NOT4BITCOLORINDEX : sprintf(dderr, "DDERR_NOT4BITCOLORINDEX"); break;
        case DDERR_NOT8BITCOLOR : sprintf(dderr, "DDERR_NOT8BITCOLOR"); break;
        case DDERR_NOTEXTUREHW : sprintf(dderr, "DDERR_NOTEXTUREHW"); break;
        case DDERR_NOVSYNCHW : sprintf(dderr, "DDERR_NOVSYNCHW"); break;
        case DDERR_NOZBUFFERHW : sprintf(dderr, "DDERR_NOZBUFFERHW"); break;
        case DDERR_NOZOVERLAYHW : sprintf(dderr, "DDERR_NOZOVERLAYHW"); break;
        case DDERR_OUTOFCAPS : sprintf(dderr, "DDERR_OUTOFCAPS"); break;
        case DDERR_OUTOFMEMORY : sprintf(dderr, "DDERR_OUTOFMEMORY"); break;
        case DDERR_OUTOFVIDEOMEMORY : sprintf(dderr, "DDERR_OUTOFVIDEOMEMORY"); break;
        case DDERR_OVERLAYCANTCLIP : sprintf(dderr, "DDERR_OVERLAYCANTCLIP"); break;
        case DDERR_OVERLAYCOLORKEYONLYONEACTIVE : sprintf(dderr, "DDERR_OVERLAYCOLORKEYONLYONEACTIVE"); break;
        case DDERR_PALETTEBUSY : sprintf(dderr, "DDERR_PALETTEBUSY"); break;
        case DDERR_COLORKEYNOTSET : sprintf(dderr, "DDERR_COLORKEYNOTSET"); break;
        case DDERR_SURFACEALREADYATTACHED : sprintf(dderr, "DDERR_SURFACEALREADYATTACHED"); break;
        case DDERR_SURFACEALREADYDEPENDENT : sprintf(dderr, "DDERR_SURFACEALREADYDEPENDENT"); break;
        case DDERR_SURFACEBUSY : sprintf(dderr, "DDERR_SURFACEBUSY"); break;
        case DDERR_CANTLOCKSURFACE : sprintf(dderr, "DDERR_CANTLOCKSURFACE"); break;
        case DDERR_SURFACEISOBSCURED : sprintf(dderr, "DDERR_SURFACEISOBSCURED"); break;
        case DDERR_SURFACELOST : sprintf(dderr, "DDERR_SURFACELOST"); break;
        case DDERR_SURFACENOTATTACHED : sprintf(dderr, "DDERR_SURFACENOTATTACHED"); break;
        case DDERR_TOOBIGHEIGHT : sprintf(dderr, "DDERR_TOOBIGHEIGHT"); break;
        case DDERR_TOOBIGSIZE : sprintf(dderr, "DDERR_TOOBIGSIZE"); break;
        case DDERR_TOOBIGWIDTH : sprintf(dderr, "DDERR_TOOBIGWIDTH"); break;
        case DDERR_UNSUPPORTED : sprintf(dderr, "DDERR_UNSUPPORTED"); break;
        case DDERR_UNSUPPORTEDFORMAT : sprintf(dderr, "DDERR_UNSUPPORTEDFORMAT"); break;
        case DDERR_UNSUPPORTEDMASK : sprintf(dderr, "DDERR_UNSUPPORTEDMASK"); break;
        case DDERR_VERTICALBLANKINPROGRESS : sprintf(dderr, "DDERR_VERTICALBLANKINPROGRESS"); break;
        case DDERR_WASSTILLDRAWING : sprintf(dderr, "DDERR_WASSTILLDRAWING"); break;
        case DDERR_XALIGN : sprintf(dderr, "DDERR_XALIGN"); break;
        case DDERR_INVALIDDIRECTDRAWGUID : sprintf(dderr, "DDERR_INVALIDDIRECTDRAWGUID"); break;
        case DDERR_DIRECTDRAWALREADYCREATED : sprintf(dderr, "DDERR_DIRECTDRAWALREADYCREATED"); break;
        case DDERR_NODIRECTDRAWHW : sprintf(dderr, "DDERR_NODIRECTDRAWHW"); break;
        case DDERR_PRIMARYSURFACEALREADYEXISTS : sprintf(dderr, "DDERR_PRIMARYSURFACEALREADYEXISTS"); break;
        case DDERR_NOEMULATION : sprintf(dderr, "DDERR_NOEMULATION"); break;
        case DDERR_REGIONTOOSMALL : sprintf(dderr, "DDERR_REGIONTOOSMALL"); break;
        case DDERR_CLIPPERISUSINGHWND : sprintf(dderr, "DDERR_CLIPPERISUSINGHWND"); break;
        case DDERR_NOCLIPPERATTACHED : sprintf(dderr, "DDERR_NOCLIPPERATTACHED"); break;
        case DDERR_NOHWND : sprintf(dderr, "DDERR_NOHWND"); break;
        case DDERR_HWNDSUBCLASSED : sprintf(dderr, "DDERR_HWNDSUBCLASSED"); break;
        case DDERR_HWNDALREADYSET : sprintf(dderr, "DDERR_HWNDALREADYSET"); break;
        case DDERR_NOPALETTEATTACHED : sprintf(dderr, "DDERR_NOPALETTEATTACHED"); break;
        case DDERR_NOPALETTEHW : sprintf(dderr, "DDERR_NOPALETTEHW"); break;
        case DDERR_BLTFASTCANTCLIP : sprintf(dderr, "DDERR_BLTFASTCANTCLIP"); break;
        case DDERR_NOBLTHW : sprintf(dderr, "DDERR_NOBLTHW"); break;
        case DDERR_NODDROPSHW : sprintf(dderr, "DDERR_NODDROPSHW"); break;
        case DDERR_OVERLAYNOTVISIBLE : sprintf(dderr, "DDERR_OVERLAYNOTVISIBLE"); break;
        case DDERR_NOOVERLAYDEST : sprintf(dderr, "DDERR_NOOVERLAYDEST"); break;
        case DDERR_INVALIDPOSITION : sprintf(dderr, "DDERR_INVALIDPOSITION"); break;
        case DDERR_NOTAOVERLAYSURFACE : sprintf(dderr, "DDERR_NOTAOVERLAYSURFACE"); break;
        case DDERR_EXCLUSIVEMODEALREADYSET : sprintf(dderr, "DDERR_EXCLUSIVEMODEALREADYSET"); break;
        case DDERR_NOTFLIPPABLE : sprintf(dderr, "DDERR_NOTFLIPPABLE"); break;
        case DDERR_CANTDUPLICATE : sprintf(dderr, "DDERR_CANTDUPLICATE"); break;
        case DDERR_NOTLOCKED : sprintf(dderr, "DDERR_NOTLOCKED"); break;
        case DDERR_CANTCREATEDC : sprintf(dderr, "DDERR_CANTCREATEDC"); break;
        case DDERR_NODC : sprintf(dderr, "DDERR_NODC"); break;
        case DDERR_WRONGMODE : sprintf(dderr, "DDERR_WRONGMODE"); break;
        case DDERR_IMPLICITLYCREATED : sprintf(dderr, "DDERR_IMPLICITLYCREATED"); break;
        case DDERR_NOTPALETTIZED : sprintf(dderr, "DDERR_NOTPALETTIZED"); break;
        case DDERR_UNSUPPORTEDMODE : sprintf(dderr, "DDERR_UNSUPPORTEDMODE"); break;
        case DDERR_NOMIPMAPHW : sprintf(dderr, "DDERR_NOMIPMAPHW"); break;
        case DDERR_INVALIDSURFACETYPE : sprintf(dderr, "DDERR_INVALIDSURFACETYPE"); break;
        case DDERR_DCALREADYCREATED : sprintf(dderr, "DDERR_DCALREADYCREATED"); break;
        case DDERR_CANTPAGELOCK : sprintf(dderr, "DDERR_CANTPAGELOCK"); break;
        case DDERR_CANTPAGEUNLOCK : sprintf(dderr, "DDERR_CANTPAGEUNLOCK"); break;
        case DDERR_NOTPAGELOCKED : sprintf(dderr, "DDERR_NOTPAGELOCKED"); break;
        case DDERR_NOTINITIALIZED : sprintf(dderr, "DDERR_NOTINITIALIZED"); break;

        default : sprintf(dderr, "Unknown Error"); break;
    }
    sprintf(err, "DirectDraw Error %s\nin file %s at line %d", dderr, sFile, nLine);
    D3Z_RegError(err);
}

//----------------------------------------------------------------------
// 
// Function     : D3Z_TraceErrorD3D()
//
// Purpose      : Traces an error (Direct3D)
//
//----------------------------------------------------------------------

void D3Z_TraceErrorD3D(HRESULT hErr, char *sFile, int nLine)
{       
    char d3derr[256];
    char err[1024];

    switch (hErr)
    {
        case D3DERR_BADMAJORVERSION : sprintf(d3derr, "D3DERR_BADMAJORVERSION"); break;
        case D3DERR_BADMINORVERSION : sprintf(d3derr, "D3DERR_BADMINORVERSION"); break;
        case D3DERR_EXECUTE_CREATE_FAILED : sprintf(d3derr, "D3DERR_EXECUTE_CREATE_FAILED"); break;
        case D3DERR_EXECUTE_DESTROY_FAILED : sprintf(d3derr, "D3DERR_EXECUTE_DESTROY_FAILED"); break;
        case D3DERR_EXECUTE_LOCK_FAILED : sprintf(d3derr, "D3DERR_EXECUTE_LOCK_FAILED"); break;
        case D3DERR_EXECUTE_UNLOCK_FAILED : sprintf(d3derr, "D3DERR_EXECUTE_UNLOCK_FAILED"); break;
        case D3DERR_EXECUTE_LOCKED : sprintf(d3derr, "D3DERR_EXECUTE_LOCKED"); break;
        case D3DERR_EXECUTE_NOT_LOCKED : sprintf(d3derr, "D3DERR_EXECUTE_NOT_LOCKED"); break;
        case D3DERR_EXECUTE_FAILED : sprintf(d3derr, "D3DERR_EXECUTE_FAILED"); break;
        case D3DERR_EXECUTE_CLIPPED_FAILED : sprintf(d3derr, "D3DERR_EXECUTE_CLIPPED_FAILED"); break;
        case D3DERR_TEXTURE_NO_SUPPORT : sprintf(d3derr, "D3DERR_TEXTURE_NO_SUPPORT"); break;
        case D3DERR_TEXTURE_CREATE_FAILED : sprintf(d3derr, "D3DERR_TEXTURE_CREATE_FAILED"); break;
        case D3DERR_TEXTURE_DESTROY_FAILED : sprintf(d3derr, "D3DERR_TEXTURE_DESTROY_FAILED"); break;
        case D3DERR_TEXTURE_LOCK_FAILED : sprintf(d3derr, "D3DERR_TEXTURE_LOCK_FAILED"); break;
        case D3DERR_TEXTURE_UNLOCK_FAILED : sprintf(d3derr, "D3DERR_TEXTURE_UNLOCK_FAILED"); break;
        case D3DERR_TEXTURE_LOAD_FAILED : sprintf(d3derr, "D3DERR_TEXTURE_LOAD_FAILED"); break;
        case D3DERR_TEXTURE_SWAP_FAILED : sprintf(d3derr, "D3DERR_TEXTURE_SWAP_FAILED"); break;
        case D3DERR_TEXTURE_LOCKED : sprintf(d3derr, "D3DERR_TEXTURE_LOCKED"); break;
        case D3DERR_TEXTURE_NOT_LOCKED : sprintf(d3derr, "D3DERR_TEXTURE_NOT_LOCKED"); break;
        case D3DERR_TEXTURE_GETSURF_FAILED : sprintf(d3derr, "D3DERR_TEXTURE_GETSURF_FAILED"); break;
        case D3DERR_MATRIX_CREATE_FAILED : sprintf(d3derr, "D3DERR_MATRIX_CREATE_FAILED"); break;
        case D3DERR_MATRIX_DESTROY_FAILED : sprintf(d3derr, "D3DERR_MATRIX_DESTROY_FAILED"); break;
        case D3DERR_MATRIX_SETDATA_FAILED : sprintf(d3derr, "D3DERR_MATRIX_SETDATA_FAILED"); break;
        case D3DERR_MATRIX_GETDATA_FAILED : sprintf(d3derr, "D3DERR_MATRIX_GETDATA_FAILED"); break;
        case D3DERR_SETVIEWPORTDATA_FAILED : sprintf(d3derr, "D3DERR_SETVIEWPORTDATA_FAILED"); break;
        case D3DERR_MATERIAL_CREATE_FAILED : sprintf(d3derr, "D3DERR_MATERIAL_CREATE_FAILED"); break;
        case D3DERR_MATERIAL_DESTROY_FAILED : sprintf(d3derr, "D3DERR_MATERIAL_DESTROY_FAILED"); break;
        case D3DERR_MATERIAL_SETDATA_FAILED : sprintf(d3derr, "D3DERR_MATERIAL_SETDATA_FAILED"); break;
        case D3DERR_MATERIAL_GETDATA_FAILED : sprintf(d3derr, "D3DERR_MATERIAL_GETDATA_FAILED"); break;
        case D3DERR_LIGHT_SET_FAILED : sprintf(d3derr, "D3DERR_LIGHT_SET_FAILED"); break;
        case D3DERR_SCENE_IN_SCENE : sprintf(d3derr, "D3DERR_SCENE_IN_SCENE"); break;
        case D3DERR_SCENE_NOT_IN_SCENE : sprintf(d3derr, "D3DERR_SCENE_NOT_IN_SCENE"); break;
        case D3DERR_SCENE_BEGIN_FAILED : sprintf(d3derr, "D3DERR_SCENE_BEGIN_FAILED"); break;
        case D3DERR_SCENE_END_FAILED : sprintf(d3derr, "D3DERR_SCENE_END_FAILED"); break;

        default : sprintf(d3derr, "Unknown Error"); break;
    }
    sprintf(err, "Direct3D Error %s\nin file %s at line %d", d3derr, sFile, nLine);
    D3Z_RegError(err);
}

//----------------------------------------------------------------------
// 
// Function     : D3Z_TraceErrorD3DRM()
//
// Purpose      : Traces an error (Direct3D retained mode)
//
//----------------------------------------------------------------------

void D3Z_TraceErrorD3DRM(HRESULT hErr, char *sFile, int nLine)
{       
    char d3drmerr[256];
    char err[1024];

    switch (hErr)
    {
        case D3DRMERR_BADOBJECT : sprintf(d3drmerr, "D3DRMERR_BADOBJECT"); break;
        case D3DRMERR_BADTYPE : sprintf(d3drmerr, "D3DRMERR_BADTYPE"); break;
        case D3DRMERR_BADALLOC : sprintf(d3drmerr, "D3DRMERR_BADALLOC"); break;
        case D3DRMERR_FACEUSED : sprintf(d3drmerr, "D3DRMERR_FACEUSED"); break;
        case D3DRMERR_NOTFOUND : sprintf(d3drmerr, "D3DRMERR_NOTFOUND"); break;
        case D3DRMERR_NOTDONEYET : sprintf(d3drmerr, "D3DRMERR_NOTDONEYET"); break;
        case D3DRMERR_FILENOTFOUND : sprintf(d3drmerr, "D3DRMERR_FILENOTFOUND"); break;
        case D3DRMERR_BADFILE : sprintf(d3drmerr, "D3DRMERR_BADFILE"); break;
        case D3DRMERR_BADDEVICE : sprintf(d3drmerr, "D3DRMERR_BADDEVICE"); break;
        case D3DRMERR_BADVALUE : sprintf(d3drmerr, "D3DRMERR_BADVALUE"); break;
        case D3DRMERR_BADMAJORVERSION : sprintf(d3drmerr, "D3DRMERR_BADMAJORVERSION"); break;
        case D3DRMERR_BADMINORVERSION : sprintf(d3drmerr, "D3DRMERR_BADMINORVERSION"); break;
        case D3DRMERR_UNABLETOEXECUTE : sprintf(d3drmerr, "D3DRMERR_UNABLETOEXECUTE"); break;

        default : sprintf(d3drmerr, "Unknown Error"); break;
    }
    sprintf(err, "Direct3D-RM Error : %s\nin file %s at line %d", d3drmerr, sFile, nLine);
    D3Z_RegError(err);
}

//////////////////////////////////////////////////
//
//	IM形式のテクスチャフォーマットを調査
//
//////////////////////////////////////////////////
BOOL D3Z_InitIMTextureFormats()
{
	int	bResult;

	bResult = -1;
	if( D3Z.lpD3DDevice->EnumTextureFormats( EnumTextureFormatsCallback,
                                                  (LPVOID)&bResult) != DD_OK) {
        D3Z_RegError("Enumeration of texture formats failed.\n");
        return FALSE;
    }
	if(bResult==0)OutputDebugString("D3Z: D3Z_SetTextureFormats succeed\n");
	else OutputDebugString("D3Z: D3Z_SetTextureFormats failed\n");
	return TRUE;
}

//////////////////////////////////////////////////
//
//	IM形式のテクスチャをPPMファイルからロードする
//
//////////////////////////////////////////////////
BOOL D3Z_LoadIMTextureFromPPM(char* imagefile,D3DTEXTUREHANDLE *lpHTEX,LPDIRECTDRAWSURFACE lpTEXsurf,LPDIRECT3DTEXTURE lpTEX)
{
    /*
		現在のドライバーがテクスチャマッピングをサポートしていたら、テクスチャをロードする。
		このテストはデバイスが生成されているときにのみ行う。
     */
     BOOL bInVideo;

	 lpTexture = lpTEX;
	 lpTextureSurf = lpTEXsurf;

	// ここでテクスチャをロード
    ATTEMPT(D3Z_ILoadTextureSurf(imagefile,&bInVideo)); 

        if (!bInVideo && D3Z.bHardware3D) {
			// ビデオメモリにロードしてなくて、かつハードウェアデバイスならば
			// テクスチャをリリースする。
            D3Z_IReleaseTexture();
        } else {
			// テクスチャハンドルを取得する。
            ATTEMPT(D3Z_IGetTextureHandle(lpHTEX));
        }
    return TRUE;

exit_with_error:
    return FALSE;
}

static HRESULT CALLBACK EnumTextureFormatsCallback(LPDDSURFACEDESC lpDDSD, LPVOID lpContext)
{
    unsigned long m;
    int r, g, b;
    /*
     * Record the DDSURFACEDESC of this texture format
     */

    memset(&D3Z.TextureFormat, 0, sizeof(D3Z_TextureFormat));
    memcpy(&D3Z.TextureFormat.ddsd, lpDDSD,sizeof(DDSURFACEDESC));

    /*
     * Is this format palettized?  How many bits?  Otherwise, how many RGB
     * bits?
     */
    if (lpDDSD->ddpfPixelFormat.dwFlags & DDPF_PALETTEINDEXED8) {
        D3Z.TextureFormat.bPalettized = TRUE;
        D3Z.TextureFormat.IndexBPP = 8;
    } else if (lpDDSD->ddpfPixelFormat.dwFlags & DDPF_PALETTEINDEXED4) {
        D3Z.TextureFormat.bPalettized = TRUE;
		D3Z.TextureFormat.IndexBPP = 4;

    } else if (lpDDSD->ddpfPixelFormat.dwFlags & DDPF_ALPHAPIXELS) {
                /*
                 * The sample apps don't currently understand
                 * the alpha bit - just filter this format
                 * away for now.
                 */

                return DDENUMRET_OK;
    } else
    {
        D3Z.TextureFormat.bPalettized = FALSE;
        D3Z.TextureFormat.IndexBPP = 0;
        for (r = 0, m = lpDDSD->ddpfPixelFormat.dwRBitMask; !(m & 1);
                                                               r++, m >>= 1);
        for (r = 0; m & 1; r++, m >>= 1);
        for (g = 0, m = lpDDSD->ddpfPixelFormat.dwGBitMask; !(m & 1);
                                                               g++, m >>= 1);
        for (g = 0; m & 1; g++, m >>= 1);
        for (b = 0, m = lpDDSD->ddpfPixelFormat.dwBBitMask; !(m & 1);
                                                               b++, m >>= 1);
        for (b = 0; m & 1; b++, m >>= 1);
        D3Z.TextureFormat.RedBPP = r;
        D3Z.TextureFormat.GreenBPP = g;
        D3Z.TextureFormat.BlueBPP = b;

		char str[200];
		sprintf(str,"Texture Format :: R:%d G:%d B:%d \n",r,g,b);
		OutputDebugString(str);
    }


    if (/*(D3Z.model == D3DCOLOR_MONO)&&*/(D3Z.TextureFormat.bPalettized)&&(
		D3Z.TextureFormat.IndexBPP >= 8)) {//パレット対応のテクスチャフォーマットを選択
        
		char str[200];
		sprintf(str,"Texture Format Palettized :: IndexBPP %d\n",D3Z.TextureFormat.IndexBPP);
		OutputDebugString(str);

        *((int*)lpContext) = (int)0; // Found;
		return DDENUMRET_CANCEL;
    }

    return DDENUMRET_OK;
}



static BOOL D3Z_ILoadTextureSurf(const char *imagefile, BOOL* bInVideo)
{
    DDSURFACEDESC ddsd;
    LPDIRECTDRAWSURFACE lpSrcTextureSurf = NULL;
    LPDIRECT3DTEXTURE lpSrcTexture = NULL;
    LPDIRECTDRAWPALETTE lpDstPalette = NULL;
    PALETTEENTRY ppe[256];
    DWORD pcaps;
    /*
     * Release the surface if it is hanging around
		まだハンドルを持っていたら、テクスチャサーフェスをリリースする。
     */
    RELEASE(lpTextureSurf);
    /*
     * Create a surface in system memory and load the PPM file into it.
     * Query for the texture interface.
		システムメモリにサーフェスを生成し、PPMファイルをそこにロードする。
		そしてTextureインターフェースをQueryする。
     */
    lpSrcTextureSurf = D3Z_ILoadSurface(D3Z.lpDD, imagefile,
                                          &D3Z.TextureFormat.ddsd,
                                          DDSCAPS_SYSTEMMEMORY);
    if (!lpSrcTextureSurf)
        goto exit_with_error;
    if( lpSrcTextureSurf->QueryInterface(IID_IDirect3DTexture,
                                             (LPVOID*)&lpSrcTexture)  != DD_OK) {
        D3Z_RegError("Failed to obtain D3D texture interface for a source texture.\n");
        goto exit_with_error;
    }
    /*
     * Create an empty texture surface to load the source texture into.
     * The DDSCAPS_ALLOCONLOAD flag allows the DD driver to wait until the
     * load call to allocate the texture in memory because at this point,
     * we may not know how much memory the texture will take up (e.g. it
     * could be compressed to an unknown size in video memory).
     * Make sure SW renderers get textures in system memory
		ソーステクスチャをロードするための空のテクスチャ・サーフェスを生成する。
		DDSCAPLS_ALLOCONLOADフラグはDirectDrawドライバに、Loadコールがくるまで
		テクスチャ領域を確保するなという指定である。
		我々は、テクスチャがどのくらいのメモリを必要とするか計る手段がない。
		（もしかしたらロード時に内部で圧縮されるかもしれないのだ）
		無論、ソフトウェア・レンダラーはシステム・メモリにテクスチャを取得する。
     */
    if( D3Z_IGetSurfDesc(&ddsd, lpSrcTextureSurf)   != DD_OK) {
        D3Z_RegError("Could not get the surface description of the source texture.\n"
                            );
        goto exit_with_error;
    }
    ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_ALLOCONLOAD;
    if (!D3Z.bHardware3D)
        ddsd.ddsCaps.dwCaps |= DDSCAPS_SYSTEMMEMORY;
    if( D3Z_ICreateSurface(&ddsd, &lpTextureSurf) != DD_OK) {
        D3Z_RegError("Could not create the destination texture surface.\n"
                            );
        goto exit_with_error;
    }
    if (ddsd.ddpfPixelFormat.dwFlags & DDPF_PALETTEINDEXED8) {
        pcaps = DDPCAPS_8BIT | DDPCAPS_ALLOW256;
    } else if (ddsd.ddpfPixelFormat.dwFlags & DDPF_PALETTEINDEXED4) {
        pcaps = DDPCAPS_4BIT;
    } else {
        pcaps = 0;
    }
    if (pcaps) {// パレットを含む場合
        memset(ppe, 0, sizeof(PALETTEENTRY) * 256);
        if( D3Z.lpDD->CreatePalette(pcaps,ppe, &lpDstPalette, NULL)!= DD_OK) {
            D3Z_RegError("Failed to create a palette for the destination texture.\n"
                                );
            goto exit_with_error;
        }
        if( lpTextureSurf->SetPalette(lpDstPalette) != DD_OK) {
            D3Z_RegError("Failed to set the destination texture's palette.\n"
                                 );
            goto exit_with_error;
        }
//      lpDstPalette->lpVtbl->Release(lpDstPalette);
    }
    /*
     * Query our destination surface for a texture interface
		ディスティネーション・サーフェスへのインターフェースをQueryする。
     */
    if( lpTextureSurf->QueryInterface(IID_IDirect3DTexture,
                                             (LPVOID*)&lpTexture) != DD_OK) {
        D3Z_RegError("Failed to obtain D3D texture interface for a destination texture.\n"
                             );
        goto exit_with_error;
    }
    /*
     * Load the source texture into the destination.  During this call, a
     * driver could compress or reformat the texture surface and put it in
     * video memory.
		ソーステクスチャをディスティネーションへロードする。
		このコールの間、ドライバはテクスチャを圧縮したり再フォーマットしたり
		してから、ビデオメモリにコピーする。
     */
    if( lpTexture->Load(lpSrcTexture) != DD_OK) {
        D3Z_RegError("Could not load a source texture into a destination texture.\n"
                              );
        goto exit_with_error;
    }

    /* 
     * Now we are done with the source texture
		ソーステクスチャはもう用済みだ。
     */
    RELEASE(lpSrcTexture);
    RELEASE(lpSrcTextureSurf);

    /*
     * Did the texture end up in video memory?
		最終的にテクスチャはビデオメモリにあるか？
     */
    if( D3Z_IGetSurfDesc(&ddsd, lpTextureSurf) != DD_OK) {
        D3Z_RegError("Could not get the surface description of the loaded texture surface.\n"
                             );
        goto exit_with_error;
    }
    if (ddsd.ddsCaps.dwCaps & DDSCAPS_VIDEOMEMORY)
        *bInVideo = TRUE;
    else
        *bInVideo = FALSE;
    
    
    return TRUE;

exit_with_error:
    RELEASE(lpSrcTexture);
    RELEASE(lpSrcTextureSurf);
    RELEASE(lpDstPalette);
    RELEASE(lpTexture);
    RELEASE(lpTextureSurf);
    return FALSE;       
}


static BOOL D3Z_IGetTextureHandle(D3DTEXTUREHANDLE *lpHTEX)
{
    return TRUE;
}

/***************************************************************************/
/*                    Loading a PPM file into a surface                    */
/***************************************************************************/
/*
 * LoadSurface
 * Loads a ppm file into a texture map DD surface of the given format.  The
 * memory flag specifies DDSCAPS_SYSTEMMEMORY or DDSCAPS_VIDEOMEMORY.

	ppmファイルを与えられたフォーマットでテクスチャマップDirectDrawサーフェスへロードする。
	メモリフラッグはDDSCAPS_SYSTEMMEMORYかDDSCAPS_VIDEOMEMORYかはっきりさせておく。
 */
static LPDIRECTDRAWSURFACE
D3Z_ILoadSurface(LPDIRECTDRAW lpDD, LPCSTR lpName,
                   LPDDSURFACEDESC lpFormat, DWORD memoryflag)
{
    LPDIRECTDRAWSURFACE lpDDS;
    DDSURFACEDESC ddsd, format;
    D3DCOLOR colors[256];
    D3DCOLOR c;
    DWORD dwWidth, dwHeight;
    int i, j;
    FILE *fp;
    char *lpC;
    LPDIRECTDRAWPALETTE lpDDPal;
    PALETTEENTRY ppe[256];
    int psize;
    DWORD pcaps;
    int color_count;
    BOOL bQuant = FALSE;
    HRESULT ddrval;

    /*
     * Find the image file and open it
		イメージファイルを探し出し、開く
     */
    fp = fopen(lpName, "rb");
    if (fp == NULL) {
        D3Z_RegError("Cannot find \n");
        return NULL;
    }
    /*
     * Parse the PPM header
		PPM ファイル・ヘッダを解析
     */
    if (!loadPPMHeader(fp, &dwWidth, &dwHeight, &i)) {
        fclose(fp);
        D3Z_RegError("Could not load or parse PPM header in .\n");
        return NULL;
    }

	char str[200];
	sprintf(str,"PPM loader :: Width %d Height %d  i %d\n",dwWidth,dwHeight,i);
	OutputDebugString(str);

    /*
     * Create a surface of the given format using the dimensions of the PPM
     * file.
		サーフェスを与えられたフォーマットとPPMファイルの大きさで生成。
     */
    memcpy(&format, lpFormat, sizeof(DDSURFACEDESC));
    if (format.ddpfPixelFormat.dwFlags & DDPF_PALETTEINDEXED8) {
        bQuant = TRUE;
        psize = 256;
        pcaps = DDPCAPS_8BIT | DDPCAPS_ALLOW256;
    } else if (format.ddpfPixelFormat.dwFlags & DDPF_PALETTEINDEXED4) {
        bQuant = TRUE;
        psize = 16;
        pcaps = DDPCAPS_4BIT;
    }
    memcpy(&ddsd, &format, sizeof(DDSURFACEDESC));
    ddsd.dwSize = sizeof(DDSURFACEDESC);
    ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | memoryflag;
    ddsd.dwHeight = dwHeight;
    ddsd.dwWidth = dwWidth;

    ddrval = lpDD->CreateSurface( &ddsd, &lpDDS, NULL);
    if (ddrval != DD_OK) {
        D3Z_RegError("CreateSurface for texture failed (loadtex).\n"
                              );
        return NULL;
    }

	// 3ztest.cppでみてみるためのテスト用処理
//	lpTest = lpDDS;
//	lpTest->AddRef();

    /*
     * Lock the surface so it can be filled with the PPM file
		サーフェスをロックし、PPMファイルの内容を転送できるようにする。
     */
    memset(&ddsd, 0, sizeof(DDSURFACEDESC));
    ddsd.dwSize = sizeof(DDSURFACEDESC);
    ddrval = lpDDS->Lock( NULL, &ddsd, 0, NULL);
    if (ddrval != DD_OK) {
        lpDDS->Release();
        D3Z_RegError("Lock failed while loading surface (loadtex).\n"
                              );
        return NULL;
    }
    /*
     * The method of loading depends on the pixel format of the dest surface
		ディスティネーション・サーフェスのピクセル形式に依存してロードする。
     */
    if (!bQuant) {
        /*
         * The texture surface is not palettized
			テスクチャ・サーフェスがパレットを使わない場合。
         */
        unsigned long* lpLP;
        unsigned short* lpSP;
        unsigned char* lpCP;
        unsigned long m;
        int s;
        int red_shift, red_scale;
        int green_shift, green_scale;
        int blue_shift, blue_scale;
        /*
         * Determine the red, green and blue masks' shift and scale.
			RGBマスクのシフト値とスケール値を決定する。
         */
        for (s = 0, m = format.ddpfPixelFormat.dwRBitMask; !(m & 1);
                                                               s++, m >>= 1);
        red_shift = s;
        red_scale = 255 / (format.ddpfPixelFormat.dwRBitMask >> s);
        for (s = 0, m = format.ddpfPixelFormat.dwGBitMask; !(m & 1);
                                                               s++, m >>= 1);
        green_shift = s;
        green_scale = 255 / (format.ddpfPixelFormat.dwGBitMask >> s);
        for (s = 0, m = format.ddpfPixelFormat.dwBBitMask; !(m & 1);
                                                               s++, m >>= 1);
        blue_shift = s;
        blue_scale = 255 / (format.ddpfPixelFormat.dwBBitMask >> s);
        /*
         * Each RGB bit count requires different pointers
			それぞれのRGBビットカウントに別々のポインタを与える。
         */
        switch (format.ddpfPixelFormat.dwRGBBitCount) {
            case 32 :
                for (j = 0; j < (int)dwHeight; j++) {
                    /*
                     * Point to next row in texture surface
                     */
                    lpLP = (unsigned long*)(((char*)ddsd.lpSurface) +
                                                            ddsd.lPitch * j);
                    for (i = 0; i < (int)dwWidth; i++) {
                        int r, g, b;
                        /*
                         * Read each value, scale it and shift it into position
                         */
                        r = getc(fp) / red_scale;
                        g = getc(fp) / green_scale;
                        b = getc(fp) / blue_scale;
                        *lpLP = (r << red_shift) | (g << green_shift) |
                                (b << blue_shift);
                        lpLP++;
                    }
                }
                break;
            case 16 :
                for (j = 0; j < (int)dwHeight; j++) {
                    lpSP = (unsigned short*)(((char*)ddsd.lpSurface) +
                                                            ddsd.lPitch * j);
                    for (i = 0; i < (int)dwWidth; i++) {
                        int r, g, b;
                        r = getc(fp) / red_scale;
                        g = getc(fp) / green_scale;
                        b = getc(fp) / blue_scale;
                        *lpSP = (r << red_shift) | (g << green_shift) |
                                (b << blue_shift);
                        lpSP++;
                    }
                }
                break;
            case 8:
                for (j = 0; j < (int)dwHeight; j++) {
                    lpCP = (unsigned char*)(((char*)ddsd.lpSurface) +
                                                            ddsd.lPitch * j);
                    for (i = 0; i < (int)dwWidth; i++) {
                        int r, g, b;
                        r = getc(fp) / red_scale;
                        g = getc(fp) / green_scale;
                        b = getc(fp) / blue_scale;
                        *lpCP = (r << red_shift) | (g << green_shift) | 
                                (b << blue_shift);
                        lpCP++;
                    }
                }
                break;
            default:
                /*
                 * This wasn't a format I recognize
                 */
                lpDDS->Unlock(NULL);
                fclose(fp);
                lpDDS->Release();
                D3Z_RegError("Unknown pixel format (loadtex).");
                return NULL;
        }
        /*
         * Unlock the texture and return the surface pointer
			テクスチャをアンロックして、サーフェスポインタを返す。
         */
        lpDDS->Unlock( NULL);
        fclose(fp);
        return (lpDDS);
    }

    /*
     * We assume the 8-bit palettized case
		８ビット以下のパレットを使っていると過程した場合の処理
     */
    color_count = 0;    /* number of colors in the texture テスクチャの使っている色数*/
    for (j = 0; j < (int)dwHeight; j++) {
        /*
         * Point to next row in surface
			サーフェスの次の列をポイントする
         */
        lpC = ((char*)ddsd.lpSurface) + ddsd.lPitch * j;
        for (i = 0; i < (int)dwWidth; i++) {
            int r, g, b, k;
            /*
             * Get the next red, green and blue values and turn them into a
             * D3DCOLOR
				ＲＧＢ値を取得し、それをD3DCOLORに変換する。
             */
            r = getc(fp);
            g = getc(fp);
            b = getc(fp);
            c = RGB_MAKE(r, g, b);
            /*
             * Search for this color in a table of colors in this texture
				さっき変換した色を、このテクスチャのカラーテーブルから探し出す
             */
            for (k = 0; k < color_count; k++)
                if (c == colors[k]) break;
            if (k == color_count) {
                /*
                 * This is a new color, so add it to the list
					これは新しい色なので、リストに加える。
                 */
                color_count++;
                /*
                 * More than 256 and we fail (8-bit) 
					２５６色を超えてしまった場合は、失敗と判断する（うひぃ）
                 */
                if (color_count > psize) {
                    color_count--;
                    k = color_count - 1;
                    //goto burst_colors;
                }
                colors[k] = c;
            }
            /*
             * Set the "pixel" value on the surface to be the index into the
             * color table
				「Pixel」値をカラーテーブルのインデクスとしてセットする。
             */
            if (psize == 16) {
                if ((i & 1) == 0)
                    *lpC = k & 0xf;
                else {
                    *lpC |= (k & 0xf) << 4;
                    lpC++;
                }
            } else {
                *lpC = (char)k;
                lpC++;
            }
        }
    }
    /*
     * Close the file and unlock the surface
		ファイルをクローズし、サーフェスをアンロックする。
     */
    fclose(fp);
    lpDDS->Unlock(NULL);

//burst_colors:
    if (color_count > psize) {
        /*
         * If there are more than 256 colors, we overran our palette
			256色以上であれば、パレットが超過したことになる。
			つまりエラーとなる。
         */
        lpDDS->Unlock(NULL);
        lpDDS->Release();
        D3Z_RegError("Palette burst. (loadtex).\n");
        return (NULL);
    }

    /*
     * Create a palette with the colors in our color table
		さっき作ったカラーテーブルをもとに、Paletteを生成する。
     */
    memset(ppe, 0, sizeof(PALETTEENTRY) * 256);
    for (i = 0; i < color_count; i++) {
        ppe[i].peRed = (unsigned char)RGB_GETRED(colors[i]);
        ppe[i].peGreen = (unsigned char)RGB_GETGREEN(colors[i]);
        ppe[i].peBlue = (unsigned char)RGB_GETBLUE(colors[i]);
    }
    /*
     * Set all remaining entry flags to D3DPAL_RESERVED, which are ignored by
     * the renderer.
		すべてのエントリにD3DPAL_RESERVEDをセットする。
     */
    for (; i < 256; i++)
        ppe[i].peFlags = D3DPAL_RESERVED;
    /*
     * Create the palette with the DDPCAPS_ALLOW256 flag because we want to
     * have access to all entries.
		DDPCAPS_ALLOW256フラグを伴ってパレットを生成する。
		なぜなら、全てのエントリにアクセスする必要があるからだ。
     */
    ddrval = lpDD->CreatePalette( DDPCAPS_INITIALIZE | pcaps,
                                         ppe, &lpDDPal, NULL);
    if (ddrval != DD_OK) {
        lpDDS->Release();
        D3Z_RegError("Create palette failed while loading surface (loadtex).\n"
                              );
        return (NULL);
    }
    /*
     * Finally, bind the palette to the surface
		最後に、パレットをサーフェスにバインドする。
     */
    ddrval = lpDDS->SetPalette(lpDDPal);
    if (ddrval != DD_OK) {
        lpDDS->Release();
        lpDDPal->Release();
        D3Z_RegError("SetPalette failed while loading surface (loadtex).\n"
                              );
        return (NULL);
    }

    lpDDPal->Release();

    return lpDDS;
}


static void D3Z_IReleaseTexture()
{
    RELEASE(lpTexture);
    RELEASE(lpTextureSurf);
    TextureHandle = 0;
}

/*
 * D3Z_IReleaseAllTextures
 * Release all texture surfaces and texture interfaces
 */
static void D3Z_IReleaseAllTextures(void)
{
        D3Z_IReleaseTexture();
}

static BOOL ppm_getbyte(FILE *fp, char *newByte)
{
    char cchar;
    int cc;

    /* Get a byte, and dump comments */
    cchar = cc = getc(fp);
    if (cc == EOF) {
      return FALSE;
    }
  
    if (cchar == '#') {
        /* Read until next end of line */
        do {
            cchar = cc = getc(fp);
            if (cc == EOF)
                return FALSE;
        } while (cchar != '\n' && cchar != '\r');
    }

  *newByte = cchar;

  return TRUE;
}


static BOOL ppm_getint(FILE *fp, int *newInt)
{
  int cint;
  char cchar;

  do {
    if (!ppm_getbyte(fp, &cchar)) return FALSE;
  } while (isspace(cchar));
  
  if (!isdigit(cchar)) {
    return FALSE;
  }
  
  cint = 0;
  
  do {
    cint = (cint * 10) + (cchar - '0');
    if (!ppm_getbyte(fp, &cchar)) return FALSE;
  } while(isdigit(cchar));

  *newInt = cint;

  return TRUE;
}

static BOOL loadPPMHeader(FILE *fp, DWORD *width, DWORD *height, int *maxgrey)
{
    char magic[MAGICBYTES], cchar;

    /* Slurp up ppm header until we get width, height and maxgrey values */

    /* Read and check the magic bytes */
    if (fread(magic, MAGICBYTES, 1, fp) != 1)
        return FALSE;
    if (magic[0] != 'P' || magic[1] != '6')
        return FALSE;

    /* Now we can actually read some numbers */
    if (!ppm_getint(fp, (int*)width))
        return FALSE;
    if (!ppm_getint(fp, (int*)height))
        return FALSE;
    if (!ppm_getint(fp, (int*)maxgrey))
        return FALSE;

    /* Slurp up rest of white space so we get to actual data */
    do {
        if (!ppm_getbyte(fp, &cchar))
            return FALSE;
    } while (cchar == ' ' || cchar == '\t' || cchar == '\n' || cchar == '\r');

    fseek(fp, -1, SEEK_CUR);

    return TRUE;
}

static HRESULT D3Z_IGetSurfDesc(LPDDSURFACEDESC lpDDSurfDesc,LPDIRECTDRAWSURFACE lpDDSurf)
{
    HRESULT result;
    memset(lpDDSurfDesc, 0, sizeof(DDSURFACEDESC));
    lpDDSurfDesc->dwSize = sizeof(DDSURFACEDESC);
    result = lpDDSurf->GetSurfaceDesc(lpDDSurfDesc);
    return result;
}

static HRESULT D3Z_ICreateSurface(LPDDSURFACEDESC lpDDSurfDesc,
                LPDIRECTDRAWSURFACE FAR *lpDDSurface) {
    HRESULT result;
    result = D3Z.lpDD->CreateSurface(lpDDSurfDesc,
                                                 lpDDSurface, NULL);
    return result;
}

