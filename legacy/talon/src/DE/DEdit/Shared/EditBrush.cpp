//------------------------------------------------------------------
//
//	FILE	  : EditBrush.cpp
//
//	PURPOSE	  : Implements the CEditBrush class.
//
//	CREATED	  : November 12 1996
//
//------------------------------------------------------------------

// talon: TProcessor.exe 0x0040b3a0..0x0040f3a0 (progress/TProcessor_map.md),
// talon: written from the image. The debug Processor.exe of os_ltdev
// talon: (dbg 0x0040d630..0x00411860) is the same code with asserts, and
// talon: Build 69's EditBrush.cpp (legacy/jupiter) gives most of the names
// talon: and statements. The 1998 brush has WORD indices and no texture
// talon: or LTA code.
// talon:
// talon: The image's order: the template copies that the module uses first
// talon: (DeleteAndClearArray for the polies 0x0040b3a0 and the brushes
// talon: 0x0040b3f0, CMoArray<WORD>::FindElement 0x0040b440 and Insert
// talon: 0x0040b490), the module's functions (0x0040b580..0x0040e750), then
// talon: the other template and inline copies (0x0040e750..0x0040f3a0).

#include "EditPoly.h"
#include "abstractio.h"


// talon: 2001 has MAX_CREAL in bdefs.h; where 1998 had it is not known.
#ifndef MAX_CREAL
	#define MAX_CREAL	1E+37
#endif


// 0x0040b580
CEditBrush::CEditBrush()
{
	m_Type = Node_Brush;

	m_pBspTree = NULL;
	m_Unknown_d0 = 1;

	m_Polies.SetCacheSize( 15 );
	m_Points.SetCacheSize( 15 );

	m_R = m_G = m_B = 255;
}


// 0x0040b700 (no caller)
CEditBrush::CEditBrush( CEditBrush &copyFrom )
{
	m_Type = Node_Brush;
	CopyEditBrush( &copyFrom );
}


// 0x0040b850
CEditBrush::~CEditBrush()
{
	Term();
}


// 0x0040b950
void CEditBrush::Term()
{
	DeleteAndClearArray( m_Polies );
	m_Points.Term();

	CWorldNode::Term();
}


// 0x0040b990
void CEditBrush::DoCopy( CWorldNode *pOther )
{
	CopyEditBrush( pOther->AsBrush() );
	CWorldNode::DoCopy( pOther );
}


// 0x0040b9c0. talon: two retail bugs (RETAIL_BUGS.md): the WORD counters
// talon: never reach a count over 65535, and the polies after one that fails
// talon: to load are left as SetSize allocated them.
BOOL CEditBrush::LoadTBW( CAbstractIO &InFile, CStringHolder *pStringHolder, DWORD unused )
{
	DWORD	nPoints, nPolies;
	WORD	i;

	Term();

	InFile >> m_R >> m_G >> m_B;

	InFile >> nPoints;
	m_Points.SetSize( nPoints );

	for( i=0; i < nPoints; i++ )
		InFile >> m_Points[i].x >> m_Points[i].y >> m_Points[i].z;

	InFile >> nPolies;
	m_Polies.SetSize( nPolies );

	for( i=0; i < nPolies; i++ )
	{
		m_Polies[i] = new CEditPoly( this );
		if( !m_Polies[i]->LoadEditPolyTBW(InFile, pStringHolder, unused) )
			return FALSE;
	}

	return TRUE;
}


// 0x0040bbf0. talon: with bTextureInfo, each poly is saved as its texture
// talon: (0x00411240) and its triangles.
void CEditBrush::SaveTBW( CAbstractIO &OutFile, BOOL bTextureInfo )
{
	DWORD		i, k;
	CEditPoly	*pPoly;

	OutFile << m_R << m_G << m_B;

	OutFile << m_Points.GetSize();
	for( i=0; i < m_Points.GetSize(); i++ )
		OutFile << m_Points[i].x << m_Points[i].y << m_Points[i].z;

	OutFile << m_Polies.GetSize();
	for( i=0; i < m_Polies.GetSize(); i++ )
	{
		pPoly = m_Polies[i];

		if( bTextureInfo )
		{
			pPoly->SaveTextureInfoTBW( OutFile );

			OutFile << pPoly->m_Triangles.GetSize();
			for( k=0; k < pPoly->m_Triangles.GetSize(); k++ )
				pPoly->m_Triangles[k]->SaveBasePolyTBW( OutFile );
		}
		else
		{
			pPoly->SaveEditPolyTBW( OutFile );
		}
	}
}


