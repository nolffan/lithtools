//------------------------------------------------------------------
//
//	FILE	  : EditBrush.h
//
//	PURPOSE	  : Defines the CEditBrush class.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it: 0xd4 bytes
// talon: (AllocateSameKind, 0x0040f250, does new(0xd4)). It is a CWorldNode
// talon: (0x94 bytes). Its vtable is 0x00455110: the scalar deleting
// talon: destructor 0x0040f2b0, Term 0x0040b950, AllocateSameKind
// talon: 0x0040f250, DoCopy 0x0040b990 (CWorldNode's: 0x004553c0).
// talon: EditBrush.cpp starts at 0x0040b3a0 (two DeleteAndClearArray
// talon: instances and two CMoArray<WORD> functions first), not at the
// talon: map's place; the COMDATs at 0x0040e750..0x0040f3a0 follow it.
// talon:
// talon: The splitting and BSP functions (0x0040c810, 0x0040d140,
// talon: 0x0040d5f0, 0x0040dfc0, 0x0040e230, 0x0040e370, 0x0040e560) are
// talon: only partly read. Their declarations below are ours where the
// talon: comment says so.

#ifndef __EDITBRUSH_H__
#define __EDITBRUSH_H__

	#include "EditVert.h"
	#include "EditPlane.h"
	#include "WorldNode.h"


	class CEditPoly;			// talon: BasePoly.h includes this file, as in 2001
	class CAbstractIO;
	class CStringHolder;
	class CEditBrushNode;		// talon: name ours: the BSP tree at +0xcc


	class CEditBrush : public CWorldNode
	{
		public:

			CEditBrush();								// 0x0040b580 (EH 0x0040b6f0)
			CEditBrush( CEditBrush &copyFrom );			// 0x0040b700 (no caller): CopyEditBrush
			virtual ~CEditBrush();						// 0x0040b850 (??_G 0x0040f2b0)

			virtual void			Term();								// 0x0040b950
			virtual CWorldNode*		AllocateSameKind()	{ return new CEditBrush; }	// 0x0040f250 (COMDAT)
			virtual void			DoCopy( CWorldNode *pOther );		// 0x0040b990: CopyEditBrush, then CWorldNode::DoCopy


		public:

			// talon: 0x0040b9c0 (ret 0xc). Only EditRegion calls it
			// talon: (0x00412600). It reads the colour bytes +0xc8..+0xca, the
			// talon: point count and points (12 bytes each), then the poly
			// talon: count, and for each poly new(0x84), CEditPoly(this) and
			// talon: LoadEditPolyTBW(file, pStringHolder, unused).
			BOOL					LoadTBW( CAbstractIO &file, CStringHolder *pStringHolder, DWORD unused );

			// talon: 0x0040bbf0 (ret 8). Only EditRegion calls it (0x004129a0).
			// talon: It calls UpdatePlane, UpdateTriangles and UpdateBoundingInfo.
			// talon: The second argument is not known yet.
			void					SaveTBW( CAbstractIO &file, DWORD unknown );

			// talon: 0x0040c210 (ret 4). Callers: EditBrush, EditRegion
			// talon: (0x00414570).
			BOOL					CopyEditBrush( CEditBrush *pBrush );

			// talon: 0x0040c7b0 (ret 4): CEditPoly::DecrementPoints on each poly.
			void					RemoveVertex( WORD iVert );

			// talon: 0x0040cc00 (no ret imm): SetupBaseTextureSpace on each
			// talon: poly. Name ours.
			void					SetupBaseTextureSpace();

			// talon: 0x0040cbd0: UpdateTriangles on each poly. Name ours.
			void					UpdateTriangles();

			// talon: 0x0040cee0. Callers: EditBrush (0x0040bbf0), EditRegion
			// talon: (0x00414700), PreBrush (0x00420a20). It sets +0xac and
			// talon: +0xb8 from the first point and extends them with the others.
			void					UpdateBoundingInfo();

			// talon: 0x0040c810 (thiscall, no ret imm). Callers: EditBrush
			// talon: (0x0040d4d1, 0x0040df5d, 0x0040e230), EditRegion
			// talon: (0x00414544). It makes a CMoArray<WORD> (0, 5) and works on
			// talon: m_Points. Name ours (2001 has RemoveUnusedVerts).
			void					RemoveUnusedVerts();


		public:

			// talon: +0x00..+0x93: CWorldNode.
			CMoArray<CEditPoly*>	m_Polies;		// +0x94 (constructed with (0, 5), 0x0040e750; cache 15)
			CEditVertArray			m_Points;		// +0xa0 (constructed with (0, 5), 0x0040eb60; cache 15)
			CVector					m_BoundingMin;	// +0xac: talon: name ours (UpdateBoundingInfo)
			CVector					m_BoundingMax;	// +0xb8: talon: name ours
			DWORD					m_Unknown_c4;	// talon: +0xc4, not known yet (2001 has m_RegionBrushIndex near here)
			BYTE					m_R, m_G, m_B;	// +0xc8..+0xca: 255 in the ctor; loaded first. talon: names ours
			BYTE					m_Pad_cb;		// talon: +0xcb, padding
			CEditBrushNode			*m_pBspTree;	// +0xcc: 0 in the ctor; 0x0040e230 builds it with 0x0040e370. talon: name ours
			DWORD					m_Unknown_d0;	// talon: +0xd0, 1 in the ctor; not known yet
	};

	typedef char TALON_SIZE_CEditBrush[sizeof(CEditBrush) == 0xd4 ? 1 : -1];

#endif  // __EDITBRUSH_H__
