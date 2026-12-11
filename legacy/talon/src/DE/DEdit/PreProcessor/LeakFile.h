//------------------------------------------------------------------
//
//	FILE	  : LeakFile.h
//
//	PURPOSE	  : Makes the leak file.
//
//------------------------------------------------------------------
// talon: what Processing uses of LeakFile.cpp (TProcessor.exe
// talon: 0x00418730..0x004191e0). The function name is the 2001
// talon: processor's (LeakFile.cpp); the header name is ours.
// talon: DoProcessing (0x00431e78) does not use the return value; its
// talon: type is the 2001 one.

#ifndef __LEAKFILE_H__
#define __LEAKFILE_H__

	class CPreWorld;

	// talon: 0x004189d0 ("Creating leak file %s").
	BOOL MakeLeakFile(CPreWorld *pWorld, const char *pFilename);

#endif  // __LEAKFILE_H__
