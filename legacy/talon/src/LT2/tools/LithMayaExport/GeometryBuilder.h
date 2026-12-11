// GeometryBuilder.h -- reads the meshes of the scene (LithMayaExport.mll,
// 1999).
//
// talon: the class is in the image (0x4 bytes: a vtable, 0x10016300, with
// its virtual destructor only; the constructor at 0x100099d0). Its code
// is 0x100099d0..0x1000a4d0. The names of the class and its functions are
// ours.

#ifndef __GEOMETRYBUILDER_H__
#define __GEOMETRYBUILDER_H__

#include <maya/MObject.h>
#include "ExpScene.h"

// talon: abc6.py's NODE_TRIS: the node has triangles (0x10009f0e). model.h
// does not define it.
#ifndef MNODE_TRIS
#define MNODE_TRIS			(1<<1)
#endif

class CGeometryBuilder
{
public:
					CGeometryBuilder();
	virtual			~CGeometryBuilder();

	// Fills the scene: one node for each transform that has a mesh under
	// it. The first one is the scene's root.
	BOOL			Build(CExpScene &scene, BOOL bExportSelected);							// 0x10009a10
	void			BuildNode(CExpNode *pNode, CExpNode *pRoot, MObject node);				// 0x10009b40

	// The mesh's points and triangles.
	BOOL			AddMesh(CExpNode *pNode, MObject transform, MObject mesh);				// 0x10009e50
	BOOL			AddPoints(CExpNode *pNode, MObject transform, MObject mesh);			// 0x1000a150
};

#endif  // __GEOMETRYBUILDER_H__
