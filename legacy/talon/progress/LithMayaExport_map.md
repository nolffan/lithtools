# LithMayaExport.mll (AvP2 v1.0): the map of the image

LithMayaExport is the Maya model exporter of the AvP2 Editing Tools v1.0.
It is a Maya 1.0 plug-in. It adds one file translator, "abc", to Maya.
The translator writes the scene, or the selected part of the scene, as a
LithTech 1.x model ("MonolithExport Model File v6"). The options string of
the export is the name of the animation. The readme of the release does
not mention the plug-in.

Linked 1999-02-21 04:11:09. 206 rows of the function table, 38,192 bytes,
are Monolith code: 0x10001000..0x1000a930. The C runtime starts at
0x1000a930.

## What built it

The Rich header:

| Rich entry | Count | What it is |
|---|--:|---|
| C++ 8168 | 33 | Monolith's objects (the project and StdLith) and the C runtime's C++ objects |
| C 8168 | 114 | the C runtime |
| masm 7299 | 26 | the C runtime |
| AliasObj 7291 | 1 | the C runtime |
| linker 5.12 8034 | 3 | import library objects made by link 5.12 |
| import | 79 | one for each imported function |
| no `@comp.id` | 99 | the import libraries' members |
| link 6.00 8168 | 1 | the exports and the link |

- **The compiler is VC6 RTM** (`msvc-6.00-8168`, cl 12.00.8168), with its
  linker and its `libcmt.lib`. There is no other compiler in the header.
- **The flags are `/O2 /GX /MT`.** Every function is optimized (frame
  pointer omission, register variables, inlined `strlen` and `memset`).
  The EH state stores show `/GX`. The C runtime is static and
  multithreaded. With VC6, `/O2` includes `/Gf` and `/Gy`:
  - **The string literals are pooled** (`/Gf`): "Failure in DAG iterator
    setup" and "Attaching MFnDagNode" are in `.data` one time, and the
    animation builder and the geometry builder use the same copy. "abc"
    is one copy for the translator and the plug-in's entry points. The
    empty string "" is zero, so it is in `.bss` (0x1001c5e8).
  - **The link folds identical functions** (`/OPT:ICF`, the default of a
    release link): `canBeOpened` and `haveWriteMethod` are one function
    (0x10007ce0). A template function that the first objects use can be
    at the address of a later copy (0x10009980, `CMoArray<>` code that
    0x100010d0 calls).
- **No MFC, no RTTI.** The image imports KERNEL32, OpenMaya.dll and
  FOUNDATION.dll only. The only RTTI is StdLith's exception classes
  (`CLithException`, `CLithIOException`) and the C runtime's `type_info`.
- **The C runtime is msvc-6.00-8168's libcmt.lib.** `tools/libscan.py`
  with it finds every member from delete.obj (`operator delete`,
  0x1000a930) and new.obj (`operator new`, 0x1000a93b) to llmul.obj's
  `__allmul` (0x100149d4). trnsctrl.obj starts at 0x1000a949.
- **The exports** are `initializePlugin`, `uninitializePlugin` (C names)
  and `?MApiVersion@@3PADA`, the string "101" (0x100193c8). The C++ name
  shows that the plug-in was compiled with the Maya 1.0 headers:
  their `MApiVersion.h` defines `_declspec(dllexport) char MApiVersion[]`
  without `extern "C"`. The Maya 2.0 and later headers define it
  `extern "C"`.

## The Maya API

The image imports 95 Maya functions by C++ name: 7 of FOUNDATION.dll
(`MObject`) and 88 of OpenMaya.dll. A mangled name gives the class, the
arguments and the return type of each function.

**The Maya 1.0 for Windows NT developer kit has all 95 imports**, with the
same names, and `MAYA_API_VERSION` 101 (its `Mtypes.h`). The project
builds against it: `toolchains/maya-1.0-devkit`, the "Developer Include
Files" and "Developer Libraries" file groups of the Maya 1.0 for Windows
NT CD (archive.org item `maya_1.0`, `maya_1.0.iso`, SHA-256
`fcc03081aaf0f43e14e4d5a59a2de774e643dd4aa30be9f11ec5a5e096d2952b`), as
`fetch.sh maya-1.0-devkit` makes it. The CD of Maya 2.0 (archive.org
`aliaswavefrontmaya2.0complete`) also has all 95 imports, but its
`MApiVersion` is `extern "C"` and its version is 200.

The Maya 3.0 developer kit does not have 6 of the imports, and the 4.0
kit does not have 9:

