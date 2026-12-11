# LithExport.dll (NOLF Tools 001): the map of the image

The Softimage|3D model exporter of NOLF Tools 001: a debug build. Linked
2000-09-11 19:42:44 (time stamp 0x39bd35b4), three weeks after AvP2
v1.0's release build of the same source (`LithExport-avp2_map.md`). It
writes `.abc` model files. Its PDB path is
`D:\Proj\Nolf\lt2\tools\model\SoftExport\Debug\LithExport.pdb`. Monolith's
code is 0x100056a0..0x10057800 (1,986 rows of the function table); the C
runtime starts at 0x10057800 (`_chkesp`).

## What built it

The Rich header: C++ 8168 x41, C 8168 x125, masm 7299 x30, AliasObj 7291,
cvtres 1720, link 8168, 91 imports, 50 objects without `@comp.id`.

- **The compiler is VC6 RTM** (`msvc-6.00-8168`, cl 12.00.8168), with
  link 6.00.8168. AvP2's build of the same source, a month earlier, is VC6
  SP3's (8447): the two images come from two machines.
- **Debug, `/MTd /GX /ZI /Od /GZ`, `_DEBUG`.** Every function of the
  project has the `/ZI` frame (`sub esp,0x40+N; push ebx; push esi; push
  edi`) and the `/GZ` checks (the 0xCC fill, `_chkesp` after the frame and
  around each call through a pointer or the import table). An `assert`
  pushes its line as a constant, but in a few functions it reads the line
  from the function's `__LINE__` variable and adds to it (`movsx ecx,word
  ptr [0x100c7de4]; add ecx,0x10`, 0x100556ff): `/ZI`'s line variables, one
  for each such function, at 0x100c7d50..0x100c7df8 in link order. The C
  runtime is `libcmtd.lib`.
- **Incremental link.** 0x10001000..0x100056a0 is the linker's jump table:
  1,806 `jmp` instructions of five bytes, one for each function, through
  which every call of the project goes. It is not Monolith's code and is
  out of the scored range. Each function starts on a 16-byte boundary, with
  `int3` between. Our link writes a map (`/map`), and VC6's linker cannot
  write a map of an incremental link: ours is not incremental, so it has
  no jump table, and calls go to the functions direct (the comparison
  masks call targets).
- **StdLith is a debug library of an older project:** `/ZI /Od` without
  `/GZ` (no fill, no `_chkesp`). Compiled so by cl 8168, with NOLF's headers
  (`src/LT2/lithshared/stdlithNOLF`) first, 46 of its functions match
  (`Lib_StdLith_Soft.dsp`, Debug).
- **The SAA.dll import library** is of the old (long) format: the 50
  objects without `@comp.id` are its 47 imports and three more (the
  descriptor, the null descriptor and the null thunk). LandExport.dll, with
  27 imports, has 30. The import table's hints are those of the SAA.dll of
  Softimage|3D 3.7 (1997-04-01): the SDK was SAAPHIRE 1.7 ("SDKv1.70.3", the
  string `init` gives to `SAA_sceneInitInternal`). `src/LT2/tools/SDKFiles/SAA`
  has the reconstructed header and the import list.
- 0x10056ae8..0x10056b00 are four import thunks (`jmp [__imp__...]`:
  GetSaveFileNameA, RegCreateKeyExA, RegQueryValueExA, RegSetValueExA),
  where the import libraries come in the link. They are out of the range.

## The link order

As in AvP2's image: the objects in the alphabetical order of their source
names, then StdLith's members, then the C runtime. Each object is its own
functions in source order, then the COMDAT functions it brings in first
(the templates of `CMoArray`, `CLinkList` and the others, and the inline
functions of the headers). The starts below are the first function of each
object as far as the matches, the strings and AvP2's map show them; a
start marked "about" is the first row after the last COMDAT of the object
before it.

"Hits" are the rows that exematch finds in our objects as the project
builds them now (the Talon model library with ModelEdit's settings, and
the stand-ins of `softexport.cpp`); they are not the scorer's count.

| Range | Module | Source we have | Hits | Evidence |
|---|---|---|--:|---|
| 0x100056a0..0x10005c40 | `conparse.cpp` | `tools/shared/engine` | 3 | `ConParse::Parse`, `ParseFind`, `cp_IsCmdSeparator` |
| 0x10005c40..0x1000c1b0 | "X" (no name) | none | 0 | AvP2's "X": merges a new model or animation into an existing `.abc`; its COMDATs from about 0x100078d0 |
| 0x1000c1b0..0x1001fb80 | `convmodel_soft.cpp` | none | 0 | the asserts (`d:\proj\nolf\lt2\tools\model\softexport\convmodel_soft.cpp`); the `DEBUG: '%s' returned %d (line %d).` helpers 0x1000c1b0, 0x1000c220; the SAA calls 0x1000c290..0x100116c1; its COMDATs 0x10011910..0x1001fb50 (about 750 rows: `CMoArray<T>` for each element type) |
| 0x1001fb80..0x10020470 | "S" (no name) | none | 0 | AvP2's "S": a small string class and registry helpers (`Software`, `Monolith Productions`, RegCreateKeyExA ...), a static initializer (0x1001fef0). 0x1001fb80 (`vsprintf`, OutputDebugStringA) is only in this build |
| 0x10020470..0x10020ac0 | `genltstream.cpp` | `tools/shared/engine` | 4 | `CGenLTStream` |
| 0x10020ac0..0x10022680 | `geomroutines.cpp` | `tools/shared/engine` | 16 | `gr_` functions |
| 0x10022680..0x10022bd0 | `ltquatbase.cpp` | `sdk/inc` | 2 | `quat_` functions |
| 0x10022bd0..0x10043a40 | `model.cpp` | `engine/model/src` (Talon's copy) | 189 | the asserts (`d:\proj\nolf\lt2\engine\model\src\model.cpp`, `model.h`); the property names (`VisRadius` ...) |
| 0x10043a40..0x10049450 | `model_cleanup.cpp` | `tools/model` (Talon's copy) | 7 | matches |
| 0x10049450..about 0x1004c580 | `model_load.cpp` | `engine/model/src` (Talon's copy) | 10 | the asserts (`D:\Proj\Nolf\lt2\engine\model\src\model_load.cpp`); `Header`, `Pieces`, `Nodes` ... |
| about 0x1004c580..0x1004cc00 | `model_ops.cpp` | `engine/model/src` (Talon's copy) | 1 | `model_RotateAnim` 0x1004c6f0 |
| 0x1004cc00..0x1004f070 | `model_save.cpp` | `tools/model` (Talon's copy) | 11 | the asserts (`d:\proj\nolf\lt2\tools\model\model_save.cpp`) |
| 0x1004f070..0x100502f0 | `modelallocations.cpp` | `engine/model/src` (Talon's copy) | 3 | `Clear`, `InitFromModel`, `Load`; 0x1004f800..0x100502f0 (seven rows) are the functions AvP2's map finds in this object and not in the Talon file |
| 0x100502f0..0x100505e0 | `modelcallbacks.cpp` | `tools/shared/model` | 3 | `CModelCallbackList` |
| 0x100505e0..0x10050880 | `simple_dalloc.cpp` | `tools/shared/engine` | 3 | `LTStream_Read`/`Write` of `LTRotation`, `dalloc` |
| 0x10050880..0x10051ab0 | the exporter: `softexport.cpp` (the name is not in the image) | `tools/model/SoftExport` (stand-ins) | 1 | `init` 0x10050880 and `cleanup` 0x10051150 (the two exports); `SDKv1.70.3`, the registry values, `MessageBox: %s` / `SoftExport`, the save dialog (0x10051300), `c:\SE_Error.log`, `StatusBar: %s` |
| 0x10051ab0..about 0x10055460 | `streamsim.cpp` | `tools/shared/engine` | 58 | the Win32 file calls; `CMoArray<BYTE>`'s COMDATs |
| about 0x10055460..0x10056ae8 | `transformmaker.cpp` | `engine/model/src` (Talon's copy) | 7 | the asserts (`transformmaker.cpp`, through the line variable at 0x100c7de4) |
| 0x10056b00..0x10057050 | StdLith `l_allocator.obj` | `lithshared/stdlith` | 14 | |
| 0x10057050..0x100570b0 | StdLith `dynarray.obj` | `lithshared/stdlith` | 1 | `MoArray_FindElementMemcmp` |
| 0x100570b0..0x100574f0 | StdLith `fileio.obj` | `lithshared/stdlith` | 10 | the asserts (`d:\proj\nolf\lt2\lithshared\stdlith\fileio.cpp`) |
| 0x100574f0..0x10057800 | StdLith `abstractio.obj` | `lithshared/stdlith` | 11 | `CAbstractIO`; from 0x10057740 its COMDATs (`CLithIOException`, `CLithException`, the empty `Open` and `Close`) |
| from 0x10057800 | the C runtime | | | `_chkesp` (`i386\chkesp.c`), libcmtd |

The paths of the asserts put the files in Monolith's tree:
`lt2\tools\model\SoftExport` (the project and `convmodel_soft.cpp`),
`lt2\tools\model` (`model_save.cpp`), `lt2\engine\model\src` (`model.cpp`,
`model_load.cpp`, `transformmaker.cpp`, `model.h`) and
`lt2\lithshared\stdlith`. Our tree follows them. The other files have no
assert: `model_ops.cpp` and `modelallocations.cpp` are in
`engine/model/src` as in Build 69's `runtime/model/src`; `model_cleanup.cpp`
beside `model_save.cpp` as in Build 69's `tools/shared/model`; the rest are
the Talon tree's files, where they are.

## What a round must know

- **The asserts are the best evidence.** Each one gives the expression and
  the line; in `convmodel_soft.cpp` they give each SAA call with its
  arguments, and the member names of the converter's node and piece
  structures.
- **Debug code has no optimizer choices.** The order of the statements, the
  types and the stack slots decide the bytes; the frame size (`sub esp`)
  less 0x40 is the size of the locals. A function that matches here
  matches in AvP2's release image too, less the `/GZ` checks (AvP2 is
  `/Od` without them), so the two images check each other.
- **The COMDATs show what each object instantiates.** An object brings in,
  after its own functions, each template function and inline function it
  calls that no earlier object brought in, in the order it first calls
  them. A COMDAT in the wrong object or the wrong order is a sign that a
  call is missing or is in the wrong place.
- The model library is NOLF's of 2000, older than the Talon copy taken
  here: functions that the Talon copy has and the image does not are to be
  taken out, and the image's functions that the Talon copy lacks are to be
  written (modelallocations has seven of them).
