// talon: PrePoly.cpp: TProcessor.exe 0x00422290..0x00423f20
// talon: (progress/TProcessor_map.md). The 1998 asserts name
// talon: F:\Proj\DE\DEdit\PreProcessor\PrePoly.cpp. The debug Processor.exe
// talon: of os_ltdev has the same functions in the same order
// talon: (dbg 0x00423cb0..0x00425d60); it is an Intel C/C++ build too, with
// talon: the asserts. The names are the 2001 processor's
// talon: (src/LT2/tools/PreProcessorNOLF/PrePoly.cpp) where the code is the
// talon: same.

#include <math.h>
#include "PreprocessorBase.h"	// talon: windows.h before the StdLith headers
#include "PrePoly.h"
#include "PrePlane.h"
#include "PreSurface.h"
#include "LeafPortals.h"
#include "basedefs_de.h"		// talon: VEC_NORM


// talon: pregeometry.cpp's (0x00421400). The 2001 processor declares it
// talon: in PreGeometry.h; 1998's header for it is not known.
void BuildFrameOfReference(PVector *pVec, PVector *pUpRef, PVector *pRight, PVector *pUp, PVector *pForward);


// talon: the 2001 PreGeometry.h's IsConvex, as 1998 has it: no threshold
// talon: argument (0.0001f, .data1 0x0045fc60). Its only copy is the COMDAT
// talon: at 0x00422290 (dbg 0x00423cb0), before CPrePoly's constructor: this
// talon: file uses it first (PostJoinFixup). The file that defines it in
// talon: 1998 is not known; it is here.
template<class T>
BOOL IsConvex(T *pPoly)
{
	DWORD		i, j, nextI;
	CPrePlane	edgePlane;
	PReal		dot, pointDots[200];

	for(i=0; i < pPoly->NumVerts(); i++)
	{
		nextI = (i+1) % pPoly->NumVerts();

		// Make an edge plane.
		edgePlane.m_Normal = pPoly->Pt(nextI) - pPoly->Pt(i);
		edgePlane.m_Normal = edgePlane.m_Normal.Cross(pPoly->GetSurface()->m_pPlane->m_Normal);
		edgePlane.m_Normal.Norm();
		if(edgePlane.m_Normal.Mag() < 0.1f)
			return FALSE;

		edgePlane.m_Dist = edgePlane.m_Normal.Dot(pPoly->Pt(i));

		// Now see if all points are on the front side;
		for(j=0; j < pPoly->NumVerts(); j++)
		{
			pointDots[j] = edgePlane.m_Normal.Dot(pPoly->Pt(j)) - edgePlane.m_Dist;
		}

		for(j=0; j < pPoly->NumVerts(); j++)
		{
			if(j == i || j == nextI)
				continue;

			dot = pointDots[j];
			if(dot < 0.0001f)
			{
				return FALSE;
			}
		}
	}

	return TRUE;
}


// talon: 0x00422550 (dbg 0x00423f??). 1998 moves the origin along the
// talon: inverse vector (the third argument), by the remainder of 20.
static void AdjustForVec(CPrePoly *pPoly, const PVector &dir, const PVector &inverse)
{
	PReal dot;

	dot = (PReal)fmod(dir.Dot(pPoly->m_PolyO), 20.0);
	if(dot > 0.0f)
		pPoly->m_PolyO -= inverse * dot;
	else
		pPoly->m_PolyO -= inverse * (dot+20.0f);
}


CPrePoly::CPrePoly()
{
	m_pIndices = NULL;
	m_bPostRemove = 0;
}


CPrePoly::~CPrePoly()
{
	Term();
}


void CPrePoly::Term()
{
	m_IndexList[0].m_Unknown_04 = 0;
	m_IndexList[0].m_Unknown_00 = 0;
	m_IndexList[0].m_Indices.SetSize(0);

	if(m_pIndices)
	{
		delete m_pIndices;
		m_pIndices = NULL;
	}
}


// Sets up the poly lightmap origin.  If pPolyO is NULL, it uses m_PolyO.
void CPrePoly::FindTextureOrigin(PVector *pPolyO, BOOL bAdjust)
{
	PReal dot;
	PVector cur = Pt(0);
	PVector unitP, unitQ;

	unitP = m_pSurface->P;
	unitP.Norm();

	unitQ = m_pSurface->Q;
	unitQ.Norm();

	// Get the main origin.
	for(DWORD i = 1; i < NumVerts(); i++ )
	{
		dot = unitP.Dot( Pt(i) - cur );
		if(dot < 0)
			cur += unitP * dot;

		dot = unitQ.Dot( Pt(i) - cur );
		if(dot < 0)
			cur += unitQ * dot;
	}

	if(pPolyO)
		*pPolyO = cur;
	else
		m_PolyO = cur;

	// Align it to a grid to help avoid edges showing up.
	if(bAdjust)
	{
		AdjustForVec(this, m_pSurface->P, m_pSurface->InverseP);
		AdjustForVec(this, m_pSurface->Q, m_pSurface->InverseQ);
	}
}


