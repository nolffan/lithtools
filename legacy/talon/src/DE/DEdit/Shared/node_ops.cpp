//------------------------------------------------------------------
//
//	FILE	  : node_ops.cpp
//
//	PURPOSE	  : Operations on the world tree's nodes.
//
//------------------------------------------------------------------

// talon: TProcessor.exe 0x0041f510..0x0041fb30 (progress/TProcessor_map.md),
// talon: written from the image, with the debug Processor.exe of os_ltdev
// talon: (node_ops.cpp asserts at dbg 0x004208b9..0x00420d14) and the 2001
// talon: node_ops.cpp (src/LT2/tools/sharedNOLF/world) as the guides. The
// talon: 1998 file has no SetupBrushProperties and no CheckNodes.
// talon:
// talon: The COMDAT copies that no_DestroyNode calls first follow it:
// talon: CMoArray<CBaseEditObj*>::Remove (0x0041f9f0), and
// talon: CLinkedList<CEditBrush*>::RemoveAt (0x0041fac0) and Find
// talon: (0x0041fb00). The palette hash after them (0x0041fb30..0x0041fd10)
// talon: is another object (PalHash.cpp).

#include <windows.h>
#include "stdlithdefs.h"
#include "EditRegion.h"
#include "EditBrush.h"
#include "node_ops.h"


// 0x0041f510
void no_DetachNode(CEditRegion *pRegion, CWorldNode *pNode, BOOL bAttachToRoot)
{
	if(pNode->GetParent())
	{
		pNode->GetParent()->m_Children.RemoveAt(pNode);
	}

	if(bAttachToRoot)
	{
		pNode->SetParent(&pRegion->m_RootNode);
		pRegion->m_RootNode.m_Children.Append(pNode);
	}
	else
	{
		pNode->SetParent(NULL);
	}
}


// Attaches the node to the parent. (0x0041f640)
void no_AttachNode(CEditRegion *pRegion, CWorldNode *pChild, CWorldNode *pParent)
{
	if(!pParent)
		pParent = &pRegion->m_RootNode;

	no_DetachNode(pRegion, pChild, FALSE);
	pChild->SetParent(pParent);

	ASSERT(pParent->m_Children.FindElement(pChild) == BAD_INDEX);

	pParent->m_Children.Append(pChild);
}


// 0x0041f700
void no_InitializeNewNode(CEditRegion *pRegion, CWorldNode *pNode, CWorldNode *pParent)
{
	if(pNode->GetType() == Node_Brush)
	{
		pRegion->m_Brushes.AddTail(pNode->AsBrush());
	}
	else if(pNode->GetType() == Node_Object)
	{
		pRegion->m_Objects.Append(pNode->AsObject());
	}

	// Set it up in the node view.
	no_AttachNode(pRegion, pNode, pParent);

	// Select it if it was selected.
	if(pNode->GetFlags() & NODEFLAG_SELECTED)
		pRegion->SelectNode(pNode);
}


// 0x0041f790
CEditBrush* no_CreateNewBrush(CEditRegion *pRegion, CWorldNode *pParent)
{
	CEditBrush *pBrush;

	pBrush = new CEditBrush;
	no_InitializeNewNode(pRegion, pBrush, pParent);
	return pBrush;
}


// 0x0041f7e0
void no_DestroyNode(CEditRegion *pRegion, CWorldNode *pNode, BOOL bDeleteChildren)
{
	GPOS pos;
	LPOS lPos;
	DWORD index;

	if(pNode->GetFlags() & NODEFLAG_SELECTED)
		pRegion->UnselectNode(pNode);

	if(pNode->GetFlags() & NODEFLAG_PATH)
	{
		index = pRegion->m_PathNodes.FindElement(pNode);
		if(index != BAD_INDEX)
			pRegion->m_PathNodes.Remove(index);
	}

	// Either delete or reattach the children.
	if(bDeleteChildren)
	{
		for(pos=pNode->m_Children; pos; )
		{
			no_DestroyNode(pRegion, pNode->m_Children.GetNext(pos), TRUE);
		}
	}
	else
	{
		// Just attach the children to the parent node.
		for(pos=pNode->m_Children; pos; )
		{
			no_AttachNode(pRegion, pNode->m_Children.GetNext(pos), pNode->GetParent());
		}
	}

	// Detach from its parent.
	no_DetachNode(pRegion, pNode, FALSE);

	// Remove it from a CEditRegion list if it's in one.
	if(pNode->GetType() == Node_Brush)
	{
		lPos = pRegion->m_Brushes.Find(pNode->AsBrush());
		if(lPos)
			pRegion->m_Brushes.RemoveAt(lPos);
	}
	else if(pNode->GetType() == Node_Object)
	{
		pRegion->m_Objects.Remove(pRegion->m_Objects.FindElement(pNode->AsObject()));
	}

	delete pNode;
}
