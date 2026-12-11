// GeometryBuilder.cpp -- reads the meshes of the scene: their points,
// triangles and UVs, under each transform (LithMayaExport.mll, 1999).
//
// talon: written from the image (progress/LithMayaExport_map.md), from
// 0x100099d0. Build is a stand-in: the code at 0x10009a10..0x1000a4d0 is
// not written yet.

#include "AbcTranslator.h"


// 0x100099d0
CGeometryBuilder::CGeometryBuilder()
{
}


// 0x10009a00
CGeometryBuilder::~CGeometryBuilder()
{
}


// 0x10009a10: STAND-IN.
BOOL CGeometryBuilder::Build(CExpScene &scene, BOOL bExportSelected)
{
	return FALSE;
}
