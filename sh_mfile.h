// ----------------------------------------------------------------------------
//                     project ACHOO for DirectX & D3Z
// ----------------------------------------------------------------------------
//
//	sh_mfile.h:CMemFile定義						Godzy	99/7/14 - 
//

#ifndef	__SH_MFILE__
#define	__SH_MFILE__

#include	"sh_inc.h"


//****************************************************************
//************************************* メモリファイルオブジェクト
typedef	class CMemFile*	LPCMEMFILE;

class CMemFile
{
	char			lpsFN[256];		// ファイル名
	char			lpsPath[512];	// ファイルパス
	D3DRMLOADMEMORY	stLM;			// サイズ・ファイルデータアドレス (D3DRM用)

public:
	CMemFile(LPSTR lpsName);		// ファイル読み込み
	~CMemFile();					// 解放

	LPSTR				GetFileName()	{ return lpsFN; }
	LPSTR				GetFilePath()	{ return lpsPath; }
	long				GetSize()		{ return stLM.dSize; }
	LPBYTE				GetData()		{ return (LPBYTE)stLM.lpMemory; }
	LPD3DRMLOADMEMORY	GetLM()			{ return &stLM; }
};

#endif
