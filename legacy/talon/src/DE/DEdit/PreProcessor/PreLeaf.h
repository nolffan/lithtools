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


	// talon: the 0x10-byte member at CPreLeaf+0x20. Its constructor
	// talon: (0x00421b40, a COMDAT) makes the array with a cache of 5
	// talon: (CMoArray::Init(0, 5), the COMDAT 0x00405330) and
	// talon: sets +0xc to 0xffff; its destructor is 0x00421ab0. The class
	// talon: name and the names are ours. The array's element is 4 bytes
	// talon: (its Allocate, 0x00405410, takes 4 * n), and its type is not
	// talon: known yet.
	class CPreLeafList
	{
		public:
							CPreLeafList() : m_Data(5)		{ m_Unknown_0c = 0xffff; }

			CMoArray<void*>	m_Data;			// +0x00
			WORD			m_Unknown_0c;	// talon: +0x0c, not known yet
	};

	typedef char TALON_SIZE_CPreLeafList[sizeof(CPreLeafList) == 0x10 ? 1 : -1];


	class CPreLeaf
	{
		public:

							CPreLeaf();		// 0x00421770
							~CPreLeaf();	// 0x004218c0

		public:

			// talon: two arrays of the same type (both made with a cache of 5:
			// talon: Init(0, 5), the COMDAT 0x00421a30). The element is 4 bytes
			// talon: (Allocate 0x0040a250); the type is the 2001 one, not
			// talon: checked yet.
			CMoArray<CPrePortal*>	m_Unknown_00;	// +0x00
			CMoArray<CPrePortal*>	m_Portals;		// +0x0c

			// talon: +0x18. 8 bytes: the count, then the head. The links
			// talon: (12 bytes: +0 previous, +4 next, +8 the data) come
			// talon: from a struct bank (0x00459ec0) that all the CLinkedLists
			// talon: share: the destructor (0x00421a80) gives each link back to
			// talon: the bank's free list (0x00459ed8), then clears both fields.
			CLinkedList<CPrePoly*>	m_Polies;

			CPreLeafList			m_LeafList;		// +0x20; talon: name ours

			// talon: +0x30. Bit 0 is cleared on each leaf before the
			// talon: visibility pass (0x00434987). The constructor clears
			// talon: both WORDs (0x00421825).
			WORD					m_Flags;
			WORD					m_Index;		// +0x32 (CPreWorld::SetLeafIndices, 0x0042a310, sets it)
	};

	typedef char TALON_SIZE_CPreLeaf[sizeof(CPreLeaf) == 0x34 ? 1 : -1];

#endif  // __PRELEAF_H__
