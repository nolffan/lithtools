# LandExport.dll (AvP2 v1.0 and NOLF Tools 001): the map of the images

LandExport is the Softimage|3D 3.7 terrain exporter. It reads the
polygon meshes of the current scene through SAA.dll and writes them as
brushes in a DEdit world (`.ed`, through `CEditRegion::SaveFile`). The two
images are one source, built twice: AvP2 v1.0's on 2000-08-19 (VC6 SP3),
NOLF Tools 001's on 2000-09-11 (VC6 RTM). The link order and the modules
are the same; the addresses differ by up to 0x350 bytes, because a small
number of functions differ (see "What differs between the two images").
This file is the map of both images.

## What built it

The Rich headers:

| | AvP2 v1.0 | NOLF Tools 001 |
|---|---|---|
| C++ objects | 29 of cl 12.00.8447, 12 of 8168 (the C runtime's) | 41 of cl 12.00.8168 (29 own + 12 of the C runtime) |
| C objects | 10 of 8447 (zlib), 122 of 8168 (the C runtime) | 132 of 8168 (zlib's 10 and the C runtime's 122) |
| masm | 27 of 7299 (the C runtime) | the same |
| without `@comp.id` | 30 (the SAA.dll import library: 28 imports and its descriptors) | the same |
| linker | 6.00.8447 | 6.00.8168 |

- **The compiler.** VC6 SP3 (`msvc-6.00-8447`) for AvP2, VC6 RTM
  (`msvc-6.00-8168`) for NOLF. The two give the same code for every
  object we compiled: each object of ours, compiled with the one and with
  the other, matches the same functions in each image.
- **The flags: `/O2 /GX`, static C runtime (`/MT`).** The VC6 "Release"
  default. With `/O2`, the DEdit world classes of `src/LT2/tools/sharedNOLF/world`
  give the shipped code byte for byte (the counts below). There is no MFC:
  the images import only KERNEL32, USER32 (`MessageBoxA`), comdlg32
  (`GetSaveFileNameA`) and SAA.dll.
- **The C runtime is libcmt.lib.** `tools/libscan.py` with
  `msvc-6.00-8447/LIB/libcmt.lib` (and with 8168's for NOLF) finds 212
  members at one address each, from trnsctrl.obj's
  `_JumpToContinuation` (AvP2 0x10013950, NOLF 0x10013810) to util.obj's
  `__decomp` (AvP2 0x1001d82c, NOLF 0x1001d6ec). This is the end of the
  first `app` range in `progress/targets.py`.
- **zlib 1.0.4 is linked after the C runtime** (AvP2 0x1001d840..0x10023250,
  NOLF 0x1001d700..0x10023110), as in DEdit. Only StdLith's
  compressedio.obj calls zlib, so the linker finds zlib's members after it
  has pulled in the C runtime (the project names zlib's library before
  StdLith's, or the linker searches zlib only after the default
  libraries). zlib is Monolith's library and ours to build: it must be a
  second `app` range.
- **The C++ unwind funclets** are at the end of `.text` (AvP2
  0x10023250..0x10023836, NOLF 0x10023110..0x100236f6), 117 rows of 8 to
  14 bytes. They are the compiler's (lithrez.exe has the same), not
  counted.

## The modules, in link order

The own objects are in alphabetical order (case is ignored), as Developer
Studio links the files of a project: BasePoly, EditBrush, EditObjects,
EditPoly, EditRegion, geomroutines, LandExport, ltengineobjects, node_ops,
PropList, WorldNode. The template functions that an object uses come after
that object's own functions (the first object that uses a template gets
the copy). Then the libraries: StdLith, the C runtime, zlib.

"Rows" is the rows of the image's function table in the range. "Matched"
is the rows that `tools/exematch.py` finds at one address for one of our
objects, compiled `/O2 /GX` as the project will compile them (the
sources as the tree has them now, not changed).

| Module | AvP2 | NOLF | Rows | Matched AvP2 | Matched NOLF | Our source |
|---|---|---|--:|---|---|---|
| BasePoly.cpp | 0x10001000 | 0x10001000 | 15 / 17 | 14 rows, 2,138 of 2,141 B | 15, 2,148 of 2,155 B | sharedNOLF/world |
| EditBrush.cpp | 0x100018b0 | 0x100018d0 | 46 / 43 | 36, 5,796 of 6,356 B | 33, 5,890 of 6,450 B | sharedNOLF/world |
| EditObjects.cpp | 0x100032c0 | 0x10003310 | 28 / 30 | 14, 1,935 of 3,605 B | 16, 1,494 of 3,164 B | sharedNOLF/world |
| EditPoly.cpp | 0x10004180 | 0x10004040 | 14 / 15 | 11, 2,266 of 2,602 B | 12, 2,528 of 2,864 B | sharedNOLF/world |
| EditRegion.cpp | 0x10004c10 | 0x10004be0 | 46 / 40 | 31, 4,757 of 5,705 B | 26, 4,191 of 5,135 B | sharedNOLF/world |
| genericprop_setup.cpp | 0x10006190 | 0x10005f00 | 6 / 6 | 6, all | 6, all | sharedNOLF/engine (2026-12-11; no 2001 global, TOOLS_2000) |
| geomroutines.cpp | 0x10006370 | 0x100060e0 | 6 / 6 | 6, all | 6, all | sharedNOLF/engine |
| LandExport.cpp (the exporter) | 0x10006760 | 0x100064d0 | 75 / 76 | 2 (templates) | 3 (templates) | none: to write |
| ltengineobjects.cpp | 0x1000bd70 | 0x1000bb20 | 112 / 112 | 4, 128 of 14,675 B | 22, 9,452 of 14,303 B | LandExport/ (2026-12-11: sdkNOLF/inc's copy for both, with the headers of each game's SDK) |
| ltquatbase.cpp | 0x1000f9d0 | 0x1000f640 | 1 / 1 | 1, all | 1, all | the SDK of each game (2026-12-11): quat_ConvertFromMatrix, which MatrixToRotation calls |
| Navigator.cpp | 0x1000fae0 | 0x1000f750 | 3 / 3 | 3, all | 3, all | DEdit/draw (2026-12-11): the three SaveTBW, which CEditRegion::SaveFile calls |
| node_ops.cpp | 0x1000fd40 | 0x1000f9b0 | 8 / 8 | (2026-12-11) all but templates | all but templates | sharedNOLF/world |
| PropList.cpp | 0x100104e0 | 0x10010230 | 48 / 49 | 40, 1,905 of 2,110 B | 40, 1,905 of 2,120 B | sharedNOLF/world |
| WorldNode.cpp | 0x10010ea0 | 0x10010c00 | 31 / 34 | 21, 1,868 of 2,152 B | 25, 2,235 of 2,509 B | sharedNOLF/world |
| StdLith (library) | 0x100117e0 | 0x100116b0 | 78 / 77 | 59, 7,356 of 8,004 B | 58, 7,405 of 7,989 B | lithshared/stdlith, stdlithNOLF headers |
| the C runtime | 0x10013950 | 0x10013810 | 303 | -- | -- | libcmt.lib |
| zlib 1.0.4 (library) | 0x1001d840 | 0x1001d700 | 60 | 58, 21,814 of 22,552 B | 58, 22,134 of 22,552 B | lithshared/zlib |
| unwind funclets | 0x10023250 | 0x10023110 | 117 | -- | -- | (the compiler's) |

In all, before any work, the sources we have match 303 of the 571 rows of
Monolith's code in the AvP2 image (52,639 of 95,070 bytes, 55%) and 321
of 571 in the NOLF image (62,347 of 94,698 bytes, 66%). Most of the rest
is LandExport.cpp (21.5 KB, no source) and, in AvP2, ltengineobjects.

### The own objects

- **The DEdit world classes** (BasePoly, EditBrush, EditObjects,
  EditPoly, EditRegion, node_ops, PropList, WorldNode) are the classes
  that hold a world in DEdit and save it: `CEditRegion::SaveFile`,
  `SaveHeader`, `RecurseAndSaveNode`, `CEditBrush::SaveTBW`,
  `CEditPoly::SaveEditPolyTBW`, `SaveNodeProperties`, the property
  classes. NOLF Tools 001's Processor.exe has the same files
  (`src/LT2/tools/sharedNOLF/world`, from 2001-01); they are near the
  2000 version. The functions that do not match yet are mostly
  `LoadNodeProperties`, `LoadObjectList`, `CopyRegionObjects` and
  `no_InitializeNewNode`, which have small differences, and some template
  copies. EditPlane.cpp, PrefabMgr.cpp, PrefabRef.cpp and the
  processor's other world files are not linked.
- **geomroutines.cpp** (`gr_SetupMatrixEuler`, `gr_EulerToRotation`,
  `MatrixToRotation`, `MatMul`) is sharedNOLF/engine's: all six match.
- **LandExport.cpp** is the exporter itself. Its name is not in the image
  (a release build has no asserts with file names); its place in the
  alphabetical order puts it between geomroutines and ltengineobjects,
  and the readme names the DLL LandExport. Its functions (AvP2
  addresses):
  - 0x10006760 and 0x10006770: the two checks of a macro that the
    exporter wraps each SAA call and each `SetSize` in. The macro passes
    the result and the expression as text (`"SAA_meshGetNbPolygons(pScene,
    pElem, &nPolies)"`, `"polies.SetSize(nPolies)"`, `"nPolyVerts >= 3"`):
    the first returns the SI_Error, the second tests a `BOOL` (`setne`).
  - 0x10006780: an error message box with the caption "LandExport".
  - 0x100067d0: builds a node's transform with
    `SAA_matrixCreateXYZRotation`.
  - 0x10006b70: sets a brush's properties ("NoSnap", "LightMap",
    "Subdivide").
  - 0x10007030 (7,342 bytes): exports one model: wire type, polygons,
    vertices, the transform, materials and textures (`tex\land\%s.dtx`),
    the bounding box, one brush per polygon.
  - 0x10008ce0: `init`, the export called by Softimage
    (`CUSTOM_INIT_FUNCTION init` in LandExport.cus): `SAA_sceneInit()`
    (`SAA_sceneInitInternal("SDKv1.70.3")`), the scene's models, a save
    dialog ("SomeFile.ed", "ED Files (*.ed)"), "landexport.tmp", the
    brushes named "Brush%d" and "Terrain%d", then the save.
  - 0x10009060: `cleanup` (3 bytes).
  - 0x10009070..0x1000bd70: the template copies of this file (CMoArray of
    SAA_SubElem, SAA_DVector, `int`, ...).
- **ltengineobjects.cpp** is the engine object classes of the LithTech SDK
  (BaseClass, WorldSection, Terrain, Container, Sound, InsideDef,
  OutsideDef, FastApproxArea, Light, ObjectLight, DirLight,
  StaticSunLight, Brush, DemoSkyWorldModel, SkyPointer, RaySelecter,
  GenericObject, Zone). With `DEFINE_CLASSES()` it makes the
  `ObjectDLLSetup` export (AvP2 0x1000bdc0, NOLF 0x1000bb70). The
  exporter uses the class definitions to give the brushes and objects
  their properties. sdkNOLF/inc's copy matches the NOLF image but for
  `BaseClass::AddAggregate`, `RemoveAggregate` and three
  `EngineMessageFn`s (Sound, SkyPointer, DemoSkyWorldModel).

### StdLith

The members, in the image's order: l_allocator (its initializers first,
0x100117e0), dynarray, abstractio, stringholder (with its CMoArray<SBank>
copies), struct_bank, compressedio (the only caller of zlib), memoryio,
helpers, linklist, fileio, goodlinklist. lithexception's classes are in the
image (the RTTI of CLithException, CLithIOException, CLithMemException).
The library is `src/LT2/lithshared/stdlith` compiled `/O2 /GX` with the
stdlithNOLF headers first, as `Lib_StdLith_NOLF.dsp` compiles it for NOLF's
processor.

