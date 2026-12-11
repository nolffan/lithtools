//------------------------------------------------------------------
//
//	FILE	  : EditPoly.cpp
//
//	PURPOSE	  : Defines the CEditPoly class.
//
//	CREATED	  : October 5 1996
//
//------------------------------------------------------------------

// talon: TProcessor.exe 0x00410b30..0x00411ed0 (progress/TProcessor_map.md),
// talon: written from the image. The 2001 EditPoly.cpp
// talon: (src/LT2/tools/sharedNOLF/world) gives the names and most of the
// talon: statements. The 1998 poly has no CTexturedPlane: it keeps the
// talon: texture alignment (offsets, rotation, scales: EditPoly.h) and
// talon: makes O, P and Q from it (SetupBaseTextureSpace).
// talon:
// talon: The image's order: DeleteAndClearArray<CMoArray<CBasePoly*>>
// talon: (0x00410b30), the three constructors, the destructor, Term, the
// talon: .ed load and save, CopyAttributes .. SetupBaseTextureSpace, the
// talon: CMoArray<CBasePoly*> copies (Init 0x00411b40, SetSize 0x00411b70,
// talon: _InitArray 0x00411be0), then the static initializer of the texture
// talon: planes (0x00411c00).

#include "EditPoly.h"
#include "stringholder.h"


// The main texture alignment planes (0x00459b88) and right vectors
// (0x00459b40). talon: the static initializer (0x00411c00) makes the planes
// first.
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

// talon: the loop starts at -1E+37 (0x0045eb98); 2001 has MAX_CREAL in
// talon: bdefs.h. Where 1998 had it is not known.
#ifndef MAX_CREAL
	#define MAX_CREAL	1E+37
#endif

#define NUM_TEXTURE_PLANES	(sizeof(g_TexturePlanes) / sizeof(CVector))


// talon: the constructors' common part (inline in each of them). Intel
// talon: C/C++ writes the stores in an order that follows the statements':
// talon: this order of the vector components gives the image's stores
// talon: (0x00410bee..0x00410c3b); P.Init, Q.Init and O.Init in any order
// talon: do not. m_pUser1 and m_pBrush are set by each constructor.
#define COMMON_CONSTRUCTOR() \
	m_Sides[1] = NULL; \
	m_Sides[0] = NULL; \
	m_SurfaceFlags = 0; \
	m_bOriginAtPt0 = 0; \
	m_Ambient[0] = 0; \
	m_Ambient[2] = 0; \
	m_Ambient[1] = 0; \
	m_pTextureName = "Default"; \
	P.x = 1.0f; \
	P.y = 0.0f; \
	Q.x = 0.0f; \
	O.x = 0.0f; \
	P.z = 0.0f; \
	Q.y = 0.0f; \
	Q.z = 1.0f; \
	O.y = 0.0f; \
	O.z = 0.0f; \
	m_xScale = m_yScale = 1.0f; \
	m_xOffset = m_yOffset = m_Rotation = 0.0f;


// 0x00410b80
CEditPoly::CEditPoly()
{
	m_pUser1 = NULL;
	m_pBrush = NULL;
	COMMON_CONSTRUCTOR();
}


// 0x00410c90
CEditPoly::CEditPoly( CEditPoly *pCopyFrom )
{
	m_pUser1 = NULL;
	m_pBrush = NULL;
	COMMON_CONSTRUCTOR();
	CopyEditPoly( pCopyFrom, TRUE );
}


// 0x00410db0
CEditPoly::CEditPoly( CEditBrush *pBrush )
{
	m_pUser1 = NULL;
	COMMON_CONSTRUCTOR();
	m_pBrush = pBrush;
}


// 0x00410ec0
CEditPoly::~CEditPoly()
{
	Term();
}


// 0x00410f70
void CEditPoly::Term()
{
	DeleteAndClearArray( m_Triangles );
	m_Indices.SetSize( 0 );
	m_Sides[0] = m_Sides[1] = NULL;
}


