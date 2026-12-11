# Microsoft Developer Studio Project File - Name="Lib_StdLith" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=Lib_StdLith - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Lib_StdLith.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Lib_StdLith.mak" CFG="Lib_StdLith - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Lib_StdLith - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "Lib_StdLith - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# talon: this library as the Softimage|3D exporters of 2000 link it
# (src/LT2/tools/model/SoftExport, progress/LithExport-nolf_map.md).
# Debug: NOLF Tools 001's LithExport.dll (2000-09-11) is a debug build, and
# the StdLith members in it (l_allocator, dynarray, fileio, abstractio,
# lithexception, 0x10056b00..0x10057800) are /ZI /Od code without /GZ (no
# _chkesp calls, no 0xcc fill): the project's settings were older than its
# own (/GZ). With NOLF's headers (stdlithNOLF) first, VC6 RTM (cl
# 12.00.8168: build.mk's SoftNOLF_* projects) compiles 46 of its functions
# byte for byte. Release: AvP2 v1.0's exporters (2000-08-19), VC6 SP3
# (8447: Soft_*); the settings of the NOLF processor's StdLith for now.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "Lib_StdLith"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Lib_StdLith - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\built\ReleaseSoft\Lib_StdLith"
# PROP Intermediate_Dir "..\built\ReleaseSoft\Lib_StdLith"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "..\stdlithNOLF" /I ".\\" /I "..\zlib" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "Lib_StdLith - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "..\built\DebugSoft\Lib_StdLith"
# PROP Intermediate_Dir "..\built\DebugSoft\Lib_StdLith"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MTd /W3 /GX /ZI /Od /I "..\stdlithNOLF" /I ".\\" /I "..\zlib" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /FD /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "Lib_StdLith - Win32 Release"
# Name "Lib_StdLith - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\abstractio.cpp
# End Source File
# Begin Source File

SOURCE=.\sys\win\compressedio.cpp
# End Source File
# Begin Source File

SOURCE=.\dynarray.cpp
# End Source File
# Begin Source File

SOURCE=.\fileio.cpp
# End Source File
# Begin Source File

SOURCE=.\goodlinklist.cpp
# End Source File
# Begin Source File

SOURCE=.\helpers.cpp
# End Source File
# Begin Source File

SOURCE=.\l_allocator.cpp
# End Source File
# Begin Source File

SOURCE=.\linklist.cpp
# End Source File
# Begin Source File

SOURCE=.\lithexception.cpp
# End Source File
# Begin Source File

SOURCE=.\memory.cpp
# End Source File
# Begin Source File

SOURCE=.\memoryio.cpp
# End Source File
# Begin Source File

SOURCE=.\stringholder.cpp
# End Source File
# Begin Source File

SOURCE=.\struct_bank.cpp
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\abstractio.h
# End Source File
# Begin Source File

SOURCE=.\sys\win\compressedio.h
# End Source File
# Begin Source File

SOURCE=.\copy_lists.h
# End Source File
# Begin Source File

SOURCE=.\dynarray.h
# End Source File
# Begin Source File

SOURCE=.\fastlinklist.h
# End Source File
# Begin Source File

SOURCE=.\fileio.h
# End Source File
# Begin Source File

SOURCE=.\genhash.h
# End Source File
# Begin Source File

SOURCE=.\genlist.h
# End Source File
# Begin Source File

SOURCE=.\glink.h
# End Source File
# Begin Source File

SOURCE=.\goodlinklist.h
# End Source File
# Begin Source File

SOURCE=.\helpers.h
# End Source File
# Begin Source File

SOURCE=.\l_allocator.h
# End Source File
# Begin Source File

SOURCE=.\linklist.h
# End Source File
# Begin Source File

SOURCE=.\lithexception.h
# End Source File
# Begin Source File

SOURCE=.\memory.h
# End Source File
# Begin Source File

SOURCE=.\memoryio.h
# End Source File
# Begin Source File

SOURCE=.\morect.h
# End Source File
# Begin Source File

SOURCE=.\multilinklist.h
# End Source File
# Begin Source File

SOURCE=.\object_bank.h
# End Source File
# Begin Source File

SOURCE=.\stdafx.h
# End Source File
# Begin Source File

SOURCE=.\stdlith.h
# End Source File
# Begin Source File

SOURCE=.\stdlithdefs.h
# End Source File
# Begin Source File

SOURCE=.\stringholder.h
# End Source File
# Begin Source File

SOURCE=.\struct_bank.h
# End Source File
# End Group
# End Target
# End Project
