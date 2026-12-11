//------------------------------------------------------------------
//
//	FILE	  : BasePoly.h
//
//	PURPOSE	  : Defines the CBasePoly class.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it: 0x24 bytes
// talon: (GetTriangles, 0x004028f0, does new(0x24) and calls the five-
// talon: argument constructor), with a vtable (0x004550d0, one slot:
// talon: CopyAttributes, 0x004039a0, an empty `ret 4`). The destructor is
// talon: not virtual: the scalar deleting destructor (0x0040f280, a COMDAT
// talon: in EditBrush's range) is called directly, also for the triangles
// talon: of a CEditPoly (0x00410b30). BasePoly.cpp is 0x00401000..0x00403a00
// talon: in the map. Its functions are in the 2001 file's order.
// talon:
// talon: Functions that nothing in TProcessor calls (so they are in no row
// talon: of the function table, but the image has them): 0x004017c0,
// talon: 0x00401d30, 0x00402100, 0x00402430, 0x004024f0, 0x004025b0,
// talon: 0x004037c0.

#ifndef __BASEPOLY_H__
#define __BASEPOLY_H__

	#include "EditVert.h"
	#include "EditPlane.h"
	#include "EditBrush.h"		// talon: PrevPt and LastPt read m_pBrush->m_Points (2001 has this include too)


	class CEditBrush;
	class CAbstractIO;


	// talon: the ray of IntersectRay (0x00402680 reads the position at +0
	// talon: and the direction at +0xc). The 2001 tree has it in EditRay.h;
	// talon: the 1998 file is not known, so it is here.
	class CEditRay
	{
		public:
			CVector		m_Pos;		// +0x00
			CVector		m_Dir;		// +0x0c
	};


	class CBasePoly
	{
		public:

			// Constructors.
			CBasePoly();													// 0x00401730
			CBasePoly( CEditBrush *pBrush );								// 0x004017c0 (no caller)
			CBasePoly( CEditBrush *pBrush, CMoWordArray &indices );		// 0x00401870
			CBasePoly( CEditBrush *pBrush, WORD i0, WORD i1, WORD i2, BOOL bUpdatePlane=FALSE );	// 0x00401920 (ret 0x14)

			// talon: no destructor is declared. The implicit one is a COMDAT
			// talon: at 0x0040f310: it only empties m_Indices and does not
			// talon: write the vtable (a declared one does, with Intel
			// talon: C/C++ 2.4). It is not virtual.


		public:

			// Loading/saving.
			BOOL				LoadBasePolyTBW( CAbstractIO& InFile );		// 0x00401a10
			void				SaveBasePolyTBW( CAbstractIO& OutFile );	// 0x00401b40


		public:

			// talon: the vtable's only slot (0x004039a0, empty). In 1998 it
			// talon: has no string holder argument (CEditPoly's, 0x00411360,
			// talon: is `ret 4`).
			virtual void		CopyAttributes( CBasePoly *pOther )	{}

			// talon: 0x00401c70 (no caller): TRUE if each index is in the
			// talon: brush's point list (2001 has it).
			BOOL				IsValid();

			void				DecrementPoints( WORD index );				// 0x00401cb0
			BOOL				PointInPlane( CVector &point );				// 0x00401d30 (no caller)
			BOOL				PointInPoly( CVector &point );				// 0x00401d90
			void				RemoveCollinearVertices();					// 0x00401f60
			BOOL				IsConvex();									// 0x00402100 (no caller)

			// talon: 0x00402430 (no caller): TRUE if there are at least two
			// talon: points and Pt(0).Equals(LastPt(), threshold) (inline).
			// talon: Name ours.
			BOOL				FirstPtEqualsLast( CReal threshold );

			void				GetCenterPoint( CVector &centerPt );		// 0x004024f0 (no caller)
			void				Flip();										// 0x004025b0 (no caller)
			void				UpdatePlane();								// 0x00402670: g_GenerateNormal(this)
			BOOL				GetTriangles( CMoArray<CBasePoly*> &polies );	// 0x004028f0

			// talon: 0x00402680 (ret 0xc). CEditPoly's IntersectRay
			// talon: (0x00411520) calls it for each triangle.
			BOOL				IntersectRay( CEditRay &ray, CReal &t, BOOL bBackface );


		public:

			// Triangulation helpers.
			BOOL				Intersect( CVector &a, CVector &b, CVector &c, CVector &d );	// 0x00402f00 (does not read this)
			BOOL				Diagonalie( WORD a, WORD b );				// 0x00403150
			BOOL				LeftOn( WORD a, WORD b, WORD c );			// 0x004032a0
			BOOL				Left( WORD a, WORD b, WORD c );				// 0x00403450
			BOOL				InsideDiagonal( WORD a, WORD b );			// 0x00403600
			BOOL				ValidTriangle( WORD a, WORD b, WORD c );	// 0x00403730


		public:

			// Accessors.
			CVector&			Normal()				{ return m_Plane.m_Normal; }
			CReal&				Dist()					{ return m_Plane.m_Dist; }

			WORD&				Index( DWORD i )		{ return m_Indices[i]; }
			WORD				NumVerts()				{ return (WORD)m_Indices.GetSize(); }

			// talon: Pt, NextPt, PrevPt and LastPt are out of line in
			// talon: BasePoly.cpp, in this order, after ValidTriangle
			// talon: (0x00403790..0x0040386f). Only BasePoly.cpp calls PrevPt
			// talon: (0x00401f93) and LastPt (0x00402458); the calls are not
			// talon: inlined, and the two functions are between NextPt and the
			// talon: object's COMDATs. The 1998 CMoArray has no Prev, Last or
			// talon: Next, so the index expressions are written out.
			CEditVert&			Pt( DWORD i );								// 0x00403790
			CEditVert&			Pt( CEditVertArray &points, DWORD i );		// 0x004037c0 (no caller; talon: name ours)
			CEditVert&			NextPt( DWORD i );							// 0x004037e0
			CEditVert&			PrevPt( DWORD i );							// 0x00403820
			CEditVert&			LastPt();									// 0x00403850


		public:

			// talon: +0x00 is the vtable (0x004550d0).
			CEditPlane			m_Plane;		// +0x04
			CMoWordArray		m_Indices;		// +0x14 (constructed with (0, 5): 0x00401760)
			CEditBrush			*m_pBrush;		// +0x20 (Pt reads its m_Points, +0xa0)
	};

	typedef char TALON_SIZE_CBasePoly[sizeof(CBasePoly) == 0x24 ? 1 : -1];

#endif  // __BASEPOLY_H__
