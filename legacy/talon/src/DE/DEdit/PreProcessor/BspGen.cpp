//------------------------------------------------------------------
//
//	FILE	  : BspGen.cpp
//
//	PURPOSE	  : Implements the CBspGen class.
//
//	CREATED	  : 2nd May 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x00405cd0..0x00408900 (progress/TProcessor_map.md
// talon: gives 0x00405d10: the first function, SplitThreadFn, is at
// talon: 0x00405cd0, in the row of BrushToWorld's last EH stub, 0x00405cc0).
// talon: The 1998 assert names F:\Proj\DE\DEdit\PreProcessor\BspGen.cpp;
// talon: the debug Processor.exe of os_ltdev has the module at dbg
// talon: 0x00406c50..0x0040a280, in the same order. The header comment
// talon: and the names are the 2001 processor's
// talon: (src/LT2/tools/PreProcessorNOLF/BspGen.cpp), where the 1998 code
// talon: has the same use.

// Includes....
#include "BspGen.h"
#include "PreWorld.h"
#include "PrePoly.h"
#include "PreSurface.h"
#include "PrePlane.h"
#include "Node.h"
#include "SplitPoly.h"
#include "Processing.h"
#include "FindWorldModel.h"		// talon: SURF_SKY, SURF_HULLMAKER


// talon: the thread functions of Threads.cpp (0x00434630..0x00434900), as
// talon: BspGen calls them. The 2001 names (Win\Threads.h); the 1998
// talon: header is not known, thus they are declared here.
typedef void*	THREAD_ID;
void*		thd_CreateCriticalSection();						// 0x00434630
void		thd_DeleteCriticalSection(void *pCS);				// 0x00434660
void		thd_EnterCriticalSection(void *pCS);				// 0x00434680
void		thd_LeaveCriticalSection(void *pCS);				// 0x004346a0
THREAD_ID	thd_BeginThread(void (*pFn)(void *pData), void *pArg);	// 0x004346f0
void		thd_EndThread();									// 0x00434770
void		thd_WaitForFinish(THREAD_ID id);					// 0x00434790
void		thd_Sleep(DWORD nMilliseconds);						// 0x004348a0


// Defines....
class CSplitThreadData
{
public:

	CSplitThreadData() : m_bDone(FALSE) {}

public:

	BOOL		m_bDone;

	CBspGen		*m_pBspGen;
	CPolyList	*m_pPolies;
	CNode		**m_pRootNode;
};


#define NUM_POLIES_TO_CREATE_THREAD	10


// talon: 0x004597e0 (.data). The 2001 name.
static DWORD g_nMinimizeCalls;



// ----------------------------------------------------------------------- //
//      Routine:        SplitThreadFn
//      Purpose:        This is the multithreaded Routine: that calls
//                      CBspGen::RecurseOnList()...
// ----------------------------------------------------------------------- //

// talon: 0x00405cd0.
static void SplitThreadFn( void *in )
{
	CSplitThreadData *pData = (CSplitThreadData*)in;

	pData->m_pBspGen->RecurseOnList( *pData->m_pPolies, pData->m_pRootNode );
	pData->m_bDone = TRUE;

	--pData->m_pBspGen->m_nThreadsBeingUsed;
	thd_EndThread();
}



// talon: 0x00405d10 (cdecl). It takes the world, not the node list.
CNode* AddNode(CPreWorld *pWorld, CPrePlane *pPlane, CPrePoly *pPoly)
{
	CNode	*pNode = new CNode;

	memset( pNode, 0, sizeof(CNode) );
	pNode->m_pPlane = pPlane;
	pNode->m_pPoly = pPoly;
	pNode->m_bPostRemove = FALSE;

	pWorld->m_Nodes.AddTail(pNode);

	return pNode;
}



// talon: the child's parent is set only when the child is a node: there
// talon: is no NULL test (0x00407e93).
inline void ParentizeNode(CNode *pParent, CNode *child, int childSide)
{
	pParent->m_Sides[childSide] = child;
	if(child != NODE_IN && child != NODE_OUT)
		child->m_pParentNode = pParent;
}



// talon: 0x004063b0. Removes the polies that SplitPoly marked (the ones
// talon: that it split). The 2001 name of the function that removes the
// talon: marked polies.
static void RemoveUnusedPolygons( CPreWorld *pWorld )
{
	GPOS pos;
	CPrePoly *pPoly;

	for(pos=pWorld->m_Polies; pos; )
	{
		pPoly = pWorld->m_Polies.GetNext(pos);

		if(!pPoly->m_bPostRemove)
			continue;

		pWorld->m_Polies.RemoveAt(pPoly);
		DeletePoly(pPoly);
	}
}



