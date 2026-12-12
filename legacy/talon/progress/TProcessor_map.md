# TProcessor.exe (NOLF Tools 001): the map of the image

The DirectEngine World Processor: a console program that compiles an `.ed`
world into a `.dat` file. Built 1998-05-31. The PDB path is
`F:\Proj\DE\DEdit\TProcessor\Release\TProcessor.pdb`. NOLF Tools 001
(2001-01) still ships it, unchanged since 1998. The image has 1,841 rows in
its function table, and 0x51082 bytes of `.text`.

## What built it

There is no Rich header. The linker is 5.10 (Visual C++ 5.0). The image has
code of two compilers:

- **Its own code is Intel C/C++ 2.4** (`toolchains/icl-2.4`, build
  P98012, January 1998: the plug-in for Visual C++ 5.0), with `/O2 /Zi`.
  These are the signs of the compiler:
  - every function starts on a 16-byte boundary, with `lea 0x0(%esi),%esi`
    and `mov %esi,%esi` as padding (0x401056);
  - the literals and the floating-point constants are in a `.data1`
    section (0x45e000..0x461770), and the EH tables too;
  - the stack frame is aligned to 8, not 16: a call with one argument
    reserves it with `push %esi` (0x4014e0);
  - there is an `fwait` before the `ret` of each function that uses the
    FPU (0x4015c8, 0x43433f);
  - floating-point compares read the status word with `fnstsw %ax; and
    $0x4000,%eax` (0x4015f2), not `sahf`;
  - Intel's `libm` is linked (0x43ad40..0x43b2f0: `sin`, `cos`, `floor`,
    `ceil`, `fmod`, `modf`, and the `CONST` section). Its SCCS strings
    (0x455496: `floor.c 1.3.6.1 08/01/96`) are older than icl 4.0's
    (`1.6.7.1 08/28/98`) and icl 4.5's (1999).

  icl 2.4's `libmmt.lib` has the same SCCS strings (`floor.c`, `fmod.c`,
  `modf.c`, `support.c`, all `08/01/96`, to the second), and 11 of its
  functions are identical in the image. `TProcessor.cpp`'s 7 functions are
  identical when they are compiled with icl 2.4 `/O2 /Zi`. Without `/Zi`,
  the compiler writes no `fwait`, and 3 functions only are identical. The
  PDB path agrees: the release build had debug information. `/Op`,
  `/Qprec`, `/QIfdiv`, `/G3`..`/G6` and `/Qpc*` do not give the `fwait`.
  The beta of January 1997 (B97013) makes the same code for these 7
  functions. Thus the build within 2.4 is not certain. P98012 is the
  release of the time.

  icl 4.0 (`toolchains/icl-4.0`, build 99100) makes code of the same kind,
  but not the same code. It aligns frames to 16 (`sub $0xc,%esp`), uses
  `sahf`, and matches none of the 7 functions.

  build.mk: `ENV_`/`CL_TProcessor` give icl 2.4 with VC5's headers and
  libraries. `build/icl24.cfg` gives `-Qvc5` (through `ICLCFG`), as the
  plug-in's setup writes it into `icl.cfg` when Visual C++ 5.0 is
  installed. Without it, `_MSC_VER` is not 1100, `_MSC_EXTENSIONS` is not
  defined, and `bool` is not a keyword. `/Zi` is in `TProcessor.dsp`.
