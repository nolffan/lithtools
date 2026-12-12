//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditBrush.cpp
//
//	PURPOSE	  : Implements the CEditBrush class.
//
//	CREATED	  : November 12 1996
//
//
//------------------------------------------------------------------

// talon: the 2001 one, 0x40d6f0..0x40eae0 (then the CMoArray<CEditVert>
// it instantiates, its vtable 0x4747dc; among that template code, 0x40e7c0
// is a CMoArray<T*> destructor, vtable 0x47483c, T not known, inside the
// function table's 0x40e790 row), written from the image: Build 69's but
// for the CEditPoly and CEditVert it has, LoadTBW and SaveTBW. Build 69's
// other CEditBrush methods are not in the image.

// Includes....
#include "bdefs.h"
#include "processing.h"
#include "editbrush.h"
#include "editpoly.h"


#ifndef TOOLS_2000

// talon: NOLF's brush splitter, 0x412770..0x4134f0: MakeCap,
// SimpleSplitBrush and the BSP walk that calls it. Nothing that the
// processor runs calls them. The link keeps them because each icl object's
// .data1 has the exception tables of its functions with an EH frame, and
// these tables point into the functions (MakeCap and SimpleSplitBrush have
// one; the walk is kept by its caller, 0x414a40, which has one). The 2000
// tools (LandExport) do not have them.

#include "editplane.h"
#include "node_ops.h"

CEditBrush* no_CreateNewBrush(CEditRegion *pRegion, CWorldNode *pParent);

// talon: CEditPoly's BSP child on side i (EditPoly.h).
static inline CEditPoly*& BspSide( CEditPoly *pPoly, int i )
{
	return (&pPoly->m_Side0)[i];
}


// talon: 0x412770: Build 69's, with one texture (SetTextureSpace, 0x412964)
// and the cap's triangles made at the end (0x412e0f). The cap's brush is
// not set again after CopyAttributes.
// talon: retail bug (RETAIL_BUGS.md): the front piece of a split is
// deleted as a CBasePoly (0x412dbb), so its triangles stay.
CEditPoly* MakeCap( CEditPoly *pCapBase, CEditBrush *pChopper, CEditBrush *pCapBrush )
{
	CEditPoly	*pCap;
	uint32		i;
	
	CReal		size = 20000.0f;
	CVector		points[4];
	PolySide	side;

	CBasePoly	*newPolies[2];


	// Build the cap (make a huge poly out of the base cap).
	pCap = new CEditPoly( pCapBrush );
	pCap->CopyAttributes( pCapBase );
	pCapBase->UpdatePlane();

	CVector u = pCapBase->Pt(1) - pCapBase->Pt(0);
	CVector v = u.Cross( pCapBase->Normal() );

	u.Norm();
	v.Norm();

	// Set up the texture space for the cap
	pCap->SetTextureSpace(CVector(0.0f,0.0f,0.0f), u,v);

	u *= size;
	v *= size;

	pCap->m_Indices.SetSize(4);

	CVector basePt = (CVector&)pCapBase->Pt(0);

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
	if( pCap->Normal().Dot(pCapBase->Normal()) < 0 )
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


// talon: 0x412e90: Build 69's, with the 1998 one's triangles for the split
// pieces (0x4131fc) and its unused sides[2]. No RefreshAllProperties or
// UpdateBrushGeometry.
void SimpleSplitBrush( CEditRegion *pRegion, CEditPoly *pRoot, CEditBrush *pToSplit, CEditBrush *newBrushes[2] )
{
	CBasePoly *newPolies[2];
	CEditPoly *pPoly, *pNewPoly, *pCap;

	PolySide side;
	CMoArray<CEditPoly*> sides[2];
	uint32 i, k;
	

	newBrushes[0] = no_CreateNewBrush(pRegion, NULL);
	newBrushes[1] = no_CreateNewBrush(pRegion, NULL);

	newBrushes[0]->m_PropList.CopyValues(&pToSplit->m_PropList);
	newBrushes[1]->m_PropList.CopyValues(&pToSplit->m_PropList);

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
			pNewPoly = new CEditPoly(pPoly);
			pNewPoly->m_pBrush = newBrushes[side];
			pNewPoly->m_Indices.Term();

			for( k=0; k < pPoly->NumVerts(); k++ )
			{
				newBrushes[side]->m_Points.Append( pPoly->Pt(k) );
				pNewPoly->m_Indices.Append( (WORD)newBrushes[side]->m_Points.LastI() );
			}

			newBrushes[side]->m_Polies.Append( pNewPoly );
		}
	}


	if (!pToSplit->IsOpen())
	{
		// If it was split, add a 'cap' polygon from pRoot.
		if( (newBrushes[0]->m_Polies > 0) && (newBrushes[1]->m_Polies > 0) )
		{
			pCap = MakeCap( pRoot, pToSplit, newBrushes[BackSide] );
			newBrushes[BackSide]->m_Polies.Append( pCap );

			pCap = MakeCap( pRoot, pToSplit, newBrushes[FrontSide] );
			pCap->Flip();

			newBrushes[FrontSide]->m_Polies.Append( pCap );
			newBrushes[FrontSide]->RemoveUnusedVerts();

			// And join the new polygons to the old polygons
			newBrushes[0]->RemoveDuplicatePoints(0.01f);
			newBrushes[1]->RemoveDuplicatePoints(0.01f);
		}
	}
}


