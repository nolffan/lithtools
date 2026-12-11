//------------------------------------------------------------------
//
//	FILE	  : PreLeaf.cpp
//
//	PURPOSE	  : Implements CPreLeaf, a leaf of the BSP.
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x00421770..0x00421bd0 (progress/TProcessor_map.md),
// talon: written from the image, with the 2001 PreLeaf.cpp
// talon: (src/LT2/tools/PreProcessorNOLF) as the guide. The debug twin is
// talon: dbg 0x004230e0. The COMDAT copies that the constructor and the
// talon: destructor call follow them: CMoArray<CPrePortal*>::Init (0x00421a30)
// talon: and _InitArray (0x00421a60), CLinkedList::RemoveAll (0x00421a80),
// talon: ~CLeafListArray (0x00421ab0) and CLeafListArray (0x00421b40).

#include <windows.h>
#include "stdlithdefs.h"
#include "PreLeaf.h"
#include "LeafPortals.h"


// 0x00421770
CPreLeaf::CPreLeaf()
{
	m_Flags = 0;
	m_Index = 0;
}


// 0x004218c0
CPreLeaf::~CPreLeaf()
{
	DWORD i;

	for(i=0; i < m_Portals; i++)
		DeletePoly(m_Portals[i]);
}
