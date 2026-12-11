//------------------------------------------------------------------
//
//	FILE	  : PalMgr.cpp
//
//	PURPOSE	  : Keeps one copy of each DTX palette.
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x0041fb30..0x0041fd10 (see PalMgr.h): written
// talon: from the image. The names are ours.

#include <windows.h>
#include <string.h>
#include "stdlithdefs.h"
#include "PalMgr.h"


// talon: the key is read as two DWORDs; dtxmgr.h's DtxPalHeader has them
// talon: as m_Key[2]. This file does not need the rest of dtxmgr.h.
#define PALKEY(pHeader)		((DWORD*)(pHeader))


// 0x0041fb30
static BOOL pal_ComparePalettes(DWORD *pColors1, DWORD *pColors2)
{
	DWORD *pEnd;

	pEnd = pColors1 + PALMGR_NUMCOLORS;
	do
	{
		if(*pColors1 != *pColors2)
			return FALSE;

		++pColors1;
		++pColors2;
	} while(pColors1 < pEnd);

	return TRUE;
}


// 0x0041fb70
DtxPaletteMgr* pal_CreatePaletteMgr()
{
	DtxPaletteMgr *pMgr;
	DWORD i;

	pMgr = (DtxPaletteMgr*)dalloc(sizeof(DtxPaletteMgr));
	pMgr->m_nPalettes = 0;

	for(i=0; i < PALMGR_NUMBUCKETS; i++)
		dl_TieOff(&pMgr->m_Buckets[i]);

	return pMgr;
}


// 0x0041fbb0
void pal_DeletePaletteMgr(DtxPaletteMgr *pMgr)
{
	DWORD i;
	DLink *pCur, *pNext;

	if(!pMgr)
		return;

	for(i=0; i < PALMGR_NUMBUCKETS; i++)
	{
		pCur = pMgr->m_Buckets[i].m_pNext;
		while(pCur != &pMgr->m_Buckets[i])
		{
			pNext = pCur->m_pNext;
			dfree(pCur->m_pData);
			pCur = pNext;
		}
	}

	dfree(pMgr);
}


// 0x0041fc10
DtxSharedPalette* pal_FindOrAddPalette(DtxPaletteMgr *pMgr, struct DtxPalHeader_t *pHeader, DWORD *pColors)
{
	DWORD index;
	DLink *pBucket, *pCur;
	DtxSharedPalette *pPalette;

	if(!pMgr)
		return NULL;

	index = PALKEY(pHeader)[0] % PALMGR_NUMBUCKETS;
	pBucket = &pMgr->m_Buckets[index];

	// talon: the test before the loop is in the image (0x0041fc48), apart
	// talon: from the loop's own test (0x0041fc5c).
	if(pBucket->m_pNext != pBucket)
	{
		for(pCur=pBucket->m_pNext; pCur != pBucket; pCur=pCur->m_pNext)
		{
			pPalette = (DtxSharedPalette*)pCur->m_pData;

			if(pPalette->m_Key[0] == PALKEY(pHeader)[0] && pPalette->m_Key[1] == PALKEY(pHeader)[1] &&
				pal_ComparePalettes(pPalette->m_Colors, pColors))
			{
				return pPalette;
			}
		}
	}

	pPalette = (DtxSharedPalette*)dalloc(sizeof(DtxSharedPalette));
	memset(pPalette, 0, sizeof(DtxSharedPalette));
	memcpy(pPalette->m_Colors, pColors, sizeof(pPalette->m_Colors));
	pPalette->m_Key[0] = PALKEY(pHeader)[0];
	pPalette->m_Key[1] = PALKEY(pHeader)[1];

	pPalette->m_Link.m_pData = pPalette;
	dl_Insert(pBucket, &pPalette->m_Link);
	++pMgr->m_nPalettes;

	return pPalette;
}