// talon: 0x413350 (name ours, the 1998 one's): splits pToSplit on the BSP
// of polies at pRoot. A piece with fewer than four polies is destroyed;
// lists[side] gets each piece that reaches a leaf.
void SplitBrushOnTree( CEditRegion *pRegion, CEditPoly *pRoot, CEditBrush *pToSplit, CMoArray<CEditBrush*> *lists[2] )
{
	CEditBrush	*newBrushes[2];
	uint32		i;

	SimpleSplitBrush( pRegion, pRoot, pToSplit, newBrushes );

	for( i=0; i < 2; i++ )
	{
		if( newBrushes[i]->m_Polies < 4 )
		{
			no_DestroyNode( pRegion, newBrushes[i], FALSE );
		}
		else if( BspSide( pRoot, i ) )
		{
			SplitBrushOnTree( pRegion, BspSide( pRoot, i ), newBrushes[i], lists );
			no_DestroyNode( pRegion, newBrushes[i], FALSE );
		}
		else
		{
			lists[i]->Append( newBrushes[i] );
		}
	}
}

#endif // TOOLS_2000


// 0x40d6f0; Build 69's.
CEditBrush::CEditBrush()
{
	m_Type			= Node_Brush;

	m_Unknown_ac	= 1;		// talon: 0x40d7cf
	m_pBspTree		= NULL;

	m_Polies.SetCacheSize( 15 );
	m_Points.SetCacheSize( 15 );

	r = g = b = 255;

}


#ifndef TOOLS_2000
// talon: NOLF's (0x413610; nothing calls it): the 1998 one's.
CEditBrush::CEditBrush( CEditBrush &copyFrom )
{
	m_Type = Node_Brush;
	CopyEditBrush( &copyFrom );
}
#endif


// 0x40d890; Build 69's.
CEditBrush::~CEditBrush()
{
	Term();
}


// 0x40d960. Build 69's, but the 2001 CEditPoly's destructor is not
// virtual (called directly, 0x40d97b).
void CEditBrush::Term()
{
	DeleteAndClearArray( m_Polies );
	m_Points.Term();

	CWorldNode::Term();
}


// 0x40da00; Build 69's.
void CEditBrush::DoCopy(CWorldNode *pOther)
{
	CopyEditBrush((CEditBrush*)pOther->AsBrush());
	CWorldNode::DoCopy(pOther);
}


