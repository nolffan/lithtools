//------------------------------------------------------------------
//
//	FILE	  : PrePoly.h
//
//	PURPOSE	  : Defines the CPrePoly class, the preprocessor's poly.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) and the debug
// talon: Processor.exe of os_ltdev (1998-05-01) have it. It is 0xf0 bytes
// talon: with three vertices; CreatePoly (0x0042e5e0) adds 40 bytes for
// talon: each other vertex. The vtable is 0x004551b0 (dbg 0x004f6440), one
// talon: slot: the scalar deleting destructor 0x00423ef0.
// talon:
// talon:   ctor  0x00422650 (dbg 0x00424130)
// talon:   dtor  0x00422700 (dbg 0x004241e0): Term
// talon:   Term  0x004227b0 (dbg 0x00424290)
// talon:
// talon: The ctor writes only the vtables, +0x38 and +0x64 and makes the
// talon: array at +0x3c. Thus +0x08..+0x1f have no constructor.

#ifndef __PREPOLY_H__
#define __PREPOLY_H__

	#include "PreBasePoly.h"
	#include "goodlinklist.h"		// talon: CGLLNode
	#include "MultiLinkList.h"		// talon: CMLLNode
	#include "PreSurface.h"			// talon: GetPlane
	#include "PrePlane.h"			// talon: Normal


	class CPreSurface;
	class CPrePlane;
	class CPrePortal;


	// talon: the 20-byte element at +0x3c (ctor 0x00423e60, dtor 0x00423dd0;
	// talon: dbg 0x00425ca0, 0x00425c10). CPrePoly::Term clears the two
	// talon: DWORDs and empties the array. Name ours.
	class CPrePolyIndexList
	{
		public:

			CPrePolyIndexList()		{ m_Unknown_04 = 0; m_Unknown_00 = 0; }	// talon: this order stores +0 first (0x00423eae)

			DWORD			m_Unknown_00;	// talon: +0x00, not known yet
			DWORD			m_Unknown_04;	// talon: +0x04, not known yet
			CMoWordArray	m_Indices;		// +0x08. talon: name ours
	};

	typedef char TALON_SIZE_CPrePolyIndexList[sizeof(CPrePolyIndexList) == 0x14 ? 1 : -1];


	// talon: the 2001 CGLLNode base is at +0x08 (Intel C/C++ 2.4 puts a
	// talon: base without a vtable after the vtable, at +0x08 in a class
	// talon: with doubles): RaySelecter's ReplaceTexturesInWorld converts a
	// talon: GPOS to the poly as pos-8 with a NULL test (0x00433814..
	// talon: 0x0043383e).
	class CPrePoly : public CGLLNode
	{
		public:

			CPrePoly();								// 0x00422650
			virtual ~CPrePoly();					// 0x00422700

			void			Term();					// 0x004227b0

			// talon: 0x004227f0 (ret 8; dbg 0x004242d0). Callers: BspGen
			// talon: (0x00407430, 0x00408570), LightMapMaker (0x0041a190).
			// talon: FindTextureOrigin (2001 name): no grid size argument;
			// talon: 1998 aligns to 20 (AdjustForVec, 0x00422550).
			void			FindTextureOrigin( PVector *pPolyO, BOOL bAdjust );

			// talon: 0x00422ce0 (ret 4; dbg 0x00424820). Callers: BspGen
			// talon: (0x00407430, 0x00408570). It sets m_PolyO and the
			// talon: lightmap size (+0x50, +0x52; ceil, 0x0043ae60). The
			// talon: argument is not known yet.
			void			CalculateTextureSize( BOOL bCapSizes );

			// talon: 0x00422fc0 (dbg 0x00424ad0). The 2001 name.
			void			RemoveCollinearVertices();

			// talon: 0x004231a0 (dbg 0x00424db0); the caller is 0x0042b910.
			// talon: RemoveCollinearVertices, then IsConvex (0x00422290,
			// talon: dbg 0x00423cb0). The 2001 name; 1998 has no threshold.
			BOOL			PostJoinFixup();

			// talon: 0x004231e0 (dbg 0x00424df0). A portal of the given size
			// talon: on this poly's plane, for the hull maker (BspGen,
			// talon: 0x004089d6). The 2001 name (provisional there too).
			CPrePortal*		MakePortal( PReal fSize );

			// talon: 0x00423ad0 (dbg 0x00425800; ASSERT(NumVerts() >= 3) at
			// talon: PrePoly.cpp line 282). The sum of the poly's fan
			// talon: triangles' cross products along the plane normal
			// talon: (twice the area). Nothing in the image calls it. The
			// talon: name is ours.
			PReal			CalcArea();

			// talon: 0x00423d70 (dbg 0x00425b60). The vertex whose index in
			// talon: m_pIndices is the one given, or -1. Nothing in the image
			// talon: calls it. The name is ours.
			DWORD			FindIndex( WORD index );

			// talon: inline (dbg: PrePoly.h lines 124, 125, in FindIndex).
			WORD&			Index( DWORD i )	{ ASSERT(m_pIndices); ASSERT(i < NumVerts()); return m_pIndices[i]; }

			CPreSurface*	GetSurface()		{ return m_pSurface; }

			// talon: the 2001 accessors (PrePoly.h), without their
			// talon: asserts. The lightmap maker's InsideConvex (0x004193b0)
			// talon: reads the plane before it makes the Cross argument:
			// talon: an inline call, not the expression written out. BspGen
			// talon: reads the plane through the surface (+0x5c, then +0xa0).
			CPrePlane*		GetPlane()			{ return GetSurface()->m_pPlane; }
			PVector&		Normal()			{ return GetPlane()->m_Normal; }
			PReal&			Dist()				{ return GetPlane()->m_Dist; }

			// talon: SplitPoly<CPrePoly, CPrePlane> (0x00405f10) copies only
			// talon: m_pSurface into the two sides at its end (0x00406375),
			// talon: with no call: thus not CPreBasePoly's virtual function.
			void			CopySplitAttributes(CPrePoly *pOther)	{ m_pSurface = pOther->m_pSurface; }

			// talon: the mean of the vertices (0x0041ee60, a COMDAT that
			// talon: ApplyLightToPoly calls). The 2001 name; 1998 keeps
			// talon: no center in the poly.
			// talon: near: ours is 160 bytes, the shipped code is 208. Ours
			// talon: makes the sum in registers and reads NumVerts() one
			// talon: time; the shipped code gets to center through a
			// talon: pointer, reads NumVerts() in each loop and copies
			// talon: center to the return value. We tried: /= in place of
			// talon: *=, a reference to center, a PVertex local, the
			// talon: locals in the two orders, i as int or WORD.
			PVector			GetCenter()
			{
				PVector	center;
				DWORD	i;

				center.Init();
				for(i=0; i < NumVerts(); i++)
					center += Pt(i);

				center *= ((PReal)1.0 / NumVerts());
				return center;
			}


		public:

			// talon: +0x00 is the vtable; +0x04 is padding; the CGLLNode base
			// talon: is +0x08..+0x0f.
			// talon: +0x10. The link in its surface's m_PolyList
			// talon: (BuildSurfacePolyLists, 0x00424068: lea 0x10). BspGen's
			// talon: CPolyList::AddTail links the poly by it too (0x004070ec).
			// talon: The name is the 2001 one.
			CMLLNode			m_PolyListNode;

			// talon: +0x1c, 4 bytes to align the double vector.
			PVector				m_PolyO;			// +0x20 (CalculateTextureSize)
			// talon: +0x38, 0 in the ctor. BspGen sets it on the polies that
			// talon: it splits (0x004083f5) and removes those polies
			// talon: (0x004063f5). The 2001 name (2001 has SetPostRemove).
			BOOL				m_bPostRemove;
			CPrePolyIndexList	m_IndexList[1];		// +0x3c: talon: the ctor uses the vector constructor iterator (0x0043ba30) with count 1
			WORD				m_LMWidth;			// +0x50 (CalculateTextureSize)
			WORD				m_LMHeight;			// +0x52
			DWORD				m_Unknown_54;		// talon: +0x54, not known yet
			DWORD				m_Unknown_58;		// talon: +0x58, not known yet
			CPreSurface			*m_pSurface;		// +0x5c (its plane pointer is at CPreSurface +0xa0)
			// talon: +0x60, the poly's index in CPreWorld::m_Polies
			// talon: (SetPolyIndices, 0x0042a2d0, and the .dat save,
			// talon: 0x0042817b, write it as a WORD). Name ours (2001 keeps
			// talon: the index in m_nName).
			WORD				m_Index;
			WORD				m_Unknown_62;		// talon: +0x62, not known yet
			WORD				*m_pIndices;		// +0x64: 0 in the ctor; Term deletes it. talon: name ours

			// talon: last, as in 2001: m_BasePoly at +0x68 (CreatePoly
			// talon: writes m_nVerts at +0x70).
			BASEPOLY_MEMBER()
	};

	typedef char TALON_SIZE_CPrePoly[sizeof(CPrePoly) == 0xf0 ? 1 : -1];

	#define CPrePolyPtrArray	CMoArray<CPrePoly*>

#endif  // __PREPOLY_H__
