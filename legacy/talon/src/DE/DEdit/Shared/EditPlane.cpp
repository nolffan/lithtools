//------------------------------------------------------------------
//
//	FILE	  : EditPlane.cpp
//
//	PURPOSE	  : Implements the CEditPlane class: it classifies a poly
//				against a plane and splits it.
//
//	CREATED	  : October 21 1996
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x00410250..0x00410b30: GetPolySide, then the two
// talon: SplitPoly functions. Written from the image, with the 2001
// talon: EditPlane.cpp (src/LT2/tools/sharedNOLF/world) as the guide; the
// talon: debug twins (dbg 0x00413640, 0x004137c0, 0x00413bd0) assert
// talon: "t >= 0 && t <= 1". Its .data1 block is 0x0045ea80..: 0.1, -0.1
// talon: (doubles) and 0.0f.

// Includes....
#include "EditPlane.h"
#include "BasePoly.h"


// talon: the epsilon is a double (0x0045ea80: 0.1, 0x0045ea88: -0.1).
#define POINT_SIDE_EPSILON		0.1


// These are filled in on GetPolySide and used by SplitPoly.
// talon: .data 0x00459b30 (g_nEditFront), 0x00459b34, 0x00459b38.
DWORD		g_nEditIntersect, g_nEditBack, g_nEditFront;
PolySide	g_EditPointSides[MAX_POLYSIDE_POINTS];
CReal		g_EditPointDots[MAX_POLYSIDE_POINTS];


// 0x00410250
PolySide CEditPlane::GetPolySide( CBasePoly *pPoly )
{
	WORD			i;


	// Classify all the points.
	g_nEditIntersect = g_nEditBack = g_nEditFront = 0;
	for( i=0; i < pPoly->m_Indices; i++ )
	{
		g_EditPointDots[i] = m_Normal.Dot(pPoly->Pt(i)) - m_Dist;
		if( g_EditPointDots[i] > POINT_SIDE_EPSILON )
		{
			++g_nEditFront;
			g_EditPointSides[i] = FrontSide;
		}
		else if( g_EditPointDots[i] < -POINT_SIDE_EPSILON )
		{
			++g_nEditBack;
			g_EditPointSides[i] = BackSide;
		}
		else
		{
			++g_nEditIntersect;
			g_EditPointSides[i] = Intersect;
		}
	}


	// See which case it is...
	if( g_nEditIntersect == pPoly->m_Indices )
	{
		if( m_Normal.Dot(pPoly->Normal()) >= 0 )
			return FrontSide;
		else
			return BackSide;
	}
	else if( g_nEditFront == 0 )
	{
		return BackSide;
	}
	else if( g_nEditBack == 0 )
	{
		return FrontSide;
	}
	else
		return Intersect;
}


// 0x004103d0
void CEditPlane::SplitPoly( CBasePoly *pToSplit, CBasePoly *sides[2], CEditVertArray &verts )
{
	WORD			iCur, iNext;
	PolySide		curSide, nextSide;
	CEditVert		newPt;
	CReal			t;


	nextSide = g_EditPointSides[0];
	for( iCur=0; iCur < pToSplit->NumVerts(); iCur++ )
	{
		iNext = iCur+1;
		if( iNext >= pToSplit->NumVerts() )
			iNext = 0;

		curSide = nextSide;
		nextSide = g_EditPointSides[iNext];


		if( curSide == Intersect )
		{
			sides[0]->m_Indices.Append(pToSplit->m_Indices[iCur]);
			sides[1]->m_Indices.Append(pToSplit->m_Indices[iCur]);
			continue;
		}

		sides[curSide]->m_Indices.Append(pToSplit->m_Indices[iCur]);
		if( nextSide == Intersect || nextSide == curSide )
			continue;

		// Do an intersection.
		CEditVert &A = pToSplit->Pt(iCur);
		CEditVert &B = pToSplit->Pt(iNext);

		t = -g_EditPointDots[iCur] / (g_EditPointDots[iNext] - g_EditPointDots[iCur]);
		ASSERT( t >= 0 && t <= 1 );

		newPt = A + ( (B - A) * t );
		verts.Append( newPt );

		sides[0]->m_Indices.Append( (WORD)verts.LastI() );
		sides[1]->m_Indices.Append( (WORD)verts.LastI() );
	}

	sides[0]->CopyAttributes( pToSplit );
	sides[1]->CopyAttributes( pToSplit );
}


// 0x00410720
void CEditPlane::SplitPoly( CBasePoly *pToSplit, CBasePoly *sides[2], CEditVertArray &verts1, CEditVertArray &verts2 )
{
	CEditVertArray	*vertSides[2] = { &verts1, &verts2 };

	WORD			iCur, iNext;
	PolySide		curSide, nextSide;
	CEditVert		newPt;
	CReal			t;


	nextSide = g_EditPointSides[0];
	for( iCur=0; iCur < pToSplit->NumVerts(); iCur++ )
	{
		iNext = iCur+1;
		if( iNext >= pToSplit->NumVerts() )
			iNext = 0;

		curSide = nextSide;
		nextSide = g_EditPointSides[iNext];


		if( curSide == Intersect )
		{
			vertSides[0]->Append( pToSplit->Pt(iCur) );
			vertSides[1]->Append( pToSplit->Pt(iCur) );

			sides[0]->m_Indices.Append( (WORD)vertSides[0]->LastI() );
			sides[1]->m_Indices.Append( (WORD)vertSides[1]->LastI() );
			continue;
		}

		vertSides[curSide]->Append( pToSplit->Pt(iCur) );
		sides[curSide]->m_Indices.Append( (WORD)vertSides[curSide]->LastI() );
		if( nextSide == Intersect || nextSide == curSide )
			continue;

		// Do an intersection.
		CEditVert &A = pToSplit->Pt(iCur);
		CEditVert &B = pToSplit->Pt(iNext);

		t = -g_EditPointDots[iCur] / (g_EditPointDots[iNext] - g_EditPointDots[iCur]);
		ASSERT( t >= 0 && t <= 1 );

		newPt = A + ( (B - A) * t );

		vertSides[0]->Append( newPt );
		vertSides[1]->Append( newPt );

		sides[0]->m_Indices.Append( (WORD)vertSides[0]->LastI() );
		sides[1]->m_Indices.Append( (WORD)vertSides[1]->LastI() );
	}

	sides[0]->CopyAttributes( pToSplit );
	sides[1]->CopyAttributes( pToSplit );
}
