# LithExport.dll (AvP2 v1.0): the map of the image

The Softimage|3D model exporter of the AvP2 Editing Tools v1.0. Linked
2000-08-19 20:34:52 (time stamp 0x399eef6c). It writes `.abc` model files.
1,408 rows of the function table, 156,440 bytes, are Monolith code:
0x10001000..0x100290d0. The C runtime starts at 0x100290d0.

## What built it

The Rich header:

| Rich entry | Count | What it is |
|---|--:|---|
| C++ 8447 | 29 | Monolith's objects (the project and StdLith) |
| C++ 8168 | 12 | the C runtime's C++ objects (libcmt.lib of msvc-6.00-8447) |
| C 8168 | 118 | the C runtime |
| masm 7299 | 29 | the C runtime |
| no `@comp.id` | 50 | the SAA.dll import library (48 imports + 2) |
| import | 89 | one for each imported function |
| cvtres 1735, link 8447 | 1 each | the resources, the link |

- **The compiler is VC6 SP3** (`msvc-6.00-8447`, cl 12.00.8447). The
  linker is link 6.00 of the same tree.
- **The project is compiled with `/Od`.** It is the "Release" build, but
  the code is not optimized: every function has `push ebp; mov ebp,esp`,
  all locals are in stack slots, and no function is inlined. There is no
  `/GZ` (no `_chkesp`, no 0xCC fill) and no `assert` text: `NDEBUG`. There
  are EH state stores (`mov [ebp-4],n`): `/GX`. The C runtime is
  `libcmt.lib` (static, multithreaded): `/MT`.
- Compiled with `/Od` and msvc-6.00-8447, the Talon sources
  (`src/LT2/tools/shared/model`, `shared/engine`, with ModelEdit's
  defines) match 515 of the 1,408 rows (58,985 bytes) by exematch. With
  `/O2` they match 7 symbols, with `/O1` 4. `/Od` is the setting.
- **StdLith is a prebuilt library, compiled with `/O2`.** Its four members
  in the image use `esi` and EH frames. Built from `src/LT2/lithshared/stdlith`
  with the `stdlithNOLF` headers (as `Lib_StdLith_NOLF.dsp` does),
  `/MT /GX /O2`, msvc-6.00-8447, 25 of its 33 rows match.
  `/O1` matches 4.
- **The link folds identical functions** (`/OPT:ICF`, the default of a
  release link). Two `CMoArray<>::operator[]` of different element types
  are one function (0x10003140); the deleting destructors of six StdLith
  classes are one function (0x10028cf0).
- The literal strings are not pooled: "DebugMode", "ForceOverwrite" and
  "Filename" are in `.data` two times each (no `/GF`).
- `GetSaveFileNameA` is called through an import thunk
  (0x10028bd6, `jmp [__imp__GetSaveFileNameA]`): the code that calls it does
  not declare it `__declspec(dllimport)` in that object, or comdlg32.lib
  supplies the thunk.

## The link order

The objects are in alphabetical order of their source names, as Developer
Studio puts the files of a project. Each object is its `.text` (functions
one after the other, no padding) and then the COMDAT functions that it
brings in first (templates and inline functions, each on a 16-byte
boundary). The project objects come first, then the import thunk, then
StdLith, then the C runtime.

"Rows" is the number of rows of the function table in the range. "Hits"
is the number of those rows that exematch finds in our objects (any
object, `/Od` sources and the `/O2` StdLith); this is not the scorer's
count.

