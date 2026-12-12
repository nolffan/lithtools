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
# ADD CPP /nologo /MT /W3 /GX /Zi /O2 /I "..\PreProcessor" /I "..\Shared" /I "..\..\AppHeaders" /I "..\..\..\StdLith" /I "..\..\..\incs" /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /FD /c
LINK32=link.exe
# talon: /debug: the image has a debug directory (0x453180, 0x54 bytes) and
# talon: the PDB path F:\Proj\DE\DEdit\TProcessor\Release\TProcessor.pdb. With
# talon: /debug, link 5.10 does not remove unreferenced COMDATs: the image keeps
# talon: functions that nothing calls (0x401000, 0x401060, CBasePoly::IsConvex
# talon: 0x402100, ExportMapFile 0x413210). dsp2mk.py removes /debug from the
# talon: link, thus /opt:noref gives the same result here.
# ADD LINK32 kernel32.lib winmm.lib /nologo /subsystem:console /debug /machine:I386 /nodefaultlib:"\proj\libs\release\zlib.lib" /opt:noref

!ENDIF

# Begin Target

# Name "TProcessor - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\Shared\BasePoly.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\BrushToWorld.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\BspGen.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\BspHullMaker.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\conparse.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\dtxmgr.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\EditBrush.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\EditObjects.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\EditPlane.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\EditPoly.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\EditRegion.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\FindWorldModel.cpp
# End Source File
# Begin Source File

SOURCE=..\..\common\GameMath.cpp
# End Source File
# Begin Source File

SOURCE=..\..\common\GeomRoutines.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\gettextureflags.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\gettextureinfo.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\LeafPortals.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\LeakFile.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\LightMapMaker.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\node_ops.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\PalMgr.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\PreBrush.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\pregeometry.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\PreLeaf.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\PreLightMap.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\PrePoly.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\PreWorld.cpp
# talon: the SGI STL (2.03) it was built with, not Visual C++ 5's
# (..\..\..\incs\sgistl203\SOURCE.txt)

!IF  "$(CFG)" == "TProcessor - Win32 Release"

# ADD CPP /I "..\..\..\incs\sgistl203"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\PreProcessor\Processing.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\PropList.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\RaySelecter.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\streamsim.cpp
# End Source File
# Begin Source File

SOURCE=.\TProcessor.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\Threads.cpp
# End Source File
# Begin Source File

SOURCE=..\PreProcessor\VisListBuilder.cpp
# End Source File
# Begin Source File

SOURCE=..\Shared\WorldNode.cpp
# End Source File
# End Group
# End Target
# End Project
