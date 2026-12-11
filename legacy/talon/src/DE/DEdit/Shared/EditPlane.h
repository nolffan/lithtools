//------------------------------------------------------------------
//
//	FILE	  : EditPlane.h
//
//	PURPOSE	  : Defines the CEditPlane class.  This is used in
//              CBasePolies and has functions to split them.
//
//	CREATED	  : October 21 1996
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it: 16 bytes,
// talon: no vtable (CBasePoly has it at +4; CEditPoly::CopyAttributes,
// talon: 0x00411360, copies the four DWORDs). EditPlane.cpp is
// talon: 0x00410250..0x00410b30 (the map has it inside "EditObjects"):
// talon: GetPolySide, then the two SplitPoly functions. The globals are
// talon: EditPlane.cpp's (in .data, zero-initialized).

#ifndef __EDITPLANE_H__
#define __EDITPLANE_H__

	#include "EditVert.h"
	#include "..\..\common\GeomRoutines.h"


	class CBasePoly;


	// These are filled in on GetPolySide and used by SplitPoly.
	// talon: 0x00459b30 g_nEditFront, 0x00459b34 g_nEditBack, 0x00459b38
	// talon: g_nEditIntersect (GetPolySide counts front points into the first:
	// talon: 0x00410320). NOLF's processor has the same order (2001 notes).
	extern DWORD		g_nEditIntersect, g_nEditBack, g_nEditFront;
	extern PolySide		g_EditPointSides[MAX_POLYSIDE_POINTS];	// 0x004599a0
	extern CReal		g_EditPointDots[MAX_POLYSIDE_POINTS];	// 0x00459810


	class CEditPlane
	{
		public:

			// talon: 0x00410250. Only EditBrush.cpp calls it.
			PolySide		GetPolySide( CBasePoly *pPoly );

			// talon: 0x004103d0 (ret 0xc). Only EditBrush.cpp calls it.
			void			SplitPoly( CBasePoly *pToSplit, CBasePoly *sides[2], CEditVertArray &verts );

			// talon: 0x00410720 (ret 0x10). EditBrush.cpp calls it (0x0040d3ad).
			void			SplitPoly( CBasePoly *pToSplit, CBasePoly *sides[2], CEditVertArray &verts1, CEditVertArray &verts2 );

			// talon: by value: the copy goes through a 16-byte temporary on the
			// talon: stack (CEditPoly::CopyAttributes, 0x00411368..0x004113aa).
			void			operator = ( CEditPlane other )	{ m_Normal = other.m_Normal; m_Dist = other.m_Dist; }

		public:

			CVector			m_Normal;	// +0x00
			CReal			m_Dist;		// +0x0c
	};

	typedef char TALON_SIZE_CEditPlane[sizeof(CEditPlane) == 0x10 ? 1 : -1];

#endif  // __EDITPLANE_H__
