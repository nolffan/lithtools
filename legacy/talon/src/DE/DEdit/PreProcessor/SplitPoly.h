//------------------------------------------------------------------
//
//	FILE	  : SplitPoly.h
//
//	PURPOSE	  : Templated poly splitting for the preprocessor's
//              poly types.
//
//------------------------------------------------------------------
// talon: F:\Proj\DE\DEdit\PreProcessor\SplitPoly.h (the debug Processor.exe
// talon: of os_ltdev names it in two asserts, lines 117 and 145). The debug
// talon: image has one out-of-line instance, SplitPoly<TempPoly, CPrePlane>
// talon: at dbg 0x00404a30 (cdecl; callers dbg 0x00404600 BrushToWorld and
// talon: 0x00421140 PreBrush). The shipped TProcessor.exe inlines it (the
// talon: message at 0x004045a5 BrushToWorld, 0x0040639d and 0x00408e46
// talon: BspGen). The body below is read from dbg 0x00404a30. The 1998
// talon: code has no vertex normals and gives no point to DrawStatusText.

#ifndef __SPLITPOLY_H__
#define __SPLITPOLY_H__

	#include "PrePlane.h"
	#include "PreBasePoly.h"
	#include "..\..\common\GeomRoutines.h"	// talon: PolySide, MAX_POLYSIDE_POINTS
	#include "Processing.h"		// talon: DrawStatusText (0x0042fa40, dbg 0x00432cd0)


	// talon: the counts are at +0, +4, +8 (dbg 0x00404a3e: nFront =
	// talon: s[2]+s[0]+2, nBack = s[0]+s[1]+2), m_PointSides at +0xc and
	// talon: m_PointDots at +0x1a0 (eight-byte alignment).
	struct SplitStruct
	{
		DWORD		m_nIntersect;
		DWORD		m_nBack;
		DWORD		m_nFront;
		PolySide	m_PointSides[MAX_POLYSIDE_POINTS];
		PReal		m_PointDots[MAX_POLYSIDE_POINTS];
	};

	typedef char TALON_SIZE_SplitStruct[sizeof(SplitStruct) == 0x4c0 ? 1 : -1];


	// talon: the epsilon of GetPolySide: 0.01 and -0.01 as doubles
	// talon: (.data1 0x0045e148, 0x0045e150; dbg 0x005081c8, 0x005081d0).
	// talon: The 2001 name.
	#ifndef PRE_POINT_SIDE_EPSILON
	#define PRE_POINT_SIDE_EPSILON	0.01
	#endif


	// ----------------------------------------------------------------------- //
	// Classifies the poly against the plane and fills in pStruct.
	// ----------------------------------------------------------------------- //
	// talon: GetPolySide<TempPoly, CPrePlane> is 0x00403ff0 (cdecl, after
	// talon: its first user, ClipPoly in BrushToWorld); dbg 0x004048b0. The
	// talon: body is the 2001 one (src/LT2/tools/PreProcessorNOLF/SplitPoly.h),
	// talon: but the distance uses DIST_TO_PLANE, not pPlane->DistTo: the
	// talon: load order at 0x00403ff0 is DIST_TO_PLANE's. The function is
	// talon: 368 bytes; the map splits it in 4 rows (0x00403ff0, 0x00404066,
	// talon: 0x0040406e, 0x0040406f).
	template<class T, class P>
	PolySide GetPolySide(P *pPlane, T *pPoly, SplitStruct *pStruct)
	{
		DWORD i;

		// Classify all the points.
		pStruct->m_nIntersect = pStruct->m_nBack = pStruct->m_nFront = 0;
		for(i=0; i < pPoly->NumVerts(); i++)
		{
			pStruct->m_PointDots[i] = DIST_TO_PLANE(pPoly->Pt(i), *pPlane);
			if(pStruct->m_PointDots[i] > PRE_POINT_SIDE_EPSILON)
			{
				++pStruct->m_nFront;
				pStruct->m_PointSides[i] = FrontSide;
			}
			else if(pStruct->m_PointDots[i] < -PRE_POINT_SIDE_EPSILON)
			{
				++pStruct->m_nBack;
				pStruct->m_PointSides[i] = BackSide;
			}
			else
			{
				++pStruct->m_nIntersect;
				pStruct->m_PointSides[i] = Intersect;
			}
		}


		// See which case it is...
		if(pStruct->m_nIntersect == pPoly->NumVerts())
		{
			if(pPlane->m_Normal.Dot(pPoly->Normal()) >= 0)
				return FrontSide;
			else
				return BackSide;
		}
		else if( pStruct->m_nFront == 0 )
		{
			return BackSide;
		}
		else if( pStruct->m_nBack == 0 )
		{
			return FrontSide;
		}
		else
		{
			return Intersect;
		}
	}


	// ----------------------------------------------------------------------- //
	// Splits pToSplit on the plane.  You should only call this routine if
	// GetPolySide() returned Intersect.  The output polygons are allocated
	// for you in sides[].
	// ----------------------------------------------------------------------- //
	// talon: the end copies one DWORD (+0x10 of TempPoly) from pToSplit into
	// talon: sides[0], then sides[1], with no call. Thus T's
	// talon: CopySplitAttributes is an inline function that is not virtual,
	// talon: not CPreBasePoly's virtual one. The constants 0, 1 and -1
	// talon: (dbg .data1 0x005081f0..0x00508207) are read from the
	// talon: comparisons; their bytes are not checked yet.
	template<class T, class P>
	BOOL SplitPoly(P *pPlane, T *pToSplit, T *sides[2], SplitStruct *pStruct)
	{
		DWORD		k, iCur, iNext, nFront, nBack, nEdgeSplits;
		PolySide	curSide, nextSide;
		PVector		newPt;
		PReal		t;


		nEdgeSplits = 0;
		nFront = pStruct->m_nFront + pStruct->m_nIntersect + 2;
		nBack = pStruct->m_nBack + pStruct->m_nIntersect + 2;

		sides[FrontSide] = CreatePoly(T, nFront, FALSE);
		sides[BackSide]  = CreatePoly(T, nBack, FALSE);

		nextSide = pStruct->m_PointSides[0];
		for(iCur=0; iCur < pToSplit->NumVerts(); iCur++)
		{
			iNext = (iCur+1) % pToSplit->NumVerts();

			curSide = nextSide;
			nextSide = pStruct->m_PointSides[iNext];

			if(curSide == Intersect)
			{
				sides[0]->AddVert(pToSplit->Pt(iCur));
				sides[1]->AddVert(pToSplit->Pt(iCur));
				continue;
			}

			sides[curSide]->AddVert(pToSplit->Pt(iCur));
			if( nextSide == Intersect || nextSide == curSide )
				continue;

			// Do an intersection.
			PVector &A = pToSplit->Pt(iCur);
			PVector &B = pToSplit->Pt(iNext);

			t = -pStruct->m_PointDots[iCur] / (pStruct->m_PointDots[iNext] - pStruct->m_PointDots[iCur]);
			ASSERT( t >= 0 && t <= 1 );

			++nEdgeSplits;
			if(nEdgeSplits > 2)
			{
				DrawStatusText("*** Bad poly found! > 2 edge splits!");
				break;
			}

			//newPt = A + ( (B - A) * t );
			for( k=0; k < 3; k++ )
			{
				if(pPlane->m_Normal[k] == 1)
					newPt[k] = pPlane->m_Dist;
				else if(pPlane->m_Normal[k] == -1)
					newPt[k] = -pPlane->m_Dist;
				else
					newPt[k] = A[k] + ((B[k] - A[k]) * t);
			}

			sides[0]->AddVert(newPt);
			sides[1]->AddVert(newPt);
		}

		sides[0]->CopySplitAttributes(pToSplit);
		sides[1]->CopySplitAttributes(pToSplit);

		ASSERT(sides[FrontSide]->NumVerts() <= nFront);
		ASSERT(sides[BackSide]->NumVerts() <= nBack);

		return nEdgeSplits <= 2;
	}


	// ----------------------------------------------------------------------- //
	// Splits the poly on the given plane, keeping the frontside.
	// You MUST have enough space in pPoly's verts array!!!
	// ----------------------------------------------------------------------- //
	// talon: SplitPolySide<CPrePortal, CPrePlane> is 0x004171a0 (cdecl; the
	// talon: copy of LeafPortals' object, called by ClipPortalToPlane). The
	// talon: debug Processor.exe has it at dbg 0x0041a7f0, with the assert
	// talon: of t at SplitPoly.h line 195. The 1998 code has no vertex
	// talon: normals: AddVert copies the position only.
	template<class T, class P>
	void SplitPolySide(PolySide sideToKeep, P *pPlane, T *pToSplit, T *pPoly, SplitStruct *pStruct)
	{
		DWORD			k, iCur, iNext;
		PolySide		curSide, nextSide;
		PVector			newPt;
		PReal			t;


		pPoly->m_BasePoly.m_nVerts = 0;

		nextSide = pStruct->m_PointSides[0];
		for(iCur=0; iCur < pToSplit->NumVerts(); iCur++)
		{
			iNext = iCur+1;
			if( iNext >= pToSplit->NumVerts() )
				iNext = 0;

			curSide = nextSide;
			nextSide = pStruct->m_PointSides[iNext];


			if(curSide == Intersect)
			{
				pPoly->AddVert(pToSplit->Pt(iCur));
				continue;
			}

			if(curSide == sideToKeep)
				pPoly->AddVert(pToSplit->Pt(iCur));

			if(nextSide == Intersect || nextSide == curSide)
				continue;

			// Do an intersection.
			PVector &A = pToSplit->Pt(iCur);
			PVector &B = pToSplit->Pt(iNext);

			t = -pStruct->m_PointDots[iCur] / (pStruct->m_PointDots[iNext] - pStruct->m_PointDots[iCur]);
			ASSERT( t >= 0 && t <= 1 );

	//		newPt = A + ( (B - A) * t );
			for( k=0; k < 3; k++ )
			{
				if(pPlane->m_Normal[k] == 1)
					newPt[k] = pPlane->m_Dist;
				else if(pPlane->m_Normal[k] == -1)
					newPt[k] = -pPlane->m_Dist;
				else
					newPt[k] = A[k] + ((B[k] - A[k]) * t);
			}

			pPoly->AddVert(newPt);
		}

		pPoly->CopySplitAttributes(pToSplit);
	}

#endif  // __SPLITPOLY_H__
