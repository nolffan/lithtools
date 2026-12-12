//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditBrush.h
//
//	PURPOSE	  : Defines the CEditBrush class.
//
//	CREATED	  : November 12 1996
//
//
//------------------------------------------------------------------

#ifndef __EDITBRUSH_H__
#define __EDITBRUSH_H__


	// Includes....
	#include "editvert.h"
	#include "boundingbox.h"
	#include "editplane.h"
	#include "worldnode.h"
	#include "boundingsphere.h"
	

	// Defines....
	class CEditPoly;
	class CEditRegion;
	class CLTANode;
	class CLTAFile;


	// Different flags for the brushes
	enum EBrushFlags
	{
		BRUSHFLAG_VISIBLE			= (NODEFLAG_USER << 0)
	};

	// EditBrush stuff.
	// talon: the 2001 class. Its vtable (0x4747c8): the scalar deleting
	// destructor (0x40d870), Term (0x40d960), AllocateSameKind (0x40d810),
	// DoCopy (0x40da00), GetUpperLeftCornerPos (0x40df80): Rotate is not
	// virtual.
	class CEditBrush : public CWorldNode
	{
		public:
	
									CEditBrush();
			virtual					~CEditBrush();
			
			virtual void			Term();
			virtual CWorldNode*		AllocateSameKind()	{return new CEditBrush;}
			virtual void			DoCopy(CWorldNode *pOther);			

		// Loading/saving.
		public:


			// talon: in 2001 the third argument is handed to each poly's
			// loader (0x40dbb2), and with bUnknown, SaveTBW saves each poly as
			// its texture (0x40fcf0) and the CBasePolys of its triangle array
			// (0x40dcfb).
			BOOL					LoadTBW( CAbstractIO& InFile, CStringHolder *pStringHolder, uint32 dwUnknown );
			void					SaveTBW( CAbstractIO& OutFile, BOOL bUnknown );

#ifdef DIRECTEDITOR_BUILD
			// talon: Build 69's, for DEdit (its LTA world, and what its
			// editing calls), until they are brought back to 2001.
			void					DoCopy(CWorldNode *pOther, CStringHolder *pStringHolder);
			BOOL					LoadLTA( CLTANode* pNode, CStringHolder *pStringHolder );
			void					SaveLTA( CLTAFile* pFile, uint32 level );
			BOOL					IsOpen();
			uint32					FindPolyWithEdge( uint32 iStart, uint32 v1, uint32 v2 );
			uint32					FindClosestVert( const LTVector &vec );
			void					RemoveUnusedVerts();
			void					FlipNormals();			// Flips all of the polygons
			void					UpdatePlanes();		

			// talon: 2001's (0x4210f5; the name is ours): every poly's
			// triangles (CEditPoly::UpdateTriangles).
			void					UpdateTriangles();

			// talon: 2001's (0x4206ef; the name is ours): TRUE when a vertex
			// is more than 0.1 in front of the plane of a poly.
			BOOL					IsConcave();

			// talon: 2001's BSP code (0x421d2b..0x422166), NOLF's processor's
			// (sharedNOLF/world/EditBrush.cpp): the names are ours (the 1998
			// one's). CarveBrush reads nothing of this.
			BOOL					CarveBrush( CEditRegion *pRegion, CEditBrush *pToSplit, CEditBrush *pCutter, CMoArray<CEditBrush*> &outside );
			CEditBrush*				MakeBspBrush();
			CEditPoly*				BuildBsp( CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> &nodes );
			CEditPoly*				ChooseRoot( CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> sides[2] );
#endif


		// Geometry stuff.
		// talon: none of these but CopyEditBrush, UpdateBSphere and
		// GetUpperLeftCornerPos is in the image. Build 69's IsOpen,
		// FindClosestVert, RemoveUnusedVerts, FlipNormals, UpdatePlanes,
		// CalcBoundingBox, DoCopy(pOther, pStringHolder) and FindPolyWithEdge
		// are left out: with them declared, the inline CMoArray destructors
		// of WorldNode.cpp's static initializer (0x44e350) and of
		// MakeWorldPVS (0x43f170) add their two counts the other way round
		// (the header declaration-count threshold, tools/guides/09).
		public:

			void					CopyEditBrush( CEditBrush *pOther, CStringHolder *pStringHolder=NULL );
			
			uint32					FindPolyWithPoints( uint32 index1, uint32 index2 );
#ifdef DIRECTEDITOR_BUILD
			// talon: 2001 (0x420cd7, 0x421114): WORD vertex indices (the
			// callers load them with `mov ...,%cx`).
			BOOL					FindPoliesWithEdge( WORD v1, WORD v2, CEditPoly*&pPoly1, CEditPoly*&pPoly2, uint32 &nContaining );
#else
			BOOL					FindPoliesWithEdge( uint32 v1, uint32 v2, CEditPoly*&pPoly1, CEditPoly*&pPoly2, uint32 &nContaining );
#endif

			//this will add a vertex to the list, unless it can find one that is within
			//fThreshold distance of the one trying to be added, in which case it will use that
			//point
			// talon: 2001 (0x42142f): the position by value, and a WORD
			// index (`ret $0x10`, `mov %di,%ax`).
			WORD					AddVertOrGetClosest(CVector vPos, CReal fThreshold);
			
#ifdef DIRECTEDITOR_BUILD
			// talon: 2001 (0x420d95): WORD indices (`mov (%ecx,%esi,2),%cx`;
			// DeleteTaggedEdges, 0x4687d2, fills a CMoArray<WORD>).
			void					RemovePolyVerts( CMoArray<WORD> &indices, CMoArray<CEditPoly*> &exclude, CMoArray<CEditPoly*> &changedPolies );
#else
			void					RemovePolyVerts( CMoDWordArray &indices, CMoArray<CEditPoly*> &exclude, CMoArray<CEditPoly*> &changedPolies );
#endif
			void					RemoveVertex( uint32 iVert );
			void					RemoveExtraEdges( CReal normalThresh, CReal distThresh );
			void					RemoveDuplicatePoints( CReal distThresh );
			void					ChangeVertexReferences( uint32 from, uint32 to );


		public:
			
#ifdef DIRECTEDITOR_BUILD
			CEditPoly*				JoinPolygons( CEditPoly *pPoly1, CEditPoly *pPoly2, WORD v1, WORD v2 );
#else
			CEditPoly*				JoinPolygons( CEditPoly *pPoly1, CEditPoly *pPoly2, uint32 v1, uint32 v2 );
#endif

			//called to update all bounding volume information
			void					UpdateBoundingInfo()		{ UpdateBSphere(); }

			//updates the bounding sphere of this brush
			void					UpdateBSphere();

			//calculates a bounding box for this brush
		
			// Returns the upper left corner of the brush as it would appear in DEdit
			CVector					GetUpperLeftCornerPos();

			// Moves a brush to a position.
			void					MoveBrush(const LTVector& vPos);
			void					OffsetBrush(const LTVector& vDelta);

			void					Rotate(LTMatrix &mMatrix, LTVector &vCenter);

		// Accessors.
		public:

			//handles determining if the brush is visible or not
			bool					IsVisible()				{ return IsFlagSet(BRUSHFLAG_VISIBLE) != 0; }
			void					SetVisible( BOOL bVis )	{ SetFlag(BRUSHFLAG_VISIBLE, bVis != 0); }

		// Brush data.
		public:

			// talon: the 2001 layout, from CEditBrush() (0x40d6f0; sizeof 0xb0 by
			// the operator new of 0x40d826 and 0x4107b2): the polies at +0x60,
			// the points at +0x74, a bounding box at +0x88 (its constructor zeroes
			// six floats), the region index, the colour at +0xa4, the BSP root at
			// +0xa8 (set NULL), and a dword at +0xac that the constructor sets to 1
			CMoArray<CEditPoly*>	m_Polies;
			CEditVertArray			m_Points;

			CBoundingBox			m_BoundingBox;

			// The brush's index into the world..
			// Only valid during saving.
			uint32					m_RegionBrushIndex;

			// The brush display color.
			uint8					r, g, b;

			// talon: the root of the brush's BSP of polies (the 1998 one's
			// name), not Build 69's region: MakeBspBrush sets it (0x421e75)
			// and CarveBrush walks it (0x421d5e).
			CEditPoly*				m_pBspTree;

			uint32					m_Unknown_ac;
		
		protected:
			//don't allow the copy constructor
			CEditBrush( CEditBrush& pCopyFrom )	{}

		// talon: no OnPropertyChanged in 2001: the vtable (0x4d75e8) is
		// CWorldNode's five slots.

				
	};


	void SimpleSplitBrush( CEditRegion *pRegion, CEditPoly *pRoot, CEditBrush *pToSplit, CEditBrush *newBrushes[2] );


#endif  // __EDITBRUSH_H__