### zlib 1.0.4

The ten members of the Rich header's C row: deflate, inflate, zutil,
adler32, trees, infblock, inftrees, infcodes, infutil, inffast.
`src/LT2/lithshared/zlib` compiled `/O2` matches 58 of the 60 rows.

## What differs between the two images

The two images have the same functions in the same order. A compare of
each AvP2 function with the NOLF functions, relocations and call targets
masked, finds 477 of 511 rows the same. Most of the others differ for one
reason:

- **The SDK headers.** In the AvP2 image `PropDef` is 44 bytes (a loop
  over a class's properties steps 0x2c, 0x100035d0; NOLF's steps 0x28,
  0x10003620) and the class definition is read at +0x20 (NOLF +0x1c,
  0x100034a0). AvP2's `ltserverobj.h` (avp2src `src/LT2/sdk/inc`, the
  talon tree's `src/LT2/sdk/inc`) has `PropDef::m_PropHelp` and a
  `PropDef` constructor with a `propHelp` argument; NOLF's (sdkNOLF/inc)
  has not. So the AvP2 build used AvP2's SDK headers and the NOLF build
  NOLF's. The property tables of ltengineobjects (`$E` initializers: 118
  bytes for each `PropDef` in AvP2, 114 in NOLF) and EditObjects'
  property code differ for this reason. The class and property names are
  the same in the two images.
