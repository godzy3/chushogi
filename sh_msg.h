//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_msg.h:メッセージパネルヘッダ						Godzy	00/2/13 - 
//

#ifndef	__SH_MSG__
#define	__SH_MSG__

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////// 定数
#define	MSGWIN_H	128		// メッセージウィンドウ高さ
#define	MSGWIN_W	256		// メッセージウィンドウ横幅
#define	MSGWIN_HM	 10		// メッセージウィンドウ縦マージン
#define	MSGWIN_WM	 14		// メッセージウィンドウ横マージン

#define	INPUTWIN_H	 48		// インプットウィンドウ高さ
#define	INPUTWIN_W	256		// インプットウィンドウ横幅
#define	INPUTWIN_HM	 18		// インプットウィンドウ縦マージン
#define	INPUTWIN_WM	 12		// インプットウィンドウ横マージン

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////// テキストリストクラス
typedef	class CMsgText*	LPCMSGTEXT;

class CMsgText
{
	static	LPCMSGTEXT	lpTop;
	static	LPCMSGTEXT	lpBottom;
	static	int			iDataCount;

	LPCMSGTEXT	lpPrev;
	LPCMSGTEXT	lpNext;
	LPSTR		lpText;

	void	InitPtr();				// ポンタ初期化サブ

public:
	CMsgText();						// 生成（テキスト無し）
	CMsgText(LPSTR lpNewText);		// 生成（テキスト有り）
	CMsgText(LPSTR lpNewText, LPCMSGTEXT lpIns);	// 生成（テキスト有り・挿入）
	~CMsgText();					// 破棄

	void	NewText(LPSTR lpNewText);		// 新規テキスト登録
	void	ClearText();					// テキスト破棄

	LPCMSGTEXT	GetRelative(int iNo);		// 相対オブジェクトアドレス取得

	inline	LPSTR		GetText()	{ return lpText; }		// テキストアドレス取得
	inline	LPCMSGTEXT	GetPrev()	{ return lpPrev; }		// 前オブジェクト
	inline	LPCMSGTEXT	GetNext()	{ return lpNext; }		// 次オブジェクト

	inline	LPCMSGTEXT	GetTop()	{ return lpTop; }		// 先頭オブジェクト
	inline	LPCMSGTEXT	GetBottom()	{ return lpBottom; }	// 末端オブジェクト
};

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 大域変数
//extern	CMsgText	cmtTopText;		// テキストリスト先頭

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////// 関数定義
extern	BOOL	CreateMsgPanel();




#endif
