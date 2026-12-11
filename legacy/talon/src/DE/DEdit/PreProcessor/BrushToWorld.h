//------------------------------------------------------------------
//
//	FILE	  : BrushToWorld.h
//
//	PURPOSE	  : Defines the class that converts a brush list (CEditRegion)
//              to a nonintersecting polygon list (CPreWorld).
//
//	CREATED	  : February 5, 1997
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------
// talon: the 1998 file, as TProcessor.exe (1998-05-31) has it. The file
// talon: name and the names are the 2001 processor's
// talon: (src/LT2/tools/PreProcessorNOLF/BrushToWorld.h). BrushToWorld.cpp
// talon: is 0x004039b0..0x00405cd0; PreBrush (MakeTempBrush, 0x00420a20)
// talon: makes the TempBrushes.

#ifndef __BRUSH_TO_WORLD_H__
	#define __BRUSH_TO_WORLD_H__

	#include "EditPoly.h"
	#include "PreWorld.h"
	#include "PrePoly.h"
	#include "PrePlane.h"
	#include "PreSurface.h"


	// talon: 0xa0 bytes: CreatePoly (0x00404160) gets 0x28 bytes for each
	// talon: vertex over 3. The constructor (0x00405ba0) and the destructor
	// talon: (0x00405b30) are the implicit ones: they only write the
	// talon: vtable of m_BasePoly (+0x18).
	class TempPoly : public CGLLNode
	{
		public:

			// talon: inline and not virtual: SplitPoly copies only
			// talon: m_pSurface (+0x10), with no call (0x0040457d).
			void CopySplitAttributes(TempPoly *pPoly)
			{
				m_pSurface = pPoly->m_pSurface;
			}

			CPreSurface*		GetSurface()	{ return m_pSurface; }
			CPrePlane*			GetPlane()		{ return GetSurface()->m_pPlane; }
			PVector&			Normal()		{ return GetPlane()->m_Normal; }

		public:

			// talon: +0x08. ClipPoly copies it into both halves of a split
			// talon: (0x00403e19). Not known yet.
			DWORD				m_Unknown_08;
			DWORD				m_Unknown_0c;	// talon: +0x0c, not known yet

			CPreSurface			*m_pSurface;	// +0x10

			//this must come last
			BASEPOLY_MEMBER()					// +0x18
	};

	typedef char TALON_SIZE_TempPoly[sizeof(TempPoly) == 0xa0 ? 1 : -1];


	// A node of a brush's plane chain: a poly behind m_pPlane goes on to
	// m_Sides[BackSide] (the next plane), one in front is outside the brush.
	// The chain ends in TEMPNODE_OUT; a poly that gets there is inside.
	struct TempNode
	{
		CPrePlane			*m_pPlane;
		TempNode			*m_Sides[2];
	};

	#define TEMPNODE_IN		((TempNode*)-1)
	#define TEMPNODE_OUT	((TempNode*)-2)


	// talon: 0x60 bytes with one node: MakeTempBrush mallocs 0x60 + 12 *
	// talon: (nNodes-1) (0x00420f66). BuildBrushTree (0x00403c30) reads the
	// talon: nodes from +0x50.
	struct TempBrush
	{
		// Index into the brush array.
		WORD					m_Index;			// +0x00

		// The brushes this one intersects (they point into one shared array).
		TempBrush				**m_Intersecters;	// +0x04
		WORD					m_nIntersecters;	// +0x08

		CGLinkedList<TempPoly*>	m_Polies;			// +0x0c

		// Bounding box (grown by 1).
		PVector					m_Min, m_Max;		// +0x18, +0x30

		TempNode				*m_pTree;			// +0x48

		// One node per poly, allocated with the brush.
		WORD					m_nNodes;			// +0x4c
		TempNode				m_Nodes[1];			// +0x50
	};

	typedef char TALON_SIZE_TempBrush[sizeof(TempBrush) == 0x60 ? 1 : -1];


	// ----------------------------------------------------------------------- //
	// Functions.
	// ----------------------------------------------------------------------- //

	// Makes the TempBrush for a brush (PreBrush, 0x00420a20).
	TempBrush* MakeTempBrush(CEditBrush *pBrush);

	// talon: 0x00404f20. Processing calls it. It returns TRUE.
	BOOL BrushToWorld(
		CMoArray<CEditBrush*> &brushes,
		CPreWorld *pOut,
		void (*ProgressCB)(float fPercent));


#endif  // __BRUSH_TO_WORLD_H__
