// AnimationBuilder.cpp -- reads the animation of the scene: the key times
// of the transforms' translate and rotate curves, and each node's transform
// at each key (LithMayaExport.mll, 1999).
//
// talon: written from the image (progress/LithMayaExport_map.md), from
// 0x10007d30. Build is a stand-in: the code at 0x10007d80..0x100099d0 is
// not written yet.

#include "AbcTranslator.h"


// 0x10007d30
CAnimationBuilder::CAnimationBuilder()
{
}


// 0x10007d70
CAnimationBuilder::~CAnimationBuilder()
{
}


// 0x10007d80: STAND-IN.
BOOL CAnimationBuilder::Build(CExpScene *pScene, const char *pAnimName, BOOL bExportSelected)
{
	return FALSE;
}