// 0x0040be70 (no caller). talon: name ours. Retail bug (RETAIL_BUGS.md):
// talon: the "center" is half the extent, not the middle of the box.
void CEditBrush::Scale( CReal scale )
{
	DWORD	i;

	UpdateBoundingInfo();
	CVector center = (m_BoundingBox.m_Max - m_BoundingBox.m_Min) * 0.5f;

	for( i=0; i < m_Points; i++ )
		m_Points[i] = center + (m_Points[i] - center) * scale;

	for( i=0; i < m_Polies; i++ )
	{
		m_Polies[i]->UpdatePlane();
		m_Polies[i]->UpdateTriangles();
	}
}


// 0x0040c110 (no caller). talon: name ours: TRUE when a point of a poly
// talon: is more than 0.1 in front of the plane of a poly.
BOOL CEditBrush::IsConcave()
{
	DWORD		i, j, k;
	CEditPoly	*pPoly, *pOther;

	for( i=0; i < m_Polies; i++ )
	{
		pPoly = m_Polies[i];

		for( j=0; j < m_Polies; j++ )
		{
			pOther = m_Polies[j];

			for( k=0; k < pOther->NumVerts(); k++ )
			{
				if( (pPoly->Normal().Dot(pOther->Pt(k)) - pPoly->Dist()) > 0.1 )
					return TRUE;
			}
		}
	}

	return FALSE;
}


// 0x0040c210
void CEditBrush::CopyEditBrush( CEditBrush *pOther )
{
	DWORD	i;

	m_Polies.SetSize( pOther->m_Polies.GetSize() );
	for( i=0; i < pOther->m_Polies; i++ )
	{
		m_Polies[i] = new CEditPoly;
		m_Polies[i]->CopyEditPoly( pOther->m_Polies[i], TRUE );
		m_Polies[i]->m_pBrush = this;
	}

	m_Points.CopyArray( pOther->m_Points );
	m_BoundingBox.m_Min = pOther->m_BoundingBox.m_Min;
	m_BoundingBox.m_Max = pOther->m_BoundingBox.m_Max;
}


// 0x0040c340 (no caller)
WORD CEditBrush::FindPolyWithEdge( WORD iStart, WORD v1, WORD v2 )
{
	WORD		p, i;
	CEditPoly	*pPoly;

	for( p=iStart; p < m_Polies; p++ )
	{
		pPoly = m_Polies[p];
		for( i=0; i < pPoly->m_Indices; i++ )
		{
			if( (pPoly->m_Indices[i] == v2) &&
				(pPoly->m_Indices[(i < pPoly->m_Indices.GetSize()-1) ? (i+1) : 0] == v1) )
				return p;
		}
	}

	return 0xFFFF;
}


// 0x0040c400 (no caller)
WORD CEditBrush::FindPolyWithPoints( WORD index1, WORD index2 )
{
	WORD		i;
	CEditPoly	*pPoly;

	for( i=0; i < m_Polies; i++ )
	{
		pPoly = m_Polies[i];

		if( (pPoly->m_Indices.FindElement(index1) != BAD_INDEX) &&
			(pPoly->m_Indices.FindElement(index2) != BAD_INDEX) )
			return i;
	}

	return 0xFFFF;
}