// talon: 0x00406470.
static CNode* NodeWithPoly(CPreWorld *pWorld, CPrePoly *pPoly)
{
	GPOS pos;
	CNode *pNode;

	for(pos=pWorld->m_Nodes; pos; )
	{
		pNode = pWorld->m_Nodes.GetNext(pos);

		if(pNode->m_pPoly == pPoly)
			return pNode;
	}

	return NULL;
}



// talon: 0x004064a0. The 1998 function has no flags: the front fragments
// talon: that reach a leaf get a node and a node of a reversed copy behind
// talon: it, the back fragments are removed. The vertex loop uses the
// talon: loop counter of the sides (0x00406a75: edi), as the reversed
// talon: copy is made in this function, not in AddReversedPoly (2001).
static void FilterPolyIntoBSP(CPreWorld *pWorld, CNode *pRoot, CPrePoly *pPoly)
{
	SplitStruct splitStruct;
	PolySide side;
	DWORD i;
	CPrePoly *sides[2];
	CPrePoly *pHullMaker, *pNewPoly;
	CPreSurface *pSurface, *pNewSurface;
	CNode *pNode;

	sides[0] = sides[1] = NULL;

	side = GetPolySide(pRoot->m_pPlane, pPoly, &splitStruct);
	if(side == Intersect)
	{
		// Split it.
		::SplitPoly(pRoot->m_pPlane, pPoly, sides, &splitStruct);
		sides[0]->m_bPostRemove = sides[1]->m_bPostRemove = FALSE;

		pWorld->m_Polies.RemoveAt(pPoly);
		DeletePoly(pPoly);

		pWorld->m_Polies.AddTail(sides[0]);
		pWorld->m_Polies.AddTail(sides[1]);
	}
	else
	{
		sides[side] = pPoly;
	}

	// Add nodes or recurse.
	for(i=0; i < 2; i++)
	{
		if(!sides[i])
			continue;

		if(pRoot->m_Sides[i] == NODE_IN || pRoot->m_Sides[i] == NODE_OUT)
		{
			if(i == FrontSide)
			{
				pHullMaker = sides[i];
				pSurface = pHullMaker->GetSurface();

				// Add a BSP node for the hullmaker.
				pNode = AddNode(pWorld, pSurface->m_pPlane, pHullMaker);
				pRoot->m_Sides[i] = pNode;

				// Add a new, reversed poly for its backside.
				pNewSurface = new CPreSurface;
				*pNewSurface = *pSurface;
				pNewSurface->m_pPlane = pWorld->FindOrAddPlane(
					-pSurface->m_pPlane->m_Normal,
					-pSurface->m_pPlane->m_Dist);

				pWorld->m_Surfaces.AddTail(pNewSurface);

				pNewPoly = CreatePoly(CPrePoly, pHullMaker->NumVerts(), FALSE);
				pNewPoly->m_pSurface = pNewSurface;
				for(i=0; i < pHullMaker->NumVerts(); i++)
				{
					pNewPoly->AddVert(pHullMaker->Pt(pHullMaker->NumVerts()-i-1));
				}

				pWorld->m_Polies.AddTail(pNewPoly);

				pNode->m_Sides[FrontSide] = NODE_IN;
				pNode->m_Sides[BackSide] = AddNode(pWorld, pNewPoly->GetPlane(), pNewPoly);
				pNode->m_Sides[BackSide]->m_Sides[FrontSide] = NODE_IN;
				pNode->m_Sides[BackSide]->m_Sides[BackSide] = NODE_OUT;
			}
			else
			{
				pWorld->m_Polies.RemoveAt(sides[i]);
				DeletePoly(sides[i]);
			}
		}
		else
		{
			FilterPolyIntoBSP(pWorld, pRoot->m_Sides[i], sides[i]);
		}
	}
}



