// talon: LeafPortals.cpp: TProcessor.exe 0x00416f30..0x00418730 (the map
// talon: says 0x00417010; ClonePortal, 0x00416f30, is this module's first
// talon: function, as in the debug image). The name is ours (the 2001
// talon: processor's portal module has the same name, also ours); it sorts
// talon: between gettextureinfo and LeakFile. The debug Processor.exe of
// talon: os_ltdev has the same code (dbg 0x0041a550..0x0041c9b0, Intel C/C++
// talon: with the asserts).
// talon:
// talon: The object's functions, in the image's order:
// talon:   0x00416f30  ClonePortal (called by BspHullMaker, 0x0040946d)
// talon:   0x00417010  CopyPortal
// talon:   0x004170d0  ClipPortalToPlane
// talon:   0x004171a0  SplitPolySide<CPrePortal, CPrePlane> (SplitPoly.h)
// talon:   0x004175a0  ClipPortalToPortal
// talon:   0x004179f0  g_GenerateNormal<CPrePortal> (GeomRoutines.h)
// talon:   0x00417ae0  _CVector<double>::Cross (DVector.h)
// talon:   0x00417b70  MakeBoxPortals
// talon:   0x00418520  CPrePortal::Flip

#include "PreprocessorBase.h"
#include "LeafPortals.h"
#include "SplitPoly.h"
#include "..\..\common\GeomRoutines.h"


// talon: dbg 0x0041a550 asserts nVerts >= 3 (PreBasePoly.h line 30).
CPrePortal* ClonePortal(CPrePortal *pPortal)
{
	CPrePortal *pRet;

	pRet = CreatePoly(CPrePortal, pPortal->NumVerts(), TRUE);
	memcpy(&pRet->Vert(0), &pPortal->Vert(0), sizeof(CPolyVert)*pPortal->NumVerts());
	pRet->m_Plane = pPortal->m_Plane;
	pRet->m_Index = pPortal->m_Index;
	return pRet;
}


void CopyPortal(CPrePortal *pSrc, CPrePortal *pDest)
{
	memcpy(&pDest->Vert(0), &pSrc->Vert(0), sizeof(CPolyVert)*pSrc->NumVerts());
	pDest->m_Plane = pSrc->m_Plane;
	pDest->m_BasePoly.m_nVerts = pSrc->m_BasePoly.m_nVerts;
	pDest->m_Index = pSrc->m_Index;
}


BOOL ClipPortalToPlane(CPrePlane *pPlane, PortalBuffer *pBuf)
{
	SplitStruct	split;
	PolySide	side;

	side = GetPolySide(pPlane, pBuf->Cur(), &split);
	if(side == BackSide || split.m_nIntersect == pBuf->Cur()->NumVerts())
		return FALSE;

	if(side == FrontSide)
		return TRUE;

	SplitPolySide(FrontSide, pPlane, pBuf->Cur(), pBuf->Other(), &split);
	pBuf->m_iCur = !pBuf->m_iCur;
	return TRUE;
}


