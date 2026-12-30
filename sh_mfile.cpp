// ----------------------------------------------------------------------------
//	3D action shooting game  ＴＰＳ－Ｘ（てんぷらそば－Ｘ） for DirectX & D3Z
// ----------------------------------------------------------------------------
//
//	ts_mfile.cpp:メモリファイルクラス(CMemFile)		Godzy	99/7/14 - 
//

#include	 <stdio.h>
#include	 <stdlib.h>
#include	 <io.h>
#include	 <fcntl.h>

#include	"sh_inc.h"
#include	"sh_main.h"
#include	"sh_mfile.h"

//****************************************************************
//************************************* メモリファイルオブジェクト

//****************************************** 構築
CMemFile::CMemFile(LPSTR lpsName)
{
	char	lpsAbs[512];
	char	lpsDrive[256];
	char	lpsExt[256];

	int		iFile;
	LPBYTE	lpData;

	//===================== ファイル読み込み
	_fullpath(lpsAbs, lpsName, 512);						// 絶対パス取得
	_splitpath(lpsAbs, lpsDrive, lpsPath, lpsFN, lpsExt);	// パス分解
	strcat(lpsFN, lpsExt);									// ファイル名と拡張子を結合

	TRY0(iFile = _open(lpsName, _O_BINARY | _O_RDONLY));				// ファイルひらく		エラーなら強制終了。
	TRY0((stLM.dSize = _filelength(iFile)) != -1L);						// ファイルサイズ取得	エラーなら強制終了。
	TRY0(lpData = new unsigned char[(stLM.dSize&0xfffffff0)+0x10]);		// バッファ確保(16byte単位)	エラーなら強制終了。
	stLM.lpMemory = (LPVOID)lpData;

	// ******** 読み込む
	_read(iFile, (void *)stLM.lpMemory, stLM.dSize);

	// ******** ファイル閉じる
	_close(iFile);
}

//****************************************** 破棄
CMemFile::~CMemFile()
{
	LPBYTE	lpData = (LPBYTE)stLM.lpMemory;

	delete[] lpData;			// バッファ解放
}
