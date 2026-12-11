// AnimationBuilder.h -- reads the animation of the scene (LithMayaExport.mll,
// 1999).
//
// talon: the class name is the image's (its error messages name
// CAnimationBuilder); 0xc bytes: a vtable (0x100162fc, its virtual
// destructor only) and an MDoubleArray of the key times. Its code
// (0x10007d30..0x100099d0) is not written yet.

#ifndef __ANIMATIONBUILDER_H__
#define __ANIMATIONBUILDER_H__

#include <maya/MDoubleArray.h>
#include "ExpScene.h"

class CAnimationBuilder
{
public:
					CAnimationBuilder();
	virtual			~CAnimationBuilder();

	BOOL			Build(CExpScene *pScene, const char *pAnimName, BOOL bExportSelected);	// 0x10007d80

	MDoubleArray	m_KeyTimes;			// 0x04
};

#endif  // __ANIMATIONBUILDER_H__
