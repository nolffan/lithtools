// talon: PreBrush.cpp: TProcessor.exe 0x0041fd10..0x00421210 (8 rows, 5,376
// talon: bytes; progress/TProcessor_map.md). The file name and MakeTempBrush
// talon: are the 2001 processor's (PreBrush.cpp); the names of the static
// talon: functions are ours (as in the 2001 reconstruction). The debug
// talon: Processor.exe of os_ltdev has the same code at dbg
// talon: 0x00421140..0x00422870 (Intel C/C++ too, with asserts).
// talon:
// talon: The 1998 MakeTempBrush is simpler than the 2001 one: it has no
// talon: out-of-bounds test, no zero-thickness test and no second
// talon: CreatePolyFromPlane after a failure, and it counts the planes that
// talon: it cannot make in a local counter for the message.
// talon:
// talon: Its .data1 block is 0x0045f8a0..0x0045fa70.

#include <string.h>
#include <malloc.h>
#include "basedefs_de.h"
#include "BrushToWorld.h"
#include "SplitPoly.h"
#include "EditBrush.h"
#include "EditPoly.h"
#include "FindWorldModel.h"
#include "Processing.h"


void BuildFrameOfReference(PVector *pVec, PVector *pUpRef, PVector *pRight, PVector *pUp, PVector *pForward);


// talon: the vertex as a PVector. The debug image has it out of line
// talon: (dbg 0x004222c0, thiscall on the vertex: thus a member function of
// talon: the 1998 vertex or vector class, which is not known). Inline, it
// talon: gives the copy that the shipped code has (0x00421042..0x00421086):
// talon: `AddVert(PVector(pt.x, pt.y, pt.z))` has no copy. Name ours.
static inline PVector EditVertToPVector(CEditVert &vert)
{
	return PVector(vert.x, vert.y, vert.z);
}

// A big square on pPlane around pOrigin, cut down by the other planes of
// the brush to its face; NULL if nothing is left.
// talon: 0x0041fd10. Name ours.
static TempPoly* CreatePolyFromPlane(CPrePlane *pPlane, PVector *pOrigin, PReal size,
	CPreSurface *pSurface, CPrePlane *pPlanes, BOOL *pValid, DWORD nPlanes)
{
	PVector right, up, forward, vNormal;
	TempPoly *pPoly, *sides[2];
	SplitStruct split;
	PolySide side;
	DWORD i;

	BuildFrameOfReference(&pPlane->m_Normal, NULL, &right, &up, &forward);

	pPoly = CreatePoly(TempPoly, 4, TRUE);
	pPoly->m_pSurface = pSurface;

	right *= size;
	up *= size;

	pPoly->Pt(0) = *pOrigin + (-right - up);
	pPoly->Pt(1) = *pOrigin + (right - up);
	pPoly->Pt(2) = *pOrigin + (right + up);
	pPoly->Pt(3) = *pOrigin + (-right + up);

	// Face the plane's way.
	vNormal = (pPoly->Pt(2) - pPoly->Pt(0)).Cross(pPoly->Pt(1) - pPoly->Pt(0));
	if(pPlane->m_Normal.Dot(vNormal) < 0.0f)
	{
		PVector temp;

		temp = pPoly->Pt(0);
		pPoly->Pt(0) = pPoly->Pt(3);
		pPoly->Pt(3) = temp;

		temp = pPoly->Pt(1);
		pPoly->Pt(1) = pPoly->Pt(2);
		pPoly->Pt(2) = temp;
	}

	for(i=0; i < nPlanes; i++)
	{
		if(pPlane == &pPlanes[i] || !pValid[i])
			continue;

		side = GetPolySide(&pPlanes[i], pPoly, &split);
		if(side == FrontSide)
		{
			DeletePoly(pPoly);
			return NULL;
		}
		else if(side == Intersect)
		{
			SplitPoly(&pPlanes[i], pPoly, sides, &split);
			DeletePoly(sides[FrontSide]);
			DeletePoly(pPoly);
			pPoly = sides[BackSide];
		}
	}

	return pPoly;
}


// A normal component, snapped to -1, 0 or 1 when it's that close.
// talon: 0x004207a0. Name ours.
static PReal SnapNormalComponent(PReal val)
{
	if(val < -0.999999)
		return -1.0f;

	if(val > 0.999999)
		return 1.0f;

	if(fabs(val) < 0.000001)
		return 0.0f;

	return val;
}


// The poly's plane through its first three points snapped to integers;
// FALSE if they don't make one.
// talon: 0x00420800. Name ours.
static BOOL CalcSnappedPlane(CEditPoly *pPoly, PVector *pPts, CPrePlane *pPlane)
{
	DWORD i, j;

	for(i=0; i < 3; i++)
	{
		for(j=0; j < 3; j++)
		{
			pPts[i][j] = (PReal)floor(pPoly->Pt(i)[j] + 0.5f);
		}
	}

	pPlane->m_Normal = (pPts[2] - pPts[0]).Cross(pPts[1] - pPts[0]);
	pPlane->m_Normal.Norm();

	pPlane->m_Normal.x = SnapNormalComponent(pPlane->m_Normal.x);
	pPlane->m_Normal.y = SnapNormalComponent(pPlane->m_Normal.y);
	pPlane->m_Normal.z = SnapNormalComponent(pPlane->m_Normal.z);

	if(pPlane->m_Normal.Mag() < 0.5)
		return FALSE;

	pPlane->m_Dist = pPlane->m_Normal.Dot(pPts[0]);
	return TRUE;
}


