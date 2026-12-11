// LandExport.cpp -- LandExport.dll, the LithTech Softimage|3D terrain
// exporter (a custom effect: LandExport.cus names its init and cleanup).
// init reads the polygon meshes of the current scene through SAA.dll and
// saves them as brushes of a DEdit world (.ed).
//
// talon: the file name is not in the images (a release build has no
// assert text); the link order puts this object between geomroutines.cpp
// and ltengineobjects.cpp (progress/LandExport_map.md). init and the
// functions it calls (AvP2 0x10006760..0x10009070, NOLF
// 0x100064d0..0x10008de0) are not yet written.

#include <SAA.h>


// AvP2 0x10008ce0 (not yet written).
extern "C" _CUS_EXTERN SI_Error init(SAA_CustomContext context)
{
	return 1;
}


// AvP2 0x10009060.
extern "C" _CUS_EXTERN SI_Error cleanup(SAA_CustomContext context)
{
	return SI_SUCCESS;
}