// 0x40da20. Build 69's LoadTBW as it was: a third argument handed to each
// poly's loader, WORD counters (the `and $0xffff` at 0x40dae3 and
// 0x40dbcc), each point's coordinates read through m_Points[i] (the array
// reloaded for each, 0x40daba), and no UpdatePlanes or UpdateBoundingInfo
// at the end.
//
// talon: two retail bugs, kept. The WORD counters never reach a count over
// 65535 (the loops do not end). And when a poly fails to load, the
// m_Polies slots after it are left as SetSize allocated them, not
// initialised (BaseNew<CEditPoly*>, 0x40f600), and Term deletes every
// non-NULL slot; the caller (0x410870) has already put the brush in the
// region.
BOOL CEditBrush::LoadTBW( CAbstractIO& InFile, CStringHolder *pStringHolder, uint32 dwUnknown )
{
	//clean up the brush
	Term();

	//load in our color
	InFile >> r >> g >> b;

	//how many points we have
	uint32 nNumPoints;
	InFile >> nNumPoints;

	//resize our point list
	m_Points.SetSize(nNumPoints);

	//read them in
	for( WORD nCurrPoint = 0; nCurrPoint < nNumPoints; nCurrPoint++ )
	{
		//position
		InFile >> m_Points[nCurrPoint].x >> m_Points[nCurrPoint].y >> m_Points[nCurrPoint].z;
	}

	//now read in the polygons
	uint32 nNumPolygons;
	InFile >> nNumPolygons;

	m_Polies.SetSize( nNumPolygons );

	for( WORD nCurrPoly = 0; nCurrPoly < nNumPolygons; nCurrPoly++ )
	{
		m_Polies[nCurrPoly] = new CEditPoly( this );
		if( !m_Polies[nCurrPoly]->LoadEditPolyTBW(InFile, pStringHolder, dwUnknown ) )
			return FALSE;
	}

	return TRUE;
}


// 0x40dc00. Build 69's SaveTBW with a second argument: when it is set,
// each poly is saved as its texture (0x40fcf0) and the CBasePolys of its
// array at 0x5c, the count first.
void CEditBrush::SaveTBW( CAbstractIO& OutFile, BOOL bUnknown )
{
	//write out the brush color
	OutFile << r << g << b;

	//write out the list of points used by this brush
	uint32 nNumPoints = m_Points.GetSize();
	OutFile << nNumPoints;

	for(uint32 nCurrPoint = 0; nCurrPoint < m_Points.GetSize(); nCurrPoint++)
	{
		//position
		OutFile << m_Points[nCurrPoint].x << m_Points[nCurrPoint].y << m_Points[nCurrPoint].z;
	}

	//write out the list of polygons used by this brush
	uint32 nNumPolies = m_Polies.GetSize();
	OutFile << nNumPolies;

	//now write out the polygons
	for(uint32 nCurrPoly = 0; nCurrPoly < m_Polies.GetSize(); nCurrPoly++)
	{
		CEditPoly *pPoly = m_Polies[nCurrPoly];

		if(bUnknown)
		{
			pPoly->SaveTextureInfoTBW(OutFile);

			uint32 nNumBasePolies = pPoly->m_Triangles.GetSize();
			OutFile << nNumBasePolies;

			for(uint32 nCurrBasePoly = 0; nCurrBasePoly < pPoly->m_Triangles.GetSize(); nCurrBasePoly++)
				pPoly->m_Triangles[nCurrBasePoly]->SaveBasePolyTBW(OutFile);
		}
		else
		{
			pPoly->SaveEditPolyTBW(OutFile);
		}
	}
}


// 0x40dd60..0x40df70 (528 bytes; the function table's 0x40ddc2 row is the
// second byte of the call at 0x40ddc1, not a function). Build 69's.
void CEditBrush::CopyEditBrush( CEditBrush *pOther, CStringHolder *pStringHolder )
{
	uint32		i;


	m_Polies.SetSize( pOther->m_Polies.GetSize() );
	for( i=0; i < pOther->m_Polies; i++ )
	{
		m_Polies[i] = new CEditPoly;
		m_Polies[i]->CopyEditPoly( pOther->m_Polies[i], TRUE, pStringHolder );
		m_Polies[i]->m_pBrush = this;
	}

	m_Points.CopyArray( pOther->m_Points );
	m_BoundingBox = pOther->m_BoundingBox;

	r = pOther->r;
	g = pOther->g;
	b = pOther->b;
}


