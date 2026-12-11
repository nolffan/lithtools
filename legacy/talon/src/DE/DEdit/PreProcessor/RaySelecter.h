//------------------------------------------------------------------
//
//	FILE	  : RaySelecter.h
//
//	PURPOSE	  : Puts the textures of the ED file onto the polies
//              of a processed world.
//
//------------------------------------------------------------------
// talon: what Processing uses of RaySelecter.cpp (TProcessor.exe
// talon: 0x004334c0..0x00433d90). The file name is the 2001 processor's
// talon: (its ReplaceTextures is in RaySelecter.cpp); the header name is
// talon: ours.

#ifndef __RAYSELECTER_H__
#define __RAYSELECTER_H__

	class CEditRegion;
	class CPreWorld;

	// talon: 0x00433990. Returns the number of polies changed ("Replaced
	// talon: %d textures", DoProcessing 0x00431b90). The 2001 name.
	int ReplaceTextures(CEditRegion *pRegion, CPreWorld *pWorld);

#endif  // __RAYSELECTER_H__
