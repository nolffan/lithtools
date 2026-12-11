//------------------------------------------------------------------
//
//	FILE	  : VisListBuilder.h
//
//	PURPOSE	  : Makes the PVS (the visibility lists of the leaves).
//
//------------------------------------------------------------------
// talon: what Processing uses of VisListBuilder.cpp (0x00434900..,
// talon: before WorldNode.cpp), as TProcessor.exe (1998-05-31) has it.
// talon: The 1998 file name is from the debug Processor.exe's asserts
// talon: ("VisListBuilder.cpp", dbg 0x0043a7d5..0x0043bdf5); the header
// talon: name is ours. PVSInfo's name and field names are the 2001
// talon: processor's (VisLeaves.h): the 1998 struct has one field fewer
// talon: between +0x10 and +0x1c and no zone list, thus most fields are
// talon: 4 bytes lower than in 2001.

#ifndef __VISLISTBUILDER_H__
#define __VISLISTBUILDER_H__

	#include "PreprocessorBase.h"


	class CPreWorld;
	class CPreLeaf;
	class CPrePortal;


	// talon: 0x5c bytes: Processing (0x004304b0) clears 0x17 DWORDs of it
	// talon: after the constructor (the COMDAT 0x00432760, which makes the
	// talon: two arrays; the destructor is 0x004326a0), then sets the
	// talon: fields that it gives. MakePVS (0x00436790) keeps a pointer to
	// talon: it in 0x00459d90 (the 2001 g_pPVSInfo).
	struct PVSInfo
	{
		DWORD					m_iCurLeaf;			// +0x00
		DWORD					m_iFirstLeaf;		// +0x04
		DWORD					m_iEndLeaf;			// +0x08: 0 (with m_iFirstLeaf 0) for all (0x004367c4)
		BOOL					m_bFast;			// +0x0c: g_pGlobs->m_bFast (0x00430531)
		void					(*m_ProgressFn)(float fPercent);	// +0x10: 0x0042fb00 (0x0043051f)
		BOOL					m_Unknown_14;		// talon: +0x14: set, MakePVS empties each leaf's m_Unknown_00 after (0x00436915); Processing leaves it 0 (2001: m_Unknown_18)
		void					(*m_Unknown_18)(DWORD iFrom, DWORD iTo);	// talon: +0x18: told the leaves done so far (0x004368e4); Processing leaves it 0 (2001: m_Unknown_1c)
		CPreWorld				*m_pWorld;			// +0x1c (0x0043051c)
		DWORD					m_nThreads;			// +0x20: clamped to 1..10 (0x0043679b)
		DWORD					m_nThreadsDone;		// +0x24 (2001 order)
		DWORD					m_nLeavesDone;		// +0x28 (0x004367ee: set to 0)
		DWORD					m_nLeavesToDo;		// +0x2c (0x00436802: m_iEndLeaf - m_iFirstLeaf)
		DWORD					m_nPortals;			// +0x30 (2001 order)
		CMoArray<CPrePortal*>	m_Portals;			// +0x34 (the COMDAT 0x00421a30, as CPreLeaf's arrays)
		DWORD					m_nVisBytes;		// +0x40 (2001 order)
		DWORD					m_nVisDWords;		// +0x44 (2001 order)
		DWORD					m_nPortalBytes;		// +0x48 (2001 order)
		BYTE					*m_pCurVis;			// +0x4c (2001 order)
		CMoArray<BYTE>			m_PortalVis;		// +0x50 (the COMDAT 0x00405100); talon: the element type is the 2001 one
	};

	typedef char TALON_SIZE_PVSInfo[sizeof(PVSInfo) == 0x5c ? 1 : -1];


	// talon: 0x00436790. Returns 0 if no error ("Error making PVS."
	// talon: otherwise, 0x00430556). The name is the 2001 one.
	DWORD MakePVS(PVSInfo *pInfo);


	// talon: the object that removes the polies no leaf can see. Processing
	// talon: (0x004305d0) keeps it on the stack (4 bytes, no fields seen)
	// talon: and calls one function. The class and function names are ours.
	class CUnseenPolyRemover
	{
		public:
			// talon: 0x00434900. Returns the number of polies removed
			// talon: (g_pGlobs->m_nPoliesRemoved). It calls 0x00434950 and
			// talon: 0x00434a50 with the world.
			DWORD				RemoveUnseenPolies(CPreWorld *pWorld);

			// talon: the helpers (names ours, as the 2001 processor's).
			void				MarkInsideLeaves(CPreWorld *pWorld);	// 0x00434950
			void				MarkLeaf_R(CPreLeaf *pLeaf);			// 0x004349f0
			DWORD				RemovePolies(CPreWorld *pWorld);		// 0x00434a50
	};

#endif  // __VISLISTBUILDER_H__
