// AnimationBuilder.h -- reads the animation of the scene (LithMayaExport.mll,
// 1999).
//
// talon: the class name is the image's (its error messages name
// CAnimationBuilder); 0xc bytes: a vtable (0x100162fc, its virtual
// destructor only) and an MDoubleArray of the key times. Its code is
// 0x10007d30..0x100099d0. The names of its functions, except Build and
// IsMeshDeformation (AbcTranslator.h), are ours.

#ifndef __ANIMATIONBUILDER_H__
#define __ANIMATIONBUILDER_H__

#include <maya/MDoubleArray.h>
#include <maya/MObject.h>
#include <maya/MString.h>
#include <maya/MStatus.h>
#include "ExpScene.h"

class CAnimationBuilder
{
public:
					CAnimationBuilder();
	virtual			~CAnimationBuilder();

	// Adds an animation called pAnimName to the scene: a key at each key
	// time of the transforms' curves. The geometry builder made the
	// scene's nodes.
	BOOL			Build(CExpScene *pScene, const char *pAnimName, BOOL bExportSelected);	// 0x10007d80

	// Makes the animation's nodes: one for each transform that has a mesh.
	BOOL			BuildAnimNodes(CExpScene *pScene, BOOL bExportSelected);		// 0x10007f60
	void			BuildAnimNode(CExpNode *pNode, CExpNode *pRoot,
						CExpAnimNode *pAnimNode, CExpAnimNode *pAnimRoot, MObject node);	// 0x10008090

	// Adds a key (the scene at the current time) to the last animation.
	BOOL			AddKeyFrame(CExpScene *pScene, BOOL bExportSelected);			// 0x10008320
	void			AddNodeKeyFrame(CExpNode *pNode, CExpNode *pRoot,
						CExpAnimNode *pAnimNode, CExpAnimNode *pAnimRoot, MObject node);	// 0x10008440
	BOOL			AddTransform(CExpNode *pNode, CExpAnimNode *pAnimNode, MObject node);	// 0x10008690
	BOOL			AddDeformation(CExpNode *pNode, CExpAnimNode *pAnimNode, MObject mesh);	// 0x10008b10

	// Gets the times (ms) of the keys of the transforms' translate and
	// rotate curves, in order, with no time two times.
	BOOL			GetKeyTimes(MDoubleArray *pTimes, BOOL bExportSelected);		// 0x10008ed0
	void			AddCurveKeyTimes(MObject node, MString attrName, MDoubleArray *pTimes);	// 0x10009170
	void			AddKeyTimes(MObject curve, MDoubleArray *pTimes);				// 0x10009250
	MObject			FindAnimCurve(MObject node, MString attrName, MStatus *pStatus);	// 0x10009410

	MDoubleArray	m_KeyTimes;			// 0x04
};

#endif  // __ANIMATIONBUILDER_H__