// talon: 0x00406c30. Puts each hull maker poly that has no node into the
// talon: tree. Name ours.
static void FilterHullMakers(CPreWorld *pWorld)
{
	GPOS pos;
	CPrePoly *pPoly;

	for(pos=pWorld->m_Polies; pos; )
	{
		pPoly = pWorld->m_Polies.GetNext(pos);

		if(pPoly->GetSurface()->m_Flags & SURF_HULLMAKER)
		{
			if(!NodeWithPoly(pWorld, pPoly))
				FilterPolyIntoBSP(pWorld, pWorld->m_RootNode, pPoly);
		}
	}
}



// talon: 0x004070b0 (a COMDAT).
void CPolyList::AddTail(CPrePoly *pPoly)
{
	DWORD level;

	level = pPoly->GetSurface()->m_bDetail;
	if(level < m_MinDetail)
		m_MinDetail = level;

	if(level > m_MaxDetail)
		m_MaxDetail = level;

	++m_nPolies;
	m_PolyLists[level].AddTail(pPoly, &pPoly->m_PolyListNode);
}



// ----------------------------------------------------------------------- //
//      Routine:        Constructor
//      Purpose:
// ----------------------------------------------------------------------- //

CBspGen::CBspGen()
{
	m_pWorld = NULL;
	m_ProgressFn = NULL;
	m_Unknown_18 = 0;
}



// ----------------------------------------------------------------------- //
//      Routine:        Destructor
//      Purpose:
// ----------------------------------------------------------------------- //

CBspGen::~CBspGen()
{
}



// talon: 0x00407230.
void CBspGen::GenerateBspTree(CPreWorld *pWorld, BOOL bMinimizePolies,
	BOOL bHullMakers, DWORD nThreads)
{
	CPolyList				polyList;
	CPrePoly				*pPoly;
	GPOS					pos;


	pWorld->RemoveAllNodes();

	if( pWorld->m_Polies.GetSize() == 0 )
		return;

	// Set our 'global' to model.
	m_pWorld = pWorld;

	// Set all the stats to defaults.
	m_nSplitPolyArrayCalls = 0;
	m_nPolySplits = 0;
	m_nThreadsBeingUsed = 0;

	m_nThreads = nThreads;
	m_bMinimizePolies = bMinimizePolies;
	m_bHullMakers = bHullMakers;

	DoPreProcessing();
	m_pCS = thd_CreateCriticalSection();


	// Create the initial poly list (without the hull makers).
	for(pos=m_pWorld->m_Polies; pos; )
	{
		pPoly = m_pWorld->m_Polies.GetNext(pos);
		pPoly->m_bPostRemove = FALSE;

		if(!(pPoly->GetSurface()->m_Flags & SURF_HULLMAKER))
			polyList.AddTail(pPoly);
	}

	// Loop thru and make the tree.
	RecurseOnList(polyList, &m_pWorld->m_RootNode);

	// Wait until all threads are done.
	while(m_nThreadsBeingUsed > 0)
	{
		thd_Sleep(100);
	}

	thd_DeleteCriticalSection( m_pCS );

	// Finish up.
	DoPostProcessing();
}



// talon: the shipped code keeps both sides in stack slots, then makes a
// talon: one-byte bool of the test (0x004079be..0x004079ed): an inline
// talon: function with reference arguments and a bool result gives this.
// talon: The 1998 source of the test is not known. Name ours.
static inline bool IsNotSide(const PolySide &a, const PolySide &b)
{
	return a != b;
}

// ----------------------------------------------------------------------- //
//      Routine:        CBspGen::MinimizePolySize
//      Purpose:        Splits the polygon into pieces of the given size if necessary.
// ----------------------------------------------------------------------- //

