# Microsoft Developer Studio Project File - Name="LandExport" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=LandExport - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "LandExport.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "LandExport.mak" CFG="LandExport - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "LandExport - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "LandExport - Win32 NOLF" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# talon: LandExport.dll, the Softimage|3D terrain exporter (a custom
# effect). Written for this project: Monolith's project is lost
# (progress/LandExport_map.md). One source, two builds: Release is AvP2
# v1.0's (2000-08-19, cl 12.00.8447: build.mk's LandExport, LandExport.dsw),
# NOLF is NOLF Tools 001's (2000-09-11, cl 12.00.8168: LandExportNOLF,
# LandExportNOLF.dsw). Both /O2 /GX, static C runtime, no MFC. The DEdit
# world classes are NOLF's processor's (sharedNOLF). Each configuration
# uses the SDK headers of its game: Release AvP2's (sdk/inc, PropDef 0x2c
# bytes), NOLF NOLF's (sdkNOLF/inc, PropDef 0x28 bytes); Release also sets
# AVP2_BUILD, for the code that differs in the AvP2 image. Both set
# TOOLS_2000: the shared files (sharedNOLF) are the 2001 processor's, and
# the code that the 2000 images have in another form is under it.
# ltengineobjects.cpp and .h (built with AUTO_DEFINE_CLASSES: the
# ObjectDLLSetup export) are the 2000 SDK's, in this directory: both
# images have NOLF's version of the classes (BaseClass is 0x10 bytes, no
# TrueBaseObj, no VisContainer class), not AvP2's later one in sdk/inc.
# ltquatbase.cpp is the SDK's of each game. The sources are listed in the
# images' link order: genericprop_setup.cpp (gp_Init and the others, AvP2
# 0x10006190), ltquatbase.cpp (quat_ConvertFromMatrix, 0x1000f9d0, which
# MatrixToRotation calls) and DEdit's Navigator.cpp (the three SaveTBW,
# 0x1000fae0, which CEditRegion::SaveFile calls) are in the images too.
# Both link StdLith and zlib 1.0.4 as the VC6 SP3 builds (Soft_StdLith,
# NOLF_ZLib): cl 8168 and 8447 give the same code for them.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "LandExport - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\..\built\Release\tools\LandExport"
# PROP Intermediate_Dir "..\..\built\Release\tools\LandExport"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "." /I "..\SDKFiles\SAA" /I "..\sharedNOLF\engine" /I "..\sharedNOLF\world" /I "..\DEdit\draw" /I "..\DEdit\lightmap" /I "..\PreProcessorNOLF" /I "..\..\sdk\inc" /I "..\..\lithshared\stdlithNOLF" /I "..\..\lithshared\stdlith\sys\win" /I "..\..\lithshared\lith" /I "..\..\lithshared\incs" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "PRE_FLOAT" /D "PREPROCESSOR_BUILD" /D "AUTO_DEFINE_CLASSES" /D "TOOLS_2000" /D "AVP2_BUILD" /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib SAA.lib /nologo /dll /machine:I386 /out:"..\..\built\Release\tools\LandExport\LandExport.dll" /libpath:"..\..\built\SAA" /nodefaultlib:"\proj\libs\release\StdLithMFC.lib" /nodefaultlib:"\proj\libs\release\StdLith.lib" /nodefaultlib:"\proj\libs\release\zlib.lib" /nodefaultlib:"\Proj\Libs\Release\lith.lib" /nodefaultlib:"\proj\libs\release\regmgr.lib"

!ELSEIF  "$(CFG)" == "LandExport - Win32 NOLF"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\..\built\ReleaseNOLF\tools\LandExport"
# PROP Intermediate_Dir "..\..\built\ReleaseNOLF\tools\LandExport"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "." /I "..\SDKFiles\SAA" /I "..\sharedNOLF\engine" /I "..\sharedNOLF\world" /I "..\DEdit\draw" /I "..\DEdit\lightmap" /I "..\PreProcessorNOLF" /I "..\..\sdkNOLF\inc" /I "..\..\lithshared\stdlithNOLF" /I "..\..\lithshared\stdlith\sys\win" /I "..\..\lithshared\lith" /I "..\..\lithshared\incs" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "PRE_FLOAT" /D "PREPROCESSOR_BUILD" /D "AUTO_DEFINE_CLASSES" /D "TOOLS_2000" /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib SAA.lib /nologo /dll /machine:I386 /out:"..\..\built\ReleaseNOLF\tools\LandExport\LandExport.dll" /libpath:"..\..\built\SAA" /nodefaultlib:"\proj\libs\release\StdLithMFC.lib" /nodefaultlib:"\proj\libs\release\StdLith.lib" /nodefaultlib:"\proj\libs\release\zlib.lib" /nodefaultlib:"\Proj\Libs\Release\lith.lib" /nodefaultlib:"\proj\libs\release\regmgr.lib"

!ENDIF 

# Begin Target

# Name "LandExport - Win32 Release"
# Name "LandExport - Win32 NOLF"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\sharedNOLF\world\BasePoly.cpp
# End Source File
# Begin Source File

SOURCE=..\sharedNOLF\world\EditBrush.cpp
# End Source File
# Begin Source File

SOURCE=..\sharedNOLF\world\EditObjects.cpp
# End Source File
# Begin Source File

SOURCE=..\sharedNOLF\world\EditPoly.cpp
# End Source File
# Begin Source File

SOURCE=..\sharedNOLF\world\EditRegion.cpp
# End Source File
# Begin Source File

SOURCE=..\sharedNOLF\engine\genericprop_setup.cpp
# End Source File
# Begin Source File

SOURCE=..\sharedNOLF\engine\geomroutines.cpp
# End Source File
# Begin Source File

SOURCE=.\LandExport.cpp
# End Source File
# Begin Source File

SOURCE=.\ltengineobjects.cpp
# End Source File
# Begin Source File

SOURCE=..\..\sdk\inc\ltquatbase.cpp

!IF  "$(CFG)" == "LandExport - Win32 Release"

!ELSEIF  "$(CFG)" == "LandExport - Win32 NOLF"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\..\sdkNOLF\inc\ltquatbase.cpp

!IF  "$(CFG)" == "LandExport - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF  "$(CFG)" == "LandExport - Win32 NOLF"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\DEdit\draw\Navigator.cpp
# End Source File
# Begin Source File

SOURCE=..\sharedNOLF\world\node_ops.cpp
# End Source File
# Begin Source File

SOURCE=..\sharedNOLF\world\PropList.cpp
# End Source File
# Begin Source File

SOURCE=..\sharedNOLF\world\WorldNode.cpp
# End Source File
# End Group
# End Target
# End Project