// 0x00410fb0. talon: the third argument is not read. A texture name of more
// talon: than 100 characters is dropped (0x004110a6).
BOOL CEditPoly::LoadEditPolyTBW( CAbstractIO &file, CStringHolder *pStringHolder, DWORD unused )
{
	char texName[256];

	if( !LoadBasePolyTBW(file) )
		return FALSE;

	file >> m_xScale;
	file >> m_yScale;
	file >> m_xOffset;
	file >> m_yOffset;
	file >> m_Rotation;
	file >> m_bOriginAtPt0;

	if( !file.ReadString(texName, 256) )
		return FALSE;

	if( strlen(texName) > 100 )
		texName[0] = 0;

	m_pTextureName = pStringHolder->AddString( texName );

	file >> m_SurfaceFlags;
	file >> m_Ambient[0];
	file >> m_Ambient[1];
	file >> m_Ambient[2];

	SetupBaseTextureSpace();
	return TRUE;
}


// 0x00411160
void CEditPoly::SaveEditPolyTBW( CAbstractIO &file )
{
	SaveBasePolyTBW( file );
	SaveTextureInfoTBW( file );

	file << m_SurfaceFlags;
	file << m_Ambient[0];
	file << m_Ambient[1];
	file << m_Ambient[2];
}


// 0x00411240
void CEditPoly::SaveTextureInfoTBW( CAbstractIO &file )
{
	file << m_xScale << m_yScale;
	file << m_xOffset << m_yOffset << m_Rotation;
	file << m_bOriginAtPt0;
	file.WriteString( m_pTextureName );
}


// 0x00411360
void CEditPoly::CopyAttributes( CBasePoly *pBase )
{
	CEditPoly *pOther = (CEditPoly*)pBase;

	m_Plane = pOther->m_Plane;

	O = pOther->O;
	P = pOther->P;
	Q = pOther->Q;

	m_pTextureName = pOther->m_pTextureName;
	m_xScale = pOther->m_xScale;
	m_yScale = pOther->m_yScale;
	m_xOffset = pOther->m_xOffset;
	m_yOffset = pOther->m_yOffset;
	m_Rotation = pOther->m_Rotation;
	m_Ambient[0] = pOther->m_Ambient[0];
	m_Ambient[1] = pOther->m_Ambient[1];
	m_Ambient[2] = pOther->m_Ambient[2];
	m_bOriginAtPt0 = pOther->m_bOriginAtPt0;
}


// 0x00411430
void CEditPoly::DecrementPoints( WORD index )
{
	WORD i;

	CBasePoly::DecrementPoints( index );

	for( i=0; i < (WORD)m_Triangles.GetSize(); i++ )
		m_Triangles[i]->DecrementPoints( index );
}


// 0x00411490
void CEditPoly::UpdateTriangles()
{
	CBasePoly *pPoly;

	DeleteAndClearArray( m_Triangles );

	pPoly = new CBasePoly( m_pBrush, m_Indices );
	pPoly->m_Plane = m_Plane;
	pPoly->GetTriangles( m_Triangles );

	delete pPoly;
}


// 0x00411520 (no caller)
BOOL CEditPoly::IntersectRay( CEditRay &ray, CReal &t, BOOL bBackface )
{
	DWORD i;

	for( i=0; i < m_Triangles.GetSize(); i++ )
	{
		if( m_Triangles[i]->IntersectRay(ray, t, bBackface) )
			return TRUE;
	}

	return FALSE;
}


// 0x00411590
BOOL CEditPoly::CopyEditPoly( CEditPoly *pPoly, BOOL bCopyIndices )
{
	if( bCopyIndices )
		m_Indices.CopyArray( pPoly->m_Indices );

	CopyAttributes( pPoly );
	m_pBrush = pPoly->m_pBrush;

	return TRUE;
}


// 0x004115e0 (no caller). talon: name ours.
void CEditPoly::RotateIndicesTo( WORD index )
{
	if( m_Indices.FindElement(index) == BAD_INDEX )
		return;

	while( m_Indices[0] != index )
	{
		m_Indices.Append( m_Indices[0] );
		m_Indices.Remove( 0 );
	}
}


// 0x00411650
void CEditPoly::Flip()
{
	DWORD i;
	WORD temp;

	for( i=0; i < m_Indices.GetSize()/2; i++ )
	{
		temp = m_Indices[i];
		m_Indices[i] = m_Indices[m_Indices.GetSize()-i-1];
		m_Indices[m_Indices.GetSize()-i-1] = temp;
	}

	Normal() = -Normal();
	Dist() = -Dist();
}


