# Microsoft Developer Studio Project File - Name="LithMayaExport" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=LithMayaExport - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "LithMayaExport.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "LithMayaExport.mak" CFG="LithMayaExport - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "LithMayaExport - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# talon: LithMayaExport.mll, the Maya model exporter of AvP2 v1.0
# (1999-02-21): an "abc" file translator that writes a LithTech 1.x model
# (MonolithExport Model File v6). Written for this project: Monolith's
# project is lost (progress/LithMayaExport_map.md). cl 12.00.8168 (VC6
# RTM: build.mk's LithMayaExport), /O2 /GX, static C runtime, no MFC,
# against the Maya 1.0 for Windows NT developer kit
# (toolchains/maya-1.0-devkit, MAYA_API_VERSION 101). It links StdLith as
# the Softimage|3D exporters do (Soft_StdLith: cl 8168 and 8447 give the
# same code for it). The sources are listed in the image's link order.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "LithMayaExport - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\..\built\Release\tools\LithMayaExport"
# PROP Intermediate_Dir "..\..\built\Release\tools\LithMayaExport"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "." /I "t:\maya-1.0-devkit\include" /I "..\..\lithshared\stdlithNOLF" /I "..\..\lithshared\stdlith\sys\win" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "NT_PLUGIN" /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 Foundation.lib OpenMaya.lib kernel32.lib /nologo /dll /machine:I386 /out:"..\..\built\Release\tools\LithMayaExport\LithMayaExport.mll" /libpath:"t:\maya-1.0-devkit\lib" /nodefaultlib:"\proj\libs\release\StdLithMFC.lib" /nodefaultlib:"\proj\libs\release\StdLith.lib" /nodefaultlib:"\proj\libs\release\zlib.lib" /nodefaultlib:"\Proj\Libs\Release\lith.lib" /nodefaultlib:"\proj\libs\release\regmgr.lib"

!ENDIF 

# Begin Target

# Name "LithMayaExport - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\exportutils.cpp
# End Source File
# Begin Source File

SOURCE=.\ExpScene.cpp
# End Source File
# Begin Source File

SOURCE=.\ExpConvert.cpp
# End Source File
# Begin Source File

SOURCE=.\model.cpp
# End Source File
# Begin Source File

SOURCE=.\ModelStandIn.cpp
# End Source File
# Begin Source File

SOURCE=.\model_cleanup.cpp
# End Source File
# Begin Source File

SOURCE=.\model_ops.cpp
# End Source File
# Begin Source File

SOURCE=.\modelcallbacks.cpp
# End Source File
# Begin Source File

SOURCE=.\simple_dalloc.cpp
# End Source File
# Begin Source File

SOURCE=.\AbcTranslator.cpp
# End Source File
# Begin Source File

SOURCE=.\AnimationBuilder.cpp
# End Source File
# Begin Source File

SOURCE=.\GeometryBuilder.cpp
# End Source File
# Begin Source File

SOURCE=.\PluginMain.cpp
# End Source File
# End Group
# End Target
# End Project
