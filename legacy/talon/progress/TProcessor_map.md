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
VisListBuilder, WorldNode. TProcessor.exe has the same order.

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
keeps it). Thus the strings and the `.data1` blocks give the module of each
function. The names come from the 1998 Processor.exe's order (above), or,
where it has no assert, from the 2001 processor's file that has the same
code (marked *2001*). A boundary is exact where it is on a module's first
`.data1` reference; elsewhere it can move by some small functions. The
module's own functions come first, then the COMDAT copies of the inline
functions it calls first (CMoArray, the vector operators).

| Range | Rows | Module | What shows it |
|---|--:|---|---|
| 0x00401000..0x00403a00 | 50 | Shared\BasePoly.cpp | CBasePoly's normal and center (0x4010c0), the poly vertex accessors (0x403790); CMoArray<WORD> (0x401260..), DVector::Norm (0x4015d0) |
| 0x00403a00..0x00405d10 | 62 | PreProcessor\BrushToWorld.cpp | "Creating temp brushes" .. "%d polies left." (0x404f20); "Bad poly found" (SplitPoly.h, 0x404490); its globals 0x4597b0..0x4597d0; its static initializer 0x405a90 |
| 0x00405d10..0x00408900 | 54 | PreProcessor\BspGen.cpp | "%d polies added for lightmapping." (0x408570) |
| 0x00408900..0x0040a9b0 | 44 | PreProcessor\BspHullMaker.cpp | "Found leak at (%.2f, %.2f, %.2f)" (0x4099d0); globals 0x459800 |
| 0x0040a9b0..0x0040b6f0 | 13 | dtxmgr (*2001*) | dtx_Create, dtx_Save with the DE_* codes (0x40abf0, 0x40b040) |
| 0x0040b6f0..0x00410250 | 103 | Shared\EditBrush.cpp | vtable 0x455110; 1998 has no assert to confirm the start |
| 0x00410250..0x00411f50 | 36 | Shared\EditObjects.cpp | "Default" (the properties, 0x410b80..0x410db0; vtables 0x455130, 0x455170); static initializer 0x411c00 |
| 0x00411f50..0x004131b0 | 30 | Shared\EditPlane.cpp, EditPoly.cpp | "CWorld" (0x4121d0); where EditPlane ends is not known |
| 0x004131b0..0x00415510 | 45 | Shared\EditRegion.cpp | the .map export ("worldspawn", "info_player_start", 0x4131b0, 0x413839) |
| 0x00415510..0x00416410 | 27 | PreProcessor\FindWorldModel.cpp | the surface flags "Solid" .. "DetailLevel" (0x415610, 0x415870); static initializer 0x415db0 |
| 0x00416410..0x00416860 | 17 | gettextureflags (*2001*) | "Imported %d texture flags" (0x416450) |
| 0x00416860..0x00417010 | 10 | gettextureinfo (*2001*) | "center", "dirlight", "LIGHTDEFS" (0x416860, 0x416ad0) |
| 0x00417010..0x004189c0 | 17 | not named | between the texture info and the leak file (2001: LeafPortals) |
| 0x004189c0..0x004191e0 | 11 | LeakFile (*2001*) | "Creating leak file %s", "OutsideDef" (0x4189d0) |
| 0x004191e0..0x00419f10 | 14 | not named | between the leak file and LightMapMaker (2001: light_table, lightmap_compress, lightmap_planes) |
| 0x00419f10..0x0041fd10 | 56 | PreProcessor\LightMapMaker.cpp | "Created %d texture lights." (0x41a190), the light objects' properties (0x41abb0); static initializer 0x41ee10 |
| 0x0041fd10..0x00420a20 | 4 | Shared\node_ops.cpp (by the 1998 order) | no string |
| 0x00420a20..0x004216f0 | 8 | PreBrush (*2001*) | "NoSnap", "** Unable to generate a plane (%d)" (0x420a20) |
| 0x004216f0..0x00421a20 | 12 | pregeometry (*2001*) | "GameStartPoint" (0x4216f0) |
| 0x00421a20..0x0042d390 | 203 | the other Pre* modules (PrePoly.cpp, the leaf, lightmap and world code): to split | vtables 0x4551b0, 0x4551d0, 0x455270; static initializer 0x42dc20 is in the next row |
| 0x0042d390..0x0042f090 | 97 | not named (PreProcessorThread.cpp's place in the 1998 order) | "out of memory" (0x42d580); vtables 0x4551dc..0x455250; static initializer 0x42dc20 |
| 0x0042f090..0x00432950 | 80 | PreProcessor\Processing.cpp | InitProcessOptions (0x42f090, the option names), the .ed and .dat loading (0x42fc60..), the log (0x42f970), DoProcessing (0x431960, called by main); static initializer 0x432560 |
| 0x00432950..0x004342e0 | 79 | Shared\PropList.cpp | the property classes' vtables 0x455310..0x455370 |
| 0x004342e0..0x00434630 | 8 | TProcessor\TProcessor.cpp | the console front end: GetTime, the status text, the progress bar, AskQuestion, main; **written** |
| 0x00434630..0x00434950 | 16 | the threads (*2001*: Threads.cpp) | the critical-section and thread imports (0x434647..0x4348a2) |
| 0x00434950..0x004371a0 | 59 | not named (VisListBuilder.cpp's place in the 1998 order) | globals 0x459d90..0x459d9c |
| 0x004371a0..0x004377e0 | 16 | Shared\WorldNode.cpp | a 0x94-byte class (0x437780) with vtable 0x4553c0; static initializer 0x4376e0 |

The static initializers (`.CRT$XCU`, 0x455020..0x455080, one in each
16 bytes) are the icl objects with globals that need construction:
0x405a90, 0x411c00, 0x415db0, 0x41ee10, 0x42dc20, 0x432560, 0x4376e0.

## The project (src/DE/DEdit/TProcessor)

- `TProcessor.dsw`: TProcessor (the program), DE_StdLith
  (`src/StdLith/StdLith.dsp`) and DE_ZLib
  (`src/LT2/lithshared/zlib/Lib_ZLib_DE.dsp`). build.mk: `WORKSPACES +=`,
  and `ENV_`/`CL_`/`LINK_TProcessor` (icl 2.4 with VC5's headers and
  libraries; VC5's link), VC5 for the two libraries. The outputs are in
  `src/DE/built/Release`.
- `TProcessor.dsp`: a Win32 console program, `/MT /GX /Zi /O2`, with
  `kernel32.lib winmm.lib`. `/O2` is icl's default; `/Zi` gives the
  `fwait` before each return. The sources are to be listed in the
  image's module order (the table above), with the shared ones as
  `..\PreProcessor\*.cpp` and `..\Shared\*.cpp`.
- `TProcessor.cpp` is the console front end, written from the image.
  `..\PreProcessor\Processing.h` declares what it calls and what it
  implements (CProcessorGlobs: 972 bytes, the first four fields known).
- `standin.cpp` is a stand-in: empty InitProcessOptions and DoProcessing,
  so that the program links. It goes when Processing.cpp is written.
- `src/StdLith` is the 1998 StdLith (see "StdLith (1998)" below). The
  program must define `dalloc` and `dfree` (Processing.cpp's first
  functions, 0x42f000 and 0x42f050: `malloc` that throws
  `CLithMemException`, and `free`).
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

## For the rounds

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
