# Microsoft Developer Studio Project File - Name="TProcessor" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

CFG=TProcessor - Win32 Release

# talon: TProcessor.exe, the DirectEngine World Processor of NOLF Tools 001
# talon: (1998-05-31; PDB F:\Proj\DE\DEdit\TProcessor\Release\TProcessor.pdb):
# talon: the console build of F:\Proj\DE\DEdit\PreProcessor's world processor.
# talon: Its own objects are an Intel C/C++ compiler's older than 4.0, which the
# talon: toolchains don't hold: icl 4.0 (build.mk's TProcessor variables, with
# talon: VC5's headers) stands in for it. The libraries are VC5 SP3's, and so is
# talon: the link (5.10) and its C runtime (libcmt, libcimt). The image's
# talon: module order is the order of the sources here (progress/TProcessor_map.md).

# Begin Project
# PROP AllowPerConfigDependencies 0
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "TProcessor - Win32 Release"

# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\..\built\Release\TProcessor"
# PROP Intermediate_Dir "..\..\built\Release\TProcessor"
# PROP Target_Dir ""
# ADD CPP /nologo /MT /W3 /GX /Zi /O2 /I "..\PreProcessor" /I "..\Shared" /I "..\..\AppHeaders" /I "..\..\..\StdLith" /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /FD /c
LINK32=link.exe
# ADD LINK32 kernel32.lib winmm.lib /nologo /subsystem:console /machine:I386

!ENDIF

# Begin Target

# Name "TProcessor - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\TProcessor.cpp
# End Source File
# Begin Source File

SOURCE=.\standin.cpp
# End Source File
# End Group
# End Target
# End Project
