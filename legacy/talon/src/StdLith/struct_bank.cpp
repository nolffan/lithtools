
#include "struct_bank.h"


// talon: 0x438fa0 (the debug Processor.exe: 0x466ee0).
void sb_Init(StructBank *pBank, DWORD structSize, DWORD cacheSize)
{
	pBank->m_StructSize = structSize;
	
	pBank->m_AlignedStructSize = structSize;
	if(pBank->m_AlignedStructSize < sizeof(StructLink))
		pBank->m_AlignedStructSize = sizeof(StructLink);

	if(pBank->m_AlignedStructSize % 4 != 0)
	{
		pBank->m_AlignedStructSize += (4 - (pBank->m_AlignedStructSize % 4));
 	}
	
	pBank->m_nPages = 0;
	pBank->m_nTotalObjects = 0;
	pBank->m_CacheSize = cacheSize;
	pBank->m_PageHead = NULL;
	pBank->m_FreeListHead = NULL;
}


// talon: 0x438ff0 (the debug Processor.exe: 0x466f71).
void sb_Term(StructBank *pBank)
{
	StructBankPage *pPage;
	StructBankPage *pNext;

	pPage = pBank->m_PageHead;
	while(pPage)
	{
		pNext = pPage->m_pNext;
		dfree(pPage);
		pPage = pNext;
	}

	pBank->m_PageHead = NULL;
	pBank->m_FreeListHead = NULL;
	pBank->m_nPages = 0;
	pBank->m_nTotalObjects = 0;
}


// talon: 0x439030 (the debug Processor.exe: 0x466fce). A page of
// talon: m_CacheSize structures; they all go on the free list.
void sb_AllocateNewStructPage(StructBank *pBank)
{
	StructLink *pStruct;
	StructBankPage *pPage;
	BYTE *pDataPos, *pDataEnd;

	// Allocate a new page.
	pPage = (StructBankPage*)dalloc((pBank->m_AlignedStructSize*pBank->m_CacheSize) + (sizeof(StructBankPage)-sizeof(DWORD)));

	pPage->m_pNext = pBank->m_PageHead;
	pBank->m_PageHead = pPage;

	++pBank->m_nPages;
	pBank->m_nTotalObjects += pBank->m_CacheSize;

	// Put its contents into the free list.
	pDataPos = (BYTE*)pPage->m_Data;
	pDataEnd = pDataPos + (pBank->m_AlignedStructSize*pBank->m_CacheSize);
	while(pDataPos < pDataEnd)
	{
		pStruct = (StructLink*)pDataPos;
		pStruct->m_pSLNext = pBank->m_FreeListHead;
		pBank->m_FreeListHead = pStruct;
		pDataPos += pBank->m_AlignedStructSize;
	}
}
