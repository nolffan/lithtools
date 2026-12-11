// GeometryBuilder.h -- reads the meshes of the scene (LithMayaExport.mll,
// 1999).
//
// talon: the class is in the image (0x4 bytes: a vtable, 0x10016300, with
// its virtual destructor only; the constructor at 0x100099d0); its name is
// ours. Its code (0x10009a10..0x1000a4d0) is not written yet.

#ifndef __GEOMETRYBUILDER_H__
#define __GEOMETRYBUILDER_H__

#include "ExpScene.h"

class CGeometryBuilder
{
public:
					CGeometryBuilder();
	virtual			~CGeometryBuilder();

	BOOL			Build(CExpScene &scene, BOOL bExportSelected);	// 0x10009a10
};

#endif  // __GEOMETRYBUILDER_H__
