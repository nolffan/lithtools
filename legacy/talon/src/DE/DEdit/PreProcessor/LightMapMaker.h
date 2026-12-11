//------------------------------------------------------------------
//
//	FILE	  : LightMapMaker.h
//
//	PURPOSE	  : Defines the CLightMapMaker class, which lights the
//              world.
//
//------------------------------------------------------------------
// talon: what Processing (LightWorld, 0x00430350) uses of LightMapMaker.cpp,
// talon: as TProcessor.exe (1998-05-31) has it. The file name is from the
// talon: debug Processor.exe's assert ("LightMapMaker.cpp", dbg 0x0041d926);
// talon: the class and function names are the 2001 processor's
// talon: (LightMapMaker.h), where the 1998 function is clearly the same.
// talon: The class's functions start before the map's LightMapMaker row
// talon: (0x00419f10): the constructor is 0x00419830, and Process
// talon: (0x004199b0) calls 0x0041abb0 on the same object.
// talon:
// talon: The class has no destructor of its own: Processing's COMDAT
// talon: 0x004325e0 destroys m_Unknown_70 (the vector destructor, with
// talon: 0x0041ef30) and m_Unknown_64 (0x0041ea60), as the compiler does.

#ifndef __LIGHTMAPMAKER_H__
#define __LIGHTMAPMAKER_H__

	#include "PreprocessorBase.h"


	class CPreWorld;
	class CEditRegion;


	// talon: the 0x14-byte element of CLightMapMaker::m_Unknown_70. Its
	// talon: constructor (0x0041efc0) makes the array with a cache of 5 and
	// talon: clears +0 and +4; its destructor is 0x0041ef30. The class name
	// talon: and the names are ours; the array's element type is not known
	// talon: yet (its COMDATs are BrushToWorld's 0x00405220, 0x00405250).
	class CLMMUnknown
	{
		public:
							CLMMUnknown() : m_Unknown_08(5)	{ m_Unknown_00 = 0; m_Unknown_04 = 0; }

			DWORD			m_Unknown_00;	// +0x00
			DWORD			m_Unknown_04;	// +0x04
			CMoArray<void*>	m_Unknown_08;	// +0x08
	};

	typedef char TALON_SIZE_CLMMUnknown[sizeof(CLMMUnknown) == 0x14 ? 1 : -1];


	class CLightMapMaker
	{
		public:

								CLightMapMaker();		// 0x00419830

			// talon: 0x004198f0. LightWorld gives (pRegion, pPreWorld,
			// talon: !g_pGlobs->m_bUnderSample, &g_pGlobs->m_AmbientLight,
			// talon: g_pGlobs->m_bClipLight, 0x0042fae0). Always returns
			// talon: TRUE. The names of the third argument and of +0x50,
			// talon: +0x58 are ours: with it, both doubles are -8.0, else 0.0.
			BOOL				Init(CEditRegion *pRegion, CPreWorld *pWorld,
									BOOL bFullSample, CVector *pAmbientLight,
									BOOL bClipLight, void (*ProgressFn)(float fPercent));

			void				Term();					// 0x00419970
			BOOL				Process();				// 0x004199b0; talon: the return value is not tested

		public:

			CPreWorld			*m_pWorld;				// +0x00 (Process reads m_pWorld->m_RootNode, 0x00419a04)
			CEditRegion			*m_pRegion;				// +0x04; talon: name ours
			void				(*m_ProgressFn)(float fPercent);	// +0x08 (Term clears it)
			CVector				m_AmbientLight;			// +0x0c (three DWORDs copied, 0x00419933)
			BOOL				m_bClipLight;			// +0x18
			DWORD				m_Unknown_1c[13];		// talon: +0x1c..+0x4f, not known yet
			double				m_Unknown_50;			// talon: +0x50, -8.0 or 0.0 (Init)
			double				m_Unknown_58;			// talon: +0x58, -8.0 or 0.0 (Init)
			BOOL				m_bFullSample;			// +0x60 (Init's third argument); talon: name ours
			CMoArray<void*>		m_Unknown_64;			// talon: +0x64, cache 5 (0x0041e940); element type not known yet
			CLMMUnknown			m_Unknown_70[2];		// talon: +0x70 (the vector constructor 0x0043ba30, 2 x 0x14)

			// talon: the size is not known yet: at least 0x98, and the
			// talon: object is at ebp-0xc0 in LightWorld's frame (0xcc bytes).
	};

#endif  // __LIGHTMAPMAKER_H__
