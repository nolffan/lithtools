// ------------------------------------------------------------------ //
//	FILE	  : BrushToWorld.cpp
//	CREATED	  : February 5, 1997
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
// ------------------------------------------------------------------ //
// talon: TProcessor.exe 0x004039b0..0x00405cd0 (progress/TProcessor_map.md
// talon: gives 0x00403a00..0x00405d10). The 1998 asserts name
// talon: F:\Proj\DE\DEdit\PreProcessor\BrushToWorld.cpp. The functions are
// talon: the debug Processor.exe's (dbg 0x00403fc0..0x00405e40), in its
// talon: order; the names are the 2001 processor's
// talon: (src/LT2/tools/PreProcessorNOLF/BrushToWorld.cpp). The 1998 code
// talon: is simpler than the 2001 code: no NoSnap/NoCSG brushes, no vertex
// talon: normals, no PP_COPLANAR flags and no physics blocks.

// Includes....
#include <windows.h>
#include "BrushToWorld.h"
#include "Processing.h"
#include "SplitPoly.h"
#include "FindWorldModel.h"


// talon: the .data order of the globals (0x004597b0..0x004597e0) is the
// talon: reverse of the order of their declarations.
static CPreWorld				*g_pWorld;				// 0x004597dc
static CMoArray<TempBrush*>		g_Intersecters;			// 0x004597d0
static CMoArray<TempBrush*>		g_TempBrushes;			// 0x004597c4
static void						(*g_ProgressCB)(float fPercent);	// 0x004597c0
static DWORD					g_nNonIntersecting;		// 0x004597bc

// talon: 0x004597b8. ClipPoly adds one for each poly that it clips
// talon: further without a call; BrushToWorld clears it. Nothing reads it.
// talon: Name ours.
static DWORD					g_nClipLoops;

static DWORD					g_nSplits;				// 0x004597b4

// Set while a brush is clipped against one that comes before it.
static BOOL						g_bEarlierBrush;		// 0x004597b0


static TempBrush* SetupTempBrush(CEditBrush *pBrush);
static TempNode* BuildBrushTree(TempBrush *pBrush);
static void ClipPoly(TempBrush *pBrush, TempPoly *pPoly, TempNode *pNode);
static void ClipBrush(TempBrush *pBrush, TempNode *pTree);
static void TransferInsideFragments(CMoArray<TempBrush*> &brushes, CPreWorld *pWorld);
static BOOL DoBrushesIntersect(TempBrush *pBrush1, TempBrush *pBrush2);
static void SortIntersecters(CMoArray<TempBrush*> &brushes);
static void FindIntersecters(CMoArray<TempBrush*> &brushes, CMoArray<TempBrush*> &intersecters);
static void MergeIntersecters(CMoArray<TempBrush*> &brushes);
static void SetBrushIndices(CMoArray<TempBrush*> &brushes);
static void AddEditPolyToWorld(CEditPoly *pEditPoly, CPreWorld *pWorld);


// talon: 0x00403a00 (dbg 0x00403fc0).
static TempBrush* SetupTempBrush(CEditBrush *pBrush)
{
	TempBrush *pRet;
	GPOS pos;
	TempPoly *pPoly;
	DWORD i;

	pRet = MakeTempBrush(pBrush);

	// Get the bounding box.
	pRet->m_Min.Init(1e37, 1e37, 1e37);
	pRet->m_Max.Init(-1e37, -1e37, -1e37);
	for(pos=pRet->m_Polies; pos; )
	{
		pPoly = pRet->m_Polies.GetNext(pos);
		for(i=0; i < pPoly->NumVerts(); i++)
		{
			if(pPoly->Pt(i).x < pRet->m_Min.x) pRet->m_Min.x = pPoly->Pt(i).x;
			if(pPoly->Pt(i).y < pRet->m_Min.y) pRet->m_Min.y = pPoly->Pt(i).y;
			if(pPoly->Pt(i).z < pRet->m_Min.z) pRet->m_Min.z = pPoly->Pt(i).z;
			if(pPoly->Pt(i).x > pRet->m_Max.x) pRet->m_Max.x = pPoly->Pt(i).x;
			if(pPoly->Pt(i).y > pRet->m_Max.y) pRet->m_Max.y = pPoly->Pt(i).y;
			if(pPoly->Pt(i).z > pRet->m_Max.z) pRet->m_Max.z = pPoly->Pt(i).z;
		}
	}

	pRet->m_Min -= PVector(1.0, 1.0, 1.0);
	pRet->m_Max += PVector(1.0, 1.0, 1.0);
	return pRet;
}


