# Microsoft Developer Studio Project File - Name="DE_ZLib" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=DE_ZLib - Win32 Release

# talon: zlib 1.0.4 as TProcessor.exe (1998-05-31) links it: Visual C++ 5.0
# talon: SP3 (cl 11.00.7303: build.mk's VC5), /O2, which compiles 63 of zlib's
# talon: functions to the image's bytes (VC6 only 16; progress/TProcessor_map.md).
# talon: Monolith's library was \Proj\Libs\Release\zlib.lib (the
# talon: /nodefaultlib of NOLF's Processor.exe); its source is this one.
# talon: inflate (0x44ce80) is near: the fill before its jump table is the
# talon: back end of the VC5 CD's (c2.exe 11.00), not SP3's; that back end
# talon: loses three other functions (progress/TProcessor_map.md).

# Begin Project
# PROP AllowPerConfigDependencies 0
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "DE_ZLib - Win32 Release"

# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\..\..\DE\built\Release\zlib"
# PROP Intermediate_Dir "..\..\..\DE\built\Release\zlib"
# PROP Target_Dir ""
# ADD CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
LIB32=link.exe -lib
# ADD LIB32 /nologo /out:"..\..\..\DE\built\Release\zlib\zlib.lib"

!ENDIF

# Begin Target

# Name "DE_ZLib - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\adler32.c
# End Source File
# Begin Source File

SOURCE=.\compress.c
# End Source File
# Begin Source File

SOURCE=.\crc32.c
# End Source File
# Begin Source File

SOURCE=.\deflate.c
# End Source File
# Begin Source File

SOURCE=.\gzio.c
# End Source File
# Begin Source File

SOURCE=.\infblock.c
# End Source File
# Begin Source File

SOURCE=.\infcodes.c
# End Source File
# Begin Source File

SOURCE=.\inffast.c
# End Source File
# Begin Source File

SOURCE=.\inflate.c
# End Source File
# Begin Source File

SOURCE=.\inftrees.c
# End Source File
# Begin Source File

SOURCE=.\infutil.c
# End Source File
# Begin Source File

SOURCE=.\trees.c
# End Source File
# Begin Source File

SOURCE=.\uncompr.c
# End Source File
# Begin Source File

SOURCE=.\zutil.c
# End Source File
# End Group
# End Target
# End Project
