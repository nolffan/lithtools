# Microsoft Developer Studio Project File - Name="LithExport" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=LithExport - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "LithExport.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "LithExport.mak" CFG="LithExport - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "LithExport - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "LithExport - Win32 Debug" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# talon: LithExport.dll, the Softimage|3D model exporter (a custom effect:
# LithExport.cus names the DSO and its init and cleanup functions). Written
# for this project: Monolith's project is lost. Its directory is the one
# the image's PDB path names (D:\Proj\Nolf\lt2\tools\model\SoftExport\
# Debug\LithExport.pdb); the model library's files are where its asserts
# name them (progress/LithExport-nolf_map.md).
# Debug: NOLF Tools 001's (2000-09-11), VC6 RTM (cl 12.00.8168), /ZI /Od
# /GZ, libcmtd, incremental link: build.mk's LithExportNOLF
# (LithExportNOLF.dsw). Release: AvP2 v1.0's (2000-08-19), VC6 SP3 (cl
# 12.00.8447), libcmt: build.mk's LithExport (LithExport.dsw). The sources
# are listed in the link order of the NOLF image (by file name).
# The Release build is not optimized: /Od, without /GZ or asserts (its
# code is the Debug build's without the debug checks;
# progress/LithExport-avp2_map.md). StdLith is the one library linked
# (Lib_StdLith_Soft.dsp). Provisional: the defines and include paths are
# ModelEdit's (the model library's Talon copy builds with them); /YX and
# /Gm are left out.
# The SDK headers are the NOLF SDK's (sdkNOLF/inc), the ones of 2000: both
# images use its 0x1c-byte AnimTimeRef, with one m_iWeightSet at +0x18
# (TransformMaker::SetupFromGVPStruct, AvP2 0x10027d50: 7 dwords a record,
# m_nAnims at 0xe0).
# LITHEXPORT_NOLF (the Debug configuration) selects the code of the NOLF
# image where it differs from the AvP2 image a month older: a difference of
# the source, not of the build. _DEBUG is only for debug-only code.
# LITHEXPORT (both configurations) selects the code of 2000 that only this
# project has, in the shared files that ModelEdit also compiles.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "LithExport - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\..\..\built\Release\tools\LithExport"
# PROP Intermediate_Dir "..\..\..\built\Release\tools\LithExport"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /Od /I "." /I "..\..\SDKFiles\SAA" /I "..\..\..\engine\model\src" /I ".." /I "..\..\shared\engine" /I "..\..\..\sdkNOLF\inc" /I "..\..\..\lithshared\stdlith" /I "..\..\..\lithshared\lith" /I "..\..\..\lithshared\incs" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "MODEL_STANDALONE" /D "LITHEXPORT" /D "BDEFS_SIM" /D "LT15_COMPAT" /D "NO_PRAGMA_LIBS" /D "BDEFS_WINDOWS_H" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib SAA.lib /nologo /dll /machine:I386 /out:"..\..\..\built\Release\tools\LithExport\LithExport.dll" /libpath:"..\..\..\built\SAA"

!ELSEIF  "$(CFG)" == "LithExport - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "..\..\..\built\Debug\tools\LithExport"
# PROP Intermediate_Dir "..\..\..\built\Debug\tools\LithExport"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /GX /ZI /Od /I "." /I "..\..\SDKFiles\SAA" /I "..\..\..\engine\model\src" /I ".." /I "..\..\shared\engine" /I "..\..\..\sdkNOLF\inc" /I "..\..\..\lithshared\stdlith" /I "..\..\..\lithshared\lith" /I "..\..\..\lithshared\incs" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "MODEL_STANDALONE" /D "LITHEXPORT" /D "BDEFS_SIM" /D "LT15_COMPAT" /D "NO_PRAGMA_LIBS" /D "BDEFS_WINDOWS_H" /D "LITHEXPORT_NOLF" /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib SAA.lib /nologo /dll /incremental:yes /debug /machine:I386 /out:"..\..\..\built\Debug\tools\LithExport\LithExport.dll" /pdbtype:sept /libpath:"..\..\..\built\SAA"

!ENDIF 

# Begin Target

# Name "LithExport - Win32 Release"
# Name "LithExport - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\..\sharedNOLF\engine\conparse.cpp
# End Source File
# Begin Source File

SOURCE=.\convmodel.cpp
# End Source File
# Begin Source File

SOURCE=.\convmodel_soft.cpp
# End Source File
# Begin Source File

SOURCE=.\exportutils.cpp
# End Source File
# Begin Source File

SOURCE=..\..\shared\engine\genltstream.cpp
# End Source File
# Begin Source File

SOURCE=..\..\shared\engine\geomroutines.cpp
# End Source File
# Begin Source File

SOURCE=..\..\..\sdkNOLF\inc\ltquatbase.cpp
# End Source File
# Begin Source File

SOURCE=..\..\..\engine\model\src\model.cpp
# End Source File
# Begin Source File

SOURCE=..\model_cleanup.cpp
# End Source File
# Begin Source File

SOURCE=..\..\..\engine\model\src\model_load.cpp
# End Source File
# Begin Source File

SOURCE=..\..\..\engine\model\src\model_ops.cpp
# End Source File
# Begin Source File

SOURCE=..\model_save.cpp
# End Source File
# Begin Source File

SOURCE=..\..\..\engine\model\src\modelallocations.cpp
# End Source File
# Begin Source File

SOURCE=..\..\shared\model\modelcallbacks.cpp
# End Source File
# Begin Source File

SOURCE=..\..\shared\engine\simple_dalloc.cpp
# End Source File
# Begin Source File

SOURCE=.\softexport.cpp
# End Source File
# Begin Source File

SOURCE=.\softutils.cpp
# End Source File
# Begin Source File

SOURCE=..\..\shared\engine\streamsim.cpp
# End Source File
# Begin Source File

SOURCE=..\..\..\engine\model\src\transformmaker.cpp
# End Source File
# Begin Source File

SOURCE=.\LithExport.rc
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\convmodel.h
# End Source File
# Begin Source File

SOURCE=.\convmodel_soft.h
# End Source File
# Begin Source File

SOURCE=.\exportutils.h
# End Source File
# Begin Source File

SOURCE=.\resource.h
# End Source File
# Begin Source File

SOURCE=.\softutils.h
# End Source File
# End Group
# End Target
# End Project