// talon: 0x00403c30.
static TempNode* BuildBrushTree(TempBrush *pBrush)
{
	DWORD i, j;
	GPOS pos, testPos;
	TempPoly *pPoly, *pTest;
	TempNode *pNode, **ppPrev;

	ppPrev = NULL;
	pos = pBrush->m_Polies;
	for(i=0; i < pBrush->m_Polies.GetSize(); i++)
	{
		pNode = &pBrush->m_Nodes[i];
		pPoly = pBrush->m_Polies.GetNext(pos);

		// Only one node per plane.
		testPos = pBrush->m_Polies;
		for(j=0; j < i; j++)
		{
			pTest = pBrush->m_Polies.GetNext(testPos);
			if(pPoly->GetPlane() == pTest->GetPlane())
				goto NextPoly;
		}

		if(ppPrev)
			*ppPrev = pNode;

		ppPrev = &pNode->m_Sides[BackSide];
		pNode->m_Sides[FrontSide] = TEMPNODE_IN;
		pNode->m_pPlane = pPoly->GetPlane();

NextPoly:;
	}

	if(ppPrev)
		*ppPrev = TEMPNODE_OUT;

	return pBrush->m_Nodes;
}


// talon: 0x00403d60 (dbg 0x00404600). GetPolySide (0x00403ff0) and
// talon: SplitPoly (0x00404160) follow it: their first user.
static void ClipPoly(TempBrush *pBrush, TempPoly *pPoly, TempNode *pNode)
{
	TempPoly *sides[2];
	SplitStruct splitStruct;
	PolySide side;

for(;;)
	{
		sides[0] = sides[1] = NULL;

		side = GetPolySide(pNode->m_pPlane, pPoly, &splitStruct);
		if(side == Intersect)
		{
			// talon: the count goes back to 0 at 29499 (0x00403deb).
			++g_nSplits;
			if(g_nSplits == 29499)
				g_nSplits = 0;

			SplitPoly(pNode->m_pPlane, pPoly, sides, &splitStruct);
			sides[0]->m_Unknown_08 = sides[1]->m_Unknown_08 = pPoly->m_Unknown_08;

			pBrush->m_Polies.AddTail(sides[0]);
			pBrush->m_Polies.AddTail(sides[1]);
			pBrush->m_Polies.RemoveAt(pPoly);
			DeletePoly(pPoly);
		}
		else
		{
			// A face coplanar with a face of an earlier brush goes.
			if(g_bEarlierBrush && splitStruct.m_nIntersect == pPoly->NumVerts() && side == FrontSide)
				side = (PolySide)!side;

			sides[side] = pPoly;
		}

		if(sides[BackSide])
		{
			if(pNode->m_Sides[BackSide] != TEMPNODE_IN && pNode->m_Sides[BackSide] != TEMPNODE_OUT)
			{
				if(sides[FrontSide])
				{
					ClipPoly(pBrush, sides[BackSide], pNode->m_Sides[BackSide]);
				}
				else
				{
					++g_nClipLoops;
					pPoly = sides[BackSide];
					pNode = pNode->m_Sides[BackSide];
					continue;
				}
			}
			else
			{
				// It's inside the brush.
				pBrush->m_Polies.RemoveAt(sides[BackSide]);
				DeletePoly(sides[BackSide]);
			}
		}

		if(!sides[FrontSide] || pNode->m_Sides[FrontSide] == TEMPNODE_IN || pNode->m_Sides[FrontSide] == TEMPNODE_OUT)
			return;

		++g_nClipLoops;
		pPoly = sides[FrontSide];
		pNode = pNode->m_Sides[FrontSide];
	}
}


// talon: 0x004045c0.
static void ClipBrush(TempBrush *pBrush, TempNode *pTree)
{
	DWORD i, nPolies;
	GPOS pos;
	TempPoly *pPoly;

	pos = pBrush->m_Polies;
	nPolies = pBrush->m_Polies.GetSize();
	for(i=0; i < nPolies; i++)
	{
		pPoly = pBrush->m_Polies.GetNext(pos);
		ClipPoly(pBrush, pPoly, pTree);
	}
}