| Range | Module | Rows | Hits | Bytes | Hit bytes | Evidence |
|---|---|--:|--:|--:|--:|---|
| 0x10001000..0x100013e0 | `conparse.cpp` | 5 | 3 | 989 | 284 | `ConParse::Parse`, `ParseFind`, `cp_IsCmdSeparator` match |
| 0x100013e0..0x10004060 | (no name: "X") | 116 | 73 | 10,641 | 4,952 | see below; its COMDATs from 0x10002440 |
| 0x10004060..0x1000c970 | `convmodel_soft.cpp` | 260 | 35 | 33,455 | 5,862 | the `DEBUG: '%s' returned %d (line %d).` helpers (0x10004060, 0x10004092), the SAA calls and their text; COMDATs from 0x10007d40 |
| 0x1000c970..0x1000cd50 | (no name: "S") | 18 | 1 | 940 | 18 | a small string class (`strlen`, `new`, `strcpy`, `strcmp`, "" default); registry helpers (`Software`, `Monolith Productions`, ADVAPI32) |
| 0x1000cd50..0x1000d070 | `genltstream.cpp` | 9 | 8 | 764 | 732 | matches |
| 0x1000d070..0x1000e780 | `geomroutines.cpp` | 33 | 26 | 5,787 | 3,804 | matches (`gr_GetPerpendicularVector` ...) |
| 0x1000e780..0x1001e3e0 | `model.cpp` | 612 | 232 | 61,305 | 30,580 | `.text` to 0x10013cea (148 functions), then its template COMDATs; model property names (`VisRadius` ...) |
| 0x1001e3e0..0x10020a90 | `model_cleanup.cpp` | 82 | 8 | 9,412 | 1,114 | matches |
| 0x10020a90..0x10022ce0 | `model_load.cpp` | 45 | 12 | 8,626 | 1,675 | `Header`, `Pieces`, `Nodes`, `ChildModels`, `Animation`, `Sockets`, `AnimBindings` |
| 0x10022ce0..0x10023140 | `model_ops.cpp` | 6 | 2 | 1,105 | 298 | matches |
| 0x10023140..0x10024410 | `model_save.cpp` | 31 | 12 | 4,730 | 1,310 | the same section names, written |
| 0x10024410..0x10025170 | `modelallocations.cpp` | 12 | 3 | 3,417 | 1,155 | `Clear`, `InitFromModel`, `Load`/`Save` match; 0x10024986..0x10025170 (five functions, called from model_load's 0x10022391) are not in the Talon file |
| 0x10025170..0x100252d0 | `modelcallbacks.cpp` | 7 | 3 | 349 | 94 | matches |
| 0x100252d0..0x100253f0 | `simple_dalloc.cpp` | 5 | 4 | 268 | 208 | matches |
| 0x100253f0..0x10026000 | the exporter (its name is not in the image) | 17 | 1 | 3,057 | 31 | `init` 0x100253f0 and `cleanup` 0x10025a01 (the exports); `SDKv1.70.3`, `SAA_sceneGetCurrent failed.`, the `.cus` values, the registry values, `MessageBox: %s` / `SoftExport`, `c:\SE_Error.log`, `StatusBar: %s`, the save dialog |
| 0x10026000..0x10027d50 | `streamsim.cpp` | 95 | 58 | 6,910 | 5,288 | matches; the Win32 file calls (`CreateFileA` ...) |
| 0x10027d50..0x10028bd6 | `transformmaker.cpp` | 21 | 9 | 3,631 | 594 | matches (`quat_Mul`, `LTRotation` ...) |
| 0x10028bd6..0x10028be0 | import thunk | 1 | 0 | 6 | 0 | `GetSaveFileNameA` |
| 0x10028be0..0x10028e30 | StdLith `l_allocator.obj` | 18 | 12 | 480 | 426 | `g_DefAlloc`'s initializer, `DefStdlithAlloc`/`Free`, `LAllocSimpleBlock` |
| 0x10028e30..0x10028e70 | StdLith `dynarray.obj` | 1 | 1 | 55 | 55 | `MoArray_FindElementMemcmp` |
| 0x10028e70..0x10029060 | StdLith `fileio.obj` | 9 | 9 | 438 | 438 | `CMoFileIO` |
| 0x10029060..0x100290d0 | StdLith `abstractio.obj` | 5 | 3 | 75 | 67 | `CAbstractIO` |
| from 0x100290d0 | the C runtime | | | | | libscan: msvc-6.00-8447 libcmt.lib, 216 functions from `strcmp.obj` (0x100290d0) to 0x10032a4c |
| | **total** | **1,408** | **515** | **156,440** | **58,985** | |

Notes on the modules:

- **"X" (0x100013e0..0x10002440, 15 functions).** Its name sorts between
  `conparse` and `convmodel_soft`. It has no strings. It calls the model
  library (the `ModelAnim` constructor, `SetName`, `CopyAnim`,
  `MakeUniqueAnimName`, `SetupChildModelRelation`, `RemoveNode`,
  `gn_BuildModelVertexNormals`) and matrix functions. Its callers are
  `convmodel_soft`'s main converter (0x10004455) and the exporter
  (0x100253f0, 0x100256ba). It is the code that merges a new model or
  animation into an existing `.abc` file.
- **"S" (0x1000c970..0x1000cd50).** Its name sorts between
  `convmodel_soft` and `genltstream`. It has a static initializer
  (0x1000cae0). The exporter and `convmodel_soft` call it.
- **The exporter** sorts between `simple_dalloc` and `streamsim`. The
  `.cus` file calls the effect "SoftExport", and the message boxes use
  "SoftExport" as their title: `softexport.cpp` is possible, but the image
  does not give the name.
- The Rich header has 29 C++ objects of 8447. The map shows 17 project
  objects and 4 StdLith members with code. The other 8 objects have no
  code in the image (data only, or code that the link removed); the
  objects "X" and "S" can also be more than one object each.

## Is it the same source as NOLF's LithExport?

NOLF Tools 001's LithExport.dll (2000-09-11) is a debug build (cl 8168,
`/ZI /Od /GZ`, `_DEBUG`). The bytes cannot be compared. The structure can.
All the evidence says: **the same source.**