| Import | Maya 3.0 | Maya 4.0 |
|---|---|---|
| `MFnAnimCurve` constructor, destructor, `numKeyframes`, `time` | in OpenMayaAnim.dll, not OpenMaya.dll | the same |
| `MItMeshPolygon::getUVIndex(int, int&, float&, float&)` | has a fifth argument, `const MString *uvSet` | the same |
| `MItSelectionList(MSelectionList&, MFn::Type, MStatus*)` | takes `const MSelectionList&` | the same |
| `MItMeshPolygon(MObject&, MStatus*)`, `polygonVertexCount` (returns `long`) | as 1.0 | changed |
| `MPlug(MObject&, MObject&)` | as 1.0 | changed |

The classes that the plug-in puts on the stack or in its own classes, and
their sizes in the 1.0 headers: `MStatus` (3 bytes: the writer tests
`fStatus` at +2), `MString` and `MObject` (4), `MDoubleArray` (8, in
`CAnimationBuilder` at +4), `MPxFileTranslator` (8: a vtable and `data`),
`MItDag`, `MFnDagNode`, `MFnMesh`, `MFnTransform`, `MItMeshPolygon`,
`MSelectionList`, `MItSelectionList`, `MPlug`, `MPlugArray`,
`MFloatPointArray`, `MTime`, `MMatrix`, `MTransformationMatrix`. The
stack frames of the written functions are the same as the shipped ones.

## The link order

Each object is its `.text` and then the COMDAT functions that it brings in
first. The objects are not in alphabetical order of their names as
we know them: the order of the project's files is not known. The objects
are found from three kinds of evidence:

- **A copy of a static array in each object.** The `.data` section has
  twelve copies of the 12-byte array {1, 2, 0} (0x10019050, 0x1001905c,
  0x10019068, 0x1001907c, 0x1001908c, 0x10019098, 0x10019114,
  0x10019120, 0x1001912c, 0x10019254, 0x100192d4, 0x100193cc).
  `quat_ConvertFromMatrix` (0x10003590) reads the copy at 0x1001907c as
  its `g_QNext`: in 1999, `static int g_QNext[3] = {QY, QZ, QX}` was in
  a header (LT2's `ltquatbase.cpp` has it), so each object that includes
  that header has a copy. Each copy starts the `.data` of one object, and
  the object's own data and its first literals follow it.
- **The literals.** With `/Gf`, a literal is in the `.data` of the first
  object that uses it.
- **The `.bss`** is in the same order: "" (0x1001c5e8, the first object),
  the five static arrays of 0x100027c0's initializers (0x1001c5f0..
  0x1001c63c), two counters that DestroyModel decrements (0x1001c648,
  0x1001c64c), the triangle strip builder's globals (0x1001c654..
  0x1001c6fc), the translator's two (0x1001c700, 0x1001c704) and
  `MhInstPlugin` (0x1001c708).

The Rich header has 33 C++ objects. The C runtime's libcmt.lib gives 12 of
them (as in LandExport.dll), StdLith 2: so the project has about 19
objects, and 12 of them have a copy of `g_QNext`.