// 0x0040c480 (no caller)
BOOL CEditBrush::FindPoliesWithEdge( WORD v1, WORD v2, CEditPoly* &pPoly1, CEditPoly* &pPoly2, DWORD &nContaining )
{
	DWORD	i, index;

	nContaining = 0;

	pPoly1 = pPoly2 = NULL;
	for( i=0; i < m_Polies; i++ )
	{
		CMoWordArray	&indices = m_Polies[i]->m_Indices;

		if( (index = indices.FindElement(v1)) != BAD_INDEX )
		{
			if( indices.Next(index) == v2 )
			{
				++nContaining;
				pPoly1 = m_Polies[i];
			}
			else if( indices.Prev(index) == v2 )
			{
				++nContaining;
				pPoly2 = m_Polies[i];
			}
		}
	}

	return (pPoly1 && pPoly2) && (nContaining == 2);
}


// 0x0040c5e0 (no caller)
WORD CEditBrush::FindClosestVert( CVector &vec )
{
	WORD	i, iMin = 0xFFFF;
	CReal	dist, minDist=(CReal)MAX_CREAL;

	for( i=0; i < (WORD)m_Points.GetSize(); i++ )
	{
		dist = (m_Points[i] - vec).Mag();
		if( dist < minDist )
		{
			iMin = i;
			minDist = dist;
		}
	}

	return iMin;
}


// 0x0040c6b0 (no caller)
void CEditBrush::RemovePolyVerts( CMoWordArray &indices, CMoArray<CEditPoly*> &exclude, CMoArray<CEditPoly*> &changedPolies )
{
	DWORD		i, k, index;
	CEditPoly	*pPoly;

	for( i=0; i < m_Polies; i++ )
	{
		pPoly = m_Polies[i];

		if( exclude.FindElement(pPoly) == BAD_INDEX )
		{
			for( k=0; k < indices; k++ )
			{
				index = pPoly->m_Indices.FindElement( indices[k] );
				if( (index != BAD_INDEX) && (pPoly->m_Indices >= 4) )
				{
					if( (changedPolies > 0) && (changedPolies[changedPolies.GetSize()-1] != pPoly) )
						changedPolies.Append( pPoly );

					pPoly->m_Indices.Remove( index );
				}
			}
		}
	}
}


// 0x0040c7b0
void CEditBrush::RemoveVertex( WORD iVert )
{
	for( DWORD i=0; i < m_Polies; i++ )
		m_Polies[i]->DecrementPoints( iVert );

	m_Points.Remove( iVert );
}


// 0x0040c810
void CEditBrush::RemoveUnusedVerts()
{
	CMoByteArray	vertsUsed;
	DWORD			i, k, nRemoved=0;

	vertsUsed.SetSize( m_Points.GetSize() );
	memset( vertsUsed.GetArray(), 0, vertsUsed.GetSize() );

	for( i=0; i < m_Polies; i++ )
		for( k=0; k < m_Polies[i]->m_Indices; k++ )
			vertsUsed[ m_Polies[i]->m_Indices[k] ] = TRUE;

	for( i=0; i < vertsUsed; i++ )
	{
		if( !vertsUsed[i] )
		{
			RemoveVertex( (WORD)(i - nRemoved) );
			nRemoved++;
		}
	}
}


// 0x0040c980 (no caller). talon: the thresholds are not read.
void CEditBrush::RemoveExtraEdges( CReal normalThresh, CReal distThresh )
{
	short		i, p;
	WORD		iPoly;
	CEditPoly	*pPoly, *pOther;

	for( p=0; p < (int)m_Polies.GetSize(); p++ )
	{
		pPoly = m_Polies[p];

		for( i=0; i < (int)pPoly->m_Indices.GetSize(); i++ )
		{
			iPoly = FindPolyWithEdge( p+1, pPoly->m_Indices[i], pPoly->m_Indices[((DWORD)i < pPoly->m_Indices.GetSize()-1) ? (i+1) : 0] );
			if( iPoly != 0xFFFF )
			{
				pOther = m_Polies[iPoly];

				pPoly->m_Plane.GetPolySide( pOther );
				if( (pPoly->Normal().Dot(pOther->Normal()) > 0.0f) && (g_nEditIntersect == pOther->m_Indices.GetSize()) )
				{
					JoinPolygons( pPoly, pOther, pPoly->m_Indices[i], pPoly->m_Indices[((DWORD)i < pPoly->m_Indices.GetSize()-1) ? (i+1) : 0] );
					i = p = -1;
					break;
				}
			}
		}
	}
}