// talon: 0x00407430 (ret 0xc). Near: the same instructions, but the
// talon: shipped frame has splitPlane, splitStruct and two vector
// talon: temporaries 0x30 bytes higher (splitPlane at esp+0x60, ours
// talon: esp+0x30); the order of the declarations did not change it.
BOOL CBspGen::MinimizeNodePolySize(CNode *pNode, CReal maxX, CReal maxY)
{
	CPrePlane			splitPlane;
	CNode				*pParent;
	PolySide			side, parentSide;
	PReal				dot;
	BOOL				bSplit;
	DWORD				i;
	CPrePoly			*sides[2];
	CNode				*pNodes[2];
	SplitStruct			splitStruct;


	CPrePoly*		pPoly = pNode->m_pPoly;
	CPreSurface*	pSurface = pPoly->GetSurface();

	++g_nMinimizeCalls;

	bSplit = FALSE;
	for( i=0; i < pPoly->NumVerts(); i++ )
	{
		// If any of the points go over maxX, split on a plane made from P*maxX
		dot = pSurface->P.Dot( pPoly->Pt(i) - pPoly->m_PolyO );
		if( dot > (maxX+0.1) )
		{
			bSplit = TRUE;
			splitPlane.m_Normal = pPoly->GetSurface()->P;
			splitPlane.m_Normal.Norm();
			splitPlane.m_Dist = splitPlane.m_Normal.Dot( pPoly->m_PolyO + (pPoly->GetSurface()->InverseP * maxX) );
			break;
		}

		// If any of the points go over maxY, split on a plane made from Q*maxY
		dot = pSurface->Q.Dot( pPoly->Pt(i) - pPoly->m_PolyO );
		if( dot > (maxY+0.1) )
		{
			bSplit = TRUE;
			splitPlane.m_Normal = pPoly->GetSurface()->Q;
			splitPlane.m_Normal.Norm();
			splitPlane.m_Dist = splitPlane.m_Normal.Dot( pPoly->m_PolyO + (pPoly->GetSurface()->InverseQ * maxY) );
			break;
		}
	}

	if(!bSplit)
		pPoly->CalculateTextureSize(TRUE);

	if(bSplit)
	{
		side = GetPolySide(&splitPlane, pPoly, &splitStruct);

		ASSERT( side == Intersect );
		if(IsNotSide(side, Intersect))
			return FALSE;

		if(!::SplitPoly(&splitPlane, pPoly, sides, &splitStruct))
		{
			DeletePoly(sides[0]);
			DeletePoly(sides[1]);

			// Leave the surface untextured so the bad poly shows.
			pPoly->GetSurface()->m_pTextureName = "";
			return FALSE;
		}

		sides[0]->FindTextureOrigin(NULL, TRUE);
		sides[1]->FindTextureOrigin(NULL, TRUE);

		pNodes[0] = AddNode(m_pWorld, sides[0]->GetPlane(), sides[0]);
		pNodes[1] = AddNode(m_pWorld, sides[1]->GetPlane(), sides[1]);

		// Insert the two new ones into the BSP correctly.
		// talon: the debug image asserts (pParent) and (FALSE) here
		// talon: (BspGen.cpp lines 334 and 345, dbg 0x0040948a, 0x00409450).
		parentSide = FrontSide;
		if(pNode == m_pWorld->m_RootNode)
		{
			m_pWorld->m_RootNode = pNodes[0];
			pNodes[0]->m_pParentNode = NULL;
		}
		else
		{
			pParent = pNode->m_pParentNode;
			ASSERT(pParent);

			if(pParent->m_Sides[BackSide] == pNode)
				parentSide = BackSide;
			else if(pParent->m_Sides[FrontSide] == pNode)
				parentSide = FrontSide;
			else
				ASSERT(FALSE);

			ParentizeNode(pParent, pNodes[0], parentSide);
		}

		ParentizeNode(pNodes[0], pNodes[1], FrontSide);
		ParentizeNode(pNodes[0], pNode->m_Sides[BackSide], BackSide);
		ParentizeNode(pNodes[1], pNode->m_Sides[FrontSide], FrontSide);
		pNodes[1]->m_Sides[BackSide] = NODE_OUT;

		// Replace the poly with the 2 new polies.
		m_pWorld->m_Polies.RemoveAt(pPoly);
		DeletePoly(pPoly);

		m_pWorld->m_Polies.AddTail( sides[0] );
		m_pWorld->m_Polies.AddTail( sides[1] );
	}

	return bSplit;
}



// ----------------------------------------------------------------------- //
//      Routine:        CBspGen::RecurseOnList
//      Purpose:        The recursive Routine: that generates a subtree
//                      of the BSP given a big list of polygons.
// ----------------------------------------------------------------------- //

