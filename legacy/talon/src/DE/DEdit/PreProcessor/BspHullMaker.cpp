//------------------------------------------------------------------
//
//	FILE	  : BspHullMaker.cpp
//
//	PURPOSE	  : Makes the hulls (the leaves) of a CPreWorld's BSP:
//              each node's leaf is split by the node's plane, the
//              node's poly makes the portal between the two sides,
//              and the sides that end at a leaf become the world's
//              leaves.
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x00408900..0x0040a880 (progress/TProcessor_map.md;
// talon: 0x0040a880.. is conparse's). The file name is from the debug
// talon: Processor.exe's asserts (F:\Proj\DE\DEdit\PreProcessor\BspHullMaker.cpp,
// talon: dbg 0x0040a280..0x0040ca90). The functions are in the image's
// talon: order. The 2001 processors have no source of this file (their
// talon: BuildHulls.cpp is a talon reconstruction), so the names of the
// talon: static functions and the globals are ours; MakeHulls and
// talon: CHullInfo are the 2001 names.

#include <windows.h>
#include "BspHullMaker.h"
#include "PreWorld.h"
#include "PreLeaf.h"
#include "PrePoly.h"
#include "PreSurface.h"
#include "SplitPoly.h"
#include "LeafPortals.h"
#include "Processing.h"


// talon: the four globals of this file (.data 0x004597f0..0x00459807).
// talon: Names ours.
static DWORD		g_MaxHullDetail;	// 0x004597f0: MakeHulls's maxDetail
static PReal		g_fPortalSize;		// 0x004597f8: twice the world's size
static CHullInfo	*g_pHullInfo;		// 0x00459800
static CPreWorld	*g_pHullWorld;		// 0x00459804


// talon: 0x00416f30: a copy of the portal. Name ours (as the 2001
// talon: reconstruction's).
CPrePortal*	ClonePortal(CPrePortal *pPortal);


// talon: 0x00408900: empty in the shipped image. The debug image's twin
// talon: (dbg 0x0040a280) asserts at line 49, for each portal of each
// talon: leaf, that the portal's partner has the portal as its partner.
static void CheckLeaves(CPreWorld *pWorld)
{
	DWORD i, j;
	CPreLeaf *pLeaf;
	CPrePortal *pPortal;

	for(i=0; i < pWorld->m_Leaves.GetSize(); i++)
	{
		pLeaf = pWorld->m_Leaves[i];
		for(j=0; j < pLeaf->m_Portals.GetSize(); j++)
		{
			pPortal = pLeaf->m_Portals[j];
			ASSERT(!pPortal->m_pPartner || pPortal->m_pPartner->m_pPartner == pPortal);
		}
	}
}


// talon: 0x00408910. A node that splits space for the hulls: a real node
// talon: whose surface is not above the detail level (dbg 0x0040a350).
static BOOL IsHullNode(CPreWorld *pWorld, NODEREF node)
{
	if(node == NODE_IN || node == NODE_OUT)
		return FALSE;

	if(node->m_pPoly->GetSurface()->m_bDetail > g_MaxHullDetail)
		return FALSE;

	return TRUE;
}


// talon: 0x00408940. Adds the nodes of the tree under node to the list,
// talon: with a stack of 1000 nodes and no recursion (dbg 0x0040a3c0).
static void AddNodePolies(CPreWorld *pWorld, NODEREF node, CLinkedList<CNode*> *pList)
{
	NODEREF stack[1000];
	NODEREF *pStack;

	pStack = stack;
	for(;;)
	{
		while(node == NODE_IN || node == NODE_OUT)
		{
			if(pStack == stack)
				return;

			node = *(--pStack);
		}

		pList->AddTail(node);
		*pStack++ = node->m_Sides[BackSide];
		node = node->m_Sides[FrontSide];
	}
}


// talon: 0x004089b0. The node poly's portal, clipped to the inside of the
// talon: leaf, or NULL (dbg 0x0040a480).
static CPrePortal* MakeNodePortal(CPreLeaf *pLeaf, CPrePoly *pPoly)
{
	SplitStruct splitStruct;
	CPrePortal *pPortal, *pClip, *sides[2];
	PolySide side;
	DWORD i;

	pPortal = pPoly->MakePortal(g_fPortalSize);

	for(i=0; i < pLeaf->m_Portals.GetSize(); i++)
	{
		pClip = pLeaf->m_Portals[i];

		side = GetPolySide(&pClip->m_Plane, pPortal, &splitStruct);
		if(splitStruct.m_nIntersect == pPortal->NumVerts())
		{
			DeletePoly(pPortal);
			pPortal = NULL;
			break;
		}

		if(side == Intersect)
		{
			SplitPoly(&pClip->m_Plane, pPortal, sides, &splitStruct);
			DeletePoly(sides[BackSide]);
			DeletePoly(pPortal);
			pPortal = sides[FrontSide];
		}
	}

	return pPortal;
}


// talon: 0x00409360 (dbg 0x0040afe0). Two of the recursive calls are
// talon: jumps back to the start in both images (0x00409961, 0x0040999e;
// talon: dbg 0x0040b560, 0x0040b59b). Our compiler does not make them, so
// talon: this file writes them as "goto Top" (an assumed shape: the 2001
// talon: reconstruction calls the function). The order of the tests and
// talon: of the two stores before each jump is the shipped order.
static void MakeHulls_R(NODEREF pRoot, CPreLeaf *pLeaf)
{
	SplitStruct splitStruct;
	CPrePoly *pPoly;
	CPreLeaf *sides[2];
	CPrePortal *pPortal, *pReverse;
	LPOS pos;
	CNode *pNode;
	PolySide side;
	DWORD i;
	int j;
	CPrePortal *pTest, *pPartner;
	CPreLeaf *pPartnerLeaf;
	CPrePortal *portalSides[2], *newSides[2];


Top:
	pPoly = pRoot->m_pPoly;

	sides[BackSide] = new CPreLeaf;
	sides[FrontSide] = new CPreLeaf;

	++g_pHullInfo->m_nNodesDone;
	if(g_pHullInfo->m_ProgressFn)
		g_pHullInfo->m_ProgressFn((float)g_pHullInfo->m_nNodesDone / g_pHullInfo->m_nNodes);

	// The node's portal.
	pPortal = MakeNodePortal(pLeaf, pPoly);
	if(pPortal)
	{
		pReverse = ClonePortal(pPortal);
		pReverse->Flip();

		sides[FrontSide]->m_Portals.Append(pPortal);
		sides[BackSide]->m_Portals.Append(pReverse);

		pPortal->m_pPartner = pReverse;
		pReverse->m_pPartner = pPortal;

		pReverse->m_pNode = pRoot;
		pPortal->m_pNode = pRoot;
	}

	// Sort the polies.
	for(pos=pLeaf->m_Polies.GetHeadPosition(); pos; )
	{
		pNode = pLeaf->m_Polies.GetNext(pos);
		ASSERT(pNode->m_pPoly);

		side = GetPolySide(pPoly->GetSurface()->m_pPlane, pNode->m_pPoly, &splitStruct);
		if(side == Intersect)
		{
			sides[FrontSide]->m_Polies.AddTail(pNode);
			sides[BackSide]->m_Polies.AddTail(pNode);
		}
		else
		{
			sides[side]->m_Polies.AddTail(pNode);
		}
	}

	// Split the portals.
	for(i=0; i < pLeaf->m_Portals.GetSize(); i++)
	{
		pTest = pLeaf->m_Portals[i];

		side = GetPolySide(pPoly->GetSurface()->m_pPlane, pTest, &splitStruct);
		if(side == Intersect)
		{
			SplitPoly(pPoly->GetSurface()->m_pPlane, pTest, portalSides, &splitStruct);
			sides[BackSide]->m_Portals.Append(portalSides[BackSide]);
			sides[FrontSide]->m_Portals.Append(portalSides[FrontSide]);

			// Its partner, in the leaf on its other side, is split the same way.
			if(pTest->m_pPartner)
			{
				pPartner = pTest->m_pPartner;
				pPartnerLeaf = pPartner->m_pLeaf;
				ASSERT(pPartnerLeaf);

				side = GetPolySide(pPoly->GetSurface()->m_pPlane, pPartner, &splitStruct);
				ASSERT(side == Intersect);

				SplitPoly(pPoly->GetSurface()->m_pPlane, pPartner, newSides, &splitStruct);
				pPartnerLeaf->m_Portals.Append(newSides[BackSide]);
				pPartnerLeaf->m_Portals.Append(newSides[FrontSide]);

				newSides[BackSide]->m_pLeaf = newSides[FrontSide]->m_pLeaf = pPartner->m_pLeaf;

				newSides[BackSide]->m_pPartner = portalSides[BackSide];
				portalSides[BackSide]->m_pPartner = newSides[BackSide];
				newSides[FrontSide]->m_pPartner = portalSides[FrontSide];
				portalSides[FrontSide]->m_pPartner = newSides[FrontSide];

				pPartnerLeaf->m_Portals.Remove(pPartnerLeaf->m_Portals.FindElement(pPartner));
				DeletePoly(pPartner);
				pTest->m_pPartner = NULL;
			}

			DeletePoly(pTest);
		}
		else
		{
			sides[side]->m_Portals.Append(pTest);
		}
	}

	pLeaf->m_Portals.SetSize(0);
	delete pLeaf;

	sides[FrontSide]->m_Polies.AddTail(pRoot);

	for(i=0; i < 2; i++)
	{
		for(j=0; j < (int)sides[i]->m_Portals.GetSize(); j++)
			sides[i]->m_Portals[j]->m_pLeaf = sides[i];
	}

	// The front side.
	if(IsHullNode(g_pHullWorld, pRoot->m_Sides[FrontSide]))
	{
		if(IsHullNode(g_pHullWorld, pRoot->m_Sides[BackSide]))
		{
			MakeHulls_R(pRoot->m_Sides[FrontSide], sides[FrontSide]);
		}
		else
		{
			delete sides[BackSide];
			pRoot = pRoot->m_Sides[FrontSide];
			pLeaf = sides[FrontSide];
			goto Top;
		}
	}
	else
	{
		// It's a leaf.
		AddNodePolies(g_pHullWorld, pRoot->m_Sides[FrontSide], &sides[FrontSide]->m_Polies);

		pRoot->m_pLeaf = sides[FrontSide];
		g_pHullWorld->m_Leaves.Append(sides[FrontSide]);
		sides[FrontSide]->m_Index = (WORD)(g_pHullWorld->m_Leaves.GetSize() - 1);
	}

	// The back side.
	if(IsHullNode(g_pHullWorld, pRoot->m_Sides[BackSide]))
	{
		pRoot = pRoot->m_Sides[BackSide];
		pLeaf = sides[BackSide];
		goto Top;
	}
	else
	{
		delete sides[BackSide];
	}
}


// talon: 0x004099d0. TRUE if one of the leaf's portals is a side of the
// talon: box around the world (MakeHulls numbers only those).
static BOOL IsOutsideLeaf(CPreLeaf *pLeaf)
{
	DWORD i;

	for(i=0; i < pLeaf->m_Portals.GetSize(); i++)
	{
		if(pLeaf->m_Portals[i]->m_Index != 0xFFFF)
			return TRUE;
	}

	return FALSE;
}


// talon: 0x00409a10: nothing calls it (dbg 0x0040b730: not called
// talon: either). A leaf on the box around the world that sees a leaf
// talon: inside through a portal is a leak.
void FindLeaks(CPreWorld *pWorld)
{
	DWORD i, j;
	CPreLeaf *pLeaf;
	CPrePortal *pPortal, *pPartner;

	for(i=0; i < pWorld->m_Leaves.GetSize(); i++)
	{
		pLeaf = pWorld->m_Leaves[i];
		if(!IsOutsideLeaf(pLeaf))
			continue;

		for(j=0; j < pLeaf->m_Portals.GetSize(); j++)
		{
			pPortal = pLeaf->m_Portals[j];
			pPartner = pPortal->m_pPartner;
			if(pPartner && !IsOutsideLeaf(pPartner->m_pLeaf))
			{
				DrawStatusText("Found leak at (%.2f, %.2f, %.2f)",
					pPortal->Pt(0).x, pPortal->Pt(0).y, pPortal->Pt(0).z);
			}
		}
	}
}


// talon: 0x00409ae0 (dbg 0x0040b8e0).
DWORD MakeHulls(CHullInfo *pInfo, CPreWorld *pWorld,
	void (*ProgressFn)(float fPercent), DWORD maxDetail)
{
	CMoArray<CNode*> unused;	// talon: made and freed, not used (the 2001 reconstruction has it too)
	PVector vMin, vMax;
	CPreLeaf *pLeaf;
	GPOS pos;
	CPrePoly *pPoly;
	DWORD i;

	pWorld->GetBoundingBox(&vMin, &vMax);
	g_fPortalSize = (vMax - vMin).Mag() * 2.0f;

	pInfo->m_ProgressFn = ProgressFn;
	pInfo->m_nNodesDone = 0;
	pInfo->m_nNodes = pWorld->NumNodes();

	g_MaxHullDetail = maxDetail;

	if((DWORD)pWorld->m_RootNode < 0)
		return 0;

	pWorld->TermLeaves();

	// The first leaf is a box around everything.
	pLeaf = new CPreLeaf;

	vMin.Init((PReal)1e37, (PReal)1e37, (PReal)1e37);
	vMax.Init((PReal)-1e37, (PReal)-1e37, (PReal)-1e37);
	for(pos=pWorld->m_Polies; pos; )
	{
		pPoly = pWorld->m_Polies.GetNext(pos);

		for(i=0; i < pPoly->NumVerts(); i++)
		{
			if(pPoly->Pt(i).x < vMin.x) vMin.x = pPoly->Pt(i).x;
			if(pPoly->Pt(i).y < vMin.y) vMin.y = pPoly->Pt(i).y;
			if(pPoly->Pt(i).z < vMin.z) vMin.z = pPoly->Pt(i).z;

			if(pPoly->Pt(i).x > vMax.x) vMax.x = pPoly->Pt(i).x;
			if(pPoly->Pt(i).y > vMax.y) vMax.y = pPoly->Pt(i).y;
			if(pPoly->Pt(i).z > vMax.z) vMax.z = pPoly->Pt(i).z;
		}
	}

	vMin -= PVector(10.0f, 10.0f, 10.0f);
	vMax += PVector(10.0f, 10.0f, 10.0f);
	MakeBoxPortals(pLeaf->m_Portals, vMin, vMax);

	for(i=0; i < pLeaf->m_Portals.GetSize(); i++)
		pLeaf->m_Portals[i]->m_Index = (WORD)i;

	g_pHullWorld = pWorld;
	g_pHullInfo = pInfo;
	MakeHulls_R(pWorld->m_RootNode, pLeaf);

	CheckLeaves(pWorld);

	return 0;
}


// talon: 0x0040a860 and 0x0040a870: two functions that nothing calls,
// talon: after CPreLeafList's ??_G (dbg 0x0040ca70 and 0x0040ca80, at the
// talon: same place). Each gives back its argument: a DWORD, then a WORD.
// talon: No string or assert gives them names: the names are ours.
DWORD BHM_GetDWord(DWORD val)
{
	return val;
}

WORD BHM_GetWord(WORD val)
{
	return val;
}