// 0x0040cb00 (no caller)
void CEditBrush::ChangeVertexReferences( WORD from, WORD to )
{
	for( DWORD i=0; i < m_Polies; i++ )
	{
		for( DWORD k=0; k < m_Polies[i]->m_Indices; k++ )
			if( m_Polies[i]->m_Indices[k] == from )
				m_Polies[i]->m_Indices[k] = to;
	}
}


// 0x0040cba0 (no caller)
void CEditBrush::UpdatePlanes()
{
	for( DWORD i=0; i < m_Polies; i++ )
		m_Polies[i]->UpdatePlane();
}


// 0x0040cbd0 (no caller)
void CEditBrush::UpdateTriangles()
{
	for( DWORD i=0; i < m_Polies; i++ )
		m_Polies[i]->UpdateTriangles();
}


// 0x0040cc00 (no caller)
void CEditBrush::SetupBaseTextureSpace()
{
	for( DWORD i=0; i < m_Polies; i++ )
		m_Polies[i]->SetupBaseTextureSpace();
}


// 0x0040cc30
CEditPoly* CEditBrush::JoinPolygons( CEditPoly *pPoly1, CEditPoly *pPoly2, WORD v1, WORD v2 )
{
	CEditPoly		*pNew;
	WORD			i, temp, i1, i2;
	WORD			iPoly1, iPoly2;
	WORD			nPtsAdded;
	CMoWordArray	&indices1 = pPoly1->m_Indices;
	CMoWordArray	&indices2 = pPoly2->m_Indices;


	iPoly1 = (WORD)m_Polies.FindElement( pPoly1 );
	iPoly2 = (WORD)m_Polies.FindElement( pPoly2 );

	i1 = (WORD)indices2.FindElement( v1 );
	i2 = (WORD)indices2.FindElement( v2 );

	if( i2 == indices2.NextI(i1) )
	{
		temp = v1;
		v1 = v2;
		v2 = temp;
	}


	// Join the two.
	pNew = new CEditPoly;
	pNew->CopyEditPoly( pPoly1 );

	pNew->m_Indices.Term();
	for( i = (WORD)indices1.NextI(indices1.FindElement(v2)); indices1[i] != v1; i = (WORD)indices1.NextI(i) )
		pNew->m_Indices.Append( indices1[i] );

	nPtsAdded = 0;
	for( i = (WORD)indices2.FindElement(v1); nPtsAdded < indices2; i = (WORD)indices2.NextI(i) )
	{
		pNew->m_Indices.Append( indices2[i] );
		++nPtsAdded;
	}


	pNew->RemoveCollinearVertices();

	// Delete the old polies and replace them with the new one.
	m_Polies[iPoly1] = pNew;
	m_Polies.Remove(iPoly2);

	delete pPoly1;
	delete pPoly2;

	return pNew;
}


// 0x0040cee0. talon: the debug image asserts m_Points > 0 first (line
// talon: 484, dbg 0x0040fc6d).
void CEditBrush::UpdateBoundingInfo()
{
	ASSERT( m_Points > 0 );

	if( m_Points )
	{
		m_BoundingBox.Init( m_Points[0] );
		for( DWORD i=1; i < m_Points; i++ )
			m_BoundingBox.Extend( m_Points[i] );
	}
}


// talon: the BSP code (0x0040d010..0x0040e750). Monolith's names are not
// talon: known (Build 69 keeps only MakeCap and a SimpleSplitBrush that
// talon: comes from 0x0040d140); the other names are ours. The tree's
// talon: nodes are CEditPolys: each one's two children are at +0x24
// talon: (BackSide) and +0x28 (FrontSide), and CEditBrush::m_pBspTree is the
// talon: root.