// talon: NOLF's 0x4157c0, near, 172 of 163 bytes: the shipped code keeps
// the result's pointer in ebp and this in ebx (a 4-byte frame), ours the
// pointer in ebx and this in a slot. m_Points.GetSize() <= 0 or == 0, and
// i declared first, give the same bytes (round 4).
// 0x40df80; Build 69's.
CVector CEditBrush::GetUpperLeftCornerPos()
{
	CVector vUpperLeft;
	vUpperLeft.x=0.0f;
	vUpperLeft.y=0.0f;
	vUpperLeft.z=0.0f;

	if (m_Points <= 0)
	{
		return vUpperLeft;
	}

	// Set the intial upper left point
	vUpperLeft=m_Points[0];

	// Find the smallest bounding edge that would appear in the upper left corner of the DEdit windows
	uint32 i;
	for( i=1; i < m_Points; i++ )
	{
		if (m_Points[i].x < vUpperLeft.x)
		{
			vUpperLeft.x=m_Points[i].x;
		}
		if (m_Points[i].y > vUpperLeft.y)
		{
			vUpperLeft.y=m_Points[i].y;
		}
#ifdef TOOLS_2000
		// talon: Build 69's way round in 2000 (both LandExport images: NOLF
		// 0x10001fee loads the point's z first)
		if (m_Points[i].z > vUpperLeft.z)
#else
		// talon: this way round (0x415826 loads the point's z first)
		if (vUpperLeft.z < m_Points[i].z)
#endif
		{
			vUpperLeft.z=m_Points[i].z;
		}
	}

	return vUpperLeft;
}


// 0x40e030; Build 69's.
void CEditBrush::UpdateBSphere()
{
	if(m_Points)
	{
		m_BoundingBox.Init( m_Points[0] );
		for( uint32 i=1; i < m_Points; i++ )
			m_BoundingBox.Extend( m_Points[i] );
	}
}


// talon: NOLF's (0x413cd0), Build 69's but for the planes: each poly's is
// updated in the first loop (0x413cfb), there is no UpdatePlanes.
BOOL CEditBrush::IsOpen()
{
	// If it's got less than 4 polies, it's definately open
	if (m_Polies.GetSize() < 4)
		return TRUE;

	// Keep track of the normal directions..
	uint32 nNormalFlags = 0;
	const uint32 NORMAL_FLAG_XPOS = 1 << 0;
	const uint32 NORMAL_FLAG_XNEG = 1 << 1;
	const uint32 NORMAL_FLAG_YPOS = 1 << 2;
	const uint32 NORMAL_FLAG_YNEG = 1 << 3;
	const uint32 NORMAL_FLAG_ZPOS = 1 << 4;
	const uint32 NORMAL_FLAG_ZNEG = 1 << 5;
	const uint32 NORMAL_FLAG_ALL = (1 << 6) - 1;

	uint32 nPolyLoop;

	for (nPolyLoop = 0; nPolyLoop < m_Polies; ++nPolyLoop)
	{
		m_Polies[nPolyLoop]->UpdatePlane();

		CEditPlane *pPlane = &m_Polies[nPolyLoop]->m_Plane;

		// Update the normal directions flags
		if (pPlane->m_Normal.x > 0)
			nNormalFlags |= NORMAL_FLAG_XPOS;
		if (pPlane->m_Normal.x < 0)
			nNormalFlags |= NORMAL_FLAG_XNEG;
		if (pPlane->m_Normal.y > 0)
			nNormalFlags |= NORMAL_FLAG_YPOS;
		if (pPlane->m_Normal.y < 0)
			nNormalFlags |= NORMAL_FLAG_YNEG;
		if (pPlane->m_Normal.z > 0)
			nNormalFlags |= NORMAL_FLAG_ZPOS;
		if (pPlane->m_Normal.z < 0)
			nNormalFlags |= NORMAL_FLAG_ZNEG;
	}

	// If we didn't find all of the cardinal directions in the brush, it's got an open face
	// (This is useful for doing a quick-check and detects a sub-divided dual-sided polygon)
	if (nNormalFlags != NORMAL_FLAG_ALL)
		return TRUE;

	// We need to be sure there's no duplicate vertices for this to work...
	RemoveDuplicatePoints(0.01f);

	// Run through the polygons looking for un-shared edges
	for (nPolyLoop = 0; nPolyLoop < m_Polies.GetSize(); ++nPolyLoop)
	{
		CEditPoly *pPoly = m_Polies[nPolyLoop];
		for (uint32 nEdgeLoop = 0; nEdgeLoop < pPoly->m_Indices.GetSize(); ++nEdgeLoop)
		{
			uint32 nPolyEdge[2];

			nPolyEdge[0] = pPoly->m_Indices[nEdgeLoop];
			nPolyEdge[1] = pPoly->m_Indices.Next(nEdgeLoop);

			bool bFoundEdge = false;

			for (uint32 nOtherPolyLoop = 0; (!bFoundEdge) && (nOtherPolyLoop < m_Polies.GetSize()); ++nOtherPolyLoop)
			{
				if (nOtherPolyLoop == nPolyLoop)
					continue;

				CEditPoly *pOtherPoly = m_Polies[nOtherPolyLoop];

				for (uint32 nOtherEdgeLoop = 0; (!bFoundEdge) && (nOtherEdgeLoop < pOtherPoly->m_Indices.GetSize()); ++nOtherEdgeLoop)
				{
					uint32 nOtherEdge[2];

					nOtherEdge[0] = pOtherPoly->m_Indices[nOtherEdgeLoop];
					nOtherEdge[1] = pOtherPoly->m_Indices.Next(nOtherEdgeLoop);

					// Compare the poly edge and the other edge, in both directions
					bFoundEdge = ((nPolyEdge[0] == nOtherEdge[0]) && (nPolyEdge[1] == nOtherEdge[1])) ||
						((nPolyEdge[0] == nOtherEdge[1]) && (nPolyEdge[1] == nOtherEdge[0]));
				}
			}

			// Found an un-shared edge..  This brush seems open..
			if (!bFoundEdge)
				return TRUE;
		}
	}

	return FALSE;
}