// talon: 0x00407d60 (ret 8).
void CBspGen::RecurseOnList(CPolyList &polies, CNode **pRootNode)
{
	CPolyList *frontList, *backList;
	CPolyList *sideArrays[2];
	CPrePoly *pSplitPoly;
	CNode *pSplitNode;


	frontList = new CPolyList;
	backList = new CPolyList;
	sideArrays[FrontSide] = frontList;
	sideArrays[BackSide] = backList;


	// Find the best polygon to split everything on.
	pSplitPoly = GetBestSplit(polies);
	pSplitNode = *pRootNode = AddNode(m_pWorld, pSplitPoly->GetPlane(), pSplitPoly);

	// Split all the polygons.
	SplitPolyArray(polies, pSplitPoly, sideArrays);

	// Go into the back side.
	if(backList->m_nPolies == 0)
		pSplitNode->m_Sides[BackSide] = NODE_OUT;
	else
		ThreadedRecurseOnList(*backList, &pSplitNode->m_Sides[BackSide]);

	delete backList;


	// Go into the front side.
	if(frontList->m_nPolies == 0)
		pSplitNode->m_Sides[FrontSide] = NODE_IN;
	else
		ThreadedRecurseOnList(*frontList, &pSplitNode->m_Sides[FrontSide]);

	delete frontList;


	// Make sure the child nodes point at the parent node.
	ParentizeNode(pSplitNode, pSplitNode->m_Sides[FrontSide], FrontSide);
	ParentizeNode(pSplitNode, pSplitNode->m_Sides[BackSide], BackSide);
}



// ----------------------------------------------------------------------- //
//      Routine:        CBspGen::ThreadedRecurseOnList
//      Purpose:        Recurses into the list of polies to generate the BSP tree.
// ----------------------------------------------------------------------- //

// talon: 0x00407ec0 (ret 8).
void CBspGen::ThreadedRecurseOnList(CPolyList &polies, CNode **pRootNode)
{
	CSplitThreadData		data;
	THREAD_ID				threadID;

	if( (m_nThreadsBeingUsed < m_nThreads) && (polies.m_nPolies > NUM_POLIES_TO_CREATE_THREAD) )
	{
		++m_nThreadsBeingUsed;

		data.m_pBspGen = this;
		data.m_pPolies = &polies;
		data.m_pRootNode = pRootNode;

		threadID = thd_BeginThread( SplitThreadFn, &data );
		thd_WaitForFinish(threadID);
	}
	else
	{
		RecurseOnList( polies, pRootNode );
	}
}



// ----------------------------------------------------------------------- //
// GetBestSplit
// Does some testing and returns which polygon is the best one to split
// the rest of them by.  It determines this by minimizing the (weighted)
// functions of number of splits and tree balance.
// ----------------------------------------------------------------------- //

// talon: the 2001 struct: seven DWORDs (0x0040824d copies them). The 1998
// talon: code keeps the difference of the front and back counts in
// talon: m_MaxSide and does not set m_nAxisAligned.
typedef struct
{
	int		m_nAxisAligned;
	int		m_nAddedPolies;
	int		m_MaxSide, m_SideDiff;
	float	m_Weight;
	DWORD	m_Index;
	CPrePoly *m_pPoly;
} SplitSelector;

static inline BOOL IsSplitBetter(SplitSelector *pTest, SplitSelector *pToBeat)
{
	return pTest->m_Weight < pToBeat->m_Weight;
}

// talon: the epsilon is 0.1 (.data1 0x0045e480, 0x0045e490).
static inline PolySide GetQuickSide(CPrePlane *pPlane, CPrePoly *pPoly)
{
	DWORD i;
	PReal dot;
	int nFront=0, nBack=0;

	for(i=0; i < pPoly->NumVerts(); i++)
	{
		dot = pPlane->DistTo(pPoly->Pt(i));
		if(dot > 0.1)
		{
			if(nBack)
				return Intersect;

			++nFront;
		}
		else if(dot < -0.1)
		{
			if(nFront)
				return Intersect;

			++nBack;
		}
	}

	if(nBack == 0)
		return FrontSide;
	else if(nFront == 0)
		return BackSide;
	else
		return Intersect;
}

// talon: a splitter that is not near an axis (each part of its normal
// talon: under 0.99) gets 1000 more weight (.data1 0x0045e488..0x0045e4a0).
// talon: The factor names are the 2001 ones; axisFactor is ours.
static inline float GetSelectorWeight(SplitSelector &split)
{
	float addedPolyFactor, diffFactor, axisFactor;

	addedPolyFactor = (float)split.m_nAddedPolies * g_pGlobs->m_SplitWeight;
	diffFactor = (float)split.m_SideDiff * g_pGlobs->m_BalanceWeight;
	PVector &normal = split.m_pPoly->Normal();
	axisFactor = (fabs(normal.x) < 0.99f && fabs(normal.y) < 0.99f &&
		fabs(normal.z) < 0.99f) ? 1000.0f : 0.0f;

	return addedPolyFactor + diffFactor + axisFactor;
}


