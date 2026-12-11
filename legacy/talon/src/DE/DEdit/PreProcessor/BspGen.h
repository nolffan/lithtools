//------------------------------------------------------------------
//
//	FILE	  : BspGen.h
//
//	PURPOSE	  : Defines the CBspGen class, which makes the BSP of a
//              CPreWorld.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it: what
// talon: Processing (0x004301e0) uses of BspGen.cpp (0x00405cd0..0x00408900).
// talon: The file and class names are the 2001 processor's (BspGen.h); the
// talon: 1998 class has no CBspGenOptions: GenerateBspTree takes the
// talon: options as arguments and keeps them in the object. The size, 0x34,
// talon: is from Processing's frame (the object at ebp-0x44, the EH state
// talon: at ebp-0x10) and the highest field (+0x30).

#ifndef __BSPGEN_H__
#define __BSPGEN_H__

	#include "PreprocessorBase.h"
	#include "MultiLinkList.h"
	#include "FindWorldModel.h"		// talon: MAX_SURFACE_DETAIL_LEVEL


	class CPreWorld;
	class CPrePoly;
	class CNode;


	// talon: the polies that the BSP is made from, in one list for each
	// talon: detail level (the surface's m_bDetail, +0xac). 0x334 bytes (the
	// talon: `new` in RecurseOnList, 0x00407d6c). The constructor (0x00407020)
	// talon: and AddTail (0x004070b0) are COMDATs; the destructor
	// talon: (0x00408830) only destroys the lists. The 2001 class of the
	// talon: same use has the same name; the member names are ours.
	class CPolyList
	{
		public:

							CPolyList()
							{
								m_MinDetail = MAX_SURFACE_DETAIL_LEVEL;
								m_nPolies = m_MaxDetail = 0;
							}

			void			AddTail(CPrePoly *pPoly);

		public:

			CMultiLinkList<CPrePoly*>	m_PolyLists[MAX_SURFACE_DETAIL_LEVEL+1];	// +0x000
			DWORD			m_MinDetail;	// +0x328
			DWORD			m_MaxDetail;	// +0x32c
			DWORD			m_nPolies;		// +0x330
	};

	typedef char TALON_SIZE_CPolyList[sizeof(CPolyList) == 0x334 ? 1 : -1];


	class CBspGen
	{
		public:

							CBspGen();		// 0x00407110
							~CBspGen();		// 0x004071a0

			// talon: 0x00407230 (ret 0x10). The callers (MakeBsp, 0x004301e0,
			// talon: from 0x00430e9b, 0x00431dbc, 0x00431e31) give (pWorld, 1, 0),
			// talon: (pWorld, !g_pGlobs->m_bUnseen, !g_pGlobs->m_bUnseen) and
			// talon: (pWorld, 1, 1), and g_pGlobs->m_nThreads. It returns
			// talon: nothing (no write to eax before the returns, 0x004073df,
			// talon: 0x00407410).
			void			GenerateBspTree(CPreWorld *pWorld, BOOL bMinimizePolies,
								BOOL bHullMakers, DWORD nThreads);

			// talon: the other functions, in the image's order.
			BOOL			MinimizeNodePolySize(CNode *pNode, CReal maxX, CReal maxY);	// 0x00407430
			void			RecurseOnList(CPolyList &polies, CNode **pRootNode);		// 0x00407d60
			void			ThreadedRecurseOnList(CPolyList &polies, CNode **pRootNode);	// 0x00407ec0
			CPrePoly*		GetBestSplit(CPolyList &polies);							// 0x00407f40
			void			SplitPolyArray(CPolyList &polies, CPrePoly *pSplitOn, CPolyList *sideArrays[2]);	// 0x004082a0
			void			SplitPoly(CPrePoly *pSplitOn, CPrePoly *pToSplit, CPolyList *sideArrays[2]);		// 0x00408380
			void			DoPreProcessing();		// 0x00408560
			BOOL			DoPostProcessing();		// 0x00408570

		public:

			CPreWorld		*m_pWorld;				// +0x00 (0x00407296)
			DWORD			m_nPolySplits;			// +0x04: SplitPoly counts its splits (0x004083d1). The 2001 name
			DWORD			m_nSplitPolyArrayCalls;	// +0x08: SplitPolyArray counts its calls (0x004082a9). The 2001 name

			// talon: +0x0c, GenerateBspTree's third argument: DoPostProcessing
			// talon: filters the hull makers into the tree when it is set
			// talon: (0x00408760). Name ours.
			BOOL			m_bHullMakers;

			DWORD			m_nThreads;				// +0x10, GenerateBspTree's fourth argument
			DWORD			m_nThreadsBeingUsed;	// +0x14 (0x00407ee0, 0x00405cf9). The 2001 name
			DWORD			m_Unknown_18;	// talon: +0x18, not known yet (the constructor clears it)
			void			*m_pCS;			// +0x1c, a critical section (thd_ 0x00434630); talon: name ours (2001: m_AppendCS)

			// talon: +0x20. The constructor clears it; MakeBsp sets it
			// talon: (0x00430219: 0x0042fac0) before GenerateBspTree.
			// talon: SplitPolyArray gives it this and the part done
			// talon: (0x004082c9..0x004082e2), as in 2001.
			void			(*m_ProgressFn)(CBspGen *pBspGen, float fPercent);

			// talon: +0x24. Made with a cache of 5 (0x00406ce0); the
			// talon: element type is not known yet (WorldNode.cpp's global
			// talon: 0x00459da0 has the same type: the same COMDATs).
			// talon: BspGen.cpp does not use it.
			CMoArray<void*>	m_Unknown_24;

			// talon: +0x30, GenerateBspTree's second argument: DoPostProcessing
			// talon: splits the polies to the light map size when it is set
			// talon: (0x00408643). Name ours (2001: m_bMinimizePolies, an
			// talon: option of the same use).
			BOOL			m_bMinimizePolies;
	};

	typedef char TALON_SIZE_CBspGen[sizeof(CBspGen) == 0x34 ? 1 : -1];

#endif  // __BSPGEN_H__