// Moves what's left of each brush into the world.
// talon: 0x00404620 (dbg 0x004050e0).
static void TransferInsideFragments(CMoArray<TempBrush*> &brushes, CPreWorld *pWorld)
{
	CMoArray<PVector> unused;
	DWORD i;
	TempBrush *pBrush;
	GPOS pos;
	TempPoly *pPoly;
	CPrePoly *pPrePoly;

	unused.SetCacheSize(1000);

	for(i=0; i < brushes; i++)
	{
		pBrush = brushes[i];
		unused.SetSize(0);

		for(pos=pBrush->m_Polies; pos; )
		{
			pPoly = pBrush->m_Polies.GetNext(pos);

			// talon: the 2001 TempPolyToPrePoly, written out.
			pPrePoly = CreatePoly(CPrePoly, pPoly->NumVerts(), TRUE);
			memcpy(&pPrePoly->Vert(0), &pPoly->Vert(0), sizeof(CPolyVert) * pPoly->NumVerts());
			pPrePoly->m_pSurface = pPoly->m_pSurface;

			pWorld->m_Polies.AddTail(pPrePoly);
		}

		// Free the brush.
		for(pos=pBrush->m_Polies; pos; )
		{
			pPoly = pBrush->m_Polies.GetNext(pos);
			DeletePoly(pPoly);
		}
		pBrush->m_Polies.RemoveAll();
		free(pBrush);
	}

	brushes.Term();
}


// talon: 0x004048e0. The brushes intersect unless one of pBrush1's
// talon: planes has all of pBrush2 more than 0.1 in front of it.
static BOOL DoBrushesIntersect(TempBrush *pBrush1, TempBrush *pBrush2)
{
	GPOS pos1, pos2;
	TempPoly *pPoly1, *pPoly2;
	CPrePlane *pPlane;
	bool bOutside;
	DWORD i;

	for(pos1=pBrush1->m_Polies; pos1; )
	{
		pPoly1 = pBrush1->m_Polies.GetNext(pos1);
		pPlane = pPoly1->GetPlane();

		bOutside = true;
		for(pos2=pBrush2->m_Polies; pos2; )
		{
			pPoly2 = pBrush2->m_Polies.GetNext(pos2);
			for(i=0; i < pPoly2->NumVerts(); i++)
			{
				if(DIST_TO_PLANE(pPoly2->Pt(i), *pPlane) <= 0.1)
				{
					bOutside = false;
					break;
				}
			}
		}

		if(bOutside)
			return FALSE;
	}

	return TRUE;
}


// Brushes with the most intersecters go first.
// talon: 0x00404a30. It does not test for an empty array (RETAIL_BUGS.md).
static void SortIntersecters(CMoArray<TempBrush*> &brushes)
{
	DWORD i;
	bool bSorted;
	TempBrush *pTemp;

	do
	{
		bSorted = true;
		for(i=0; i < brushes.GetSize()-1; i++)
		{
			if(brushes[i]->m_nIntersecters < brushes[i+1]->m_nIntersecters)
			{
				pTemp = brushes[i];
				brushes[i] = brushes[i+1];
				brushes[i+1] = pTemp;
				bSorted = false;
			}
		}
	} while(!bSorted);
}


// talon: inline. Name ours.
inline BOOL DoBoxesTouch(TempBrush *pBrush1, TempBrush *pBrush2)
{
	return pBrush1->m_Min.x <= pBrush2->m_Max.x && pBrush1->m_Min.y <= pBrush2->m_Max.y && pBrush1->m_Min.z <= pBrush2->m_Max.z &&
		pBrush1->m_Max.x >= pBrush2->m_Min.x && pBrush1->m_Max.y >= pBrush2->m_Min.y && pBrush1->m_Max.z >= pBrush2->m_Min.z;
}


// talon: 0x00404aa0 (dbg 0x004057d0).
static void FindIntersecters(CMoArray<TempBrush*> &brushes, CMoArray<TempBrush*> &intersecters)
{
	DWORD i, j, iCur;
	TempBrush *pBrush, *pOther;

	intersecters.Term();
	intersecters.SetCacheSize(50000);

	for(i=0; i < brushes; i++)
	{
		pBrush = brushes[i];
		pBrush->m_nIntersecters = 0;

		for(j=0; j < brushes; j++)
		{
			if(i == j)
				continue;

			pOther = brushes[j];
			if(DoBoxesTouch(pBrush, pOther))
			{
				if(DoBrushesIntersect(pBrush, pOther))
				{
					intersecters.Append(pOther);
					pBrush->m_nIntersecters++;
				}
				else
				{
					g_nNonIntersecting++;
				}
			}
		}
	}

	// Point each brush at its part of the array.
	iCur = 0;
	for(i=0; i < brushes; i++)
	{
		if(brushes[i]->m_nIntersecters > 0)
		{
			brushes[i]->m_Intersecters = &intersecters[iCur];
			iCur += brushes[i]->m_nIntersecters;
		}
	}
}


