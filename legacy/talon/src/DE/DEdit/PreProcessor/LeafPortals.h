//------------------------------------------------------------------
//
//	FILE	  : LeafPortals.h
//
//	PURPOSE	  : The portals of the leaves, and the functions that
//              clip them (LeafPortals.cpp).
//
//------------------------------------------------------------------
// talon: the file name is ours (as the module's, and as the 2001
// talon: processor's LeafPortals.h, also ours). The 2001 processor has
// talon: CPrePortal in PreLeaf.h. BspHullMaker uses it too: its object has
// talon: the COMDAT copy of the constructor (0x0040a760; dbg 0x0040c970).

#ifndef __LEAFPORTALS_H__
#define __LEAFPORTALS_H__

	#include "PreprocessorBase.h"
	#include "PrePlane.h"
	#include "PreBasePoly.h"


	class CNode;
	class CPreLeaf;


	// A convex face of a leaf: the part of a node's plane between two
	// leaves.
	// talon: the 1998 class. It is 0x100 bytes with three vertices:
	// talon: CreatePoly allocates 0x128 for four (0x00417db9) and the debug
	// talon: ClonePortal 0x100 + 40 * (n - 3) (dbg 0x0041a57a). It has no
	// talon: vtable. The member names are the 2001 CPrePortal's, where the
	// talon: 1998 code uses the member in the same way; the others are ours.
	class CPrePortal
	{
		public:

			// talon: 0x0040a760 (dbg 0x0040c970; BspHullMaker's COMDAT
			// talon: copy). The 2001 order of the statements gives its
			// talon: registers; the code stores +0x10, +0x0c, +0x48, +0x4c.
			CPrePortal()
			{
				m_pPartner	= NULL;
				m_pLeaf		= NULL;
				m_pNode		= NULL;
				m_Index		= 0xFFFF;
			}

			// talon: 0x0040a6a0 (BspHullMaker's COMDAT copy).
			~CPrePortal()
			{
				if(m_pPartner)
					m_pPartner->m_pPartner = NULL;
			}

			// talon: SplitPolySide's end (0x004174d6) copies these three.
			void CopySplitAttributes(CPrePortal *pPortal)
			{
				m_pNode		= pPortal->m_pNode;
				m_Plane		= pPortal->m_Plane;
				m_Index		= pPortal->m_Index;
			}

			// Reverses the vertices and the plane (0x00418520).
			void				Flip();

			// talon: g_GenerateNormal (0x004179f0) uses these.
			PVector&			Normal()	{ return m_Plane.m_Normal; }
			PReal&				Dist()		{ return m_Plane.m_Dist; }

		public:

			DWORD				m_Unknown_00[3];	// talon: +0x00..+0x0b, not known yet

			// The node whose plane it lies on.
			CNode				*m_pNode;			// +0x0c

			WORD				m_Index;			// +0x10 (0xFFFF in the constructor)

			CPrePlane			m_Plane;			// +0x18

			CPreLeaf			*m_pLeaf;			// +0x48

			// The same portal seen from the leaf on its other side.
			CPrePortal			*m_pPartner;		// +0x4c

			// talon: +0x50. The center of the portal (VisListBuilder,
			// talon: 0x00436598..0x00436639). The 2001 name.
			PVector				m_vCenter;

			// talon: +0x68. The elements are bytes (its SetSize, 0x00401500,
			// talon: allocates n bytes, 0x00401590).
			CMoByteArray		m_Unknown_68;

			//this must come last
			BASEPOLY_MEMBER()
	};

	typedef char TALON_SIZE_CPrePortal[sizeof(CPrePortal) == 0x100 ? 1 : -1];


	// Two portals to clip back and forth between; m_iCur is the one that
	// holds the current shape.
	// talon: the names are ours (as in the 2001 LeafPortals.h).
	struct PortalBuffer
	{
		CPrePortal*		Cur()		{return m_pPortals[m_iCur];}
		CPrePortal*		Other()		{return m_pPortals[!m_iCur];}

		int				m_iCur;
		CPrePortal		*m_pPortals[2];
	};


	// A copy of pPortal: its vertices, plane and index (0x00416f30).
	CPrePortal* ClonePortal(CPrePortal *pPortal);

	// pSrc's vertices, plane and index into pDest (0x00417010). talon: name
	// ours.
	void CopyPortal(CPrePortal *pSrc, CPrePortal *pDest);

	// Clips the current portal to pPlane's front side; FALSE when nothing
	// is left (0x004170d0). talon: name ours.
	BOOL ClipPortalToPlane(CPrePlane *pPlane, PortalBuffer *pBuf);

	// talon: 0x004175a0. Nothing calls it (dbg 0x0041ad00 neither). Name ours.
	BOOL ClipPortalToPortal(CPrePortal *pPortal, PortalBuffer *pOther);

	// The six portals of a box (0x00417b70). talon: name ours (2001).
	BOOL MakeBoxPortals(CMoArray<CPrePortal*> &portals, PVector &vMin, PVector &vMax);

#endif  // __LEAFPORTALS_H__
