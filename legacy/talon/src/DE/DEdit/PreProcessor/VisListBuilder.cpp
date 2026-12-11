//------------------------------------------------------------------
//
//	FILE	  : VisListBuilder.cpp
//
//	PURPOSE	  : Makes the PVS (the visibility lists of the leaves),
//				and removes the polies that no leaf can see.
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x00434900..0x00436e30 (56 rows, 9,520 bytes;
// talon: progress/TProcessor_map.md). The 1998 asserts name
// talon: F:\Proj\DE\DEdit\PreProcessor\VisListBuilder.cpp (the debug
// talon: Processor.exe of os_ltdev: 0x00439980..0x0043c000). Written from
// talon: the image. The 2001 processor has the same algorithm, grown
// talon: (src/LT2/tools/PreProcessorNOLF/VisLeaves.cpp): its names are used
// talon: where the function is the same; the other names are ours.
// talon:
// talon: The globals are .bss 0x00459d90..0x00459d9f, in this order:
// talon: g_pPVSInfo, g_pFloodPortal, g_pLeafCS, g_pProgressCS.

#include "PreWorld.h"
#include "PreLeaf.h"
#include "LeafPortals.h"
#include "PrePoly.h"
#include "PreSurface.h"
#include "Node.h"
#include "FindWorldModel.h"
#include "Threads.h"
#include "VisListBuilder.h"
#include <string.h>


// The bits of a leaf set: a byte array indexed by CPreLeaf::m_Index.
#define VIS_TESTBIT(arr, i)		((arr)[(i) >> 3] & (1 << ((i) & 7)))
#define VIS_SETBIT(arr, i)		((arr)[(i) >> 3] |= (1 << ((i) & 7)))
#define VIS_CLEARBIT(arr, i)	((arr)[(i) >> 3] &= ~(1 << ((i) & 7)))

// talon: CPreLeaf::m_Flags: reached from the inside leaf (0x004349ff). The
// talon: name is the 2001 one.
#define LEAFF_INSIDE			(1<<0)





// talon: the flow from one portal (VisFlowPortal's local, 0x1c bytes). Its
// talon: constructor (0x00436d70) and destructor (0x00436cb0) are out of
// talon: line. The 2001 struct (VisFlowState) has more.
struct VisFlowState
{
	CMoArray<BYTE>		m_OnPath;		// +0x00: the leaves on the way here
	CMoArray<BYTE>		m_Seen;			// +0x0c: what the portal sees
	CPreLeaf			*m_pLeaf;		// +0x18: the leaf the flow starts in
};


// talon: pregeometry.cpp (0x004216f0).
class CBaseEditObj;
CPreLeaf* FindInsideLeaf(CPreWorld *pWorld, CBaseEditObj **ppObj);


// ------------------------------------------------------------------ //
// CUnseenPolyRemover (0x00434900..0x00434c50).
// ------------------------------------------------------------------ //

// talon: 0x00434900. The root test is unsigned: it is never true (retail
// talon: bug, harmless: the test is dead, as in the 2001 code).
DWORD CUnseenPolyRemover::RemoveUnseenPolies(CPreWorld *pWorld)
{
	if((DWORD)pWorld->m_RootNode < 0)
		return 0;

	MarkInsideLeaves(pWorld);
	return RemovePolies(pWorld);
}


// talon: 0x00434950. With no inside leaf, every leaf is inside. 1998 has
// talon: no InsideDef objects.
void CUnseenPolyRemover::MarkInsideLeaves(CPreWorld *pWorld)
{
	CPreLeaf *pLeaf;
	DWORD i;

	pLeaf = FindInsideLeaf(pWorld, NULL);
	if(!pLeaf)
	{
		for(i=0; i < pWorld->m_Leaves; i++)
			pWorld->m_Leaves[i]->m_Flags |= LEAFF_INSIDE;

		return;
	}

	for(i=0; i < pWorld->m_Leaves; i++)
		pWorld->m_Leaves[i]->m_Flags &= ~LEAFF_INSIDE;

	MarkLeaf_R(pLeaf);
}


// talon: 0x004349f0.
void CUnseenPolyRemover::MarkLeaf_R(CPreLeaf *pLeaf)
{
	CPrePortal *pPortal;
	DWORD i;

	pLeaf->m_Flags |= LEAFF_INSIDE;

	for(i=0; i < pLeaf->m_Portals; i++)
	{
		pPortal = pLeaf->m_Portals[i];

		if(pPortal->m_pPartner && !(pPortal->m_pPartner->m_pLeaf->m_Flags & LEAFF_INSIDE))
			MarkLeaf_R(pPortal->m_pPartner->m_pLeaf);
	}
}


// talon: 0x00434a50. Marks every poly, unmarks those of the inside
// talon: leaves' nodes, and deletes the rest but hull makers; returns how
// talon: many it deleted.
DWORD CUnseenPolyRemover::RemovePolies(CPreWorld *pWorld)
{
	GPOS pos;
	LPOS leafPos;
	CPrePoly *pPoly;
	CPreLeaf *pLeaf;
	CNode *pNode;
	DWORD i, nRemoved;

	nRemoved = 0;

	for(pos=pWorld->m_Polies; pos; )
	{
		pPoly = pWorld->m_Polies.GetNext(pos);
		pPoly->m_bPostRemove = TRUE;
	}

	for(i=0; i < pWorld->m_Leaves; i++)
	{
		pLeaf = pWorld->m_Leaves[i];

		if(pLeaf->m_Flags & LEAFF_INSIDE)
		{
			for(leafPos=pLeaf->m_Polies.GetHeadPosition(); leafPos; )
			{
				pNode = pLeaf->m_Polies.GetNext(leafPos);
				if(pNode->m_pPoly)
					pNode->m_pPoly->m_bPostRemove = FALSE;
			}
		}
	}

	for(pos=pWorld->m_Polies; pos; )
	{
		pPoly = pWorld->m_Polies.GetNext(pos);

		if(pPoly->m_bPostRemove && !(pPoly->GetSurface()->m_Flags & SURF_HULLMAKER))
		{
			++nRemoved;
			pWorld->m_Polies.RemoveAt(pPoly);
			DeletePoly(pPoly);
		}
	}

	return nRemoved;
}


// ------------------------------------------------------------------ //
// The PVS (0x00434c50..0x00436980).
// ------------------------------------------------------------------ //

PVSInfo			*g_pPVSInfo;
CPrePortal		*g_pFloodPortal;
void			*g_pLeafCS;
void			*g_pProgressCS;


// talon: 0x00434c50. Clips the portal in pBuf to each plane through an
// talon: edge of pA and a vertex of pB that has pA behind it and pB in
// talon: front; bFlip turns the edges around. FALSE when nothing is left.
// talon: The 2001 VisClipToSeparators has the roles of its first two
// talon: arguments the other way round.
// talon: NEAR (976 of 1016 bytes). Ship keeps pA+0x88 in %edi and spills
// talon: more temporaries. Local orders and an fInv temporary did not change it.
BOOL VisClipToSeparators(CPrePortal *pA, CPrePortal *pB, PortalBuffer *pBuf, BOOL bFlip)
{
	CPrePlane plane;
	PVector *pts[2];
	PReal fMag;
	DWORD i, j, k;

	for(i=0; i < pA->NumVerts(); i++)
	{
		pts[bFlip] = &pA->Pt(i);
		pts[!bFlip] = &pA->NextPt(i);

		for(j=0; j < pB->NumVerts(); j++)
		{
			plane.m_Normal = (pB->Pt(j) - *pts[0]).Cross(*pts[1] - *pts[0]);

			fMag = plane.m_Normal.Mag();
			if(fMag < 0.1f)
				continue;

			plane.m_Normal *= 1.0 / fMag;
			plane.m_Dist = plane.m_Normal.Dot(*pts[0]);

			for(k=0; k < pA->NumVerts(); k++)
			{
				if(plane.DistTo(pA->Pt(k)) > 0.1)
					goto NextVert;
			}

			for(k=0; k < pB->NumVerts(); k++)
			{
				if(plane.DistTo(pB->Pt(k)) < -0.1)
					goto NextVert;
			}

			if(!ClipPortalToPlane(&plane, pBuf))
				return FALSE;

NextVert:;
		}
	}

	return TRUE;
}


// talon: the size of a portal buffer: a portal of up to 100 vertices.
#define VIS_PORTALBUF_SIZE	(sizeof(CPrePortal) + sizeof(CPolyVert)*97)


// talon: 0x00435050. One step of the flow: from pPass (the clipped portal
// talon: into the current leaf), through each portal out of it to a leaf
// talon: pMightSee allows and that adds to what is seen, clipped to what
// talon: pSource lets through.
// talon: NEAR (1248 of 1312 bytes). Ship puts mightSee below the four
// talon: portal buffers (-0x40f4) and pass/source below that; ours puts
// talon: mightSee at the top of the frame. Declaration orders did not change it.
void VisFlow_R(VisFlowState *pState, CPrePortal *pSource, CPrePortal *pPass, BYTE *pMightSee)
{
	CMoArray<BYTE> mightSee;
	BYTE portalBufs[4][VIS_PORTALBUF_SIZE];
	PortalBuffer source, pass;
	CPrePortal *pPortal;
	CPreLeaf *pLeaf;
	CPrePlane backPlane;
	DWORD *pPortalBits, *pSeen, *pOut;
	DWORD i, j, more;

	pass.m_iCur = 0;
	pass.m_pPortals[0] = (CPrePortal*)portalBufs[2];
	pass.m_pPortals[1] = (CPrePortal*)portalBufs[0];
	source.m_iCur = 0;
	source.m_pPortals[0] = (CPrePortal*)portalBufs[3];
	source.m_pPortals[1] = (CPrePortal*)portalBufs[1];

	pLeaf = pPass->m_pLeaf;
	mightSee.SetSize(g_pPVSInfo->m_nVisBytes);

	if(g_pPVSInfo->m_nThreads > 1)
		thd_Sleep(0);

	VIS_SETBIT(pState->m_OnPath, pLeaf->m_Index);
	VIS_SETBIT(pState->m_Seen, pLeaf->m_Index);

	for(i=0; i < pLeaf->m_Unknown_00; i++)
	{
		pPortal = pLeaf->m_Unknown_00[i];

		if(VIS_TESTBIT(pState->m_OnPath, pPortal->m_pLeaf->m_Index))
			continue;

		if(!VIS_TESTBIT(pMightSee, pPortal->m_pLeaf->m_Index))
			continue;

		pPortalBits = (DWORD*)pPortal->m_Unknown_68.GetArray();
		pSeen = (DWORD*)pState->m_Seen.GetArray();
		pOut = (DWORD*)mightSee.GetArray();

		more = 0;
		for(j=0; j < g_pPVSInfo->m_nVisDWords; j++)
		{
			pOut[j] = pPortalBits[j] & ((DWORD*)pMightSee)[j];
			more |= pOut[j] & ~pSeen[j];
		}

		if(!more)
			continue;

		CopyPortal(pPortal, pass.Cur());
		CopyPortal(pSource, source.Cur());

		if(!ClipPortalToPlane(&pSource->m_Plane, &pass))
			continue;

		if(pSource != pPass)
		{
			if(!ClipPortalToPlane(&pSource->m_Plane, &pass))
				continue;

			if(!ClipPortalToPlane(&pPass->m_Plane, &pass))
				continue;

			backPlane.m_Normal = -pass.Cur()->m_Plane.m_Normal;
			backPlane.m_Dist = -pass.Cur()->m_Plane.m_Dist;
			if(!ClipPortalToPlane(&backPlane, &source))
				continue;

			if(!VisClipToSeparators(source.Cur(), pPass, &pass, FALSE))
				continue;

			if(!VisClipToSeparators(pass.Cur(), pPass, &source, TRUE))
				continue;
		}

		pass.Cur()->m_pLeaf = pPortal->m_pLeaf;
		VIS_SETBIT(pPortal->m_pPartner->m_Unknown_68, pState->m_pLeaf->m_Index);
		VisFlow_R(pState, source.Cur(), pass.Cur(), mightSee.GetArray());
	}

	VIS_CLEARBIT(pState->m_OnPath, pLeaf->m_Index);
}


// talon: 0x00435580. From pLeaf through pPortal: what the leaves behind it
// talon: can see, into the portal's m_Unknown_68.
void VisFlowPortal(CPreLeaf *pLeaf, CPrePortal *pPortal)
{
	VisFlowState state;

	state.m_OnPath.SetSize(g_pPVSInfo->m_nVisBytes);
	memset(state.m_OnPath.GetArray(), 0, g_pPVSInfo->m_nVisBytes);
	state.m_Seen.SetSize(g_pPVSInfo->m_nVisBytes);
	memset(state.m_Seen.GetArray(), 0, g_pPVSInfo->m_nVisBytes);

	state.m_pLeaf = pLeaf;

	VisFlow_R(&state, pPortal, pPortal, pPortal->m_Unknown_68.GetArray());

	memcpy(pPortal->m_Unknown_68.GetArray(), state.m_Seen.GetArray(), g_pPVSInfo->m_nVisBytes);
}


// talon: 0x00435690. Writes the nBits bits of bits into pList, run-length
// talon: coded: the lengths of the runs, the first of clear bits; a run
// talon: longer than 255 goes on after a run of 0 of the other kind.
void VisCompressBits(CMoArray<BYTE> &bits, CPreLeafList *pList, DWORD nBits)
{
	DWORD i, bCur, bBit, nRun;

	pList->m_Data.SetCacheSize(100);

	bCur = FALSE;
	nRun = 0;
	for(i=0; i < nBits; i++)
	{
		bBit = !!VIS_TESTBIT(bits, i);

		if(bBit != bCur)
		{
			pList->m_Data.Append((BYTE)nRun);
			bCur = !bCur;
			nRun = 0;
		}
		else if(nRun == 0xff)
		{
			pList->m_Data.Append((BYTE)0xff);
			pList->m_Data.Append((BYTE)0);
			nRun = 0;
		}

		++nRun;
	}

	if(nRun)
		pList->m_Data.Append((BYTE)nRun);
}


// talon: 0x004357d0. The surface users of the portals out of the leaves
// talon: set in leaves, each once, into users.
void VisCollectUsers(CPreWorld *pWorld, CMoArray<BYTE> &leaves, CMoArray<PreSurfaceUser*> &users)
{
	CPreLeaf *pLeaf;
	CPrePortal *pPortal;
	PreSurfaceUser *pUser;
	DWORD i, j, k, iLeaf;

	iLeaf = 0;
	for(i=0; i < leaves; i++)
	{
		for(j=0; j < 8; j++)
		{
			if(leaves[i] & (1 << j))
			{
				pLeaf = pWorld->m_Leaves[iLeaf];
				for(k=0; k < pLeaf->m_Unknown_00; k++)
				{
					pPortal = pLeaf->m_Unknown_00[k];

					if(pPortal->m_pNode &&
						(pUser = pPortal->m_pNode->m_pPoly->GetSurface()->m_pUser))
					{
						if(users.FindElement(pUser) == BAD_INDEX)
							users.Append(pUser);
					}
				}
			}

			iLeaf++;
		}
	}
}


// talon: 0x004358c0. Floods from pLeaf through the leaves set in allowed,
// talon: marking each in visited and in reached; it does not cross a
// talon: portal on a surface of a user other than iUser (-1: none).
void VisFloodZone(CMoArray<BYTE> &visited, CMoArray<BYTE> &allowed, CMoArray<BYTE> &reached,
	DWORD iUser, CPreLeaf *pLeaf)
{
	CPrePortal *pPortal;
	PreSurfaceUser *pUser;
	DWORD i;

	if(VIS_TESTBIT(visited, pLeaf->m_Index))
		return;

	VIS_SETBIT(visited, pLeaf->m_Index);
	VIS_SETBIT(reached, pLeaf->m_Index);

	for(i=0; i < pLeaf->m_Unknown_00; i++)
	{
		pPortal = pLeaf->m_Unknown_00[i];

		if(!VIS_TESTBIT(allowed, pPortal->m_pLeaf->m_Index))
			continue;

		if(pPortal->m_pNode &&
			(pUser = pPortal->m_pNode->m_pPoly->GetSurface()->m_pUser))
		{
			if(pUser->m_Index == iUser)
				VisFloodZone(visited, allowed, reached, iUser, pPortal->m_pLeaf);
		}
		else
		{
			VisFloodZone(visited, allowed, reached, iUser, pPortal->m_pLeaf);
		}
	}
}


// talon: 0x00435a10. Clears in bits each bit set in mask.
void VisClearBits(CMoArray<BYTE> &bits, CMoArray<BYTE> &mask)
{
	DWORD i, j;

	for(i=0; i < mask; i++)
	{
		for(j=0; j < 8; j++)
		{
			if(mask[i] & (1 << j))
				bits[i] &= ~(1 << j);
		}
	}
}


// talon: 0x00435a70. Whether a bit is set.
BOOL VisAnyBits(CMoArray<BYTE> &bits)
{
	DWORD i;

	for(i=0; i < bits; i++)
	{
		if(bits[i])
			return TRUE;
	}

	return FALSE;
}


// talon: 0x00435aa0. Whether two leaves' lists hold the same sets.
BOOL VisCompareLeafLists(CMoArray<CPreLeafList*> &lists1, CMoArray<CPreLeafList*> &lists2)
{
	CPreLeafList *pList1, *pList2;
	DWORD i, j;

	if(lists1 != lists2)
		return FALSE;

	for(i=0; i < lists1; i++)
	{
		pList1 = lists1[i];

		for(j=0; j < lists2; j++)
		{
			pList2 = lists2[j];

			if(pList1->m_Unknown_0c == pList2->m_Unknown_0c &&
				pList1->m_Data.GetSize() == pList2->m_Data.GetSize() &&
				memcmp(pList1->m_Data.GetArray(), pList2->m_Data.GetArray(), pList1->m_Data.GetSize()) == 0)
			{
				break;
			}
		}

		if(j == lists2)
			return FALSE;
	}

	return TRUE;
}


// talon: 0x00435b60. The first of the first nLeaves leaves whose lists
// talon: are the same as lists, or NULL.
CPreLeaf* VisFindSameLeafLists(CPreWorld *pWorld, CMoArray<CPreLeafList*> &lists, DWORD nLeaves)
{
	CPreLeaf *pLeaf;
	DWORD i;

	for(i=0; i < nLeaves; i++)
	{
		pLeaf = pWorld->m_Leaves[i];

		if(VisCompareLeafLists(pLeaf->m_LeafLists.m_Lists, lists))
			return pLeaf;
	}

	return NULL;
}


// talon: 0x00435bc0. Makes each leaf's lists of the leaves it can see:
// talon: those it sees with no surface user between, then those it sees
// talon: through each user's surfaces. A leaf whose lists are the same as
// talon: those of an earlier leaf keeps only that leaf's index.
// talon:
// talon: Retail bug: users is not emptied for each leaf, so each leaf also
// talon: floods through the users of the leaves before it. And the search
// talon: for the same lists stops before the leaf just before (i-1
// talon: leaves). Both only cost time and memory.
void VisMakeLeafLists()
{
	CMoArray<BYTE> visible, zone, userZone, visited;
	CMoArray<PreSurfaceUser*> users;
	CPreWorld *pWorld;
	CPreLeaf *pLeaf, *pSame;
	CPrePortal *pPortal;
	CPreLeafList *pList;
	DWORD i, j, k;

	visible.SetSize(g_pPVSInfo->m_nVisBytes);
	zone.SetSize(g_pPVSInfo->m_nVisBytes);
	userZone.SetSize(g_pPVSInfo->m_nVisBytes);
	visited.SetSize(g_pPVSInfo->m_nVisBytes);

	g_pPVSInfo->m_pWorld->SetLeafIndices();

	for(i=g_pPVSInfo->m_iFirstLeaf; i < g_pPVSInfo->m_iEndLeaf; i++)
	{
		pWorld = g_pPVSInfo->m_pWorld;
		pLeaf = pWorld->m_Leaves[i];

		memset(visible.GetArray(), 0, g_pPVSInfo->m_nVisBytes);
		for(j=0; j < pLeaf->m_Unknown_00; j++)
		{
			pPortal = pLeaf->m_Unknown_00[j];

			for(k=0; k < g_pPVSInfo->m_nVisBytes; k++)
				visible[k] |= pPortal->m_Unknown_68[k];
		}

		VIS_SETBIT(visible, pLeaf->m_Index);

		pList = new CPreLeafList;
		pLeaf->m_LeafLists.m_Lists.Append(pList);

		memset(zone.GetArray(), 0, g_pPVSInfo->m_nVisBytes);
		memset(visited.GetArray(), 0, g_pPVSInfo->m_nVisBytes);
		VisFloodZone(visited, visible, zone, (DWORD)-1, pLeaf);

		pList->m_Unknown_0c = (DWORD)-1;
		VisCompressBits(zone, pList, g_pPVSInfo->m_pWorld->m_Leaves);

		VisCollectUsers(g_pPVSInfo->m_pWorld, visible, users);

		for(j=0; j < users; j++)
		{
			memset(userZone.GetArray(), 0, userZone.GetSize());
			memset(visited.GetArray(), 0, g_pPVSInfo->m_nVisBytes);
			VisFloodZone(visited, visible, userZone, users[j]->m_Index, pLeaf);

			VisClearBits(userZone, zone);
			if(VisAnyBits(userZone))
			{
				pList = new CPreLeafList;
				pLeaf->m_LeafLists.m_Lists.Append(pList);

				pList->m_Unknown_0c = users[j]->m_Index;
				VisCompressBits(userZone, pList, g_pPVSInfo->m_pWorld->m_Leaves);
			}
		}

		if(i > 0)
		{
			pSame = VisFindSameLeafLists(g_pPVSInfo->m_pWorld, pLeaf->m_LeafLists.m_Lists, i-1);
			if(pSame)
			{
				pLeaf->m_LeafLists.m_iSameAs = pSame->m_Index;
				DeleteAndClearArray(pLeaf->m_LeafLists.m_Lists);
			}
		}
	}
}


// talon: 0x00436130. Whether pPortal is partly in front of pFrom and
// talon: pFrom partly behind pPortal: whether vis can flow from pFrom
// talon: through pPortal.
// talon: NEAR (same size). Ship loads m_Dist and the normal before the
// talon: 0.1 constant; ours loads the constant first.
BOOL VisCanFlow(CPrePortal *pFrom, CPrePortal *pPortal)
{
	DWORD i;
	PReal dot;

	for(i=0; i < pPortal->NumVerts(); i++)
	{
		dot = pFrom->m_Plane.DistTo(pPortal->Pt(i));
		if(dot > 0.1)
			goto Front;
	}

	return FALSE;

Front:;
	for(i=0; i < pFrom->NumVerts(); i++)
	{
		dot = pPortal->m_Plane.DistTo(pFrom->Pt(i));
		if(dot < -0.1)
			return TRUE;
	}

	return FALSE;
}


// talon: 0x00436230. Marks in the flood's set pLeaf and the leaves that
// talon: g_pFloodPortal can see through the portals out of it. fDist (the
// talon: squared distances from portal to portal, added up) is not used.
// talon: NEAR (240 of 256 bytes). Ship reloads the bit byte for the set
// talon: after the test; ours keeps it in a register.
void VisFloodPortal_R(CPreLeaf *pLeaf, CPrePortal *pFrom, PReal fDist)
{
	CPrePortal *pPortal;
	PReal fDistSqr;
	DWORD i;

	if(VIS_TESTBIT(g_pPVSInfo->m_pCurVis, pLeaf->m_Index))
		return;

	VIS_SETBIT(g_pPVSInfo->m_pCurVis, pLeaf->m_Index);

	for(i=0; i < pLeaf->m_Unknown_00; i++)
	{
		pPortal = pLeaf->m_Unknown_00[i];

		fDistSqr = (pPortal->m_vCenter - pFrom->m_vCenter).MagSqr();
		if(VisCanFlow(g_pFloodPortal, pPortal))
			VisFloodPortal_R(pPortal->m_pLeaf, pPortal, fDist + fDistSqr);
	}
}


// talon: 0x00436330. The leaves that pPortal can see at most, into its
// talon: m_Unknown_68.
void VisFloodPortal(CPrePortal *pPortal)
{
	pPortal->m_Unknown_68.SetSize(g_pPVSInfo->m_nVisBytes);
	memset(pPortal->m_Unknown_68.GetArray(), 0, g_pPVSInfo->m_nVisBytes);
	memset(g_pPVSInfo->m_PortalVis.GetArray(), 0, g_pPVSInfo->m_nPortalBytes);

	g_pFloodPortal = pPortal;
	g_pPVSInfo->m_pCurVis = pPortal->m_Unknown_68.GetArray();

	VisFloodPortal_R(pPortal->m_pLeaf, pPortal, 0.0);
}


// talon: 0x004363c0. Floods each portal out of each leaf.
void VisFloodPortals()
{
	CPreWorld *pWorld;
	CPreLeaf *pLeaf;
	DWORD i, j;

	pWorld = g_pPVSInfo->m_pWorld;
	g_pPVSInfo->m_PortalVis.SetSize(g_pPVSInfo->m_nPortalBytes);

	for(i=0; i < pWorld->m_Leaves; i++)
	{
		pLeaf = pWorld->m_Leaves[i];

		for(j=0; j < pLeaf->m_Unknown_00; j++)
			VisFloodPortal(pLeaf->m_Unknown_00[j]);

		if(g_pPVSInfo->m_bFast && g_pPVSInfo->m_ProgressFn)
			g_pPVSInfo->m_ProgressFn((float)i / (float)pWorld->m_Leaves.GetSize());
	}

	g_pPVSInfo->m_PortalVis.SetSize(0);
}


// talon: 0x00436480. Puts each leaf's portals out (the partners of its
// talon: portals) into its m_Unknown_00 and all of them into
// talon: g_pPVSInfo->m_Portals, and finds their centers. The portal
// talon: buffers are set up and not used.
// talon: NEAR (480 of 496 bytes). Ship treats the PortalBuffer as escaped and
// talon: reloads g_pPVSInfo->m_pWorld for SetLeafIndices.
void VisSetupPortals()
{
	BYTE buf1[VIS_PORTALBUF_SIZE], buf2[VIS_PORTALBUF_SIZE];
	PortalBuffer portalBuf;
	CPreWorld *pWorld;
	CPreLeaf *pLeaf;
	CPrePortal *pPortal;
	DWORD i, j, iPortal;

	portalBuf.m_iCur = 0;
	portalBuf.m_pPortals[0] = (CPrePortal*)buf1;
	portalBuf.m_pPortals[1] = (CPrePortal*)buf2;

	g_pPVSInfo->m_nPortals = 0;
	pWorld = g_pPVSInfo->m_pWorld;

	g_pPVSInfo->m_pWorld->SetLeafIndices();

	for(i=0; i < pWorld->m_Leaves; i++)
	{
		pLeaf = pWorld->m_Leaves[i];

		pLeaf->m_Unknown_00.SetSize(0);
		for(j=0; j < pLeaf->m_Portals; j++)
		{
			pPortal = pLeaf->m_Portals[j];

			if(pPortal->m_pPartner)
			{
				pLeaf->m_Unknown_00.Append(pPortal->m_pPartner);
				g_pPVSInfo->m_nPortals++;
			}
		}
	}

	g_pPVSInfo->m_Portals.SetSize(g_pPVSInfo->m_nPortals);

	iPortal = 0;
	for(i=0; i < pWorld->m_Leaves; i++)
	{
		pLeaf = pWorld->m_Leaves[i];

		for(j=0; j < pLeaf->m_Unknown_00; j++)
			g_pPVSInfo->m_Portals[iPortal++] = pLeaf->m_Unknown_00[j];
	}

	for(i=0; i < g_pPVSInfo->m_Portals; i++)
	{
		pPortal = g_pPVSInfo->m_Portals[i];

		pPortal->m_vCenter.Init();
		for(j=0; j < pPortal->NumVerts(); j++)
			pPortal->m_vCenter += pPortal->Pt(j);

		pPortal->m_vCenter /= (PReal)pPortal->NumVerts();
	}

	g_pPVSInfo->m_nPortalBytes = (g_pPVSInfo->m_nPortals >> 3) + 1;
}


// talon: 0x00436670. A thread is done with a leaf.
void VisLeafDone()
{
	thd_EnterCriticalSection(g_pProgressCS);

		g_pPVSInfo->m_nLeavesDone++;
		if(g_pPVSInfo->m_ProgressFn)
			g_pPVSInfo->m_ProgressFn((float)g_pPVSInfo->m_nLeavesDone / (float)g_pPVSInfo->m_nLeavesToDo);

	thd_LeaveCriticalSection(g_pProgressCS);
}


// talon: 0x004366e0. The next leaf for a thread, or BAD_INDEX.
DWORD VisGetNextLeaf()
{
	DWORD ret;

	thd_EnterCriticalSection(g_pLeafCS);

		if(g_pPVSInfo->m_iCurLeaf == g_pPVSInfo->m_iEndLeaf)
			ret = BAD_INDEX;
		else
			ret = g_pPVSInfo->m_iCurLeaf++;

	thd_LeaveCriticalSection(g_pLeafCS);
	return ret;
}


// talon: 0x00436730. A PVS thread: flows the portals out of each leaf it
// talon: takes.
void VisThreadFn(void *pData)
{
	CPreLeaf *pLeaf;
	DWORD iLeaf, i;

	while(1)
	{
		iLeaf = VisGetNextLeaf();
		if(iLeaf == BAD_INDEX)
			break;

		pLeaf = g_pPVSInfo->m_pWorld->m_Leaves[iLeaf];

		for(i=0; i < pLeaf->m_Unknown_00; i++)
			VisFlowPortal(pLeaf, pLeaf->m_Unknown_00[i]);

		VisLeafDone();
	}

	g_pPVSInfo->m_nThreadsDone++;
}


// talon: 0x00436790.
DWORD MakePVS(PVSInfo *pInfo)
{
	DWORD i, iLast, iCur;

	pInfo->m_nThreads = (pInfo->m_nThreads < 1) ? 1 : ((pInfo->m_nThreads > 10) ? 10 : pInfo->m_nThreads);

	if(pInfo->m_iFirstLeaf == 0 && pInfo->m_iEndLeaf == 0)
		pInfo->m_iEndLeaf = pInfo->m_pWorld->m_Leaves;

	g_pProgressCS = thd_CreateCriticalSection();
	g_pLeafCS = thd_CreateCriticalSection();

	g_pPVSInfo = pInfo;

	pInfo->m_nLeavesDone = 0;
	g_pPVSInfo->m_nLeavesToDo = pInfo->m_iEndLeaf - pInfo->m_iFirstLeaf;

	pInfo->m_pWorld->SetPolyIndices();

	g_pPVSInfo->m_nVisBytes = (pInfo->m_pWorld->m_Leaves >> 3) + 1;
	g_pPVSInfo->m_nVisBytes += 4 - (g_pPVSInfo->m_nVisBytes & 3);
	g_pPVSInfo->m_nVisDWords = g_pPVSInfo->m_nVisBytes / 4;

	VisSetupPortals();
	VisFloodPortals();

	if(!g_pPVSInfo->m_bFast)
	{
		g_pPVSInfo->m_iCurLeaf = pInfo->m_iFirstLeaf;
		g_pPVSInfo->m_nThreadsDone = 0;

		if(g_pPVSInfo->m_nThreads == 1)
		{
			VisThreadFn(NULL);
		}
		else
		{
			for(i=0; i < g_pPVSInfo->m_nThreads; i++)
				thd_BeginThread(VisThreadFn, NULL);
		}

		iLast = g_pPVSInfo->m_iFirstLeaf;
		while(1)
		{
			iCur = g_pPVSInfo->m_iCurLeaf;
			if(iCur > iLast)
			{
				if(g_pPVSInfo->m_Unknown_18)
					g_pPVSInfo->m_Unknown_18(iLast, iCur);

				iLast = iCur;
			}

			if(g_pPVSInfo->m_nThreadsDone == g_pPVSInfo->m_nThreads)
				break;

			thd_Sleep(100);
		}
	}

	VisMakeLeafLists();

	if(g_pPVSInfo->m_Unknown_14)
	{
		for(i=0; i < pInfo->m_pWorld->m_Leaves; i++)
			pInfo->m_pWorld->m_Leaves[i]->m_Unknown_00.SetSize(0);
	}

	thd_DeleteCriticalSection(g_pProgressCS);
	thd_DeleteCriticalSection(g_pLeafCS);
	g_pProgressCS = NULL;

	return 0;
}