// talon: the rotation of SetupBaseTextureSpace. The shipped code passes
// talon: the axis by value (it copies it into three locals, -0x30, -0x28,
// talon: -0x20 at 0x00411947..0x00411965, and keeps the angle at -0x38), so
// talon: it is not matrix_ops.h's Mat_SetupRot (a DVector pointer). This is
// talon: the C++ matrix of LithMayaExport's dmatrix.h (1999; LT2's
// talon: LTMatrix::SetupRot and Apply), inline. The 1998 file and class
// talon: names are not known: the names are ours. With it the function is
// talon: near: same instructions but for the x87 scheduling of the nine
// talon: rotation terms (from 0x004119c9), and one more spill in ours (its
// talon: frame is 0x108, the image's 0x100).
	template<class T>
	class _CMatrix
	{
	public:

		// Sets up a rotation around vVec by fRadians.
		void	SetupRot(_CVector<T> vVec, T fRadians);

		// Transforms vec.
		void	Apply(_CVector<T> &vec);

	public:

		T		m[4][4];
	};


	#define CMatrix	_CMatrix<float>


	template<class T>
	inline void _CMatrix<T>::SetupRot(_CVector<T> vVec, T fRadians)
	{
		T s, c, t;
		T tx, ty, tz;
		T sx, sy, sz;

		s = (T)sin(fRadians);
		c = (T)cos(fRadians);
		t = 1.0f - c;

		tx = t * vVec.x;	ty = t * vVec.y;	tz = t * vVec.z;
		sx = s * vVec.x;	sy = s * vVec.y;	sz = s * vVec.z;

		m[0][0] = tx*vVec.x + c;
		m[1][0] = tx*vVec.y + sz;
		m[2][0] = tx*vVec.z - sy;
		m[0][1] = tx*vVec.y - sz;
		m[1][1] = ty*vVec.y + c;
		m[2][1] = ty*vVec.z + sx;
		m[0][2] = tx*vVec.z + sy;
		m[1][2] = ty*vVec.z - sx;
		m[2][2] = tz*vVec.z + c;

		// Make the unfilled parts identity.
		m[3][0] = 0.0f; 	m[3][1] = 0.0f;		m[3][2] = 0.0f;
		m[0][3] = 0.0f;		m[1][3] = 0.0f;		m[2][3] = 0.0f;
		m[3][3] = 1.0f;
	}


	template<class T>
	inline void _CMatrix<T>::Apply(_CVector<T> &s)
	{
		T x, y, z;

		x = s.x*m[0][0] + s.y*m[0][1] + s.z*m[0][2] + m[0][3];
		y = s.x*m[1][0] + s.y*m[1][1] + s.z*m[1][2] + m[1][3];
		z = s.x*m[2][0] + s.y*m[2][1] + s.z*m[2][2] + m[2][3];

		s.x = x;
		s.y = y;
		s.z = z;
	}


// 0x00411700
void CEditPoly::SetupBaseTextureSpace()
{
	DWORD i, closestPlane;
	CReal dot, maxDot;
	CVector axis;
	CMatrix mat;


	// Find the closest texture alignment plane to this poly.
	closestPlane = 0;
	maxDot = (CReal)-MAX_CREAL;
	for( i=0; i < NUM_TEXTURE_PLANES; i++ )
	{
		dot = Normal().Dot( g_TexturePlanes[i] );
		if( dot > maxDot )
		{
			maxDot = dot;
			closestPlane = i;
		}
	}

	P = g_RightVectors[closestPlane];
	Q = P.Cross( g_TexturePlanes[closestPlane] );

	P *= 1.0f / m_xScale;
	Q *= 1.0f / m_yScale;

	if( m_bOriginAtPt0 )
		O = Pt(0);
	else
		O.Init();

	O += P * m_xOffset;
	O += Q * m_yOffset;

	axis = P.Cross( Q );
	axis.Norm();

	mat.SetupRot( axis, m_Rotation );
	mat.Apply( P );
	mat.Apply( Q );
}