// 0x0040d010 (no caller). talon: name ours. Splits pToSplit on pCutter's
// talon: tree. TRUE when there are pieces on both sides; the pieces outside
// talon: are in outside.
BOOL CEditBrush::CarveBrush( CEditBrush *pToSplit, CEditBrush *pCutter, CMoArray<CEditBrush*> &outside )
{
	CMoArray<CEditBrush*>	inside;
	CMoArray<CEditBrush*>	*lists[2];
	DWORD					nInside, nOutside;

	lists[0] = &inside;
	lists[1] = &outside;

	SplitBrushOnTree( pCutter->m_pBspTree, pToSplit, lists );

	nOutside = lists[1]->GetSize();
	nInside = lists[0]->GetSize();

	DeleteAndClearArray( *lists[0] );

	if( (nInside == 0) || (nOutside == 0) )
	{
		DeleteAndClearArray( outside );
		return FALSE;
	}

	return TRUE;
}


// 0x0040d140. talon: name ours. Build 69's SimpleSplitBrush comes from it:
// talon: the unused sides[2] is there too.
void CEditBrush::SplitBrushOnTree( CEditPoly *pRoot, CEditBrush *pToSplit, CMoArray<CEditBrush*> *lists[2] )
{
	CBasePoly		*newPolies[2];
	CEditPoly		*pPoly, *pNewPoly, *pCap;
	CEditBrush		*newBrushes[2];
	PolySide		side;
	DWORD			i, k;


	newBrushes[0] = new CEditBrush;
	newBrushes[1] = new CEditBrush;

	CMoArray<CEditPoly*> sides[2];

	// Classify the sides that each poly is on.
	for( i=0; i < pToSplit->m_Polies; i++ )
	{
		pPoly = pToSplit->m_Polies[i];

		side = pRoot->m_Plane.GetPolySide( pPoly );
		if( side == Intersect )
		{
			newPolies[0] = new CEditPoly( newBrushes[0] );
			newPolies[1] = new CEditPoly( newBrushes[1] );

			pRoot->m_Plane.SplitPoly( pPoly, newPolies, newBrushes[0]->m_Points, newBrushes[1]->m_Points );

			((CEditPoly*)newPolies[0])->UpdateTriangles();
			((CEditPoly*)newPolies[1])->UpdateTriangles();

			newBrushes[0]->m_Polies.Append( (CEditPoly*)newPolies[0] );
			newBrushes[1]->m_Polies.Append( (CEditPoly*)newPolies[1] );
		}
		else
		{
			pNewPoly = new CEditPoly( pPoly );
			pNewPoly->m_pBrush = newBrushes[side];
			pNewPoly->m_Indices.Term();

			for( k=0; k < pPoly->NumVerts(); k++ )
			{
				newBrushes[side]->m_Points.Append( pPoly->Pt(k) );
				pNewPoly->m_Indices.Append( (WORD)(newBrushes[side]->m_Points.GetSize() - 1) );
			}

			pNewPoly->m_pBrush = newBrushes[side];
			newBrushes[side]->m_Polies.Append( pNewPoly );
		}
	}


	// If it was split, add a 'cap' polygon from pRoot.
	if( (newBrushes[0]->m_Polies > 0) && (newBrushes[1]->m_Polies > 0) )
	{
		pCap = MakeCap( pRoot, pToSplit, newBrushes[BackSide] );
		newBrushes[BackSide]->m_Polies.Append( pCap );

		pCap = MakeCap( pRoot, pToSplit, newBrushes[FrontSide] );
		pCap->Flip();

		newBrushes[FrontSide]->m_Polies.Append( pCap );
		newBrushes[FrontSide]->RemoveUnusedVerts();
	}

	for( i=0; i < 2; i++ )
	{
		if( newBrushes[i]->m_Polies < 4 )
			newBrushes[i]->Term();

		if( newBrushes[i]->m_Polies == 0 )
		{
			delete newBrushes[i];
		}
		else if( pRoot->m_Sides[i] )
		{
			SplitBrushOnTree( pRoot->m_Sides[i], newBrushes[i], lists );
			delete newBrushes[i];
		}
		else
		{
			lists[i]->Append( newBrushes[i] );
		}
	}
}