// talon: 0x00420a20.
TempBrush* MakeTempBrush(CEditBrush *pBrush)
{
	CGLinkedList<TempPoly*> polies;
	TempBrush *pRet;
	TempPoly *pPoly;
	CEditPoly *pEditPoly;
	CPrePlane *pPlanes;
	PVector *pPts;
	CEditPoly **pPlanePolies;
	BOOL *pValid;
	DWORD i, j, nPlanes, size, nBadPlanes;
	PReal polySize;
	CPreSurface *pSurface;
	GPOS pos;


	if(GetBoolProp(&pBrush->m_PropList, "NoSnap"))
	{
		// As it is: a TempPoly for each poly.
		nPlanes = pBrush->m_Polies.GetSize();
		size = sizeof(TempBrush) + sizeof(TempNode)*(nPlanes-1);
		pRet = (TempBrush*)malloc(size);
		memset(pRet, 0, size);
		pRet->m_nNodes = (WORD)nPlanes;

		for(i=0; i < pBrush->m_Polies; i++)
		{
			pEditPoly = pBrush->m_Polies[i];

			pPoly = CreatePoly(TempPoly, pEditPoly->NumVerts(), FALSE);
			pPoly->m_pSurface = (CPreSurface*)pEditPoly->m_pUser1;
			pPoly->m_Unknown_0c = 0;
			pPoly->m_Unknown_08 = 1;

			for(j=0; j < pEditPoly->NumVerts(); j++)
			{
				pPoly->AddVert(EditVertToPVector(pEditPoly->Pt(j)));
			}

			pRet->m_Polies.AddTail(pPoly);
		}

		return pRet;
	}

	pBrush->UpdateBoundingInfo();

	// Big enough to cross the brush.
	polySize = (pBrush->m_BoundingBox.m_Max - pBrush->m_BoundingBox.m_Min).Mag() * 2.0f;

	pPlanes = new CPrePlane[pBrush->m_Polies.GetSize()];
	pPts = new PVector[pBrush->m_Polies.GetSize()*3];
	pPlanePolies = new CEditPoly*[pBrush->m_Polies.GetSize()];
	pValid = new BOOL[pBrush->m_Polies.GetSize()];

	nPlanes = 0;
	nBadPlanes = 0;
	for(i=0; i < pBrush->m_Polies; i++)
	{
		pEditPoly = pBrush->m_Polies[i];

		if(CalcSnappedPlane(pEditPoly, &pPts[nPlanes*3], &pPlanes[nPlanes]))
		{
			pSurface = (CPreSurface*)pEditPoly->m_pUser1;
			pSurface->m_pPlane->m_Normal = pPlanes[nPlanes].m_Normal;
			pSurface->m_pPlane->m_Dist = pPlanes[nPlanes].m_Dist;
			pValid[nPlanes] = TRUE;
			pPlanePolies[nPlanes] = pEditPoly;
			nPlanes++;
		}
		else
		{
			DrawStatusText("** Unable to generate a plane (%d)", nBadPlanes++);
			if(g_ProblemBrushes.FindElement(pBrush) == BAD_INDEX)
				g_ProblemBrushes.Append(pBrush);
		}
	}

	for(i=0; i < nPlanes; i++)
	{
		pSurface = (CPreSurface*)pPlanePolies[i]->m_pUser1;
		pPoly = CreatePolyFromPlane(&pPlanes[i], &pPts[i*3], polySize,
			pSurface, pPlanes, pValid, nPlanes);

		if(pPoly)
		{
			pPoly->m_pSurface = pSurface;
			pPoly->m_Unknown_0c = 0;
			pPoly->m_Unknown_08 = 1;
			polies.AddTail(pPoly);
		}
		else
		{
			pValid[i] = FALSE;
			if(g_ProblemBrushes.FindElement(pBrush) == BAD_INDEX)
				g_ProblemBrushes.Append(pBrush);
		}
	}

	delete [] pPlanes;
	delete [] pPts;
	delete [] pPlanePolies;
	delete [] pValid;

	nPlanes = polies.GetSize();
	size = sizeof(TempBrush) + sizeof(TempNode)*(nPlanes-1);
	pRet = (TempBrush*)malloc(size);
	memset(pRet, 0, size);
	pRet->m_nNodes = (WORD)nPlanes;

	for(pos=polies; pos; )
	{
		pRet->m_Polies.AddTail(polies.GetNext(pos));
	}

	return pRet;
}
