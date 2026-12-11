//------------------------------------------------------------------
//
//	FILE	  : BasePoly.cpp
//
//	PURPOSE	  : Defines the CBasePoly class.
//
//	CREATED	  : October 15 1996
//
//------------------------------------------------------------------
// talon: F:\Proj\DE\DEdit\Shared\BasePoly.cpp: TProcessor.exe
// talon: 0x00401000..0x00403a00 (progress/TProcessor_map.md). The functions
// talon: are in the image's order, which is the 2001 file's order
// talon: (src/LT2/tools/sharedNOLF/world/BasePoly.cpp) with IntersectRay
// talon: after UpdatePlane. The debug Processor.exe of os_ltdev (also Intel
// talon: C/C++, with asserts) has this file at dbg 0x00401000..0x00403fb0.

// Includes....
#include "BasePoly.h"
#include "memoryio.h"
#include "..\..\common\GeomRoutines.h"


// talon: PointInPlane compares with the doubles -0.1 and 0.1
// talon: (.data1 0x0045e0b0, 0x0045e0b8).
#define POINT_SIDE_EPSILON		0.1


// talon: the 2001 bdefs.cpp globals (names from there). The 1998 image has
// talon: them in BasePoly's object: .data 0x004550e0 (9) and 0x004550e4,
// talon: after CBasePoly's vtable (0x004550d0); the string is in
// talon: BasePoly's .data1 block (0x0045e110). Only dtxmgr reads them
// talon: (0x0040ae6a..).
int		g_DebugLevel = 9;
char	*g_ReturnErrString = "DE ERROR: %s returned %s (%s)";


CBasePoly::CBasePoly()
{
	m_pBrush = NULL;
}


CBasePoly::CBasePoly( CEditBrush *pBrush )
{
	m_pBrush = pBrush;
}


CBasePoly::CBasePoly( CEditBrush *pBrush, CMoWordArray &indices )
{
	m_pBrush = pBrush;
	m_Indices.CopyArray( indices );
}


CBasePoly::CBasePoly( CEditBrush *pBrush, WORD i0, WORD i1, WORD i2, BOOL bUpdatePlane )
{
	m_pBrush = pBrush;
	m_Indices.SetSize( 3 );
	m_Indices[0] = i0;
	m_Indices[1] = i1;
	m_Indices[2] = i2;

	if( bUpdatePlane )
		UpdatePlane();
}


BOOL CBasePoly::LoadBasePolyTBW( CAbstractIO& InFile )
{
	DWORD	nNumVerts, nCurrVert;

	InFile >> nNumVerts;

	m_Indices.SetSize( nNumVerts );

	for( nCurrVert=0; nCurrVert < nNumVerts; nCurrVert++ )
	{
		InFile >> m_Indices[nCurrVert];

		if( m_Indices[nCurrVert] >= m_pBrush->m_Points.GetSize() )
		{
			m_Indices[nCurrVert] = 0;
			return FALSE;
		}
	}

	InFile >> Normal().x;
	InFile >> Normal().y;
	InFile >> Normal().z;

	InFile >> Dist();

	return TRUE;
}


void CBasePoly::SaveBasePolyTBW( CAbstractIO& OutFile )
{
	DWORD i;

	OutFile << m_Indices.GetSize();
	for( i=0; i < m_Indices.GetSize(); i++ )
		OutFile << m_Indices[i];

	OutFile << m_Plane.m_Normal.x << m_Plane.m_Normal.y << m_Plane.m_Normal.z;
	OutFile << m_Plane.m_Dist;
}


// talon: 0x00401c70: not in the function table (nothing calls it).
BOOL CBasePoly::IsValid()
{
	for( DWORD i=0; i < NumVerts(); i++ )
		if( m_Indices[i] >= m_pBrush->m_Points.GetSize() )
			return FALSE;

	return TRUE;
}


void CBasePoly::DecrementPoints( WORD index )
{
	for( WORD i=0; i < NumVerts(); i++ )
		if( m_Indices[i] >= index )
			--m_Indices[i];
}


BOOL CBasePoly::PointInPlane( CVector &point )
{
	CReal dist = Normal().Dot( point ) - Dist();
	return (dist > -POINT_SIDE_EPSILON) && (dist < POINT_SIDE_EPSILON);
}


BOOL CBasePoly::PointInPoly( CVector &point )
{
	CReal		area;

	for( WORD i=0; i < NumVerts(); i++ )
	{
		area = g_TriArea2( Normal(), Pt(i), NextPt(i), point );
		if( area > 0 )
			return FALSE;
	}

	return TRUE;
}