// 0x0040d5f0. Build 69's MakeCap, but the cap is centred on the plane
// (Normal * Dist), not on the base's first point, and is 10000 wide.
// talon: retail bug (RETAIL_BUGS.md): the front piece of a split is
// talon: deleted as a CBasePoly (0x0040ddd7), so its triangles stay.
CEditPoly* CEditBrush::MakeCap( CEditPoly *pCapBase, CEditBrush *pChopper, CEditBrush *pCapBrush )
{
	CEditPoly	*pCap;
	DWORD		i;

	CReal		size = 10000.0f;
	CVector		points[4];
	CVector		u, v, basePt;
	PolySide	side;

	CBasePoly	*newPolies[2];


	// Build the cap (make a huge poly out of the base cap).
	pCap = new CEditPoly( pCapBrush );
	pCap->CopyAttributes( pCapBase );

	u = pCapBase->Pt(1) - pCapBase->Pt(0);
	v = u.Cross( pCapBase->Normal() );

	u.Norm();
	u *= size;
	v.Norm();
	v *= size;

	pCap->m_Indices.SetSize(4);

	basePt = pCapBase->Normal() * pCapBase->Dist();

	for( i=0; i < 4; i++ )
		pCap->m_Indices[i] = (WORD)(pCapBrush->m_Points + i);

	points[0] = ( basePt + (-u + v) );
	points[1] = ( basePt + ( u + v) );
	points[2] = ( basePt + ( u - v) );
	points[3] = ( basePt + (-u - v) );

	for( i=0; i < 4; i++ )
		pCapBrush->m_Points.Append( points[i] );

	// Make sure the polygon goes the right way.
	pCap->UpdatePlane();
	if( pCap->Normal().Dot(pCapBase->Normal()) < 0.0f )
		pCap->Flip();


	// Chop the cap up on the chopper brush.
	for( i=0; i < pChopper->m_Polies; i++ )
	{
		side = pChopper->m_Polies[i]->m_Plane.GetPolySide( pCap );

		if( g_nEditIntersect == pCap->NumVerts() )
		{
		}
		else
		{
			if( side == Intersect )
			{
				newPolies[0] = new CEditPoly( pCapBrush );
				newPolies[1] = new CEditPoly( pCapBrush );

				pChopper->m_Polies[i]->m_Plane.SplitPoly( pCap, newPolies, pCapBrush->m_Points );

				delete newPolies[FrontSide];
				delete pCap;
				pCap = (CEditPoly*)newPolies[BackSide];
			}
		}
	}

	pCap->UpdateTriangles();
	return pCap;
}


// 0x0040de30 (no caller). talon: name ours. Returns a copy of pSrc with its
// talon: polies split on pCutter's tree; for each side whose bKeep is set,
// talon: the pieces on it are kept and startIndex is where they start in
// talon: the new brush's m_Polies. Retail bug (RETAIL_BUGS.md): the first
// talon: new brush is never used or freed.
CEditBrush* CEditBrush::SplitBrushPolies( CEditBrush *pSrc, CEditBrush *pCutter, BOOL bKeep[2], DWORD startIndex[2] )
{
	CEditBrush	*pNew = new CEditBrush;
	CMoArray<CEditPoly*>	sides[2];
	WORD		i;

	pNew = new CEditBrush;
	pNew->CopyEditBrush( pSrc );

	SplitPolyList( pCutter->m_pBspTree, pNew, pNew->m_Polies, sides );
	pNew->m_Polies.Term();

	for( i=0; i < 2; i++ )
	{
		if( bKeep[i] )
		{
			startIndex[i] = pNew->m_Polies.GetSize();
			pNew->m_Polies.AppendArray( sides[i] );
		}
		else
		{
			DeleteAndClearArray( sides[i] );
		}
	}

	pNew->RemoveUnusedVerts();
	return pNew;
}