// talon: 0x00407f40 (ret 4). Near: the same instructions, but the shipped
// talon: frame has bestSplit at esp+4 and pos at esp+0x20, ours the
// talon: opposite; the stores of bestSplit's first values come in a
// talon: different order with it. The order of the declarations, an
// talon: aggregate initializer, inner-scope declarations and other names
// talon: did not change the layout.
CPrePoly* CBspGen::GetBestSplit(CPolyList &polies)
{
	CMultiLinkList<CPrePoly*> *pList;
	SplitSelector bestSplit;
	MPOS pos;
	SplitSelector testSplit;
	MPOS comparePos;
	CPrePoly *pPoly, *pComparePoly;
	PolySide side;
	DWORD index;



	bestSplit.m_nAxisAligned = 0;
	bestSplit.m_nAddedPolies = 2000000;
	bestSplit.m_MaxSide = 100000;
	bestSplit.m_SideDiff = 100000;
	bestSplit.m_Weight = 100000.0f;
	bestSplit.m_Index = 0;
	bestSplit.m_pPoly = NULL;


	// The lowest detail level first.
	pList = &polies.m_PolyLists[polies.m_MinDetail];

	// A sky poly is always the splitter.
	for(pos=*pList; pos; )
	{
		pPoly = pList->GetNext(pos);
		if(pPoly->GetSurface()->m_Flags & SURF_SKY)
			return pPoly;
	}

	index = 0;
	for(pos=*pList; pos; )
	{
		pPoly = pList->GetNext(pos);

		// Stop when the first ones gave a good enough splitter.
		if(index >= 35 && bestSplit.m_Weight < g_pGlobs->m_WorstWeight)
			break;

		testSplit.m_MaxSide = testSplit.m_SideDiff = testSplit.m_nAddedPolies = testSplit.m_nAxisAligned = 0;
		testSplit.m_Index = index;
		testSplit.m_pPoly = pPoly;

		for(comparePos=*pList; comparePos; )
		{
			pComparePoly = pList->GetNext(comparePos);
			if(pPoly == pComparePoly)
				continue;

			side = GetQuickSide(pPoly->GetPlane(), pComparePoly);
			if(side == Intersect)
			{
				++testSplit.m_nAddedPolies;
			}
			else
			{
				if(side == FrontSide)
					--testSplit.m_MaxSide;
				else if(side == BackSide)
					++testSplit.m_MaxSide;

				testSplit.m_SideDiff = abs(testSplit.m_MaxSide);
			}

			// Stop when it is no better than the best one.
			// talon: a splitter that is not near an axis (each part of
			// talon: its normal under 0.99) gets 1000 more weight
			// talon: (.data1 0x0045e488..0x0045e4a0).
			testSplit.m_Weight = GetSelectorWeight(testSplit);
			if(!IsSplitBetter(&testSplit, &bestSplit))
				break;
		}

		if(IsSplitBetter(&testSplit, &bestSplit))
			bestSplit = testSplit;

		++index;
	}

	return bestSplit.m_pPoly;
}



// ----------------------------------------------------------------------- //
//      Routine:        CBspGen::SplitPolyArray
//      Purpose:        Splits all the polygons in polies against iSplitOn.
//                      Fills in the lists of left and right polygons.
// ----------------------------------------------------------------------- //

// talon: 0x004082a0 (ret 0xc).
void CBspGen::SplitPolyArray(CPolyList &polies, CPrePoly *pSplitOn, CPolyList *sideArrays[2])
{
	MPOS pos;
	CPrePoly *pPoly;
	DWORD i;


	++m_nSplitPolyArrayCalls;
	if(m_ProgressFn)
		m_ProgressFn(this, (CReal)(m_nSplitPolyArrayCalls+1) / m_pWorld->m_Polies.GetSize());

	for(i=polies.m_MinDetail; i <= polies.m_MaxDetail; i++)
	{
		for(pos=polies.m_PolyLists[i]; pos; )
		{
			pPoly = polies.m_PolyLists[i].GetNext(pos);

			if(pPoly == pSplitOn)
				continue;

			SplitPoly(pSplitOn, pPoly, sideArrays);
		}
	}
}



// ----------------------------------------------------------------------- //
//      Routine:        CBspGen::SplitPoly
//      Purpose:        Splits the polygon pToSplit on the polygon
//                      pSplitOn.  Fills in pLeft and pRight based on
//                      where pToSplit lies in relation to pSplitOn.
//                      Returns FALSE if there is no more memory.
// ----------------------------------------------------------------------- //