- **ltengineobjects.cpp** is also a little older in AvP2: sdkNOLF's copy
  matches 79 of its functions in NOLF's image and 56 in AvP2's.
- CEditPoly::SetupBaseTextureSpace (AvP2 0x10004ac0, NOLF 0x10004980,
  267 bytes; 2026-12-11) is in both images. Its loop counter is a uint32
  in AvP2's build (`jb`) and an int in NOLF's (`jl`): the one function
  whose code differs, under AVP2_BUILD. NOLF's 0x10004ad0 is a folded
  CMoArray GenAppend that many vtables share.
- The AvP2 image's SDK is neither NOLF's nor AvP2's retail one
  (2026-12-11): ObjectCreateStruct has no m_UserFlags (the strings at
  +0x2fc, not +0x300) but four skins; ILTServer's function-pointer members
  are 0xc bytes later than in the retail header (GetPropGeneric +0x13c,
  not +0x130), m_pCommonLT is at +0x274 (retail +0x8), and the vtable
  differs (GetObjectFlags at 0x140, retail 0x1b4). ltengineobjects'
  EngineMessageFns stay near in the AvP2 image until that header is
  written. NOLF's image has one ILTServer virtual fewer before
  RemoveObject than sdkNOLF (RemoveObject 0xd8, GetObjectFlags 0x1a4,
  FindNamedObjects 0x13c); nothing in the image says which one.