// talon: 0x00422ce0 (dbg 0x00424820). The lightmap's size in pixels,
// talon: rounded up to the grid of 20. 1998 gives one argument that the
// talon: code does not read (2001: bCapSizes, which only sets an unused
// talon: error flag); its name is ours.
void CPrePoly::CalculateTextureSize(BOOL bCapSizes)
{
	PReal dot;
	PReal maxX, maxY;
	int gridSize;

	maxY = maxX = (PReal)-1e37;
	for(DWORD i = 0; i < NumVerts(); i++ )
	{
		dot = m_pSurface->P.Dot( Pt(i) - m_PolyO );
		if( dot > maxX )
			maxX = dot;

		dot = m_pSurface->Q.Dot( Pt(i) - m_PolyO );
		if( dot > maxY )
			maxY = dot;
	}

	m_LMWidth = (WORD)ceil(maxX);
	m_LMHeight = (WORD)ceil(maxY);

	gridSize = 20;
	if(m_LMWidth % gridSize)
		m_LMWidth = m_LMWidth + (gridSize - (m_LMWidth % gridSize));

	if(m_LMHeight % gridSize)
		m_LMHeight = m_LMHeight + (gridSize - (m_LMHeight % gridSize));
}


// talon: near (size-exact, 480 bytes): the shipped code stores m_Dist with
// talon: fstpl and reads it back from the frame for DistTo; ours keeps a
// talon: copy on the FPU stack (fstl), and the adds after it are scheduled
// talon: the other way round. The 2001 form with the edge in a local makes
// talon: 544 bytes; Dot - m_Dist written out, Pt(i).Dot(m_Normal), the
// talon: other Dot for m_Dist and fabs of DistTo without dot are no closer.
void CPrePoly::RemoveCollinearVertices()
{
	CPrePlane edgePlane;
	PReal dot;

	for(DWORD i = 0; i < NumVerts(); i++)
	{
		PVector &prev = PrevPt(i);
		PVector &next = NextPt(i);

		edgePlane.m_Normal = (next - prev).Cross(m_pSurface->m_pPlane->m_Normal);
		edgePlane.m_Normal.Norm();
		edgePlane.m_Dist = edgePlane.m_Normal.Dot(prev);

		dot = edgePlane.DistTo(Pt(i));
		if(fabs(dot) < 0.0001f)
		{
			RemoveVert(i);
			--i;
		}
	}
}


BOOL CPrePoly::PostJoinFixup()
{
	RemoveCollinearVertices();

	if(!IsConvex(this))
		return FALSE;

	if(NumVerts() < 3)
		return FALSE;

	return TRUE;
}


// talon: near (2,192 bytes against 2,288). The rest is the same, but at
// talon: the end the shipped code copies the plane's PPlane part (0x20
// talon: bytes) into a frame temporary first, then into pRet->m_Plane
// talon: (0x004239e6..0x00423a94); ours copies it directly. Which source
// talon: form makes the temporary is not known.
CPrePortal* CPrePoly::MakePortal(PReal fSize)
{
	CPrePortal *pRet;
	PVector right, up, forward, vCenter;

	pRet = CreatePoly(CPrePortal, 4, TRUE);

	BuildFrameOfReference(&m_pSurface->m_pPlane->m_Normal, NULL, &right, &up, &forward);

	VEC_NORM(right);
	VEC_NORM(up);
	right *= fSize;
	up *= fSize;

	vCenter = Pt(0);

	pRet->Pt(0) = vCenter + (-right - up);
	pRet->Pt(1) = (right - up) + vCenter;
	pRet->Pt(2) = (up + right) + vCenter;
	pRet->Pt(3) = (-right + up) + vCenter;

	pRet->m_Plane = *m_pSurface->m_pPlane;
	return pRet;
}


// talon: near (624 bytes against 672): the shipped code copies the normal
// talon: and the three points into the frame with integer moves and
// talon: reads the copies; ours loads some of them straight onto the FPU
// talon: stack. With the locals assigned at the top of the function it
// talon: is 720 bytes, without locals 400.
PReal CPrePoly::CalcArea()
{
	PReal area;
	DWORD i;

	area = 0.0;
	ASSERT(NumVerts() >= 3);

	for(i=0; i < NumVerts()-2; i++)
	{
		PVector normal = m_pSurface->m_pPlane->m_Normal;
		PVector v0 = Pt(0);
		PVector v1 = Pt(i+1);
		PVector v2 = Pt(i+2);

		area += (v1 - v0).Cross(v2 - v0).Dot(normal);
	}

	return area;
}


DWORD CPrePoly::FindIndex(WORD index)
{
	DWORD i;

	for(i=0; i < NumVerts(); i++)
	{
		if(Index(i) == index)
			return i;
	}

	return (DWORD)-1;
}