// 0x0040dfc0. talon: name ours (Build 69 names a SplitPolyList with
// talon: ChopUpBrush in a comment).
void CEditBrush::SplitPolyList( CEditPoly *pRoot, CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> outSides[2] )
{
	CMoArray<CEditPoly*>	sides[2];
	CBasePoly				*newPolies[2];
	PolySide				side;
	DWORD					i;

	for( i=0; i < polies; i++ )
	{
		side = pRoot->m_Plane.GetPolySide( polies[i] );
		if( side == Intersect )
		{
			newPolies[0] = new CEditPoly( pBrush );
			newPolies[1] = new CEditPoly( pBrush );

			pRoot->m_Plane.SplitPoly( polies[i], newPolies, pBrush->m_Points );

			sides[0].Append( (CEditPoly*)newPolies[0] );
			sides[1].Append( (CEditPoly*)newPolies[1] );

			delete polies[i];
		}
		else
		{
			sides[side].Append( polies[i] );
		}
	}

	polies.Term();

	for( i=0; i < 2; i++ )
	{
		if( pRoot->m_Sides[i] )
			SplitPolyList( pRoot->m_Sides[i], pBrush, sides[i], outSides );
		else
			outSides[i].AppendArray( sides[i] );
	}
}


// 0x0040e240 (no caller). talon: name ours. A copy of the brush whose polies
// talon: are the nodes of its BSP tree (m_pBspTree).
CEditBrush* CEditBrush::MakeBspBrush()
{
	CMoArray<CEditPoly*>	nodes;
	CEditBrush				*pBrush;

	pBrush = new CEditBrush;
	pBrush->CopyEditBrush( this );

	pBrush->m_pBspTree = BuildBsp( pBrush, pBrush->m_Polies, nodes );
	if( pBrush->m_pBspTree )
		nodes.Append( pBrush->m_pBspTree );

	DeleteAndClearArray( pBrush->m_Polies );
	pBrush->m_Polies.CopyArray( nodes );
	pBrush->RemoveUnusedVerts();

	return pBrush;
}


// 0x0040e370. talon: name ours. Each node is a new poly; nodes gets every
// talon: node but the root.
CEditPoly* CEditBrush::BuildBsp( CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> &nodes )
{
	CMoArray<CEditPoly*>	sides[2];
	CEditPoly				*pRoot;

	if( polies.GetSize() == 0 )
		return NULL;

	if( polies.GetSize() == 1 )
		return new CEditPoly( polies.GetArray()[0] );

	pRoot = ChooseRoot( pBrush, polies, sides );

	pRoot->m_Sides[0] = BuildBsp( pBrush, sides[0], nodes );
	pRoot->m_Sides[1] = BuildBsp( pBrush, sides[1], nodes );

	if( pRoot->m_Sides[0] )
		nodes.Append( pRoot->m_Sides[0] );

	if( pRoot->m_Sides[1] )
		nodes.Append( pRoot->m_Sides[1] );

	DeleteAndClearArray( sides[0] );
	DeleteAndClearArray( sides[1] );

	return pRoot;
}


// 0x0040e560. talon: name ours. The first poly is the root; the others go
// talon: to its sides, split where they cross it.
CEditPoly* CEditBrush::ChooseRoot( CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> sides[2] )
{
	CEditPoly	*pRoot;
	CBasePoly	*newPolies[2];
	PolySide	side;
	DWORD		i;

	pRoot = new CEditPoly( polies[0] );

	for( i=1; i < polies; i++ )
	{
		side = pRoot->m_Plane.GetPolySide( polies[i] );
		if( side == Intersect )
		{
			newPolies[0] = new CEditPoly( pBrush );
			newPolies[1] = new CEditPoly( pBrush );

			pRoot->m_Plane.SplitPoly( polies[i], newPolies, pBrush->m_Points );

			sides[0].Append( (CEditPoly*)newPolies[0] );
			sides[1].Append( (CEditPoly*)newPolies[1] );
		}
		else
		{
			sides[side].Append( new CEditPoly(polies[i]) );
		}
	}

	return pRoot;
}
