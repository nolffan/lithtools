//------------------------------------------------------------------
//
//	FILE	  : BspHullMaker.h
//
//	PURPOSE	  : Makes the hulls (the leaves) of a CPreWorld's BSP.
//
//------------------------------------------------------------------
// talon: what Processing (0x00430440) uses of BspHullMaker.cpp
// talon: (0x00408900..0x0040a9b0), as TProcessor.exe (1998-05-31) has it.
// talon: The 1998 file name is from the debug Processor.exe's asserts
// talon: ("BspHullMaker.cpp"); the names are the 2001 processor's
// talon: (BuildHulls.h: CHullInfo, MakeHulls). The 1998 MakeHulls takes
// talon: one more argument: the maximum detail level.

#ifndef __BSPHULLMAKER_H__
#define __BSPHULLMAKER_H__

	#include "PreprocessorBase.h"


	class CPreWorld;


	// talon: 12 bytes (MakeHulls fills it: 0x00409bf2..0x00409c06). The
	// talon: caller does not initialize it.
	class CHullInfo
	{
		public:
			void		(*m_ProgressFn)(float fPercent);	// +0x00
			DWORD		m_nNodesDone;						// +0x04 (set to 0)
			DWORD		m_nNodes;							// +0x08
	};

	typedef char TALON_SIZE_CHullInfo[sizeof(CHullInfo) == 0xc ? 1 : -1];


	// talon: 0x00409ae0. Returns 0 if no error ("Error making hulls."
	// talon: otherwise, 0x0043049c). maxDetail goes to the module's global
	// talon: 0x004597f0; the callers give g_pGlobs->m_MaxVisDetail or 100.
	DWORD MakeHulls(CHullInfo *pInfo, CPreWorld *pWorld,
		void (*ProgressFn)(float fPercent), DWORD maxDetail);

#endif  // __BSPHULLMAKER_H__
