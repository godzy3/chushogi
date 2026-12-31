//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_inc.h:各種定数・テンプレート他				Godzy	99/12/16 - 
//

// ※基本インクルードファイルです。

#ifndef __SH_INC__
#define __SH_INC__

#include	<windows.h>
#include	<d3drmwin.h>
#include	"dbgout.h"		// ＭＳデバッグマクロ
#include	"direct3z.h"

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 各種定数
//*********************************** メインウィンドウのサイズ
#define	MAINWIN_W	640
#define	MAINWIN_H	480

//*********************************** 全体処理番号(cJob)
#define	GJ_LOGO		0
#define	GJ_TITLE	1
#define	GJ_OPTION	2
#define	GJ_PLAY		3
#define	GJ_DEMO		4

//*********************************** D3D Tick DELTA
#define	DEFAULT_DELTA	D3DVAL(1.0)

//*********************************** メッシュ最大数
#define	MESH_MAX	128

//*********************************** メインタイマーＩＤ
#define	MAIN_TIMER	0x3306

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////// エラー処理マクロ
// TRY ... BOOL関数内からBOOL関数をコールする場合にのみ使用可能。
// TRY0 ... void関数内からBOOL関数をコールする場合にのみ使用可能。エラー時は強制終了。
// TRYWP ... ウィンドウプロシージャ用。エラー時はウィンドウ破棄。

#define TRY(f) { { if (!(f)) { ODS("Error fault! :"); return FALSE; } } }
#define TRY0(f) { { if (!(f)) { ODS("Error fault Program terminated! :"); Finish(); exit(0xffff); } } }
#define	TRYWP(f) { { if (!(f)) { ODS("Error fault Window closed! :"); PostQuitMessage(0); return 0L; } } }

extern	void	Finish();

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////// 汎用マクロ
#define	BOOLINT(b)	((b) ? 1 : 0)

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////// 汎用型



////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////// 汎用関数テンプレート

//********************************* 最大値
template<class T> T maximum(T a, T b)
{
	return (a > b) ? a : b;
}

//********************************* 最小値
template<class T> T minimum(T a, T b)
{
	return (a < b) ? a : b;
}

//********************************* 絶対値
template<class T> T absolute(T x)
{
	return (x > 0) ? x : -x;
}

//********************************* リミット
template<class T> T limit(T a, T min, T max)
{
	if		(a > max)	return max;
	else if	(a < min)	return min;
	return	a;
}

//********************************* レンジチェック
template<class T> BOOL range(T a, T min, T max)
{
	if		(a > max)	return FALSE;
	else if	(a < min)	return FALSE;
	return TRUE;
}

//********************************* 正負
template<class T> int sign(T a)
{
	if		(a > 0)	return  1;
	else if (a < 0)	return -1;
	return 0;
}

#endif
