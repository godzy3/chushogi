/*//////////////////////////////////////////////////////////////////////
	Direct3Z	a nucleus of DirectDraw and Direct3D programing
				極めていい加減なDirectDraw/3D用御助けルーチんズ
					Copryright 1997 Ryo Shi-3z
//////////////////////////////////////////////////////////////////////*/


// Project ACHOO
// 適当に修正中。
// ---------------------
// D3DRM3に対応(00.4.23)


#ifndef __Direct3Z_H_
#define __Direct3Z_H_


/*
 * D3DAppTextureFormat stucture
 * Describes a texture format
 */
typedef struct tagD3Z_TextureFormat {
    DDSURFACEDESC ddsd; /* DDSURFACEDESC for complete information */
    BOOL bPalettized;   /* is this format palettized */
    int RedBPP;         /* number of red, */
    int BlueBPP;        /*                blue, */
    int GreenBPP;       /*                      and green bits per pixel */
    int IndexBPP;       /* number of bits in palette index */
} D3Z_TextureFormat;

typedef struct {
// Direct3Zが使用する変数群をまとめて管理する


	// DirectX object Interfaces
	LPDIRECTDRAW            lpDD;		 //= NULL;      // DirectDraw object
	LPDIRECT3D2             lpD3D;		 //= NULL;      // Direct3D3 object
	LPDIRECT3D              lpOldD3D;	 //= NULL;      // old Direct3D object
	LPDIRECT3DRM3           lpD3DRM;	 //= NULL;      // Direct3D RM3 object				UPDATE!
	LPDIRECT3DRM            lpOldD3DRM;	 //= NULL;      // old Direct3D RM object

	// DirectDrawSurface object Interfaces

	LPDIRECTDRAWSURFACE     lpPrimary;		//= NULL;	// Primary surface
	LPDIRECTDRAWSURFACE     lpBackBuffer;	//= NULL;	// BackBuffer surface
	LPDIRECTDRAWSURFACE     lpZBuffer;		//= NULL;   // ZBuffer
	LPDIRECTDRAWPALETTE     lpPalette;		//= NULL;   // Palette
	PALETTEENTRY            rPal[256];					// stored palette
	LPDIRECTDRAWCLIPPER		lpClipper;		//=NULL		//Clipper object

	// Devices Interfaces
	LPDIRECT3DDEVICE2       lpD3DDevice;		 //= NULL;	// Direct3D2 device
	LPDIRECT3DDEVICE        lpOldD3DDevice;		 //= NULL;	// old Direct3D device
	LPDIRECT3DRMDEVICE3     lpD3DRMDevice;		 //= NULL;	// Direct3D RM Device			UPDATE!
	LPDIRECT3DRMDEVICE      lpOldD3DRMDevice;	 //= NULL;	// old Direct3D RM Device
	LPDIRECT3DRMVIEWPORT2   viewport;			 //= NULL;	// Direct3D RM Viewport			UPDATE!
	LPSTR	lpDeviceName;
	LPSTR	lpDriverName;

	// Color model
	D3DRMCOLORMODEL model;

	// Window client rectangle
	RECT	rcClient;

	// Capabilities
	DDCAPS            g_driverCaps;           // Driver capabilities
	DDCAPS            g_HELcaps;              // HEL capabilities
	
	D3Z_TextureFormat	TextureFormat;		// Texture Format capabiliteis

	// Z-Buffer Capabilities
	DWORD        dwZBufferBitDepth; //= 16;// ZBuffer bit depth
	DWORD        dwZBufferMemType; //= DDSCAPS_SYSTEMMEMORY;// Type of ZBuffer
	
	// Boolians 
	BOOL        bHardware3D; //= FALSE;  // Do we have hardware?
	BOOL		bUseHEL; //= FALSE;	  // Do the user want to use 'HEL'?
	BOOL		bUseRGB; //= FALSE;	  // Do the user want to use 'RGB-model'?
	BOOL		bCustomScreenMode; // = FALSE;
	BOOL		bInitialized; //=FALSE; // Have we finished to initialize?

	BOOL		bUseWindow; // = FALSE // Window mode? (version 0.3)
	BOOL		bDisableFlip;	// = FLASE // FlipDisable?(version 1.0)
	BOOL		bIsActive;	// = FLASE // Does Application is active?
	
	char            g_sError[2048];	// Error Message
	BOOL            g_bErrorOccured; //= FALSE; // Do we have a error?
	
	// screen mode
	int		ScreenW,ScreenH;	// Screen metrics
	int		BPP;				// Bit Per Pixel
	HWND	hwnd;				// handle of main window
}D3Zvars;

