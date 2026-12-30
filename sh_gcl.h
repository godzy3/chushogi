//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_gcl.h:各種汎用クラス							Godzy	00/4/12 - 
//

#ifndef	__SH_GCL__
#define	__SH_GCL__

#include	"sh_inc.h"

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////// 各種クラス


///////////////////////////////////////////// DirectSound/Musicクラス
class CSound
{
		// ********************** 内部変数
		
		
		// ********************** 内部関数
		
		
public:
		// ********************** 構築・破棄
		
		
		// ********************** 関数
		
		
};


///////////////////////////////////////////// DirectInputクラス
class CInput
{
		// ********************** 内部変数
		
		
		// ********************** 内部関数
		
		
public:
		// ********************** 構築・破棄
		
		
		// ********************** 関数
		
		
};


///////////////////////////////////////////// オプション情報クラス
// オプションで設定される情報。

//構築時にはデフォルト設定をする。
//オプション設定の読み込み・書き出しに対応する。

typedef	class COption*	LPCOPTION;

class COption
{
	// ********************** オプション情報

	// ****** タイトル画面で設定
	int			iPlayType;			// プレイタイプ  0:CPU 1:NET 2:MAIL 3:棋譜再生

	// ****** オプション画面で設定
	BOOL		fCharMode;			// プレイモード  FALSE:ノーマルモード  TRUE:キャラモード
	BOOL		fSente;				// 先手		FALSE:プレイヤーが先手	TRUE:ＡＩ／通信相手が先手
	BOOL		fMatta;				// 待った	FALSE:なし				TRUE:あり
	int			iDefaultTimer;		// 残り時間初期値	０なら制限時間なし
	int			iLevel;				// ＡＩ思考レベル	0:赤ちゃん  1:園児  2:児童

public:
	// ********************** 構築・破棄
	COption();
	~COption();

	// ********************** アクセス関数
	// ****** 取得
	int			GetPlayType()			{ return iPlayType; }
	BOOL		GetCharMode()			{ return fCharMode; }
	BOOL		GetSente()				{ return fSente; }
	BOOL		GetMatta()				{ return fMatta; }
	int			GetDefaultTimer()		{ return iDefaultTimer;	}
	int			GetLevel()				{ return iLevel; }

	// ****** 設定
	BOOL		SetPlayType(int i)		{ iPlayType = i; return TRUE; }
	void		SetCharMode(BOOL f)		{ fCharMode = f; }
	void		SetSente(BOOL f)		{ fSente = f; }
	void		SetMatta(BOOL f)		{ fMatta = f; }
	BOOL		SetDefaultTimer(int i)	{ iDefaultTimer = i; return TRUE; }
	BOOL		SetLevel(int i)			{ iLevel = i; return TRUE; }
};


////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 大域変数
// 用途別に構造体にしている（クラス化はしない）。

extern	CSound		cSound;		// サウンド関連
extern	CInput		cInput;		// 入力関連
extern	COption		cOpt;		// オプションデータ



#endif
