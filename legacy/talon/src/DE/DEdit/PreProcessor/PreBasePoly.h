//------------------------------------------------------------------
//
//	FILE	  : PreBasePoly.h
//
//	PURPOSE	  : Defines CPreBasePoly, the vertex list of the
//              preprocessor's polies.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) and the debug
// talon: Processor.exe of os_ltdev (1998-05-01) have it. It is smaller than
// talon: the 2001 class: no center, radius or vertex normals. It is 0x88
// talon: bytes with three vertices: CPrePoly has it at +0x68 and is 0xf0
// talon: bytes. All members are inline; the debug image has the asserts of
// talon: Pt (PreBasePoly.h line 68) and RemoveVert (lines 116, 117).
// talon:
// talon: The vtable is 0x00455100 (dbg 0x004f61a0), one slot:
// talon: CopySplitAttributes, 0x00405c10, an empty `ret 4`. The owners
// talon: (CPrePoly's ctor, 0x00422650; TempPoly's, 0x00405ba0) write the
// talon: vtable address inline.

#ifndef __PREBASEPOLY_H__
#define __PREBASEPOLY_H__

	#include "stdlithdefs.h"		// talon: ASSERT before DynArray.h
	#include "PreprocessorBase.h"
	#include <new.h>			// talon: placement new
	#include <malloc.h>
	#include <string.h>			// talon: memmove (RemoveVert)


	// talon: 40 bytes (the splitters copy a vertex with ten DWORDs,
	// talon: 0x00404721). The splitters write only m_Vec.
	class CPolyVert
	{
		public:

			PVector		m_Vec;				// +0x00

			// talon: +0x18, the vertex colour (0..255). The .dat load
			// talon: (0x00426f77..0x00426fe5) reads three bytes and stores
			// talon: them as floats. The 2001 name; +0x24 is padding.
			CVector		m_Color;
	};

	typedef char TALON_SIZE_CPolyVert[sizeof(CPolyVert) == 0x28 ? 1 : -1];


	// talon: CreatePoly for CPrePoly is 0x0042e5e0 (cdecl): malloc
	// talon: (0x0043b870) of sizeof(T) + 40*(nVerts-3), the constructor
	// talon: (0x00422650) when malloc does not return NULL, then m_nVerts.
	// talon: The debug image inlines it (SplitPoly, dbg 0x00404a30) with
	// talon: ASSERT(nVerts >= 3) at PreBasePoly.h line 30.
	template<class T>
	class CPreBasePolyInitializer
	{
		public:

			static T* CreatePoly(DWORD nVerts, BOOL bSetNumVerts)
			{
				ASSERT(nVerts >= 3);

				DWORD size = sizeof(T) + sizeof(CPolyVert)*(nVerts-3);
				T *pRet = (T*)malloc(size);

				::new(pRet) T;

				if(bSetNumVerts)
					pRet->m_BasePoly.m_nVerts = (WORD)nVerts;
				else
					pRet->m_BasePoly.m_nVerts = 0;

				return pRet;
			}

			// talon: CPreWorld::TermGeometry (0x00425200) calls the
			// talon: destructor through the vtable (slot 0, with 0: not
			// talon: deleting), then free (0x0043b800), as 2001 does.
			// talon: The unseen-poly removal (0x00434c1f) does the same.
			// talon: BrushToWorld deletes a TempPoly the same way: a call to
			// talon: ~TempPoly (0x00405b30), then free (0x00403f14, 0x00404848).
			static void FreePoly(T *pPoly)
			{
				pPoly->~T();
				free(pPoly);
			}
	};


	class CPreBasePoly
	{
		public:

			CPreBasePoly() {}

			// talon: inline and not virtual. The owners' constructors have
			// talon: an EH state for m_BasePoly whose funclet writes the
			// talon: vtable 0x00455100 back (CPrePoly 0x00422790, TempPoly
			// talon: 0x00405bf2), and CPrePoly's destructor writes it after
			// talon: Term (0x00422752): the destructor of a class with a vtable.
			~CPreBasePoly() {}

		public:

			// Accessors
			PVector&				Pt(DWORD i)				{ASSERT(i < m_nVerts); return m_Verts[i].m_Vec;}
			PVector&				NextPt(DWORD i)			{return Pt((i+1) % m_nVerts);}
			PVector&				PrevPt(DWORD i)			{return Pt((i==0) ? (m_nVerts-1) : (i-1));}

			DWORD					NumVerts()				{return m_nVerts;}

			// talon: the center of the vertices. The leak search inlines it
			// talon: (0x004187cf; dbg 0x0041ca60, with the Pt assert in the
			// talon: loop). The name is the 2001 one; 1998 computes it, it
			// talon: does not keep it. A copy of this loop that is not a
			// talon: member adds z before y (0x00418809).
			PVector					GetCenter()
			{
				PVector vCenter;
				DWORD i;

				vCenter.x = vCenter.y = vCenter.z = 0.0f;
				for(i=0; i < NumVerts(); i++)
					vCenter += Pt(i);

				vCenter *= (PReal)1.0 / NumVerts();
				return vCenter;
			}

			// talon: SplitPoly (dbg 0x00404a30) copies only the 24 bytes
			// talon: of the position, with no assert.
			void					AddVert(PVector &vec)	{m_Verts[m_nVerts++].m_Vec = vec;}

			// talon: the debug image asserts (m_nVerts > 0) at line 116,
			// talon: then (i < m_nVerts) at line 117 (dbg 0x00424ca2), and
			// talon: both images move the vertices with memmove
			// talon: (CPrePoly::RemoveCollinearVertices: 0x00423174,
			// talon: dbg 0x00424cd8).
			void					RemoveVert(DWORD i)
			{
				ASSERT(m_nVerts > 0);
				ASSERT(i < m_nVerts);

				memmove(&m_Verts[i], &m_Verts[i+1], sizeof(CPolyVert)*(m_nVerts-i-1));
				--m_nVerts;
			}

			// talon: the only slot of 0x00455100 (0x00405c10, empty).
			virtual void			CopySplitAttributes(CPreBasePoly *pInPoly) {}

		public:

			// talon: +0x00 is the vtable. Intel C/C++ 2.4 puts the first
			// talon: member of a class with doubles at +0x08, so +0x04 is
			// talon: padding, not a member.
			WORD		m_nVerts;			// +0x08
			CPolyVert	m_Verts[3];			// +0x10 (eight-byte alignment for the doubles)
	};

	typedef char TALON_SIZE_CPreBasePoly[sizeof(CPreBasePoly) == 0x88 ? 1 : -1];


	// talon: the 2001 macro. It puts the vertex list into a poly class.
	#define BASEPOLY_MEMBER() \
		CPolyVert&			Vert(DWORD i) {return m_BasePoly.m_Verts[i];}\
		DWORD				NumVerts() {return m_BasePoly.NumVerts();}\
		PVector&			Pt(DWORD i) {return m_BasePoly.Pt(i);}\
		PVector&			NextPt(DWORD i) {return m_BasePoly.NextPt(i);}\
		PVector&			PrevPt(DWORD i) {return m_BasePoly.PrevPt(i);}\
		void				AddVert(PVector &vec) {m_BasePoly.AddVert(vec);}\
		void				RemoveVert(DWORD i) {m_BasePoly.RemoveVert(i);}\
		CPreBasePoly		m_BasePoly;


	// CPreBasePoly-derived classes must be created with these routines.
	template<class T>
	inline void InternalFreePoly(T *pPoly)
	{
		CPreBasePolyInitializer<T>::FreePoly(pPoly);
	}

	#define CreatePoly(type, nVerts, bSetNumVerts) \
		CPreBasePolyInitializer<type>::CreatePoly(nVerts, bSetNumVerts)

	#define DeletePoly(poly) \
		InternalFreePoly(poly)

#endif // __PREBASEPOLY_H__
