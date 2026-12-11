//------------------------------------------------------------------
//
//	FILE	  : gettextureflags.h
//
//	PURPOSE	  : Gets the texture flags of the world's surfaces.
//
//------------------------------------------------------------------
// talon: what Processing uses of gettextureflags.cpp (TProcessor.exe
// talon: 0x00416410..0x00416860). The names are the 2001 processor's
// talon: (gettextureflags.h); 1998 takes a CPreWorld. DoProcessing
// talon: (0x00431baf, 0x00431ebe) does not use the return value; its
// talon: type is the 2001 one.

#ifndef __GETTEXTUREFLAGS_H__
#define __GETTEXTUREFLAGS_H__

	class CPreWorld;

	// talon: 0x00416450 ("Imported %d texture flags").
	DWORD GetTextureFlags(CPreWorld *pWorld);

#endif  // __GETTEXTUREFLAGS_H__
