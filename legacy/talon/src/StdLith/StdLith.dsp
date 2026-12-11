# Microsoft Developer Studio Project File - Name="DE_StdLith" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=DE_StdLith - Win32 Release

# talon: StdLith as TProcessor.exe (1998-05-31) links it (0x438fa0..0x43ad40,
# talon: progress/TProcessor_map.md): Visual C++ 5.0 SP3 (cl 11.00.7303: build.mk's
# talon: VC5), /O2. Monolith's library was \Proj\Libs\Release\StdLith.lib, built
# talon: from F:\Proj\StdLith (this tree). The objects are the image's:
# talon: struct_bank, abstractio, stringholder, compressedio,
# talon: memoryio, helpers, fileio, and lithexception (g_LithExceptionType).
# talon: The 2001 copy's dynarray.cpp, goodlinklist.cpp, l_allocator.cpp,
# talon: linklist.cpp and memory.cpp are not in it: their functions serve the
# talon: 2001 GenList and LAlloc, which the 1998 headers do not have.
# talon: CStringHolder::FindString (0x4395d0) is near: the C++ front end of
# talon: the VC5 CD (c1xx.dll 11.00) makes it identical (progress/TProcessor_map.md).

# Begin Project
# PROP AllowPerConfigDependencies 0
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "DE_StdLith - Win32 Release"

# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\DE\built\Release\StdLith"
# PROP Intermediate_Dir "..\DE\built\Release\StdLith"
# PROP Target_Dir ""
# ADD CPP /nologo /MT /W3 /GX /O2 /I "." /I "..\LT2\lithshared\zlib" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
LIB32=link.exe -lib
# ADD LIB32 /nologo /out:"..\DE\built\Release\StdLith\StdLith.lib"

!ENDIF

# Begin Target

# Name "DE_StdLith - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\abstractio.cpp
# End Source File
# Begin Source File

SOURCE=.\sys\win\compressedio.cpp
# End Source File
# Begin Source File

SOURCE=.\fileio.cpp
# End Source File
# Begin Source File

SOURCE=.\helpers.cpp
# End Source File
# Begin Source File

SOURCE=.\lithexception.cpp
# End Source File
# Begin Source File

SOURCE=.\linklist.cpp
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
# End Target
# End Project