void CBasePoly::RemoveCollinearVertices()
{
	CVector			v1, v2;
	short			i;

	for( i=0; i < (int)m_Indices.GetSize(); i++ )
	{
		v1 = Pt(i) - PrevPt(i);
		v2 = NextPt(i) - Pt(i);

		v1.Norm();
		v2.Norm();

		if( v1.Equals(v2, 0.00001f) )
		{
			m_Indices.Remove(i);
			i = -1;
		}
	}
}


BOOL CBasePoly::IsConvex()
{
	CVector			v1, v2, v3;
	CVector			vec1, vec2;
	short			i;
	double			dot, sign=0.0f;


	for( i=0; i < (short)m_Indices.GetSize(); i++ )
	{
		v1 = Pt(i);
		v2 = NextPt(i);
		v3 = NextPt( (WORD)((i < m_Indices.GetSize()-1) ? (i+1) : 0) );

		vec1 = v2 - v1;
		vec2 = v3 - v2;

		vec1.Norm();
		vec2.Norm();

		dot = Normal().Dot( vec1.Cross(vec2) );
		if( (sign == 0.0f) && (dot != 0.0f) )
		{
			sign = dot;
		}
		else
		{
			if( sign < 0.0f && dot > 0.0f )
				return FALSE;
			else if( sign > 0.0f && dot < 0.0f )
				return FALSE;
		}
	}

	return TRUE;
}


BOOL CBasePoly::FirstPtEqualsLast( CReal threshold )
{
	if( NumVerts() >= 2 )
	{
		CEditVert &first = Pt(0);
		CEditVert &last = LastPt();

		if( (DIFF(first.x, last.x) < threshold) && (DIFF(first.y, last.y) < threshold) && (DIFF(first.z, last.z) < threshold) )
			return TRUE;
	}

	return FALSE;
}


void CBasePoly::GetCenterPoint( CVector &centerPt )
{
	WORD		i;

	centerPt.Init();
	for( i=0; i < NumVerts(); i++ )
		centerPt += Pt(i);

	centerPt /= (CReal)(DWORD)NumVerts();
}


void CBasePoly::Flip()
{
	for( WORD i=0; i < m_Indices.GetSize()/2; i++ )
	{
		WORD temp = m_Indices[i];
		m_Indices[i] = m_Indices[m_Indices.GetSize()-i-1];
		m_Indices[m_Indices.GetSize()-i-1] = temp;
	}

	Normal() = -Normal();
	Dist() = -Dist();
}


void CBasePoly::UpdatePlane()
{
	g_GenerateNormal( this );
}


BOOL CBasePoly::IntersectRay( CEditRay &ray, CReal &t, BOOL bBackface )
{
	CVector		intersection;
	CReal		dot;
	CReal		dot2;


	dot = Normal().Dot( ray.m_Pos ) - Dist();
	if( dot >= 0.0f )
	{
		if( Normal().Dot(ray.m_Dir) >= -0.001f )
			return FALSE;
	}
	else
	{
		if( bBackface )
			return FALSE;

		if( Normal().Dot(ray.m_Dir) <= 0.001f )
			return FALSE;
	}

	CVector vTemp = ray.m_Pos + ray.m_Dir;
	dot2 = Normal().Dot( vTemp ) - Dist();

	t = (CReal)(-dot / (dot2 - dot));
	intersection = ray.m_Pos + (ray.m_Dir * t);

	return PointInPoly( intersection );
}


BOOL CBasePoly::GetTriangles( CMoArray<CBasePoly*> &polies )
{
	WORD			i, i1, i2;
	CReal			area;

	RestartLoop:;
	if( m_Indices.GetSize() > 3 )
	{
		for( i=0; i < m_Indices.GetSize(); i++ )
		{
			i1 = (WORD)((i < m_Indices.GetSize()-1) ? (i+1) : 0);
			i2 = (WORD)((i1 < m_Indices.GetSize()-1) ? (i1+1) : 0);

			// Get rid of collinear vertices.
			area = g_TriArea2( Normal(), Pt(i), Pt(i1), Pt(i2) );
			if( (area >= -0.1f) && (area <= 0.1f) )
			{
				m_Indices.Remove( i1 );
				goto RestartLoop;
			}

			if( ValidTriangle(i, i1, i2) )
			{
				polies.Append( new CBasePoly(m_pBrush, m_Indices[i], m_Indices[i1], m_Indices[i2], TRUE) );

				m_Indices.Remove( i1 );
				goto RestartLoop;
			}
		}
	}

	if( m_Indices.GetSize() == 3 )
	{
		area = g_TriArea2( Normal(), Pt(0), Pt(1), Pt(2) );
		if( area <= -0.1f )
			polies.Append( new CBasePoly(m_pBrush, m_Indices[0], m_Indices[1], m_Indices[2], TRUE) );
	}

	return TRUE;
}


/*
	Returns True if ab and cd intersect.
*/

