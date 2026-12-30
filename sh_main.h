//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_main.h:メインプログラムヘッダ					Godzy	99/12/16 - 
//

#ifndef	__SH_MAIN__
#define	__SH_MAIN__


extern	void	GameMain();
extern	BOOL	InitD3D();
extern	BOOL	RenderD3D();
extern	void	Finish();

extern	BOOL	GameInit();		// 初期化

extern	BOOL	TestInit();		// 初期化（テスト用）
extern	BOOL	TestScene();

extern	void	OutputDebugString2(char *lpszMsg, ...);		// デバッグ出力（拡張版）

#endif
