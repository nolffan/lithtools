//------------------------------------------------------------------
//
//	FILE	  : PreLeaf.h
//
//	PURPOSE	  : Defines the CPreLeaf class, a leaf of the BSP.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it. The file
// talon: name and the class name are the 2001 processor's (PreLeaf.h);
// talon: the 1998 class is smaller (0x34 bytes, 2001: 0xa4). The size is
// talon: in the `new` calls (0x00409360 and 0x00409ae0 in BspHullMaker,
// talon: 0x004262a0 in the world load), each followed by the constructor
// talon: 0x00421770. The constructor and the destructor (0x004218c0) are
// talon: in the pregeometry code (0x004216f0..); the COMDAT copies of the
// talon: member functions that they call follow them (0x00421a30..0x00421bc0).

#ifndef __PRELEAF_H__
#define __PRELEAF_H__

	#include "PreprocessorBase.h"
	#include "LinkList.h"


	class CPrePoly;
	class CPrePortal;
	class CNode;


	// talon: a list of the leaves that a leaf can see: run-length coded
	// talon: bits (VisListBuilder's 0x00435690), and m_Unknown_0c: -1 for
	// talon: the leaves the leaf sees with no vis user between, else the
	// talon: index of the surface user (+0x10 of what CPreSurface+0x58
	// talon: points to) that it sees through (0x00435e58, 0x00435f74). It is
	// talon: 0x10 bytes (`new` 0x10, 0x00435dcb). Its constructor (0x0042eb00:
	// talon: Init(0, 5), COMDAT 0x00405100) and destructor (0x00405c50:
	// talon: SetSize(0), 0x00401500) are out of line. The 2001 processor has
	// talon: the same class (PreLeaf.h: CPreLeafList, 0x18 bytes there).
	// talon: The name of m_Data is the 2001 one; the other name is ours.
	class CPreLeafList
	{
		public:

							CPreLeafList()	{}

			CMoArray<BYTE>	m_Data;			// +0x00
			DWORD			m_Unknown_0c;	// talon: +0x0c (the 2001 m_Unknown_14)
	};

	typedef char TALON_SIZE_CPreLeafList[sizeof(CPreLeafList) == 0x10 ? 1 : -1];


	// talon: the 0x10-byte member at CPreLeaf+0x20: the leaf's lists of
	// talon: visible leaves (VisListBuilder's 0x00435bc0 fills them), or,
	// talon: when m_iSameAs is not 0xffff, those of the leaf with that index
	// talon: (0x00435fcc). Its constructor (0x00421b40, a COMDAT) makes the
	// talon: array with a cache of 5 (CMoArray::Init(0, 5), the COMDAT
	// talon: 0x00405330) and sets +0xc to 0xffff; its destructor is
	// talon: 0x00421ab0. The names are the 2001 ones (PreLeaf.h:
	// talon: CLeafListArray).
	class CLeafListArray
	{
		public:
							CLeafListArray() : m_Lists(5)		{ m_iSameAs = 0xffff; }

							// talon: 0x00421ab0: DeleteAndClearArray (0x004039b0),
							// talon: then the array's destructor.
							~CLeafListArray()				{ DeleteAndClearArray(m_Lists); }

			CMoArray<CPreLeafList*>	m_Lists;		// +0x00 (Insert 0x00424b00)
			WORD					m_iSameAs;		// +0x0c
	};

	typedef char TALON_SIZE_CLeafListArray[sizeof(CLeafListArray) == 0x10 ? 1 : -1];


	class CPreLeaf
	{
		public:

							CPreLeaf();		// 0x00421770
							~CPreLeaf();	// 0x004218c0

		public:

			// talon: two arrays of the same type (both made with a cache of 5:
			// talon: Init(0, 5), the COMDAT 0x00421a30). The element is 4 bytes
			// talon: (Allocate 0x0040a250). m_Portals has the leaf's own
			// talon: portals; m_Unknown_00 has their partners, the portals out
			// talon: of the leaf (VisListBuilder's 0x00436480 makes it).
			CMoArray<CPrePortal*>	m_Unknown_00;	// +0x00
			CMoArray<CPrePortal*>	m_Portals;		// +0x0c

			// talon: +0x18. 8 bytes: the count, then the head. The links
			// talon: (12 bytes: +0 previous, +4 next, +8 the data) come
			// talon: from a struct bank (0x00459ec0) that all the CLinkedLists
			// talon: share: the destructor (0x00421a80) gives each link back to
			// talon: the bank's free list (0x00459ed8), then clears both fields.
			// talon: The data are nodes, not polies: the unseen-poly removal
			// talon: reads the poly at +0x30 of each (CNode::m_pPoly,
			// talon: 0x00434b32), and so does MakeHulls_R (0x0040954b; dbg
			// talon: 0x0040b1ab asserts it), which adds the node itself
			// talon: (0x00409873). The 2001 name is kept.
			CLinkedList<CNode*>		m_Polies;

			CLeafListArray			m_LeafLists;	// +0x20; talon: the 2001 name

			// talon: +0x30. Bit 0 is cleared on each leaf before the
			// talon: visibility pass (0x00434987). The constructor clears
			// talon: both WORDs (0x00421825).
			WORD					m_Flags;
			WORD					m_Index;		// +0x32 (CPreWorld::SetLeafIndices, 0x0042a310, sets it)
	};

	typedef char TALON_SIZE_CPreLeaf[sizeof(CPreLeaf) == 0x34 ? 1 : -1];

#endif  // __PRELEAF_H__
