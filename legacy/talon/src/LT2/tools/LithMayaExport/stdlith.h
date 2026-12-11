// stdlith.h -- StdLith, as LithMayaExport.mll (1999-02) uses it.
//
// talon: the image links two StdLith objects, abstractio.obj and
// fileio.obj (0x1000a680..0x1000a930), and the 2001 sources of these two
// compile to its bytes (Lib_StdLith, the Soft build). Its CMoArray is
// older than the 2001 one (dynarray.h here tells how). So this header
// takes the 2001 files that the image's code agrees with from
// lithshared/stdlithNOLF, and the 1999 dynarray.h from this directory.
// The 2001 stdlith.h is not included: its other headers (genlist.h,
// compressedio.h, memoryio.h, stringholder.h, copy_lists.h) are written
// for the 2001 CMoArray. The two StdLith objects do not use CMoArray, so
// they and the 1999 CMoArray do not conflict.
//
// The 1999 DynArray.h belongs in the 1998 StdLith tree (src/StdLith, that
// is F:\Proj\StdLith) when that tree is brought back to 1998: TProcessor
// (1998) has the same CMoArray. Until then it is here, so that the 2001
// headers that src/StdLith still has keep compiling for TProcessor.

#ifndef __STDLITH_H__
	#define __STDLITH_H__

	#include "../../lithshared/stdlithNOLF/stdlithdefs.h"
	#include "../../lithshared/stdlithNOLF/lithexception.h"
	#include "../../lithshared/stdlithNOLF/memory.h"
	#include "dynarray.h"
	#include "../../lithshared/stdlithNOLF/abstractio.h"
	#include "../../lithshared/stdlithNOLF/fileio.h"

#endif  // __STDLITH_H__
