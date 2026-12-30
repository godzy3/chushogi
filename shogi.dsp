# Microsoft Developer Studio Project File - Name="shogi" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 5.00
# ** 編集しないでください **

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=shogi - Win32 Debug
!MESSAGE これは有効なﾒｲｸﾌｧｲﾙではありません。 このﾌﾟﾛｼﾞｪｸﾄをﾋﾞﾙﾄﾞするためには NMAKE を使用してください。
!MESSAGE [ﾒｲｸﾌｧｲﾙのｴｸｽﾎﾟｰﾄ] ｺﾏﾝﾄﾞを使用して実行してください
!MESSAGE 
!MESSAGE NMAKE /f "shogi.mak".
!MESSAGE 
!MESSAGE NMAKE の実行時に構成を指定できます
!MESSAGE ｺﾏﾝﾄﾞ ﾗｲﾝ上でﾏｸﾛの設定を定義します。例:
!MESSAGE 
!MESSAGE NMAKE /f "shogi.mak" CFG="shogi - Win32 Debug"
!MESSAGE 
!MESSAGE 選択可能なﾋﾞﾙﾄﾞ ﾓｰﾄﾞ:
!MESSAGE 
!MESSAGE "shogi - Win32 Release" ("Win32 (x86) Application" 用)
!MESSAGE "shogi - Win32 Debug" ("Win32 (x86) Application" 用)
!MESSAGE 

# Begin Project
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "shogi - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /o NUL /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /o NUL /win32
# ADD BASE RSC /l 0x411 /d "NDEBUG"
# ADD RSC /l 0x411 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:windows /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:windows /machine:I386

!ELSEIF  "$(CFG)" == "shogi - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /Zi /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /W3 /Gm /GX /Zi /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /FR /YX /FD /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /o NUL /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /o NUL /win32
# ADD BASE RSC /l 0x411 /d "_DEBUG"
# ADD RSC /l 0x411 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:windows /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib dxguid.lib ddraw.lib d3drm.lib /nologo /subsystem:windows /incremental:no /map /debug /machine:I386 /nodefaultlib:"libc.lib" /pdbtype:sept
# SUBTRACT LINK32 /pdb:none

!ENDIF 

# Begin Target

# Name "shogi - Win32 Release"
# Name "shogi - Win32 Debug"
# Begin Source File

SOURCE=.\Dbgout.h
# End Source File
# Begin Source File

SOURCE=.\Direct3z.cpp
# End Source File
# Begin Source File

SOURCE=.\Direct3z.h
# End Source File
# Begin Source File

SOURCE=.\icon1.ico
# End Source File
# Begin Source File

SOURCE=.\Script1.rc

!IF  "$(CFG)" == "shogi - Win32 Release"

!ELSEIF  "$(CFG)" == "shogi - Win32 Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\sh_ai.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_ai.h
# End Source File
# Begin Source File

SOURCE=.\sh_bg.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_bg.h
# End Source File
# Begin Source File

SOURCE=.\sh_char.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_char.h
# End Source File
# Begin Source File

SOURCE=.\sh_cmc.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_cmc.h
# End Source File
# Begin Source File

SOURCE=.\sh_demo.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_demo.h
# End Source File
# Begin Source File

SOURCE=.\sh_gcl.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_gcl.h
# End Source File
# Begin Source File

SOURCE=.\sh_gene.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_gene.h
# End Source File
# Begin Source File

SOURCE=.\sh_inc.h
# End Source File
# Begin Source File

SOURCE=.\sh_logo.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_logo.h
# End Source File
# Begin Source File

SOURCE=.\sh_main.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_main.h
# End Source File
# Begin Source File

SOURCE=.\sh_mfile.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_mfile.h
# End Source File
# Begin Source File

SOURCE=.\sh_msg.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_msg.h
# End Source File
# Begin Source File

SOURCE=.\sh_norm.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_norm.h
# End Source File
# Begin Source File

SOURCE=.\sh_opt.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_opt.h
# End Source File
# Begin Source File

SOURCE=.\sh_panel.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_panel.h
# End Source File
# Begin Source File

SOURCE=.\sh_play.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_play.h
# End Source File
# Begin Source File

SOURCE=.\sh_sel.h
# End Source File
# Begin Source File

SOURCE=.\sh_tai.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_tai.h
# End Source File
# Begin Source File

SOURCE=.\sh_title.cpp
# End Source File
# Begin Source File

SOURCE=.\sh_title.h
# End Source File
# Begin Source File

SOURCE=.\sh_win.cpp
# End Source File
# End Target
# End Project