- **Strings.** The two images have the same 355 application strings. No
  string of the application is in one image only. NOLF has more strings,
  but all of them are `assert` text, file names and the debug C runtime's.
  The SAA call text of `convmodel_soft`'s `DEBUG:` macro, the registry
  value names (`DebugMode`, `ForceOverwrite`, `Filename`, `LithExport`,
  `SoftExport`, `Monolith Productions`), `SDKv1.70.3`, `model.abc` and the
  messages are in both.
- **SAA calls.** The 11 functions that call SAA.dll call the same SAA
  functions in the same order, in both images (AvP2 0x10004833 is one
  function; the NOLF table splits its copy at 0x1000d73f, but the
  sequence is the same). The import hints are the same (both from the
  SAA.dll of Softimage|3D 3.7).
- **Stack frames.** The 10 large `convmodel_soft` and exporter functions
  have the same frame: NOLF's `sub esp` is AvP2's plus 0x40 (the `/ZI`
  area) in all 10. Locals are at the same `ebp` offsets (for example
  `[ebp-0x114]`, `[ebp-0x118]`, `[ebp-0x120]` in the texture loop).
- **Structure offsets.** The member offsets these functions use are the
  same sets (8, 12, 16, 180, 708; 3, 8, 18, 36, 180, 284, 708; 180, 280,
  708).
- **Calls.** The count of calls in each function is the same, after the
  debug build's `_chkesp` calls are taken out, in 8 of 10. In the other
  two the difference is `assert` (NOLF calls `GetSize` and `_assert` for
  `pPiece->m_Verts.GetSize() == (DWORD)nActualVertices` and the envelope
  asserts) and the release link's folding (AvP2 calls one folded
  `operator[]` where NOLF calls two of different types).

**Recommendation: one source tree**, with the Release configuration for
AvP2 (cl 8447, `/MT /GX /Od /D NDEBUG`, StdLith `/O2` as a library) and the
Debug configuration for NOLF (cl 8168, `/MTd /GX /ZI /Od /GZ /D _DEBUG`).
No `#ifdef` is necessary on this evidence. If a difference is found later,
put an `#ifdef` only at that place.
