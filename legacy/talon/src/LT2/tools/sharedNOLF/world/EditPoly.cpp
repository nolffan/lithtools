//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditPoly.cpp
//
//	PURPOSE	  : Defines the CEditPoly class.
//
//	CREATED	  : October 5 1996
//
//
//------------------------------------------------------------------

// talon: the 2001 one, 0x40f620..0x410110, written from the image: the
// texture planes, CEditPoly (one texture, its triangles, the .ed
// load/save; its vtable 0x474880). Build 69's other functions are not in
// the image.

// Includes....
#include "bdefs.h"
#include "processing.h"
#include "editobjects.h"
#include "editplane.h"
#include "stringholder.h"
#include "editpoly.h"


// The main texture alignment planes (0x484d70, 0x40f620 -> 0x40f630) and
// right vectors (0x484db8, 0x40f6f0 -> 0x40f700): Build 69's.
CVector g_TexturePlanes[] =
{
	CVector(0.0f, 1.0f, 0.0f),		// Bottom
	CVector(0.0f, -1.0f, 0.0f),		// Top

	CVector(1.0f, 0.0f, 0.0f),		// East-facing wall
	CVector(-1.0f, 0.0f, 0.0f),		// West-facing wall
	CVector(0.0f, 0.0f, 1.0f),		// North-facing wall
	CVector(0.0f, 0.0f, -1.0f)		// South-facing wall
};

CVector g_RightVectors[] =
{
	CVector(1.0f, 0.0f, 0.0f),
	CVector(-1.0f, 0.0f, 0.0f),

	CVector(0.0f, 0.0f, 1.0f),	
	CVector(0.0f, 0.0f, -1.0f),
	CVector(-1.0f, 0.0f, 0.0f),
	CVector(1.0f, 0.0f, 0.0f),	
};

#define NUM_TEXTURE_PLANES	(sizeof(g_TexturePlanes) / sizeof(CVector))


#ifndef TOOLS_2000
// talon: NOLF's (0x41aaa0, out of line: the constructors have EH frames).
// The vectors are set member by member: it calls no inline (Init would be
// called out of line beside the constructors' /Ob0 code). The statements
// are in the order that gives the image's stores.
inline void CEditPoly::CommonConstructor( )
{
	m_pTextureName			= "Default";
	m_Unknown_70			= 1;
	m_pUser1				= NULL;
	m_Unknown_78			= 0;
	m_pBrush				= NULL;
	m_Sides[1]				= NULL;
	m_Sides[0]				= NULL;
	m_SurfaceFlags			= 0;

	m_Ambient[2]			= 0;
	m_Ambient[1]			= 0;
	m_Ambient[0]			= 0;

	P.y = 0.0f;
	P.z = 0.0f;
	Q.x = 0.0f;
	Q.y = 0.0f;
	O.x = 0.0f;
	O.y = 0.0f;
	O.z = 0.0f;
	P.x = 1.0f;
	Q.z = 1.0f;
}
#else
inline void CEditPoly::CommonConstructor( )
{
	m_pUser1				= NULL;
	m_Unknown_78			= 0;
	m_pBrush				= NULL;
	m_Sides[1]				= NULL;
	m_Sides[0]				= NULL;

	m_pTextureName			= "Default";
	m_SurfaceFlags			= 0;

	P.Init( 1.0f, 0.0f, 0.0f );
	Q.Init( 0.0f, 0.0f, 1.0f );
	O.Init( 0.0f, 0.0f, 0.0f );

	m_Unknown_70			= 1;
	m_Ambient[2]			= 0;
	m_Ambient[1]			= 0;
	m_Ambient[0]			= 0;
}
#endif


// CEditPoly::CEditPoly (0x40f7c0).
CEditPoly::CEditPoly()
{
	CommonConstructor( );
}


// talon: NOLF's (0x419b40; SimpleSplitBrush calls it, 0x412fce): Build
// 69's.
CEditPoly::CEditPoly( CEditPoly *pCopyFrom )
{
	CommonConstructor( );
	CopyEditPoly( pCopyFrom );
}


