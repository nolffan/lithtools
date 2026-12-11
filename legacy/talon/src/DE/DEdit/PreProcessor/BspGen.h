//------------------------------------------------------------------
//
//	FILE	  : BspGen.h
//
//	PURPOSE	  : Defines the CBspGen class, which makes the BSP of a
//              CPreWorld.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it: what
// talon: Processing (0x004301e0) uses of BspGen.cpp (0x00405d10..0x00408900).
// talon: The file and class names are the 2001 processor's (BspGen.h); the
// talon: 1998 class has no CBspGenOptions: GenerateBspTree takes the
// talon: options as arguments and keeps them in the object. The size, 0x34,
// talon: is from Processing's frame (the object at ebp-0x44, the EH state
// talon: at ebp-0x10) and the highest field (+0x30).

#ifndef __BSPGEN_H__
#define __BSPGEN_H__

	#include "PreprocessorBase.h"


	class CPreWorld;


	class CBspGen
	{
		public:

							CBspGen();		// 0x00407110
							~CBspGen();		// 0x004071a0

			// talon: 0x00407230. The callers (MakeBsp, 0x004301e0, from
			// talon: 0x00430e9b, 0x00431dbc, 0x00431e31) give (pWorld, 1, 0),
			// talon: (pWorld, !g_pGlobs->m_bUnseen, !g_pGlobs->m_bUnseen) and
			// talon: (pWorld, 1, 1), and g_pGlobs->m_nThreads. The names of
			// talon: the two flags are not known yet. The return value is
			// talon: not tested.
			BOOL			GenerateBspTree(CPreWorld *pWorld, BOOL bUnknown_30,
								BOOL bUnknown_0c, DWORD nThreads);

		public:

			CPreWorld		*m_pWorld;		// +0x00 (0x00407296)
			DWORD			m_Unknown_04;	// talon: +0x04, not known yet (GenerateBspTree clears it)
			DWORD			m_Unknown_08;	// talon: +0x08, not known yet (GenerateBspTree clears it)
			BOOL			m_Unknown_0c;	// talon: +0x0c, GenerateBspTree's third argument
			DWORD			m_nThreads;		// +0x10, GenerateBspTree's fourth argument
			DWORD			m_Unknown_14;	// talon: +0x14, not known yet (GenerateBspTree clears it)
			DWORD			m_Unknown_18;	// talon: +0x18, not known yet (the constructor clears it)
			void			*m_pCS;			// +0x1c, a critical section (thd_ 0x00434630); talon: name ours

			// talon: +0x20. The constructor clears it; MakeBsp sets it
			// talon: (0x00430219: 0x0042fac0) before GenerateBspTree.
			void			(*m_ProgressFn)(float fPercent);

			// talon: +0x24. Made with a cache of 5 (0x00406ce0); the
			// talon: element type is not known yet (WorldNode.cpp's global
			// talon: 0x00459da0 has the same type: the same COMDATs).
			CMoArray<void*>	m_Unknown_24;

			BOOL			m_Unknown_30;	// talon: +0x30, GenerateBspTree's second argument
	};

	typedef char TALON_SIZE_CBspGen[sizeof(CBspGen) == 0x34 ? 1 : -1];

#endif  // __BSPGEN_H__