// talon: 0x00404c20 (dbg 0x00405a90).
static void MergeIntersecters(CMoArray<TempBrush*> &brushes)
{
	WORD i, j, iOther;
	TempBrush *pBrush;

	for(i=0; i < (WORD)brushes.GetSize(); i++)
	{
		pBrush = brushes[i];
		pBrush->m_pTree = BuildBrushTree(pBrush);
	}

	for(i=0; i < (WORD)brushes.GetSize(); i++)
	{
		pBrush = brushes[i];
		for(j=0; j < pBrush->m_nIntersecters; j++)
		{
			iOther = pBrush->m_Intersecters[j]->m_Index;
			g_bEarlierBrush = i > iOther;
			ClipBrush(brushes[iOther], pBrush->m_pTree);
		}

		if(g_ProgressCB)
			g_ProgressCB((float)i / brushes.GetSize());
	}
}


// talon: 0x00404d50 (dbg 0x00405c30).
static void SetBrushIndices(CMoArray<TempBrush*> &brushes)
{
	DWORD i;

	for(i=0; i < brushes; i++)
		brushes[i]->m_Index = (WORD)i;
}


// talon: 0x00404d80 (dbg 0x00405c90). The 2001 EditPolyToPrePoly, with
// talon: the world's AddTail in it: a HullMaker brush gives its first
// talon: poly to the world as it is. Name ours.
static void AddEditPolyToWorld(CEditPoly *pEditPoly, CPreWorld *pWorld)
{
	CPrePoly *pPrePoly;
	CPreSurface *pSurface;
	DWORD i;

	pSurface = (CPreSurface*)pEditPoly->m_pUser1;
	pPrePoly = CreatePoly(CPrePoly, pEditPoly->NumVerts(), FALSE);
	pPrePoly->m_pSurface = pSurface;

	for(i=0; i < pEditPoly->NumVerts(); i++)
	{
		CEditVert &pt = pEditPoly->Pt(i);
		PVector vec(pt.x, pt.y, pt.z);
		pPrePoly->AddVert(vec);
	}

	pWorld->m_Polies.AddTail(pPrePoly);
}


// talon: 0x00404f20 (dbg 0x00405e40).
BOOL BrushToWorld(
	CMoArray<CEditBrush*> &brushes,
	CPreWorld *pWorld,
	void (*ProgressCB)(float fPercent))
{
	DWORD i, nPolies;
	CEditBrush *pBrush;
	CPreSurface *pSurface;


	g_pWorld = pWorld;
	g_ProgressCB = ProgressCB;
	g_TempBrushes.SetCacheSize(1000);
	g_nSplits = 0;

	// Create the TempBrushes.
	DrawStatusText("Creating temp brushes");
	for(i=0; i < brushes; i++)
	{
		pBrush = brushes[i];

		if(pBrush->m_Polies.GetSize() > 0)
		{
			pSurface = (CPreSurface*)pBrush->m_Polies[0]->m_pUser1;
			if(pSurface->m_Flags & SURF_HULLMAKER)
				AddEditPolyToWorld(pBrush->m_Polies[0], pWorld);
			else
				g_TempBrushes.Append(SetupTempBrush(pBrush));
		}
	}

	g_nNonIntersecting = 0;
	DrawStatusText("Finding intersecters");
	FindIntersecters(g_TempBrushes, g_Intersecters);

	DrawStatusText("Sorting intersecters");
	SortIntersecters(g_TempBrushes);
	SetBrushIndices(g_TempBrushes);

	g_nClipLoops = 0;
	DrawStatusText("Merging intersecters");
	MergeIntersecters(g_TempBrushes);
	g_Intersecters.Term();

	DrawStatusText("Transferring inside fragments");
	TransferInsideFragments(g_TempBrushes, pWorld);
	pWorld->InitPolyVertexIndices();

	DrawStatusText("%d BTW poly splits.", g_nSplits);

	nPolies = pWorld->m_Polies.GetSize();
	DrawStatusText("Num Polies: %d.  Joining polies...", nPolies);
	pWorld->JoinPolies();
	DrawStatusText("%d polies removed.", nPolies - pWorld->m_Polies.GetSize());
	DrawStatusText("%d polies left.", pWorld->m_Polies.GetSize());

	return TRUE;
}


// talon: This object has CMoArray<PVector>::Insert (0x00405780, between
// talon: the array's Init 0x00405750 and SetSize 0x004059b0), but nothing
// talon: calls it. Intel C/C++ 2.4 does not keep a static function that
// talon: nothing calls, but it makes the templates that the function uses.
// talon: Thus a static function of the 1998 file, which nothing called,
// talon: added a point to a CMoArray<PVector>. Its name and its other code
// talon: are not known: this one is ours, and has only that Append.
static void AddPoint(CMoArray<PVector> &points, PVector &pt)
{
	points.Append(pt);
}