// CEditPoly::CEditPoly( CEditBrush *pBrush ) (0x40f8f0).
CEditPoly::CEditPoly( CEditBrush *pBrush )
{
	CommonConstructor( );
	m_pBrush = pBrush;
}


// CEditPoly::~CEditPoly (0x40f9e0).
CEditPoly::~CEditPoly()
{
	Term();
}


// talon: NOLF's is 0x419d40 (203 bytes, a todo row), without an EH frame:
// DeleteAndClearArray and SetSize(0) inline, the triangles' ~CBasePoly
// (0x416c50) called out of line. Ours inlines ~CBasePoly too, which gives
// Term an EH frame (848 bytes): the limit's other half, a function with a
// frame inlined. The destructor (0x419ca0) calls Term out of line.
// CEditPoly::Term (0x40faa0).
void CEditPoly::Term()
{
	DeleteAndClearArray(m_Triangles);
	m_Indices.SetSize(0);
	m_Sides[1] = NULL;
	m_Sides[0] = NULL;
}


// CEditPoly::LoadEditPolyTBW (0x40fb30, Build 69's name; the .ed's poly, called
// at 0x40dbb6). The third argument is never read. A texture name over 100
// characters is dropped (0x40fc08).
BOOL CEditPoly::LoadEditPolyTBW( CAbstractIO &file, CStringHolder *pStringHolder, uint32 unused )
{
	char texName[256];

	if( !LoadBasePolyTBW(file) )
		return FALSE;

	file >> O.x;
	file >> O.y;
	file >> O.z;

	file >> P.x;
	file >> P.y;
	file >> P.z;

	file >> Q.x;
	file >> Q.y;
	file >> Q.z;

	file >> m_Unknown_70;

	if( !file.ReadString(texName, 256) )
		return FALSE;

	if( strlen(texName) > 100 )
		texName[0] = 0;

	m_pTextureName = pStringHolder->AddString(texName);

	file >> m_SurfaceFlags;
	file >> m_Ambient[0];
	file >> m_Ambient[1];
	file >> m_Ambient[2];

	return TRUE;
}


// CEditPoly::SaveEditPolyTBW (0x40fc70, Build 69's name).
void CEditPoly::SaveEditPolyTBW( CAbstractIO &file )
{
	SaveBasePolyTBW(file);
	SaveTextureInfoTBW(file);

	file << m_SurfaceFlags;
	file << m_Ambient[0];
	file << m_Ambient[1];
	file << m_Ambient[2];
}


// CEditPoly::SaveTextureInfoTBW (0x40fcf0; Build 69's CTexturedPlane name, also called at
// 0x40dcfd).
void CEditPoly::SaveTextureInfoTBW( CAbstractIO &file )
{
	file << O.x << O.y << O.z;
	file << P.x << P.y << P.z;
	file << Q.x << Q.y << Q.z;

	file << m_Unknown_70;

	if( strlen(m_pTextureName) < 256 )
		file.WriteString( m_pTextureName );
	else
		file.WriteString( "" );
}


// CEditPoly::CopyAttributes (0x40fe10).
void CEditPoly::CopyAttributes( CBasePoly *pBase, CStringHolder *pStringHolder )
{
	CEditPoly	*pOther = (CEditPoly*)pBase;

	m_Plane = pOther->m_Plane;

	O = pOther->O;
	P = pOther->P;
	Q = pOther->Q;

	if (pStringHolder)
	{
		m_pTextureName=pStringHolder->AddString(pOther->m_pTextureName);
	}
	else
	{
		m_pTextureName=pOther->m_pTextureName;
	}	

	m_Ambient[0] = pOther->m_Ambient[0];
	m_Ambient[1] = pOther->m_Ambient[1];
	m_Ambient[2] = pOther->m_Ambient[2];
	m_Unknown_70 = pOther->m_Unknown_70;
	m_SurfaceFlags = pOther->m_SurfaceFlags;
}


