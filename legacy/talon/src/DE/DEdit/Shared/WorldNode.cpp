//------------------------------------------------------------------
//
//	FILE	  : WorldNode.cpp
//
//	PURPOSE	  : Implements the CWorldNode class.
//
//	CREATED	  : January 19 1996
//
//------------------------------------------------------------------

// talon: TProcessor.exe 0x00436e30..0x004377e0 (progress/TProcessor_map.md),
// talon: written from the image, with the debug Processor.exe of os_ltdev
// talon: (dbg 0x0043c7b0..0x0043d380) and the 2001 WorldNode.cpp
// talon: (src/LT2/tools/sharedNOLF/world) as the guides. The 1998 node has
// talon: a fixed label (m_Label) and no tree item.
// talon:
// talon: The COMDAT copies come after ReleaseUniqueID, in this order:
// talon: GDeleteAndRemoveElements<CWorldNode*> (0x00436f10, from Term),
// talon: CMoArray<DWORD>::FindElement (0x00436fa0, from AddUniqueID),
// talon: CMoArray<DWORD>::Insert (0x00436fe0) and Remove (0x004370d0).
// talon: AddUniqueID itself is not in the image (static, and nothing
// talon: calls it), but its FindElement is.

#include <windows.h>
#include "stdlithdefs.h"
#include "WorldNode.h"


// ------------------------------------------------------------------ //
// Unique ID management helpers.
// ------------------------------------------------------------------ //

// ID reference counts.. (0x00459dac; the static initializer, 0x004376e0,
// makes it first)
static CMoArray<WORD> g_IDRefCounts(1000);

// Free ID list. (0x00459da0)
static CMoArray<DWORD> g_FreeIDs(400);


/************************************************************************/
static void AddUniqueID(DWORD id)
{
	DWORD nAdded, index;

	// Create as many new IDs as we have to.
	nAdded = 0;
	while((id+1) > g_IDRefCounts.GetSize())
	{
		g_IDRefCounts.Append(0);
		g_FreeIDs.Append(g_IDRefCounts.LastI());
		++nAdded;
	}

	if(nAdded > 0)
	{
		g_FreeIDs.Pop();
	}
	else
	{
		index = g_FreeIDs.FindElement(id);
		if(index != BAD_INDEX)
			g_FreeIDs.Remove(index);
	}

	g_IDRefCounts[id]++;
}

/************************************************************************/
// 0x00436e30 (dbg 0x0043c7b0)
static DWORD GenerateUniqueID()
{
	DWORD ret;

	if(g_FreeIDs > 0)
	{
		ret = g_FreeIDs.Last();
		g_FreeIDs.Pop();

		g_IDRefCounts[ret] = 1;
		return ret;
	}
	else
	{
		g_IDRefCounts.Append(1);
		return g_IDRefCounts.LastI();
	}
}

/************************************************************************/
// 0x00436eb0 (dbg 0x0043c8a0)
static void ReleaseUniqueID(DWORD id)
{
	if(id < g_IDRefCounts)
	{
		--g_IDRefCounts[id];
		if(g_IDRefCounts[id] == 0)
			g_FreeIDs.Append(id);
	}
}

/************************************************************************/
// Constructor (0x004371a0)
CWorldNode::CWorldNode()
{
	CommonConstructor();

	m_TypeName[0] = 0;
	m_Label[0] = 0;
	m_UniqueID = GenerateUniqueID();
}

/************************************************************************/
// Destructor (0x00437250)
CWorldNode::~CWorldNode()
{
	Term();

	ReleaseUniqueID(m_UniqueID);
}

/************************************************************************/
// 0x00437310
void CWorldNode::Term()
{
	GDeleteAndRemoveElements(m_Children);

	m_pParent = NULL;
}

/************************************************************************/
// 0x00437340
void CWorldNode::DoCopy(CWorldNode *pOther)
{
	m_Flags = pOther->m_Flags;

	strncpy(m_TypeName, pOther->m_TypeName, sizeof(m_TypeName)-1);
	m_PropList.CopyValues(&pOther->m_PropList);
}

//------------------------------------------------------------------------------
//
//  CWorldNode::RemoveFromTree()
//
//  Purpose:	Removes a node from a tree.  Removed from children of object's
//				parent.  Object's Children's parent set to object's parent.
//
//------------------------------------------------------------------------------
// 0x00437390
void CWorldNode::RemoveFromTree()
{
	GPOS pos;
	CWorldNode *pChild;

	ASSERT( m_pParent );

	// Give object's children to their grandparent...
	for(pos=m_Children; pos; )
	{
		pChild = m_Children.GetNext(pos);

		m_Children.RemoveAt(pChild);
		pChild->SetParent(m_pParent);
		m_pParent->m_Children.Append(pChild);
	}

	// Remove object from parent's children...
	m_pParent->RemoveChild( this );

	// Orphan...
	SetParent( NULL );
}

/************************************************************************/
// 0x00437530
void CWorldNode::RemoveChild( CWorldNode *pChild )
{
	ASSERT(m_Children.FindElement(pChild) != BAD_INDEX);

	m_Children.RemoveAt(pChild);
}

/************************************************************************/
// 0x00437580
BOOL CWorldNode::FindNodeInChildren( CWorldNode *pNode )
{
	GPOS pos;

	if( this == pNode )
		return TRUE;

	for(pos=m_Children; pos; )
		if(m_Children.GetNext(pos)->FindNodeInChildren(pNode))
			return TRUE;

	return FALSE;
}

/************************************************************************/
// 0x00437610
void CWorldNode::FindParentNodes( CMoArray< CWorldNode * > &nodes )
{
	DWORD i, j;
	CWorldNode *pNode, *pTestNode;

	// Find all the topmost nodes...
	for( i = 0; i < nodes.GetSize( ); i++ )
	{
		pNode = nodes[i];
		ASSERT( pNode );

		for( j = 0; j < nodes.GetSize( ); j++ )
		{
			if( i == j )
				continue;

			pTestNode = nodes[j];
			ASSERT( pTestNode );

			if( pNode->FindNodeInChildren( pTestNode ))
			{
				nodes.Remove( nodes.FindElement( pTestNode ));
				if( j < i )
					i--;
				j--;
			}
		}
	}
}

/************************************************************************/
// 0x00437690
void CWorldNode::ForceUniqueID(CWorldNode *pNode)
{
	DWORD id;

	id = pNode->m_UniqueID;

	ReleaseUniqueID(m_UniqueID);

	ASSERT(id < g_IDRefCounts);
	ASSERT(g_IDRefCounts[id] != 0);

	g_IDRefCounts[id]++;
	m_UniqueID = id;
}

/************************************************************************/
// 0x004376d0
void CWorldNode::CommonConstructor( )
{
	m_pParent = NULL;
	m_Type = Node_Null;
	m_Flags = 0;
}
