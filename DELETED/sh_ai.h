//-------------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
//-------------------------------------------------------------------------------
//	sh_ai.h:思考ルーチンヘッダ							Godzy	00/3/3 - 
//

#ifndef	__SH_AI__
#define	__SH_AI__

#include	"sh_tai.h"

////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////// ＡＩクラス
class	CBrain
{
	// ********************** 内部変数
	CBan	cAIBan;					// ＡＩ用 盤データ
	int		iLevel;					// 思考レベル	0:赤ちゃん  1:園児  2:児童

	// ********************** 内部関数
	BOOL	InitTable();			// 各種テーブル初期化

public:
	// ********************** 構築・破棄
	CBrain();						// 初期化
	~CBrain();						// 終了処理
	BOOL	Initialize(int iLV);	// 初期化 外部コール

	// ********************** ＡＩ
	LPCKOMALIST	Think();			// ＡＩ起動  NULL:投了		２or３個構成のリストを返す

	void	CreateTree();			// 探索木生成
	void	Estimate();				// 静的評価関数
	void	Select();				// 指し手選択（ＡＩ本体）

	
	
	
	
	

	// ********************** 各種関数
	void	Translate(APPTAI *lpTai);		// 盤面転送

};

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////// 探索木クラス
typedef	class	CTree*	LPCTREE;

class	CTree
{
	// ********************** 静的変数
	static LPCBAN	lpBan;		// 盤アドレス

	// ********************** 内部変数		※大量に発生するので内部変数はできるだけコンパクトに。
	char		chChildlen = 0;	// 子の数
	char		chDepth = 0;	// 探索深さ
	char		chPly;			// 手を進めたかどうか
	char		chPlayer;		// この節はＡＩ側かプレイヤー側か
	LPCTREE		lpParent;		// 親アドレス
	LPCTREE		*lpChildlen;	// 子アドレス列
	LPCKOMALIST	lpPly;			// この節の手	※通常はデータは１個	獅子（飛鷲・角鷹）の場合は２個

	// ********************** 内部関数
	BOOL		Multiplication();					// 子オブジェクト生成サブ
	int			OneStep(int iNo, LPKBASE lpKoma);	// 居食い駒が一手分進んだか二手分進んだかのチェック	 KLU_????を返す
	BOOL		PlySet();							// 手を進める
	BOOL		PlyReset();							// 手を戻す

public:
	// ********************** 構築・破棄
	CTree();										// 未使用
	CTree(LPCBAN lpB)								// 構築（根元用）
	CTree(int iD, LPCTREE lpP, LPCKOMALIST lpPL);	// 構築（枝用）
	~CTree();										// 破棄

	// ********************** 各種関数
	
	
	
	
	
};









#endif