| # | Range | Rows | `.data` | What it is | Our source |
|---|---|--:|---|---|---|
| 1 | 0x10001000..0x100010d0 | 3 | 0x10019050 | the string class (`Clear`, `operator=`, `Dup`; the 2000 Softimage\|3D exporter has the same class, in an object of its own) | `exportutils.cpp`: all match |
| 2 | 0x100010d0..0x10001930 | 17 | 0x1001905c | the scene (0x48 bytes), its nodes (0x38, vtable 0x10016294), its animations (0x48, vtable 0x10016290) and their nodes (0x30); then `ExportString`'s destructor (0x10001430) and the deleting destructors, after the functions that need them first, and the `CMoArray` `SetSize` code (0x10001860, 0x100018d0) | `ExpScene.cpp`: all match but `CExpAnimNode::Term` |
| 3 | 0x10001930..0x100027c0 | 14 (0x100026a0 and 0x100026bf are one function) | 0x10019068, then 0x10019074 (8 bytes, {short 1, short 2, 0}, no reference) | the conversion of a scene to a model (0x10001930) and of its animations (0x10001d00); then its `CMoArray` code (`Insert` 0x100026a0, `_AllocateTArray` 0x10002730) | `ExpConvert.cpp`: near: `ConvertGeometry`, `BuildVertexAnim`, `CopyTransforms` |
| 4 | 0x100027c0..0x100040b0 | 47 | 0x1001907c, and `g_CV_DefaultDrawIndexedDist` (500.0, 0x10019088) that the model constructor reads | the LithTech 1.x model's classes (see "The model's object"): five static objects with their initializers (0x100027c0..0x100029b0), `AnimKeyFrame` (0x2c bytes) and `ModelAnim` (0x78), `Model` (0x100) and its node removal (`RemoveNode`, 0x10003860, and the functions that move the transforms), `quat_ConvertToMatrix` (0x10003070), `MatMul` (0x10003370), `quat_ConvertFromMatrix` (0x10003590), then the template code (0x10003e60..0x100040b0) | `model.cpp`: written |
| 5 | 0x100040b0..0x10005290 | 18 | 0x1001908c (no literals, no `.bss`) | the geometry's normals and cleanup (the 1999 ancestor of LT2's `model_cleanup.cpp`): the texture coordinates to and from an array (0x100040b0, 0x10004120), the vertex normals (0x100041d0: 127.0, 1/127; `VertPolyAdjacency`, its constructor 0x10004430), the triangle normals (0x10004490), the cleanup that ConvertScene calls (0x100045e0): the vertices of a lower detail, the duplicate vertices (0x10004600, and the index changes 0x10004940..0x10004ca0), the triangles with no area (0x10004ca0); its template code (0x10004fc0..0x10005284) | `model_cleanup.cpp`: written |
| 6 | 0x10005290..0x10007380 | 35 (one a gap row, 0x100052d9) | 0x10019098, then "TransformInfo" .. "Header"; `.bss` 0x1001c648..0x1001c6fc | CreateModel (0x10005290: `new Model`), DestroyModel (0x100052f0), the node frees (0x10005330, 0x10005390), the node lists (0x10005410..0x100057a0), the node transforms between two keyframes (0x100057f0, 0x100058d0: a quaternion slerp, the matrix of the quaternion, the root's third row negated if Model+0xd4 is set) and the vertex animation (0x10006150), the animation bounds (0x100062a0, 0x10006400), the string list (0x100064c0), the node allocation (0x10006570), the copy of an animation (0x10006650), and the save (0x100068a0: "Header", "Geometry", "Nodes", "Animation", "AnimDims", "TriStrips" if Model+0xdc is not NULL, "TransformInfo", through a `CAbstractIO`) | `model_ops.cpp`: written |
| 7 | 0x10007380..0x10007430 | 5 | 0x10019114 | the model's callback list (LT2's `modelcallbacks.cpp`: the model's constructor makes one, 0x10007380) | `modelcallbacks.cpp`: LT2's, all match |
| 8 | 0x10007430..0x100074a0 | 3 | 0x10019120 | `dalloc`, `dalloc_z`, `dfree` (LT2's `simple_dalloc.cpp`) | `simple_dalloc.cpp`: LT2's, all match |
| 9 | 0x100074a0..0x10007d30 | 18 | 0x1001912c, then "Unable to add animation: geometry does not match" .. "abc" | the translator class, and the helpers that the builders use: IsMeshDeformation (its message names it `CAnimationBuilder::IsMeshDeformation`), the selection test, the save, the debug output | `AbcTranslator.cpp`: written |
| 10 | 0x10007d30..0x100099d0 | 21 | 0x10019254, then "Failure in DAG iterator setup" .. "translateX" | `CAnimationBuilder` (0xc bytes, vtable 0x100162fc): the key times of the translate and rotate curves (0x10008ed0, 0x10009250, 0x10009410), the transforms of each node at each key (0x10008690), the meshes' deformation (0x10008b10); and its template code (0x10009740..0x100099d0) | `AnimationBuilder.cpp` (and `dmatrix.h`): written; 0x10008690, 0x10008b10 and 0x10009750 near |
| 11 | 0x100099d0..0x1000a4d0 | 7 | 0x100192d4, then "Geometry ****" .. "Warning: Polygon found without exactly 3 vertices" | the geometry builder (4 bytes, vtable 0x10016300): the DAG walk (0x10009a10, 0x10009b40), the triangles and UVs of a mesh (0x10009e50), its points (0x1000a150) | `GeometryBuilder.cpp`: written; 0x10009e50 near |
| 12 | 0x1000a4d0..0x1000a670 | 3 | "101" (`MApiVersion`), 0x100193cc, then "registerFileTranslator" .. "Unknown" | `DllMain` (from `MFnPlugin.h`), `initializePlugin`, `uninitializePlugin` | `PluginMain.cpp`: written |
| -- | 0x1000a670 | 1 | -- | the linker's thunk for the imported `MPxFileTranslator::reader` (the translator's vtable has it): out of the scored ranges | -- |
| -- | 0x1000a680..0x1000a930 | 15 | -- | StdLith: abstractio.obj, fileio.obj (`CMoFileIO`, which the save uses) | `lithshared/stdlith` (Soft_StdLith): all match |
| -- | 0x1000a930.. | -- | -- | the C runtime | libcmt.lib |

The boundaries of objects 1 to 3: each object's template code (COMDATs)
follows its own functions, so the `SetSize` code at 0x10001860 ends the
object of the scene's classes and `Insert` (0x100026a0) and
`_AllocateTArray` (0x10002730) end the conversion's. The string class is
the first object: the 2000 descendant has it in a module of its own
("S"), and its functions are first in it in the same order. There are
three `g_QNext` copies for the three objects.

Objects 1 to 8 are the LithTech 1.x model library and the exporter's own
scene, with no Maya calls. No source of that time is known. LT2's model
library (`src/LT2/engine/model`, `src/LT2/tools/model`) is their
descendant, but it is a different format (LT2's save writes "Pieces",
"ChildModels", "Sockets"). Of our sources, only these match functions in
the range: `ltquatbase.cpp`'s `quat_ConvertToMatrix` and
`quat_ConvertFromMatrix` (as LandExport compiles them) and
`geomroutines.cpp`'s `MatMul`. The 1999 `CMoArray` is not StdLith's of
2001: it has no allocator argument, and its cache size is a WORD at +0xa
(5 for the arrays in the scene), with a WORD count of cached elements at
+8 (0x100098a0 is its `Insert`).

## The model's object

Object 4, `model.cpp`, is 0x100027c0..0x100040b0. Its order is the order
in which VC6 emits the functions of a file:

1. The initializers of the static objects (for each, a function that
   calls the initializer and registers the destructor with atexit), in
   the order of their definitions. Their .bss is in another order
   (0x1001c5f0, 0x1001c608, 0x1001c620, 0x1001c630, 0x1001c638).
2. Two template functions that only object 5 calls: `Init` of an array
   of 0x18-byte elements (0x100029b0) and `_AllocateTArray` of an array
   of 0x1c-byte elements (0x10002a40). The code of object 4 that brought
   them in is not in the image (the link removed it).
3. The functions of the file in the order of their definitions. A static
   or inline function that VC6 does not expand comes after the first
   function that calls it, and the functions that it brings in come in
   the order of their definitions: `UnrotateAnimNode` (0x10002fd0), then
   `quat_ConvertToMatrix` (static in quatbase.h), `ApplyMatrixToKeyframes`
   (static), `MatMul` (matrix_ops.h's __inline one), and then
   `quat_ConvertFromMatrix`, which the file defines (the animation builder
   calls it, 0x10008875, so it is not static). That MatMul is before
   quat_ConvertFromMatrix shows that bdefs.h includes matrix_ops.h before
   quatbase.h, as the 1998 basetypes_de.h does. The static functions of
   RemoveNode (0x10003d40, 0x10003d80, 0x10003dc0) follow RemoveNode.
4. The template code: the destructors, `SetSize` and `Insert` of the
   arrays that the file uses (0x10003e60..0x100040b0).

0x100040b0 and 0x10004120 (they copy `Model::m_TriUVs` to and from a
`CMoArray`) start object 5: they are not template code, and only object
5 calls them.

The classes (model.h) follow the 2000 model.cpp, which comes from this
one: `Model` starts with a `DLink` (its `m_pData` is the model), has the
callback list at 0x34 and its root node at 0x44, and `~Model` frees the
string list (0xd0) and eleven dalloc'd arrays. `RemoveNode` first moves
the node's translation into its children (`UntranslateNode`, 0x10003810,
not in 2000) and then its rotation (`UnrotateNode`). Then it merges the
node's children into its parent's array, in the model and in each
animation, and maps the node indices of the vertices and triangles.

Near: `RemoveNode` (the shipped `CMoArray` constructor calls
`_InitArray`, 0x10005270, where our build expands it: the caller's inline
budget, as the scene's constructors expand it too) and
`ApplyMatrixToKeyframes` (the FPU order of the dot products).
## Objects 5 and 6
The boundaries come from the template code. VC6 puts a source file's
template functions after its own functions (cl 8168, tested), and an
implicit constructor or a `??_E` after the function that needs it.
Object 4 ends with its template code (0x10003e60..0x100040a7, the last
`CMoArray<DVector>::Insert`). 0x100040b0 and 0x10004120 are not template
code, and only 0x10004ca0 calls them. Object 5 ends with its template
code (0x10004fc0..0x10005284: `Clear`, `SetSize`, `Init`, `Remove`,
`_InitArray`). Object 5 has no literals and no `.bss`; object 6 has the
save's literals and all of the `.bss` from 0x1001c648 (DestroyModel's
two counters) to 0x1001c6fc (the statics of the transforms).
- The map called 0x100057f0..0x10006150 the triangle strip builder.
  It is the node transforms at a time between two keyframes (for the
  animation bounds). Nothing in the image builds triangle strips: the
  save writes the TriStrips chunk only from what Model+0xdc..0xf0 hold,
  and the exporter never sets them.
- 0x100058d0 has three function-scope statics with an (empty)
  constructor. VC6 RTM gives each one a guard bit (0x1001c6a4) and an
  `atexit` of an empty function (0x10006120, 0x10006130, 0x10006140).
- The 1999 `CMoArray::Remove` tests only the new array (0x10005130).

## The translator

`CAbcTranslator` (the name ours) is 0x18 bytes: `MPxFileTranslator` (8),
the geometry builder at 8, `CAnimationBuilder` at 0xc. Its vtable
(0x100162dc) is `MPxFileTranslator`'s eight virtual functions; `reader` is
Maya's own.

`writer` (0x100075f0):

1. The access mode `kExportActiveAccessMode` (5) exports the selection
   only.
2. The geometry builder fills a scene (0x48 bytes, on the stack). A scene
   with no elements in its root node's array at 0x1c gives "Error: no
   valid geometry was found".
3. The options string, without a first ';', is the animation name
   (`CopyAnimName`, 0x10007780: 2,048 bytes).
4. `CAnimationBuilder::Build` adds the animation to the scene.
5. The scene is converted to a LithTech model (0x10001930), and its
   animations are added to the model (0x10001d00: 1 is "geometry does
   not match", 2 is "invalid animation").
6. The model's field at 0xd4 is set to 1, and the model is written
   (0x10007aa0: a `CMoFileIO` opened "wb", the model save 0x100068a0)
   and freed (0x100052f0).

## The builders

The two builders walk the DAG breadth first (`MItDag(kBreadthFirst)`),
from the first selected node when the export is of the selection
(0x10007920). They are not in alphabetical order: the animation builder
(object 10) is before the geometry builder (object 11).

- **The geometry builder** makes one scene node for each transform that
  has a mesh child. The first one is the scene's root. The name of the
  node is the transform's name. The "d_" test (0x10009ef9) is on the
  mesh, and it sets the node's flags to 4 (deformation); else the flags
  are 2 (abc6.py's `NODE_TRIS`). The triangles' vertex and UV order is
  reversed, and v is 1 - v. The points are in object space, scaled by
  the transform's `getScale` (0x1000a150).
- **The animation builder** first reads the key times (0x10008ed0): 0,
  then the times in milliseconds of the keys of the anim curves that
  drive `translateX`..`rotateZ` of each transform (found through the
  plug's source connections, `MFn::kAnimCurve`), sorted, with no time two
  times. It makes the animation (its key times are DWORDs) and its nodes
  in the geometry builder's order (0x10008090). Then, for each key time,
  it sets the view frame and adds a key to the last animation
  (0x10008320): for a transform, the translation, turned by the X, Y and
  Z rotations of `getRotation`, and the rotation matrix (transposed) as a
  quaternion (`quat_ConvertFromMatrix`, object 4); for a transform whose
  name starts with "d_", the world-space points of its mesh child.
- `CExpAnimNode`'s field at 0x2c is the index of the next child that a key
  reads (0x10008573); `ResetNextChild` (0x10001340) sets it to zero before each key.
- The template code at the end of object 10 (0x10009740..0x100099d0) also
  holds a small matrix class's `SetupRot` (0x10009750) and `Apply`
  (0x10009840): thiscall, the vector by value. The first rotation of
  0x10008690 is expanded, the two others call them.

## The score

First link (2026-12-11, the translator and the entry points written, the
rest stand-ins): 41 identical of 203 rows, 2,836 of 37,704 bytes (7.5%).
With LT2's model callback list and dalloc (objects 7 and 8): 47
identical, 3,031 bytes (8.0%). The writer is near: the shipped code keeps
zero in ebx (the EH states, the count and `pModel` tests, `kSuccess`)
where ours uses immediates. The other near rows are stand-ins that the
scorer pairs with shipped functions. The 3 unplaced rows are stand-ins,
and the 115 text differences are the strings of the code that is not
written yet.
