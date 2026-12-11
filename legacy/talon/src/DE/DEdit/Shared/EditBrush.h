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


	// talon: the 1998 box, as Build 69's BoundingBox.h has it, but its
	// talon: constructor sets both corners to a zero vector (CEditBrush's two
	// talon: constructors, 0x0040b621, 0x0040b79e: after m_Points, before
	// talon: their bodies). The 1998 file of this class is not known.
	class CBoundingBox
	{
		public:

							CBoundingBox()			{ m_Min = m_Max = CVector(0.0f, 0.0f, 0.0f); }

			void			Init( CVector &start )	{ m_Min = m_Max = start; }
			void			Extend( CVector &extendBy );

			// talon: as Build 69's (BoundingBox.h); inline in
			// talon: CEditRegion::GetBoxIntersectBrushes (0x00414841..0x004148c9).
			BOOL			Intersects( const CBoundingBox &other ) const;

		public:

			CVector			m_Min, m_Max;
	};

	inline BOOL CBoundingBox::Intersects( const CBoundingBox &other ) const
	{
		if( (m_Min.x > other.m_Max.x) ||
			(m_Min.y > other.m_Max.y) ||
			(m_Min.z > other.m_Max.z) ||

			(m_Max.x < other.m_Min.x) ||
			(m_Max.y < other.m_Min.y) ||
			(m_Max.z < other.m_Min.z) )
			return FALSE;

		return TRUE;
	}


	inline void CBoundingBox::Extend( CVector &extendBy )
	{
		if( extendBy.x < m_Min.x )	m_Min.x = extendBy.x;
		if( extendBy.y < m_Min.y )	m_Min.y = extendBy.y;
		if( extendBy.z < m_Min.z )	m_Min.z = extendBy.z;

		if( extendBy.x > m_Max.x )	m_Max.x = extendBy.x;
		if( extendBy.y > m_Max.y )	m_Max.y = extendBy.y;
		if( extendBy.z > m_Max.z )	m_Max.z = extendBy.z;
	}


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
			// talon: (0x00412600).
			BOOL					LoadTBW( CAbstractIO &file, CStringHolder *pStringHolder, DWORD unused );

			// talon: 0x0040bbf0 (ret 8). Only EditRegion calls it
			// talon: (0x004129a0). With bTextureInfo, each poly is saved as
			// talon: its texture info and its triangles.
			void					SaveTBW( CAbstractIO &file, BOOL bTextureInfo );

			void					Scale( CReal scale );				// 0x0040be70 (no caller). talon: name ours
			BOOL					IsConcave();						// 0x0040c110 (no caller). talon: name ours

			void					CopyEditBrush( CEditBrush *pBrush );	// 0x0040c210

			// talon: these return 0xFFFF where 2001 returns BAD_INDEX.
			WORD					FindPolyWithEdge( WORD iStart, WORD v1, WORD v2 );	// 0x0040c340
			WORD					FindPolyWithPoints( WORD index1, WORD index2 );		// 0x0040c400
			BOOL					FindPoliesWithEdge( WORD v1, WORD v2, CEditPoly* &pPoly1, CEditPoly* &pPoly2, DWORD &nContaining );	// 0x0040c480
			WORD					FindClosestVert( CVector &vec );	// 0x0040c5e0

			void					RemovePolyVerts( CMoWordArray &indices, CMoArray<CEditPoly*> &exclude, CMoArray<CEditPoly*> &changedPolies );	// 0x0040c6b0
			void					RemoveVertex( WORD iVert );			// 0x0040c7b0
			void					RemoveUnusedVerts();				// 0x0040c810
			void					RemoveExtraEdges( CReal normalThresh, CReal distThresh );	// 0x0040c980
			void					ChangeVertexReferences( WORD from, WORD to );	// 0x0040cb00

			void					UpdatePlanes();						// 0x0040cba0
			void					UpdateTriangles();					// 0x0040cbd0. talon: name ours
			void					SetupBaseTextureSpace();			// 0x0040cc00. talon: name ours

			CEditPoly*				JoinPolygons( CEditPoly *pPoly1, CEditPoly *pPoly2, WORD v1, WORD v2 );	// 0x0040cc30

			// talon: 0x0040cee0. Callers: EditBrush, EditRegion
			// talon: (0x00414700), PreBrush (0x00420a20).
			void					UpdateBoundingInfo();


		public:

			// talon: the BSP code (0x0040d010..0x0040e750). The names are
			// talon: ours but MakeCap's (Build 69). The tree's nodes are
			// talon: CEditPolys (EditPoly.h: their children).
			BOOL					CarveBrush( CEditBrush *pToSplit, CEditBrush *pCutter, CMoArray<CEditBrush*> &outside );	// 0x0040d010 (no caller)
			void					SplitBrushOnTree( CEditPoly *pRoot, CEditBrush *pToSplit, CMoArray<CEditBrush*> *lists[2] );	// 0x0040d140
			CEditPoly*				MakeCap( CEditPoly *pCapBase, CEditBrush *pChopper, CEditBrush *pCapBrush );	// 0x0040d5f0
			CEditBrush*				SplitBrushPolies( CEditBrush *pSrc, CEditBrush *pCutter, BOOL bKeep[2], DWORD startIndex[2] );	// 0x0040de30 (no caller)
			void					SplitPolyList( CEditPoly *pRoot, CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> outSides[2] );	// 0x0040dfc0
			CEditBrush*				MakeBspBrush();						// 0x0040e240 (no caller)
			CEditPoly*				BuildBsp( CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> &nodes );	// 0x0040e370
			CEditPoly*				ChooseRoot( CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> sides[2] );	// 0x0040e560


		public:

			// talon: +0x00..+0x93: CWorldNode.
			CMoArray<CEditPoly*>	m_Polies;		// +0x94 (constructed with (0, 5), 0x0040e750; cache 15)
			CEditVertArray			m_Points;		// +0xa0 (constructed with (0, 5), 0x0040eb60; cache 15)
			CBoundingBox			m_BoundingBox;	// +0xac: the minimum, +0xb8: the maximum (UpdateBoundingInfo)
			DWORD					m_Unknown_c4;	// talon: +0xc4, not known yet (2001 has m_RegionBrushIndex near here)
			BYTE					m_R, m_G, m_B;	// +0xc8..+0xca: 255 in the ctor; loaded first. talon: names ours
			BYTE					m_Pad_cb;		// talon: +0xcb, padding
			CEditPoly				*m_pBspTree;	// +0xcc: 0 in the ctor; MakeBspBrush (0x0040e240) builds it. talon: name ours
			DWORD					m_Unknown_d0;	// talon: +0xd0, 1 in the ctor; not known yet
	};

	typedef char TALON_SIZE_CEditBrush[sizeof(CEditBrush) == 0xd4 ? 1 : -1];

#endif  // __EDITBRUSH_H__
