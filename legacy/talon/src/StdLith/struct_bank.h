
#ifndef __STRUCTBANK_H__
#define __STRUCTBANK_H__


	// talon: the 1998 struct bank, as TProcessor.exe (0x438fa0..0x439090)
	// talon: and the debug Processor.exe of 1998-05-01 (0x466ee0..0x467077)
	// talon: have it: three functions, and the memory comes from the
	// talon: program's dalloc and dfree (stdlithdefs.h). A page is the link
	// talon: to the next page, then m_CacheSize structures. The 2001 copy
	// talon: adds the object count of a page, sb_Init2, sb_FreeAll and
	// talon: sb_IsObjectAllocated, and allocates through LAlloc.

	#include "stdlithdefs.h"


	typedef struct StructLink_t
	{
		struct StructLink_t *m_pSLNext;
	} StructLink;


	typedef struct StructBankPage_t
	{
		struct StructBankPage_t	*m_pNext;
		DWORD			m_Data[1];
	} StructBankPage;


	typedef struct StructBank_t
	{
		// Struct size.
		unsigned long	m_StructSize;
		
		// The actual size we allocate with (aligned to 4 bytes and with 4 bytes
		// extra for the StructLink).
		unsigned long	m_AlignedStructSize;
		
		// How many structs per page.
		unsigned long	m_CacheSize;

		// How many pages have we allocated?
		unsigned long	m_nPages;
		
		// Total number of objects this StructBank has allocated.
		unsigned long	m_nTotalObjects;

		// The first page.
		StructBankPage	*m_PageHead;

		// The free list.
		StructLink		*m_FreeListHead;
	} StructBank;


	// Internal.. don't call this.
	void sb_AllocateNewStructPage(StructBank *pBank);

	// Initialize.. pass in the size of your structure and how much to cache.
	void sb_Init(StructBank *pBank, unsigned long structSize, unsigned long cacheSize);

	// Free all the memory.
	void sb_Term(StructBank *pBank);


	// Allocate an instance.
	inline void* sb_Allocate(StructBank *pBank)
	{
		StructLink *pRet;

		if(!pBank->m_FreeListHead)
			sb_AllocateNewStructPage(pBank);

		pRet = pBank->m_FreeListHead;
		ASSERT(pRet);

		pBank->m_FreeListHead = pRet->m_pSLNext;
		return pRet;
	}

	inline void sb_Free(StructBank *pBank, void *pObj)
	{
		StructLink *pLink = (StructLink*)pObj;

		pLink->m_pSLNext = pBank->m_FreeListHead;
		pBank->m_FreeListHead = pLink;
	}

#endif