BOOL CBasePoly::Intersect( CVector &a, CVector &b, CVector &c, CVector &d )
{
	CEditPlane	plane;
	BOOL		bIntersect;


	plane.m_Normal = Normal().Cross( b - a );
	plane.m_Dist = plane.m_Normal.Dot( a );
	bIntersect = ((plane.m_Normal.Dot(c)-plane.m_Dist)>0.0f) != ((plane.m_Normal.Dot(d)-plane.m_Dist)>0.0f);

	if( bIntersect )
	{
		plane.m_Normal = Normal().Cross( d - c );
		plane.m_Dist = plane.m_Normal.Dot( c );
		bIntersect = ((plane.m_Normal.Dot(a)-plane.m_Dist)>0.0f) != ((plane.m_Normal.Dot(b)-plane.m_Dist)>0.0f);

		return bIntersect;
	}
	else
		return FALSE;
}


// ----------------------------------------------------------------------- //
//      ROUTINE:        CBasePoly::Diagonalie
//		PURPOSE:		Returns True if line ab is a proper (internal OR external)
//						diagonal of poly, or |a-b|=2 and a and b are collinear
//						with the middle vertex; only checks nonblocked condition.
// ----------------------------------------------------------------------- //

BOOL CBasePoly::Diagonalie( WORD a, WORD b )
{
	WORD		k, k1;

	for( k=0; k < (short)m_Indices.GetSize(); k++ )
	{
		k1 = (WORD)((k < m_Indices.GetSize()-1) ? (k+1) : 0);

		// Skip edges incident to a or b.
		if( !( (k==a) || (k1==a) || (k==b) || (k1==b) ) )
		{
			if( Intersect(Pt(a), Pt(b), Pt(k), Pt(k1)) )
				return FALSE;
		}
	}

	return TRUE;
}


// ----------------------------------------------------------------------- //
//      ROUTINE:        CBasePoly::LeftOn
//		PURPOSE:		Tells if C is left of or on line AB.
// ----------------------------------------------------------------------- //

BOOL CBasePoly::LeftOn( WORD a, WORD b, WORD c )
{
	CReal area = g_TriArea2( Normal(), Pt(a), Pt(b), Pt(c) );
	return (area <= 0.0f);
}


// ----------------------------------------------------------------------- //
//      ROUTINE:        CBasePoly::Left
//		PURPOSE:		Tells if C is left of line AB.
// ----------------------------------------------------------------------- //

BOOL CBasePoly::Left( WORD a, WORD b, WORD c )
{
	CReal area = g_TriArea2( Normal(), Pt(a), Pt(b), Pt(c) );
	return (area < 0.0f);
}


// ----------------------------------------------------------------------- //
//      ROUTINE:        CBasePoly::InsideDiagonal
//		PURPOSE:		Tells if the diagonal (a,b) lies inside the polygon
//                      in the vicinity of a.
// ----------------------------------------------------------------------- //

BOOL CBasePoly::InsideDiagonal( WORD a, WORD b )
{
	WORD	a_plus_1, a_minus_1;

	a_plus_1 = (WORD)((a < m_Indices.GetSize()-1) ? (a+1) : 0);
	a_minus_1 = (WORD)((a == 0) ? (m_Indices.GetSize()-1) : (a-1));

	if( LeftOn(a_minus_1, a, a_plus_1) )
	{
		return Left(a, b, a_minus_1) && Left(b, a, a_plus_1);
	}
	else
	{
		return !( LeftOn(a, b, a_plus_1) && LeftOn(b, a, a_minus_1) );
	}
}


// ----------------------------------------------------------------------- //
//      ROUTINE:        CBasePoly::ValidTriangle
//		PURPOSE:		Tells if (a,b,c) is a valid triangle on this poly.
// ----------------------------------------------------------------------- //

BOOL CBasePoly::ValidTriangle( WORD a, WORD b, WORD c )
{
	if( InsideDiagonal(a, c) )
	{
		return Diagonalie( a, c );
	}
	else
		return FALSE;
}


CEditVert& CBasePoly::Pt( DWORD i )
{
	return m_pBrush->m_Points[m_Indices[i]];
}


CEditVert& CBasePoly::Pt( CEditVertArray &points, DWORD i )
{
	return points[m_Indices[i]];
}


CEditVert& CBasePoly::NextPt( DWORD i )
{
	return m_pBrush->m_Points[m_Indices[(i < m_Indices.GetSize()-1) ? (i+1) : 0]];
}


CEditVert& CBasePoly::PrevPt( DWORD i )
{
	return m_pBrush->m_Points[m_Indices[(i == 0) ? (m_Indices.GetSize()-1) : (i-1)]];
}


CEditVert& CBasePoly::LastPt()
{
	return m_pBrush->m_Points[m_Indices[m_Indices.GetSize()-1]];
}