// talon: NOLF's (0x414070): Build 69's, with a WORD index.
void CEditBrush::RemoveVertex( WORD iVert )
{
	for( uint32 i=0; i < m_Polies; i++ )
		m_Polies[i]->DecrementPoints( iVert );

	m_Points.Remove( iVert );
}


// talon: NOLF's (0x414200; SimpleSplitBrush calls it, 0x413312): Build
// 69's, with a WORD index for RemoveVertex.
void CEditBrush::RemoveUnusedVerts()
{
	CMoByteArray	vertsUsed;
	uint32			i, k, nRemoved=0;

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


// talon: NOLF's (0x4143c0): Build 69's, but the squared threshold is a
// double (0x4143e2) and the distance is from a copy of the current point
// (0x414426).
void CEditBrush::RemoveDuplicatePoints( CReal distThresh )
{
	// Jump out on an empty list
	if (!m_Points.GetSize())
		return;

	// Square the distance threshold to avoid sqrts
	double fThreshSqr = distThresh * distThresh;

	uint32 iCurrPoint;
	for (iCurrPoint = 0; iCurrPoint < m_Points.GetSize() - 1; iCurrPoint++)
	{
		uint32 iOtherPoint;
		for (iOtherPoint = iCurrPoint + 1; iOtherPoint < m_Points.GetSize(); iOtherPoint++)
		{
			CVector vCurr = m_Points[iCurrPoint];
			CVector cDistVect(m_Points[iOtherPoint] - vCurr);
			// Don't join a vertex if it's further away from the main vertex
			if (cDistVect.Dot(cDistVect) > fThreshSqr)
				continue;

			// Scan through the polygons looking for this vertex
			uint32 iPolyLoop;
			for (iPolyLoop = 0; iPolyLoop < m_Polies.GetSize(); iPolyLoop++)
			{
				CEditPoly *pPoly = m_Polies[iPolyLoop];
				uint32 iIndexLoop;
				for (iIndexLoop = 0; iIndexLoop < pPoly->m_Indices.GetSize(); iIndexLoop++)
				{
					// Replace duplicate polies with the correct index
					if (pPoly->m_Indices[iIndexLoop] == iOtherPoint)
						pPoly->m_Indices[iIndexLoop] = (WORD)iCurrPoint;
				}
				pPoly->DecrementPoints((WORD)iOtherPoint);
			}

			// Remove the point from the list
			m_Points.Remove(iOtherPoint);
			iOtherPoint--;
		}
	}
}


#ifndef TOOLS_2000

// talon: NOLF's (0x414670; nothing calls it): the 1998 one's.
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


// talon: NOLF's BSP code (0x414a40..0x4157c0): the 1998 one's, but the
// pieces are the region's brushes (no_CreateNewBrush, no_DestroyNode).

// talon: 0x414a40. TRUE when pCutter's tree cuts pToSplit into pieces on
// both sides; the pieces outside are in outside.
BOOL CEditBrush::CarveBrush( CEditRegion *pRegion, CEditBrush *pToSplit, CEditBrush *pCutter, CMoArray<CEditBrush*> &outside )
{
	CMoArray<CEditBrush*>	inside;
	CMoArray<CEditBrush*>	*lists[2];
	uint32					nInside, nOutside, i;

	lists[0] = &inside;
	lists[1] = &outside;

	SplitBrushOnTree( pRegion, pCutter->m_pBspTree, pToSplit, lists );

	nOutside = lists[1]->GetSize();
	nInside = lists[0]->GetSize();

	for( i=0; i < *lists[0]; i++ )
		no_DestroyNode( pRegion, (*lists[0])[i], FALSE );

	if( (nInside == 0) || (nOutside == 0) )
	{
		for( i=0; i < outside; i++ )
			no_DestroyNode( pRegion, outside[i], FALSE );

		outside.Term();
		return FALSE;
	}

	return TRUE;
}


// talon: 0x414bf0. A copy of pSrc with its polies split on pCutter's tree;
// for each side whose bKeep is set, the pieces on it are kept and
// startIndex is where they start in the new brush's m_Polies.
// talon: retail bug (RETAIL_BUGS.md): the first new brush is never used or
// freed (0x414c1b).
CEditBrush* CEditBrush::SplitBrushPolies( CEditBrush *pSrc, CEditBrush *pCutter, BOOL bKeep[2], uint32 startIndex[2] )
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


// talon: 0x414e40.
void CEditBrush::SplitPolyList( CEditPoly *pRoot, CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> outSides[2] )
{
	CMoArray<CEditPoly*>	sides[2];
	CBasePoly				*newPolies[2];
	PolySide				side;
	uint32					i;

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
		if( BspSide( pRoot, i ) )
			SplitPolyList( BspSide( pRoot, i ), pBrush, sides[i], outSides );
		else
			outSides[i].AppendArray( sides[i] );
	}
}