#ifndef D3Z_CODE
						// D3Z変数を外部定義
	extern D3Zvars D3Z;
#endif

// 関数プロトタイプ

BOOL D3Z_Initialize();	// D3Zシステム初期化
BOOL D3Z_InitScreenMode(int,int,int); // 内部変数にスクリーン解像度を設定
BOOL D3Z_InitUseHEL(BOOL); // 内部変数にHELを強制使用するかどうかを設定
BOOL D3Z_InitUseRGB(BOOL); // 内部変数にRGBモデルを強制使用するかどうかを設定
BOOL D3Z_Cleanup();		// D3Zオブジェクト・クリーンアップ
BOOL D3Z_CreateDirectDraw(HWND hwnd);// DirectDrawオブジェクト生成
BOOL D3Z_CreateDirectDrawWin(HWND hwnd);// DirectDrawオブジェクト生成
BOOL D3Z_CreateDirect3DRM();	// Direct3D-RMオブジェクト生成
BOOL D3Z_CreateViewport(LPDIRECT3DRMFRAME3 camera); // viewport生成
BOOL D3Z_IfLostThenRestore();	// DirectDrawサーフェスを復元
BOOL D3Z_Flip3D(LPDIRECT3DRMFRAME3 scene); //D3DRMを描画・フリップする
BOOL D3Z_FlipDD(); //フリップする
BOOL D3Z_Render3D(LPDIRECT3DRMFRAME3 scene); //D3DRMを描画する
BOOL D3Z_PaintHandle(HWND win); // WM_PAINTメッセージハンドラ
BOOL D3Z_ActivateHandle(WPARAM wparam);	// WM_ACTIVATEメッセージハンドラ
BOOL D3Z_SizeHandle(HWND win,WORD wparam,LPARAM lparam);// WM_SIZEメッセージハンドラ
BOOL D3Z_MoveHandle(HWND win); // WM_MOVEメッセージハンドラ
BOOL D3Z_ReadyToRender(BOOL ready); //D3Zにレンダリング準備完了を通知
BOOL D3Z_InitIMTextureFormats(); // こちらの目的に合致したテクスチャフォーマットを検索する
BOOL D3Z_LoadIMTextureFromPPM(char *,D3DTEXTUREHANDLE *,LPDIRECTDRAWSURFACE,LPDIRECT3DTEXTURE); // PPM形式のテクスチャをロードする
BOOL D3Z_ChangeDisplayMode(int t);
BOOL D3Z_ResizeWindow(HWND win,int w,int h); // ウィンドウサイズを変更する

	//エラー処理系

void D3Z_RegError(char *sErr);
void D3Z_TraceErrorDD(HRESULT hErr, char *sFile, int nLine);
void D3Z_TraceErrorD3D(HRESULT hErr, char *sFile, int nLine);
void D3Z_TraceErrorD3DRM(HRESULT hErr, char *sFile, int nLine);


// Macros

// 下記のマクロはDirectDraw,Direct3D,Direct3D-RMのエラーハンドル用です
#define TRY_DD(exp) { { HRESULT rval = exp; if (rval != DD_OK) { D3Z_TraceErrorDD(rval, __FILE__, __LINE__); D3Z_Cleanup();return FALSE; } } }
#define TRY_D3D(exp) { { HRESULT rval = exp; if (rval != D3D_OK) { D3Z_TraceErrorD3D(rval, __FILE__, __LINE__); D3Z_Cleanup();return FALSE; } } }
#define TRY_D3DRM(exp) { { HRESULT rval = exp; if (rval != D3DRM_OK) { D3Z_TraceErrorD3DRM(rval, __FILE__, __LINE__); D3Z_Cleanup();return FALSE; } } }


#define RELEASE(x) if (x != NULL) {x->Release(); x = NULL;}


#endif
