//------------------------------------------------------------------
//
//	FILE	  : Node.h
//
//	PURPOSE	  : Defines the CNode class, the node of a BSP.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it. The file
// talon: name and the names are the 2001 processor's (Node.h), whose
// talon: CNode has the same fields in the same order, with one DWORD more.
// talon: Its size, 0x48, is in CPreWorld's load (0x004262a0: `new` 0x48
// talon: for each node, with no constructor call; the nodes go on
// talon: CPreWorld::m_Nodes with the list's AddTail, 0x0042e7e0).

#ifndef __NODE_H__
#define __NODE_H__

	#include "PreprocessorBase.h"
	#include "GoodLinkList.h"


	class CPrePlane;
	class CPrePoly;
	class CPreLeaf;


	// talon: CPreWorld's constructor sets m_RootNode to NODE_OUT
	// talon: (0x00424bf0: 0xfffffffe at +0x88); NodeToIndex (0x0042ee20)
	// talon: and IndexToNode (0x0042ee50) test both values.
	#define NODE_IN		((CNode*)-1)
	#define NODE_OUT	((CNode*)-2)


	class CNode : public CGLLNode
	{
		public:

			// talon: 1998 has no constructor: the load makes the nodes
			// talon: with a plain `new` and sets each field.

			PVector			m_vCenter;		// +0x08 (0x00427186..: three doubles)
			PReal			m_fRadius;		// +0x20 (read after the center)
			WORD			m_Index;		// +0x28 (NodeToIndex, 0x0042ee39)
			WORD			m_Unknown_2a;	// talon: +0x2a, not known yet
			CPrePlane		*m_pPlane;		// +0x2c (0x00427099: the plane of the index read)
			CPrePoly		*m_pPoly;		// +0x30 (0x004270b9: the poly of the index read)
			CPreLeaf		*m_pLeaf;		// +0x34 (0x004270f9: from CPreWorld::m_Leaves, or NULL for 0xffff)
			DWORD			m_Unknown_38;	// talon: +0x38, not known yet (2001: m_Unknown_28 or m_pParentNode)
			CNode			*m_Sides[2];	// +0x3c, +0x40 (0x00427124, 0x00427143: IndexToNode)
			DWORD			m_Unknown_44;	// talon: +0x44, not known yet (2001: m_bPostRemove)
	};

	typedef char TALON_SIZE_CNode[sizeof(CNode) == 0x48 ? 1 : -1];


	typedef CGLinkedList<CNode*>	CNodeList;
	typedef CNode*					NODEREF;


	inline BOOL IsValidNode(NODEREF node) {return !!node && node!=NODE_IN && node!=NODE_OUT;}

	// talon: the COMDAT copies at the end of the Pre* code; the names are
	// talon: the 2001 ones (PreWorld.h's NodeToIndex). The index of
	// talon: NODE_IN is -1, of NODE_OUT -2.
	inline DWORD NodeToIndex(NODEREF node)				// 0x0042ee20
	{
		if(node == NODE_IN)
			return (DWORD)-1;
		else if(node == NODE_OUT)
			return (DWORD)-2;
		else
			return node->m_Index;
	}

	// talon: name ours (0x0042ee50).
	inline NODEREF IndexToNode(DWORD index, CMoArray<CNode*> &nodes)
	{
		if(index == (DWORD)-1)
			return NODE_IN;
		else if(index == (DWORD)-2)
			return NODE_OUT;
		else
			return nodes[index];
	}

#endif  // __NODE_H__