// talon: clips a copy of pPortal to the planes through the edges of
// talon: pOther's current portal, then pOther to the planes through the
// talon: edges of the clipped copy. FALSE when one of them is gone. Each
// talon: plane holds the edge and the portal's normal. The two buffers are
// talon: big enough for MAX_POLYSIDE_POINTS vertices (0x1028 bytes each,
// talon: 0x004175c2). The code reaches the buffer through a pointer
// talon: (&buf is kept at ebp-0x14, 0x004175de) and does not fold
// talon: m_iCur, thus pBuf.
// talon: Near: the code is the same but for the frame. The image puts
// talon: the plane between the two temporaries of the first loop (plane
// talon: ebp-0x20d8, Cross result ebp-0x20f0, edge copy ebp-0x20a8); we put
// talon: it below them (ebp-0x20f0). The order of the declarations, a
// talon: plane in each loop, and named edge or normal vectors do not
// talon: change this or make it worse.
BOOL ClipPortalToPortal(CPrePortal *pPortal, PortalBuffer *pOther)
{
	PortalBuffer	buf, *pBuf;
	char			portal1[sizeof(CPrePortal) + sizeof(CPolyVert)*(MAX_POLYSIDE_POINTS-3)];
	char			portal2[sizeof(CPrePortal) + sizeof(CPolyVert)*(MAX_POLYSIDE_POINTS-3)];
	CPrePortal		*pPoly;
	CPrePlane		plane;
	DWORD			i, iNext;

	pBuf = &buf;
	pBuf->m_iCur = 0;
	pBuf->m_pPortals[pBuf->m_iCur] = (CPrePortal*)portal1;
	pBuf->m_pPortals[!pBuf->m_iCur] = (CPrePortal*)portal2;
	CopyPortal(pPortal, pBuf->Cur());

	pPoly = pOther->Cur();
	for(i=0; i < pPoly->NumVerts(); i++)
	{
		iNext = (i+1) % pPoly->NumVerts();

		plane.m_Normal = pPoly->Normal().Cross(pPoly->Pt(i) - pPoly->Pt(iNext));
		plane.m_Normal.Norm();
		plane.m_Dist = plane.m_Normal.Dot(pPoly->Pt(i));

		if(!ClipPortalToPlane(&plane, pBuf))
			return FALSE;
	}

	pPoly = pBuf->Cur();
	for(i=0; i < pPoly->NumVerts(); i++)
	{
		iNext = (i+1) % pPoly->NumVerts();

		plane.m_Normal = pPoly->Normal().Cross(pPoly->Pt(i) - pPoly->Pt(iNext));
		plane.m_Normal.Norm();
		plane.m_Dist = plane.m_Normal.Dot(pPoly->Pt(i));

		if(!ClipPortalToPlane(&plane, pOther))
			return FALSE;
	}

	return TRUE;
}


// talon: Near (ours 2496 bytes, the image's 2480, the same instructions):
// talon: the image keeps `portals` in a register from the start (0x00417b8c)
// talon: and counts the first loop by the destination index (cmp $0x14,
// talon: 0x00417e6f); we count it by the source pointer. An int counter,
// talon: `i <= 3`, `i != 4` and the order of the declarations do not
// talon: change it.
BOOL MakeBoxPortals(CMoArray<CPrePortal*> &portals, PVector &vMin, PVector &vMax)
{
	PVector	pts[8];
	DWORD	i;

	pts[0].Init(vMin.x, vMin.y, vMin.z);
	pts[1].Init(vMax.x, vMin.y, vMin.z);
	pts[2].Init(vMax.x, vMax.y, vMin.z);
	pts[3].Init(vMin.x, vMax.y, vMin.z);
	pts[4].Init(vMin.x, vMin.y, vMax.z);
	pts[5].Init(vMax.x, vMin.y, vMax.z);
	pts[6].Init(vMax.x, vMax.y, vMax.z);
	pts[7].Init(vMin.x, vMax.y, vMax.z);

	portals.SetSize(6);
	for(i=0; i < 6; i++)
		portals[i] = CreatePoly(CPrePortal, 4, TRUE);

	// Bottom and top.
	for(i=0; i < 4; i++)
		portals[0]->Pt(i) = pts[i];

	for(i=0; i < 4; i++)
		portals[1]->Pt(i) = pts[7-i];

	// The sides.
	portals[2]->Pt(0) = pts[1];
	portals[2]->Pt(1) = pts[5];
	portals[2]->Pt(2) = pts[6];
	portals[2]->Pt(3) = pts[2];

	portals[3]->Pt(0) = pts[2];
	portals[3]->Pt(1) = pts[6];
	portals[3]->Pt(2) = pts[7];
	portals[3]->Pt(3) = pts[3];

	portals[4]->Pt(0) = pts[3];
	portals[4]->Pt(1) = pts[7];
	portals[4]->Pt(2) = pts[4];
	portals[4]->Pt(3) = pts[0];

	portals[5]->Pt(0) = pts[0];
	portals[5]->Pt(1) = pts[4];
	portals[5]->Pt(2) = pts[5];
	portals[5]->Pt(3) = pts[1];

	for(i=0; i < 6; i++)
		g_GenerateNormal(portals[i]);

	return TRUE;
}


void CPrePortal::Flip()
{
	DWORD	i;
	PVector	temp;

	for(i=0; i < NumVerts()/2; i++)
	{
		temp = Pt(i);
		Pt(i) = Pt(NumVerts()-i-1);
		Pt(NumVerts()-i-1) = temp;
	}

	m_Plane.m_Normal = -m_Plane.m_Normal;
	m_Plane.m_Dist = -m_Plane.m_Dist;
}
