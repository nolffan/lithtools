// talon: PreWorld.cpp: TProcessor.exe 0x00423f20..0x0042f000 (261 rows,
// talon: 45,280 bytes; progress/TProcessor_map.md). The name is the 2001
// talon: processor's; the 1998 asserts name PreWorld.h. The 2001 file
// talon: (src/LT2/tools/PreProcessorNOLF/PreWorld.cpp) is the guide to the
// talon: names and the statements; each function is checked against the
// talon: shipped bytes. Names that no source gives are ours: the comments
// talon: say so.

#include <windows.h>
#include "PreWorld.h"
#include "PrePoly.h"
#include "PreSurface.h"
#include "PrePlane.h"
#include "PreLeaf.h"
#include "Node.h"
#include "FindWorldModel.h"


// ----------------------------------------------------------------------- //
// CPreSurface. The 2001 processor has these in ProcessorApp.cpp.
// ----------------------------------------------------------------------- //

// 0x00423f20
CPreSurface::CPreSurface()
{
	m_Unknown_58		= 0;
	m_TextureFlags		= 0;
	m_pTextureName		= NULL;
	m_pPlane			= NULL;
	m_Unknown_b4		= 0;
	m_Unknown_b8		= 0;
	m_Ambient[2]		= 0;
	m_Ambient[1]		= 0;
	m_Ambient[0]		= 0;
}


// 0x00423fc0
BOOL CPreSurface::ShouldSubdivide() const
{
	if(m_Flags & SURF_SKY)
		return FALSE;

	if(m_Flags & SURF_HULLMAKER)
		return FALSE;

	if((m_Flags & SURF_NOSUBDIV) && !(m_Flags & SURF_LIGHTMAP))
		return FALSE;

	return TRUE;
}


// 0x00423ff0
BOOL CPreSurface::IsDetail() const
{
	return m_bDetail > 0;
}


// ----------------------------------------------------------------------- //
// Helpers.
// ----------------------------------------------------------------------- //

void TermSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces);


// 0x00424010
void BuildSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces, CGLinkedList<CPrePoly*> &polies)
{
	GPOS pos;
	CPrePoly *pPoly;

	TermSurfacePolyLists(surfaces);

	for(pos=polies; pos; )
	{
		pPoly = polies.GetNext(pos);
		pPoly->GetSurface()->m_PolyList.AddTail(pPoly, &pPoly->m_PolyListNode);
	}
}


// 0x00424090
void TermSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces)
{
	GPOS pos;

	for(pos=surfaces; pos; )
		surfaces.GetNext(pos)->m_PolyList.RemoveAll();
}


// 0x004240e0
void SetNodeIndices(CNodeList &theList)
{
	DWORD curIndex;
	CNode *pNode;
	GPOS pos;

	curIndex = 0;
	for(pos=theList; pos; )
	{
		pNode = theList.GetNext(pos);
		pNode->m_Index = (WORD)curIndex;
		curIndex++;
	}
}


// talon: GetTreeDepth's (0x0042af80) recursion. The deepest level is in
// talon: 0x00459c10.
static int g_MaxRecursionDepth;

// 0x00424120
static void RecurseAndGetTreeDepth(NODEREF iRoot, int depth)
{
	if(iRoot == NODE_IN || iRoot == NODE_OUT)
		return;

	if(depth > g_MaxRecursionDepth)
		g_MaxRecursionDepth = depth;

	RecurseAndGetTreeDepth(iRoot->m_Sides[0], depth+1);
	RecurseAndGetTreeDepth(iRoot->m_Sides[1], depth+1);
}




// ----------------------------------------------------------------------- //
// CPreWorld.
// ----------------------------------------------------------------------- //

// 0x00424bf0
CPreWorld::CPreWorld()
{
	m_WorldName[0] = 0;
	m_RootNode = NODE_OUT;
	m_StringHolder.SetAllocSize( 600 );
	m_Leaves.SetCacheSize(500);

	m_RootNode = NODE_OUT;
	m_WorldTranslation.Init();

	m_PosMin.x = m_PosMin.y = m_PosMin.z = 0.0;
	m_PosMax.x = m_PosMax.y = m_PosMax.z = 0.0;
}


// 0x00424f00
CPreWorld::~CPreWorld()
{
	Term();
}


// 0x004251c0
void CPreWorld::Term()
{
	m_WorldName[0] = 0;
	TermGeometry();

	DeleteAndClearArray(m_Objects);
	m_StringHolder.ClearStrings();
	m_RootNode = NODE_OUT;
}


// 0x00425200
void CPreWorld::TermGeometry()
{
	GPOS pos;

	m_RootNode = NODE_OUT;

	DeleteAndClearArray(m_WorldModels);
	DeleteAndClearArray(m_Leaves);

	GDeleteAndRemoveElements(m_Nodes);
	GDeleteAndRemoveElements(m_Unknown_08);

	pos = m_Polies.GetHeadPosition();
	while(pos)
		DeletePoly(m_Polies.GetNext(pos));

	m_Polies.RemoveAll();

	GDeleteAndRemoveElements( m_Planes );
	GDeleteAndRemoveElements( m_Surfaces );

	m_Points.Term();
	m_TextureNames.Term();
	m_WorldTranslation.x = 0.0f;
	m_WorldTranslation.y = 0.0f;
	m_WorldTranslation.z = 0.0f;
}
