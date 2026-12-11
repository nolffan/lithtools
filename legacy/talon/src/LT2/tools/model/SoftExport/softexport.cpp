// softexport.cpp -- LithExport.dll's custom effect entry points: init
// exports the current Softimage|3D scene to an .abc file, cleanup does
// nothing (LithExport.cus: CUSTOM_INIT_FUNCTION init,
// CUSTOM_CLEANUP_FUNCTION cleanup).
//
// talon: the file name is not in the image (no assert names it); it is
// the project directory's, and the image's link order puts this object
// between modelallocations.cpp and streamsim.cpp
// (progress/LithExport-nolf_map.md). init is not yet written.

#include "convmodel_soft.h"


// NOLF 0x10050880 (not yet written).
extern "C" _CUS_EXTERN SI_Error init(SAA_CustomContext context)
{
	return 1;
}


// NOLF 0x10051150.
extern "C" _CUS_EXTERN SI_Error cleanup(SAA_CustomContext context)
{
	return SI_SUCCESS;
}