// talon: 0x41a340 (NOLF's; not in the AvP2 image): the poly's indices,
// then each triangle's (a WORD counter against the WORD-cast count).
void CEditPoly::DecrementPoints( WORD index )
{
	WORD i;

	CBasePoly::DecrementPoints(index);

	for(i=0; i < (WORD)m_Triangles.GetSize(); i++)
		m_Triangles[i]->DecrementPoints(index);
}


// CEditPoly::UpdateTriangles (0x40fec0, the name ours; called at
// 0x411225): triangulates a copy of the poly into m_Triangles.
void CEditPoly::UpdateTriangles()
{
	CBasePoly	*pPoly;

	DeleteAndClearArray(m_Triangles);

	pPoly = new CBasePoly(m_pBrush, m_Indices);
	pPoly->m_Plane = m_Plane;
	pPoly->GetTriangles(m_Triangles);

	delete pPoly;
}


// 0x410000: as Build 69 has it (CopyAttributes is the 2001 CBasePoly's only
// virtual, slot 0).
BOOL CEditPoly::CopyEditPoly( CEditPoly *pPoly, BOOL bCopyIndices, CStringHolder *pStringHolder )
{
	if( bCopyIndices )
		m_Indices.CopyArray( pPoly->m_Indices );

	CopyAttributes( pPoly, pStringHolder );
	m_pBrush = pPoly->m_pBrush;

	return TRUE;
}


// talon: the 2000 one, in both LandExport images (AvP2 0x10004ac0, NOLF
// 0x10004980; LandExport.cpp calls it for each new poly) and not in the
// processor's: Build 69's for its one texture. A SURF_XZONLY poly takes
// the first plane (each branch sets closestPlane: the shipped code clears
// it in both, 0x10004adb and 0x10004adf). The loop counter is a uint32 in AvP2's build (`jb`,
// 0x10004b36) and an int in NOLF's (`jl`, 0x100049f6).
void CEditPoly::SetupBaseTextureSpace()
{
#ifdef AVP2_BUILD
	uint32 i, closestPlane;
#else
	int i, closestPlane;
#endif
	CReal dot, maxDot;


	// Find the closest texture alignment plane to this poly.
	maxDot = (CReal)-MAX_CREAL;

	if( m_SurfaceFlags & SURF_XZONLY )
	{
		closestPlane = 0;
	}
	else
	{
		closestPlane = 0;
		for( i=0; i < NUM_TEXTURE_PLANES; i++ )
		{
			dot = Normal().Dot( g_TexturePlanes[i] );
			if( dot > maxDot )
			{
				maxDot = dot;
				closestPlane = i;
			}
		}
	}

	P = g_RightVectors[closestPlane];
	Q = P.Cross( g_TexturePlanes[closestPlane] );
}


// talon: 0x41a580 (NOLF's; MakeCap and SimpleSplitBrush call it, 0x412c59,
// 0x4132f5): CBasePoly::Flip's body. Near: shipped schedules the frame's
// `add $0x14,%esp` before the last fstps (0x41a5f7); the m_Plane spellings and
// the two statements' order don't move it.
void CEditPoly::Flip()
{
	for(uint32 i=0; i < m_Indices/2; i++ )
	{
		uint32 temp = m_Indices[i];
		m_Indices[i] = m_Indices[m_Indices-i-1];
		m_Indices[m_Indices-i-1] = temp;
	}

	Normal() = -Normal();
	Dist() = -Dist();
}


// talon: NOLF's (0x41a610). Not Build 69's (CTexturedPlane's): it keeps the
// lengths of P and Q and makes Q perpendicular to P.
// talon: retail bug (RETAIL_BUGS.md): it subtracts the dot product from each
// component of Q (0x41a74a), not P times the dot product.
void CEditPoly::SetTextureSpace( LTVector newO, LTVector newP, LTVector newQ )
{
	O = newO;
	P = newP;
	Q = newQ;

	double pMag = P.Mag();
	double qMag = Q.Mag();

	P.Norm();
	Q.Norm();
	Q -= P.Dot(Q);
	Q.Norm();

	P *= pMag;
	Q *= qMag;
}