// talon: 0x00408380 (ret 0xc).
void CBspGen::SplitPoly(CPrePoly *pSplitOn, CPrePoly *pToSplit, CPolyList *sideArrays[2])
{
	CPrePoly *sides[2];
	PolySide side;
	DWORD i;
	SplitStruct splitStruct;


	sides[1] = sides[0] = NULL;

	// Test for trivial cases.
	side = GetPolySide(pSplitOn->GetPlane(), pToSplit, &splitStruct);


	// Test for the trivial cases...
	switch( side )
	{
		case BackSide:
			sideArrays[BackSide]->AddTail(pToSplit);
			return;

		case FrontSide:
			sideArrays[FrontSide]->AddTail(pToSplit);
			return;

		default:
			++m_nPolySplits;
			break;
	}


	// Allocate 2 new polygons.
	::SplitPoly(pSplitOn->GetPlane(), pToSplit, sides, &splitStruct);

	// The poly is removed in DoPostProcessing.
	pToSplit->m_bPostRemove = TRUE;
	sides[0]->m_bPostRemove = sides[1]->m_bPostRemove = FALSE;


	// Fix up and append the new polygons to the correct arrays..
	for(i=0; i < 2; i++)
	{
		thd_EnterCriticalSection( m_pCS );
		m_pWorld->m_Polies.AddTail( sides[i] );
		thd_LeaveCriticalSection( m_pCS );

		sideArrays[i]->AddTail(sides[i]);
	}
}



// ----------------------------------------------------------------------- //
//      Routine:        CBspGen::DoPreProcessing
//      Purpose:        Does any preprocessing on all the geomety.
// ----------------------------------------------------------------------- //

// talon: 0x00408560.
void CBspGen::DoPreProcessing()
{
}



// talon: 0x00408570. The split polies are 299.8 units at most: the
// talon: constant is 0x4395e666 (0x0040865e); the bytes do not show how
// talon: it was written.
BOOL CBspGen::DoPostProcessing()
{
	CNode		*pNode;
	CPrePoly	*pPoly;
	GPOS		pos;
	DWORD		nStartingPolies;


	// Remove polygons marked to be removed.
	RemoveUnusedPolygons( m_pWorld );

	for(pos=m_pWorld->m_Polies; pos; )
	{
		pPoly = m_pWorld->m_Polies.GetNext(pos);
		pPoly->FindTextureOrigin(NULL, TRUE);
	}

	nStartingPolies = m_pWorld->m_Polies.GetSize();

	for(pos=m_pWorld->m_Nodes; pos; )
	{
		m_pWorld->m_Nodes.GetNext(pos)->m_bPostRemove = FALSE;
	}

	// Minimize polygon sizes.
	if(m_bMinimizePolies)
	{
		for(pos=m_pWorld->m_Nodes; pos; )
		{
			// It does GetAt/GetNext here so it'll work if new nodes get added to the
			// list in between GetAt and GetNext.
			pNode = m_pWorld->m_Nodes.GetAt(pos);

			if(pNode->m_pPoly->GetSurface()->ShouldSubdivide())
			{
				if(MinimizeNodePolySize(pNode, 299.8f, 299.8f))
					pNode->m_bPostRemove = TRUE;
			}

			m_pWorld->m_Nodes.GetNext(pos);
		}

		DrawStatusText("%d polies added for lightmapping.", m_pWorld->m_Polies.GetSize() - nStartingPolies);
	}

	// Remove the nodes that got split.
	for(pos=m_pWorld->m_Nodes; pos; )
	{
		pNode = m_pWorld->m_Nodes.GetNext(pos);

		if(pNode->m_bPostRemove)
		{
			m_pWorld->m_Nodes.RemoveAt(pNode);
			delete pNode;
		}
	}

	if(m_bHullMakers)
		FilterHullMakers(m_pWorld);

	for(pos=m_pWorld->m_Polies; pos; )
	{
		pPoly = m_pWorld->m_Polies.GetNext(pos);
		pPoly->CalculateTextureSize(pPoly->GetSurface()->ShouldSubdivide() && m_bMinimizePolies);
	}

	m_pWorld->CalcNodeBoundingBoxes();
	m_pWorld->InitPolyVertexIndices();
	return TRUE;
}