// talon: 0x415130. A copy of the brush whose polies are the nodes of its
// BSP.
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


// talon: 0x4152a0. Each node is a new poly; nodes gets every node but the
// root.
CEditPoly* CEditBrush::BuildBsp( CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> &nodes )
{
	CMoArray<CEditPoly*>	sides[2];
	CEditPoly				*pRoot;

	if( polies.GetSize() == 0 )
		return NULL;

	if( polies.GetSize() == 1 )
		return new CEditPoly( polies[0] );

	pRoot = ChooseRoot( pBrush, polies, sides );

	pRoot->m_Side0 = BuildBsp( pBrush, sides[0], nodes );
	pRoot->m_Side1 = BuildBsp( pBrush, sides[1], nodes );

	if( pRoot->m_Side0 )
		nodes.Append( pRoot->m_Side0 );

	if( pRoot->m_Side1 )
		nodes.Append( pRoot->m_Side1 );

	DeleteAndClearArray( sides[0] );
	DeleteAndClearArray( sides[1] );

	return pRoot;
}


// talon: 0x4154f0. The first poly is the root; the others go to its sides,
// split where they cross it.
CEditPoly* CEditBrush::ChooseRoot( CEditBrush *pBrush, CMoArray<CEditPoly*> &polies, CMoArray<CEditPoly*> sides[2] )
{
	CEditPoly	*pRoot;
	CBasePoly	*newPolies[2];
	PolySide	side;
	uint32		i;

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

#endif // TOOLS_2000
