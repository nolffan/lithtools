//------------------------------------------------------------------
//
//	FILE	  : node_ops.h
//
//	PURPOSE	  : Operations on the world tree's nodes.
//
//------------------------------------------------------------------

// talon: the 1998 node_ops.h, as TProcessor.exe (1998-05-31) uses it.
// talon: Written from the image, with the 2001 node_ops.h
// talon: (src/LT2/tools/sharedNOLF/world) as the guide to names. The debug
// talon: Processor.exe of os_ltdev asserts node_ops.cpp at dbg
// talon: 0x004207d0..0x00420a10.
// talon:
// talon: In TProcessor.exe, node_ops.cpp starts at 0x0041f510 (or a little
// talon: before: the module has no .data1 block to show its start), not at
// talon: 0x0041fd10: the functions at 0x0041fd10..0x00420a20 are called only
// talon: from PreBrush (0x00420a20). 0x0041f9f0 is a COMDAT that
// talon: no_DestroyNode calls; where the module ends is not known.

#ifndef __NODEOPS_H__
	#define __NODEOPS_H__

	class CEditRegion;
	class CWorldNode;
	class CEditBrush;


	// Detach the node.
	void no_DetachNode(CEditRegion *pRegion, CWorldNode *pNode, BOOL bAttachToRoot);	// 0x0041f510

	// Attach the node to a parent node.
	void no_AttachNode(CEditRegion *pRegion, CWorldNode *pNode, CWorldNode *pParent=NULL);	// 0x0041f640

	// talon: 0x0041f700. Puts a new node in the region's lists (a brush in
	// talon: m_Brushes, an object in m_Objects), attaches it and selects it
	// talon: if it has NODEFLAG_SELECTED. Name from the 2001 NOLF node_ops.cpp.
	void no_InitializeNewNode(CEditRegion *pRegion, CWorldNode *pNode, CWorldNode *pParent);

	// talon: 0x0041f790: new CEditBrush (0xd4), then no_InitializeNewNode.
	// talon: Nothing calls it, and the function table has no row for it.
	CEditBrush* no_CreateNewBrush(CEditRegion *pRegion, CWorldNode *pParent);

	// Removes all traces of the node's existance and burns its papers.
	// If bDeleteChildren is TRUE, then it calls no_DestroyNode for each child.
	// Otherwise, it attaches the children to the parent node.
	void no_DestroyNode(CEditRegion *pRegion, CWorldNode *pNode, BOOL bDeleteChildren);	// 0x0041f7e0

#endif  // __NODEOPS_H__