- **StdLith, zlib and the C runtime are Visual C++ 5.0 SP3's**
  (`toolchains/msvc-5.00-7303`, cl 11.00.7303), the compiler of
  lithrez.exe:
  - libcmt.lib: libscan.py finds 303 functions of VC5 SP3's libcmt.lib at
    one address each, and 27 of VC6 RTM's. The image imports `TlsAlloc`:
    the multithreaded runtime.
  - libcimt.lib (the old iostreams: `ostream`, `filebuf`, `streambuf`):
    45 functions of VC5 SP3's, none of VC6's.
  - zlib 1.0.4 (`src/LT2/lithshared/zlib`, unchanged): VC5 SP3 `/O2`
    compiles 63 of its functions to the image's bytes, VC6 SP5 only 16.
    gzio, compress, uncompress and crc32 are not linked. `inflate`
    (0x44ce80) is near: its only difference is the fill before its jump
    table (0x44d26d): the image has `nop; mov %edi,%edi`, SP3's back end
    writes `lea 0x0(%ecx),%ecx`. The back end of the Visual C++ 5.0 CD
    (RTM: `c2.exe` 11.00, in `vc50-cd1.iso`, which `toolchains/fetch.sh`
    downloads) writes the image's fill and makes `inflate` identical, but
    it loses three functions that SP3 makes identical (`fill_window`,
    `bi_windup`, `send_all_trees`).
  - StdLith: the 1998 sources (`src/StdLith`, brought back from the 2001
    copy with the debug Processor.exe below as the guide) compiled with
    VC5 SP3 `/O2` give 59 identical rows; 9 rows are too small to score.
    `CStringHolder::FindString` (0x4395d0) is near: one `lea` has its base
    and index registers the other way round, and the return adds them the
    other way round. The C++ front end of the VC5 CD (`c1xx.dll` 11.00)
    with SP3's back end makes it identical, and every other StdLith
    function stays identical.

  The two results agree with a Visual C++ 5.0 between the CD and SP3
  (SP1 or SP2, 1997): a C++ front end that does what the CD's does, and a
  back end that makes SP3's code with the CD's fill. SP2 is not it
  (`toolchains/COMPILERS.md`): its `c2.exe` (11.00.7153) writes SP3's
  fill, `FindString` stays near, and it loses `CustomZAlloc` and
  `CCompressedIO::InitRead`. SP2's `c1xx.dll` (11.00.7149) with SP3's back
  end makes SP3's code. SP1 is not found. Until we have the right
  compiler, `inflate` and `FindString` stay near. (The test: `out/exp`-style copies of
  `msvc-5.00-7303/BIN` with the CD's `c2.exe`, or its `c1xx.dll`, put in;
  the CD's `BIN` is `DEVSTUDIO/VC/BIN` in `vc50-cd1.iso`.)

## The 1998 sources (the LithTech FTP dump)

`downloads/lithtech-ftp-dump/LithTech FTP Dump.7z` has two archives of
this time:

- `os_ltdev.zip`, a developer setup of 1998-05-04. It has a
  **TProcessor.exe of 1998-05-01** (383,488 bytes, `.text` 0x50ce2: the
  same program one month earlier), and a **Processor.exe of 1998-05-01
  built with assertions** (1,070,080 bytes, MFC, Visual C++). Its assert
  strings give Monolith's file names and the module order (see below). It
  also has the API headers of 1998-04 (`appheaders`), now in
  `src/DE/AppHeaders`.
- `ltsdk242.zip`, the LithTech SDK of 1998-12 (headers of 1998-12, and
  later builds of DEdit and Processor.exe). No tool source.

The assert strings of the 1998 Processor.exe name these files:
`F:\Proj\DE\DEdit\PreProcessor\` BrushToWorld.cpp, BspGen.cpp,
BspHullMaker.cpp, FindWorldModel.cpp, LightMapMaker.cpp, PrePoly.cpp,
PreProcessor.cpp, PreProcessorDlg.cpp, PreProcessorThread.cpp,
Processing.cpp, ProcessingOptionsDlg.cpp, VisListBuilder.cpp,
PreBasePoly.h, PrePoly.h, PreWorld.h, SplitPoly.h;
`F:\Proj\DE\DEdit\Shared\` BasePoly.cpp, EditBrush.cpp, EditObjects.cpp,
EditPlane.cpp, EditPoly.cpp, EditRegion.cpp, node_ops.cpp, PropList.cpp,
WorldNode.cpp, WorldNode.h; `F:\Proj\StdLith\` CompressedIO.cpp,
FileIO.cpp, StringHolder.cpp, DynArray.h; `f:\proj\incs\../StdLith/`
(the include directory); `..\..\common\GeomRoutines.h`. Its modules are
in this order: BasePoly, BrushToWorld, BspGen, BspHullMaker, (dtxmgr),
EditBrush, EditObjects, EditPlane, EditPoly, EditRegion, FindWorldModel,
(texture flags, leak file), LightMapMaker, node_ops, (NoSnap,
GameStartPoint), PrePoly, PreProcessorThread, Processing, PropList,
VisListBuilder, WorldNode. TProcessor.exe has the same order, less the
dialog program's files (see "The modules of the own code").

So `src/` stands for `F:\Proj`: the project is
`src/DE/DEdit/TProcessor`, the shared processor sources go to
`src/DE/DEdit/PreProcessor` and `src/DE/DEdit/Shared`, and the 1998
StdLith is `src/StdLith`.

## Layout

| Range | What | Built by |
|---|---|---|
| 0x00401000..0x004377e0 | the processor's own objects, with the COMDAT copies of the inline and template functions they call | Intel C/C++ (pre-4.0) |
| 0x004377e0..0x00437822 | import thunks (WINMM, KERNEL32) | the linker |
| 0x00437830..0x00438fa0 | `operator delete`, then libcimt.lib (cerrinit, cloginit, ostream, filebuf, ios, iostrini, streamb) | VC5 SP3 |
| 0x00438fa0..0x0043ad40 | StdLith (1998): struct_bank, abstractio, stringholder, compressedio, memoryio, helpers, fileio | VC5 SP3 `/O2` |
| 0x0043ad40..0x0043b2e0 | Intel's libm | Intel |
| 0x0043b2e0..0x0044b9a0 | `operator new`, libcmt.lib (from exsup.obj's `__global_unwind2` to strdup.obj) | VC5 SP3 |
| 0x0044b9a0..0x00451710 | zlib 1.0.4: deflate, inflate, zutil, adler32, trees, infblock, inftrees, infcodes, infutil, inffast | VC5 SP3 `/O2` |
| 0x00451710..0x004518d0 | import thunks (KERNEL32) | the linker |
| 0x004518d0..0x00451dd0 | libcmt.lib (getch, putch, kbhit, ...) | VC5 SP3 |
| 0x00451dd0..0x00452082 | the C++ unwind funclets of the VC5 objects | VC5 SP3 |

`progress/targets.py` scores the three ranges of Monolith's code:
0x00401000..0x004377e0 (1,171 rows, 223,200 bytes), StdLith (68 rows,
7,584 bytes) and zlib (65 rows, 23,920 bytes).

The function table starts at 0x4010c0. 0x401000 and 0x401060 are two
functions that nothing refers to (a three-way compare of two byte ranges);
they are not in the table.

## The modules of the own code

The `.data1` section has the literals, constants and EH tables of each
object in link order. A function refers to the block of its own object,
except to pooled strings (`/Gf`: the first object that has the string
keeps it). An EH handler stub (`mov $table,%eax; jmp 0x43b4b0`) comes
after the function that it serves (0x421770 pushes 0x4218b0). In a block,
the literals are mostly after the constants and the EH tables, but not
always (Processing has literals in the middle of its block), so a change
from literals to constants is a sign of a new object, not a proof. A
function with no `.data1` reference can be in either object.

The "debug" Processor.exe is not Visual C++ code everywhere: much of
the processor's own code in it is Intel C/C++ code with the asserts compiled
in (`fwait` before `ret`, the icl fill), with the same shapes and frames as
TProcessor.exe: FindWorldModel (dbg 0x418ca0..0x4196d0; dbg 0x419710 has
the bytes of 0x415b90), the gettextureinfo and leak file twins, LeafPortals
(dbg 0x41a550..; most functions the same bytes but for the asserts), and
dbg 0x4203c0 (0x41f230). Its lightmap maker (dbg 0x41d742..0x4203a0) is
Visual C++ code and one month older (no twin of ApplyLightToPoly,
ClampMapValues, DownSample or LightmapToGouraud).

The 1998 debug Processor.exe is the better guide: its asserts name the
files, and most of its functions have a twin in TProcessor.exe with the
same callers and calls (`out/`-style pairing by the strings, then by the
order of the calls). The debug image's order is not alphabetical
everywhere: its gettextureinfo is last (0x43d4f0..0x43d6c0, after
WorldNode), and it has the dialog program's PreProcessor.cpp,
PreProcessorDlg.cpp and PreProcessorThread.cpp (0x425d60..0x427220)
between PrePoly and PreWorld. TProcessor.exe has neither of these: its
order is alphabetical (not case-sensitive).

The names come from the 1998 asserts, or, where there is no assert, from
the 2001 processor's file that has the same code (marked *2001*). The
module's own functions come first; the COMDAT copies of the inline and
template functions are not always at a module's end: some objects start
with their template copies (BasePoly's g_GenerateNormal, EditBrush's
DeleteAndClearArray, EditRegion's list inserts), and others have them
after the function that uses them first (BasePoly's CMoArray<WORD> at
0x401260). A static initializer and its exit function are near the end of
their object.

| Range | Rows | Bytes | Module | What shows it |
|---|--:|--:|---|---|
| 0x00401000..0x004039b0 | 49 | 10,672 | Shared\BasePoly.cpp | g_GenerateNormal<CBasePoly> first (0x4010c0; 0x401000 and 0x401060 are not in the table: the STL lexicographical_compare for bool and lexicographical_compare_3way for char*), CBasePoly's normal and center (0x4010c0), the poly vertex accessors (0x403790); CMoArray<WORD> (0x401260..), the CMoArray<BYTE> copies that memoryio.h gives (0x401500..0x4015a0), CVector::Norm (0x4015d0); it also has the bdefs globals g_DebugLevel and g_ReturnErrString. Row 0x401f60 has five functions (RemoveCollinearVertices .. Flip) |
| 0x004039b0..0x00405cd0 | 63 | 8,992 | PreProcessor\BrushToWorld.cpp | DeleteAndClearArray over CPreLeafList's array first (0x4039b0; its ??_G 0x405c20 and element destructor 0x405c50 are at the end); "Creating temp brushes" .. "%d polies left." (0x404f20); "Bad poly found" (SplitPoly.h, 0x404490); GetPolySide (0x403ff0) is 4 rows and SplitPoly (0x404160) is 3 rows; its globals 0x4597b0..0x4597d0; its static initializer 0x405a90; row 0x405cc0 has BrushToWorld's last EH stub and then BspGen's first function |
| 0x00405cd0..0x00408900 | 54 | 11,312 | PreProcessor\BspGen.cpp | SplitThreadFn first (0x405cd0, inside row 0x405cc0; ThreadedRecurseOnList pushes its address at 0x407f06); "%d polies added for lightmapping." (0x408570) |
| 0x00408900..0x0040a880 | 43 | 8,064 | PreProcessor\BspHullMaker.cpp | "Found leak at (%.2f, %.2f, %.2f)" (0x4099d0); globals 0x459800; CPrePortal's destructor (0x40a6a0) and constructor (0x40a760), CPreLeaf's ??_G (0x40a830); 0x40a490 (a CMoArray of a 12-byte element), 0x40a860 and 0x40a870 have no caller (written: `BHM_GetDWord`, `BHM_GetWord`, names ours). conparse follows at 0x40a880 |
| 0x0040a880..0x0040aa40 | 2 | 448 | conparse (*2001*) | cp_GetNewToken (0x40a880, static: only cp_Parse calls it) and cp_Parse (0x40a9b0, called by gettextureinfo 0x4168af); the 1998 tokenizer (quotes, no '%' and no parentheses); **written** |
| 0x0040aa40..0x0040b3a0 | 4 | 2,400 | dtxmgr (*2001*) | dtx_Alloc (0x40aa40), dtx_Create with the DE_* codes (0x40abf0), dtx_Destroy and dtx_Save (0x40b040, 0x40b100: one row), dtx_FindSection and dtx_RemoveSection (0x40b300, 0x40b360: one row); the 1998 texture has a palette (0x408 bytes) and 4-bit alpha masks; **written** |
| 0x0040b3a0..0x0040f3a0 | 82 | 16,384 | Shared\EditBrush.cpp | its template copies first (DeleteAndClearArray, 0x40b3a0, 0x40b3f0), CEditBrush (0xd4 bytes, constructor 0x40b580, vtable 0x455110); the debug image's EditBrush.cpp asserts |
| 0x0040f3a0..0x00410250 | 29 | 3,760 | Shared\EditObjects.cpp | CreatePropFromCode (0x40f3a0), the object list load and save, CBaseEditObj (0xbc bytes, constructor 0x40fe20, vtable 0x455130); its EH tables from 0x45e948, its literals "Name", "Pos", "Rotation" (0x45ea50..0x45ea70), its .data from 0x455120 |
| 0x00410250..0x00410b30 | 3 | 2,272 | Shared\EditPlane.cpp | the debug twins of 0x410250, 0x4103d0 and 0x410720 (0x413640, 0x4137c0, 0x413bd0: same callers) have the EditPlane.cpp asserts |
| 0x00410b30..0x00411ed0 | 32 | 5,024 | Shared\EditPoly.cpp | CEditPoly's constructors with "Default" (0x410b80, 0x410c90, 0x410db0), vtable 0x455170, static initializer 0x411c00 (with its exit function, its last row); the debug twin of 0x411590 (0x414b70) has the EditPoly.cpp assert |
| 0x00411ed0..0x00415210 | 69 | 13,120 | Shared\EditRegion.cpp | 0x411ed0 (called only by EditRegion, 0x414c80), the template copies it uses first (0x411f50, the CGLinkedList InsertBefore and InsertAfter 0x4120f0, 0x412170), CEditRegion's constructor (0x4121d0, "CWorld" is its default info string), the .ed load and save (0x412600, 0x4129a0), the .map export ("worldspawn", 0x4131b0, 0x413839); the debug twin of 0x412c90 has the EditRegion.cpp assert |
| 0x00415210..0x00415b50 | 22 | 2,368 | PreProcessor\FindWorldModel.cpp | the surface flags "Solid" .. "DetailLevel" (0x415610, 0x415870); 0x415210..0x415340 have only FindWorldModel callers; its template copies (FindElement .. _AllocateTArray), then CWorldModelDef's constructor (0x415ac0, its last row); the debug twin (dbg 0x418ca0..0x4196d0) has the FindWorldModel.cpp assert (line 72); **written** |
| 0x00415b50..0x00415de0 | 11 | 656 | GameMath (*the engine's gamemath.cpp*; `src/DE/common/GameMath.cpp`) | the Math class: its octant table 0x459be0, g_Math 0x459be8, constructor 0x415b50, empty destructor 0x415b90, ATan2 0x415ba0 (nothing calls it); static initializer 0x415db0 and its exit function 0x415dd0; its own `.data1` block 0x45f060..0x45f0a4; **written** |
| 0x00415de0..0x00416410 | 1 | 1,584 | GeomRoutines (`src/DE/common/GeomRoutines.cpp`) | two functions that nothing calls: 0x415de0 (a transform from a position, Euler angles and a scale; name ours) and 0x415fa0 (gr_SetupTransformation, with the quaternion to matrix code); its `.data1` block 0x45f0a4..0x45f0d0. The 2001 Processor-nolf map has genltstream and geomroutines at this place; **written** |
| 0x00416410..0x00416860 | 17 | 1,104 | gettextureflags (*2001*) | "Imported %d texture flags" (0x416450); FindTInfo (0x416800) is its last function; **written** |
| 0x00416860..0x00416f30 | 8 | 1,744 | gettextureinfo (*2001*) | "center", "dirlight", "LIGHTDEFS" (0x416860, 0x416ad0); TInfo's constructor (0x416ea0) is its last function; **written** |
| 0x00416f30..0x00418730 | 16 | 6,144 | LeafPortals (name ours) | ClonePortal (0x416f30, called by BspHullMaker 0x40946d) is its first function; the poly clipping and portal code that BspHullMaker (0x409360, 0x409ae0) and VisListBuilder call; the debug twin (0x41a550..0x41c9a0) has SplitPoly.h and PreBasePoly.h asserts and sorts between gettextureflags and the leak file. The 2001 processor's portal module has the same name (also ours); **written** |
| 0x00418730..0x004191e0 | 14 | 2,736 | LeakFile (*2001*) | "Creating leak file %s", "OutsideDef" (0x4189d0); 0x418730 is its recursive helper (calls 0x418d80..0x419100, called by 0x4189d0; debug twin 0x41c9b0); **written** |
| 0x004191e0..0x0041f510 | 59 | 25,392 | PreProcessor\LightMapMaker.cpp | the debug twin of 0x4199b0 (0x41d8fe) has the LightMapMaker.cpp assert, and the twins of 0x419830 and 0x4198f0 follow the leak file directly; "Created %d texture lights." (0x41a190), the light objects' properties (0x41abb0); static initializer 0x41ee10; **written** |
| 0x0041f510..0x0041fb30 | 7 | 1,568 | Shared\node_ops.cpp | no_DetachNode (0x41f510), no_AttachNode, no_InitializeNewNode, no_CreateNewBrush (0x41f790), no_DestroyNode; then the COMDAT copies that no_DestroyNode calls first (CMoArray Remove 0x41f9f0, CLinkedList RemoveAt 0x41fac0 and Find 0x41fb00); **written** |
| 0x0041fb30..0x0041fd10 | 4 | 480 | PalMgr (name ours) | the DTX palette manager: a hash of 30 DLink lists that keeps one copy of each palette (0x41fc10, called by dtx_Create 0x40ac79; made and freed by gettextureinfo 0x416ae3, 0x416b07). No string or assert names it; the debug twin (dbg 0x420f80..) also follows node_ops' COMDAT copies, so the name sorts between node_ops and PreBrush; **written** |
| 0x0041fd10..0x00421210 | 8 | 5,376 | PreBrush (*2001*) | "NoSnap", "** Unable to generate a plane (%d)" (0x420a20); 0x41fd10..0x420a20 are its static functions (only PreBrush calls them); **written** (all identical; 0x420062 is a split row inside CreatePolyFromPlane) |
| 0x00421210..0x00421770 | 5 | 1,376 | pregeometry (*2001*) | "GameStartPoint" (0x4216f0); its .data1 starts with 0x421210's (0x45fa78), after PreBrush's literals; **written** (all identical; 1998 LocatePointInTree gives back the node) |
| 0x00421770..0x00421bd0 | 21 | 1,120 | PreLeaf (*2001*) | CPreLeaf's constructor (0x421770: a 0x34-byte object that BspHullMaker and PreWorld make) and destructor (0x4218c0); the debug twin (0x4230e0) follows pregeometry; **written** |
| 0x00421bd0..0x00422290 | 2 | 1,728 | PreLightMap (*2001*) | the light map's ColorFill (0x421bd0, called by LightMapMaker), 0x421c40. The end is by the code's kind (0x422290 works on polies), not by data; **written**: the class is CFullLightMap (PreLightMap.h); 0x421c40 is GetInterpolatedColor (name ours, no caller, near), and the 0x4221b5 row is its tail |
| 0x00422290..0x00423f20 | 23 | 7,312 | PreProcessor\PrePoly.cpp | the debug twin of 0x4231e0 (0x424df0..0x425c10) has the PrePoly.cpp asserts; **written** (3 near: RemoveCollinearVertices, MakePortal, CalcArea) |
| 0x00423f20..0x0042f000 | 261 | 45,280 | PreWorld (*2001*; the 1998 asserts name PreWorld.h) | the debug twin of 0x423f20 (0x427220) follows PreProcessorThread.cpp; CPreWorld's constructor (0x424bf0, 0x148 bytes); its static initializer 0x42dc20 (a global CMoArray at 0x459c18); the SGI STL allocator's templates (0x42d3a0 refill, 0x42d420 chunk_alloc, 0x42d580 the out-of-memory loop, "out of memory"), whose static data is 0x4551dc..0x455250 (the free lists and the handler, not vtables). The STL is SGI's 2.03 (`src/incs/sgistl203`: its list::erase, 0x4256f6), without its thread support. JoinPolies (0x42b910) is the 1998 per-surface join, by the points of the edges; InitPolyVertexIndices (0x425350) is a priority_queue over a vector and a list; **written** (JoinPolies, InitPolyVertexIndices and their helpers identical) |
| 0x0042f000..0x00432910 | 83 | 14,608 | PreProcessor\Processing.cpp | dalloc and dfree (0x42f000, 0x42f050: no `.data1`, so the module is by the 2001 Processing.cpp and the debug order), two empty functions (0x42f070, 0x42f080), InitProcessOptions (0x42f090, the option names: its `.data1` starts at 0x4604a8), the log (0x42f970), the .ed and .dat loading and saving (0x42fc60..0x4301d0), the stages (MakeBsp 0x4301e0, LightWorld 0x430350, BuildWorldHulls 0x430440, MakeWorldPVS 0x4304b0), the surfaces and world models (0x4307a0, 0x430d10), DoProcessing (0x431960, called by main); static initializer 0x432560 (g_ProblemBrushes, then g_StringHolder); its COMDATs to 0x432910 |
| 0x00432910..0x004334c0 | 46 | 2,992 | Shared\PropList.cpp | DeleteAndClearArray<CBaseProp*> (0x432910: Processing.obj does not use it, PropList.obj does, so the module starts with it), the property classes' vtables 0x455310..0x455370, CPropList (0x432ee0..0x433180) |
| 0x004334c0..0x00433d90 | 15 | 2,256 | RaySelecter (*2001*) | ReplaceTextures (0x433990, after "Replacing textures..." in DoProcessing) and the poly and surface tests that it calls (0x4334c0..0x4337f0); the debug twin follows PropList (0x438700, PreBasePoly.h asserts). The 2001 processor's ReplaceTextures is in RaySelecter.cpp |
| 0x00433d90..0x004342e0 | 19 | 1,360 | Shared\streamsim.cpp (*2001*) | the DStream file and memory streams that gettextureinfo opens (0x416bbb) and closes (0x416d2c); the slots are set in the order Read, ReadString, Write, WriteString, SeekTo, GetPos, ErrorStatus. The debug twin is 0x439160..0x4396a0, before Threads |
| 0x004342e0..0x00434630 | 8 | 848 | TProcessor\TProcessor.cpp | the console front end: GetTime, the status text, the progress bar, AskQuestion, main; **written** |
| 0x00434630..0x00434900 | 14 | 720 | Threads (*2001*: Win\Threads.cpp) | the critical-section and thread imports (0x434647..0x4348a2); the debug twins 0x4396b0..0x439960; **written** (all identical) |
| 0x00434900..0x00436e30 | 56 | 9,520 | PreProcessor\VisListBuilder.cpp | the debug twins of 0x435580..0x436790 have the VisListBuilder.cpp asserts; 0x434900 (the unseen polies, before "Number of (unseen) polies removed") has its debug twin (0x439980) right after the threads; its `.data1` from 0x4614c0 (0x434e45); globals 0x459d90..0x459d9c; **written** (5 near: VisClipToSeparators, VisFlow_R, VisCanFlow, VisFloodPortal_R, VisSetupPortals) |
| 0x00436e30..0x004377e0 | 21 | 2,480 | Shared\WorldNode.cpp | GenerateUniqueID (0x436e30), ReleaseUniqueID (0x436eb0); CWorldNode (0x94 bytes, constructor 0x4371a0, vtable 0x4553c0); static initializer 0x4376e0; AddUniqueID is not in the image, but its CMoArray<DWORD>::FindElement copy is (0x436fa0); **written** (all identical) |

The static initializers (`.CRT$XCU`, 0x455020..0x455080, one in each
16 bytes) are the icl objects with globals that need construction:
0x405a90 (BrushToWorld), 0x411c00 (EditPoly), 0x415db0 (GameMath),
0x41ee10 (LightMapMaker), 0x42dc20 (PreWorld), 0x432560 (Processing),
0x4376e0 (WorldNode).

## The project (src/DE/DEdit/TProcessor)

- `TProcessor.dsw`: TProcessor (the program), DE_StdLith
  (`src/StdLith/StdLith.dsp`) and DE_ZLib
  (`src/LT2/lithshared/zlib/Lib_ZLib_DE.dsp`). build.mk: `WORKSPACES +=`,
  and `ENV_`/`CL_`/`LINK_TProcessor` (icl 2.4 with VC5's headers and
  libraries; VC5's link), VC5 for the two libraries. The outputs are in
  `src/DE/built/Release`.
- `TProcessor.dsp`: a Win32 console program, `/MT /GX /Zi /O2`, with
  `kernel32.lib winmm.lib`. `/O2` is icl's default; `/Zi` gives the
  `fwait` before each return. The sources are listed in the
  image's module order (the table above), with the shared ones as
  `..\PreProcessor\*.cpp` and `..\Shared\*.cpp`; each module that is
  not written yet is a file with only a comment. `/I ..\..\..\incs` is
  `F:\Proj\incs` (the debug image's `f:\proj\incs\../StdLith/DynArray.h`):
  the vector class, `DVector.h`. `..\..\common\GeomRoutines.h` is
  included by that path, as the debug image's asserts spell it.
- `TProcessor.cpp` is the console front end, written from the image.
  `..\PreProcessor\Processing.h` declares what it calls and what it
  implements (CProcessorGlobs: 972 bytes, the first four fields known).
- `src/StdLith` is the 1998 StdLith (see "StdLith (1998)" below). The
  program must define `dalloc` and `dfree` (Processing.cpp's first
  functions, 0x42f000 and 0x42f050: `malloc` that throws
  `CLithMemException`, and `free`).
  It must also define the linked lists' shared struct bank and its
  reference count (0x459ec0, 0x459edc; `linklist.h`): which object has
  them is not known.
- `src/DE/AppHeaders` has the API headers of 1998-04 (basetypes_de.h,
  de_codes.h and others), from os_ltdev.zip.

## StdLith (1998)

The debug Processor.exe of os_ltdev.zip has the same StdLith without
optimization (0x466ee0..0x469c00), so each function's statements and
locals show in order. The 1998 copy differs from the 2001 one in these
points:

- `CMoArray` (DynArray.h) has no GenList base, no vtable and no allocator.
  It is 12 bytes: the array, the count, then two WORDs (the free elements
  at +8, the wanted cache at +0xa). The default cache is 5. Only the
  destructors (0x439720, 0x439750, 0x43a470, 0x43a4a0) and
  `Insert<void*>` (0x439780) are out of line; the other COMDATs that
  StdLith calls are the copies of the processor's own objects (0x401500,
  0x405130, 0x406d10, 0x406d80, 0x406da0, 0x40b490, 0x436fe0).
- The struct bank (0x438fa0..0x439090) has three functions: `sb_Init`,
  `sb_Term` and `sb_AllocateNewStructPage(pBank)`, which allocates
  `m_CacheSize` structures with `dalloc`. A page has no object count.
- `CStringHolder` (0x439260..0x439850) keeps its pages in a `CMoPtrArray`
  and their used sizes in a `CMoArray<WORD>` (0xc); `m_AllocSize` is at
  0x18. A new page is always `m_AllocSize` bytes.
- `CustomZAlloc` (0x439850) returns from its try block and catches a
  named `CLithException`.
- `CHelpers::ExtractPathAndFileName` (0x43a860) finds the backslash only.
- `CAbstractIO` has no virtual destructor (its vtable, 0x453288: `Open`,
  `Close`, then the five pure functions).
- The lists (`linklist.h`, `goodlinklist.h`) have no GenList base and no
  vtable: each is 8 bytes, the count then the head (0x4371e6, 0x415157).
  `CLinkedList` takes its 12-byte links from one struct bank for all its
  types (0x459ec0, reference count 0x459edc): the constructor makes the
  bank when the count is zero, the destructor frees it when the count
  comes back to zero. `CGLinkedList` is intrusive (`CGLLNode`).
- The library has no dynarray.cpp, goodlinklist.cpp, l_allocator.cpp or
  linklist.cpp (the image has none of their functions, and they serve the
  2001 GenList and LAlloc).

## The first link (2026-12-11)

TProcessor.exe links with TProcessor.cpp, the stand-in and the two
libraries. `make progress`: 94 identical of 1,305 rows (24,036 of 252,839
bytes, 9.5%): zlib 63 (all but `inflate`, near), StdLith 29 (10 near: the
1998 code), and two small functions of the own code by chance. The other
targets do not change. The new target's text differences (the strings of
the modules not yet written) are to be recorded when the branch is merged.

## Coverage (2026-12-12)

The unwritten and unplaced counts of TProcessor.exe are 0. These are the
causes that we found:

- **The link keeps unreferenced COMDATs.** The image has a debug
  directory (0x453180) and a PDB path, thus the link had `/debug`, which
  does not remove an unreferenced COMDAT. The image has functions that
  nothing calls: 0x401000 and 0x401060 (two SGI STL functions),
  `CBasePoly::IsConvex` (0x402100) and `GetCenterPoint` (0x4024f0),
  `ExportMapFile` (0x413210), `ClipPortalToPortal` (0x4175a0),
  `GetInterpolatedColor` (0x421c40), `CPrePoly::CalcArea` (0x423ad0),
  `zlibVersion` (0x44d420) and `CAbstractIO::IsExceptionsEnabled`
  (0x4390c0). `dsp2mk.py` removes `/debug` from the link line, thus
  `TProcessor.dsp` also gives `/opt:noref`.
- **Intel C/C++ 2.4 does not keep a static function that nothing calls**,
  but it keeps an extern one, and it makes each template that a static
  function uses. Thus the functions of the image that nothing calls are
  extern (PreWorld's `FindSurfacePoly` 0x4248d0 and `GetVertDists`
  0x424910; BspHullMaker's 0x40a860 and 0x40a870). BrushToWorld's
  `CMoArray<PVector>::Insert` (0x405780), which nothing calls, comes from
  a static function that nothing calls (`AddPoint`, name ours).
- **PreWorld has a group of functions that nothing calls** (names ours):
  `PolyPt` (0x425320), `RemoveUnusedSurfaces` (0x429440, the 2001 name),
  `FloodPolies` (0x4294f0, near), `GetSurfacePolies` (0x429700),
  `MakeEdges` (0x4298c0, near), `FindSurfaceUser` (0x42a070), and the
  static `FindPolyEdge` (0x424670) that two of them call. `PolyEdge` is
  16 bytes: the two point indices, then the two polies.
- **LeakFile's path is not of PVertex.** Its `CMoArray<T>::Insert`
  (0x418ed0) copies each element straight; PVertex's `operator=` copies
  through a temporary (PreWorld's copy, 0x42c5d0). The leak file uses
  `LeakVertex` (name ours), a class derived from PVector.
- **The function table has rows that are not functions.**
  `TProcessor-screen-exclude.csv` names, for each, the function that
  holds it: the unwind actions and catch handlers of the EH frames
  (each found through its FuncInfo, which the function's EH stub names),
  rows from e8 bytes and from dwords of strings that are not code
  pointers, and return points. `extent-splits.csv` has the starts of the
  functions that nothing calls, which the rows before them ran over.

Near, but placed: `FloodPolies` (the test of which poly of the edge is
the other one has another branch order), `MakeEdges` (the shipped code
compares the two point indices as `int`, ours as `WORD`).


- The own code can become identical: it is icl 2.4's (`/O2 /Zi`), and
  `TProcessor.cpp`'s 7 functions are identical. A near is a source-shape
  question first (two of the 7 were a store order and `argc <= 1`), as for
  Visual C++. StdLith (VC5) can become identical too, but for `FindString`
  (above).
- The 1998 Processor.exe of os_ltdev.zip is the best guide that we have:
  the same sources, a month earlier, with assertions. Its asserts give the
  file and the line of each check, and its code is Visual C++'s.
- The 2001 processors (`src/LT2/tools/PreProcessor`,
  `PreProcessorNOLF`) are the descendants: most of the strings are the
  same, and most of the modules have the same names.