- `init` and the rest of LandExport.cpp are the same code at other
  addresses.
- The enumeration (2026-12-12): the gap rows 0x1000efa2, 0x1000f7a8
  (AvP2) and 0x1000ec32 (NOLF), and the false call target 0x1000eadf
  (AvP2), are the interior of an EngineMessageFn
  (`LandExport-*-screen-exclude.csv`). 0x1000dd90 (AvP2, 219 bytes) is
  the AvP2 build's StaticSunLight::EngineMessageFn: it reads "InnerColor"
  two times and calls the ILTServer function at +0x78 on
  MID_INITIALUPDATE. The import thunk of GetSaveFileNameA (AvP2
  0x100117e0, NOLF 0x100116b0) is in the first `app` range; it is not
  game code.

The simplest layout is one source tree with the two builds: the same
.cpp files, the SDK include path of each game (sdk/inc for AvP2,
sdkNOLF/inc for NOLF), and an `#ifdef` only where an object's own code
differs (the function at 0x10004ac0).

## The SAA calls

LandExport imports 28 functions of SAA.dll (Softimage|3D 3.7, SAA SDK
SDKv1.70.3). The hint of each import in the image is the index of the
name in 3.7's SAA.dll (SI3D 3.7, 1997-04-01). Each call is cdecl (the
caller removes the arguments). `SAA_SubElem` is 36 bytes (the polygon loop
steps 0x24), as the SDK 4.0 header has it. `SAA_GEOM_DEFORMED` is 2.
