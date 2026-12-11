//------------------------------------------------------------------
//
//	FILE	  : dtxmgr.cpp
//
//	PURPOSE	  : Loads, saves and frees DTX textures.
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x0040aa40..0x0040b3a0 (the map had 0x0040a9b0:
// talon: that is conparse's cp_Parse). No 1998 source: written from the
// talon: image, with the 2001 dtxmgr.cpp (src/LT2/tools/sharedNOLF/engine)
// talon: as the guide. See dtxmgr.h.

#include "dtxmgr.h"


// talon: the dsys interface (Processing.cpp, 0x0042f070 and 0x0042f080) and
// talon: the error globals: .data 0x004550e0 (9) and 0x004550e4 (the
// talon: format "DE ERROR: %s returned %s (%s)", .data1 0x0045e110). The
// talon: names are the 2001 ones (bdefs.h).
void dsi_PrintToConsole(char *pMsg, ...);
void dsi_OnReturnError(int err);

extern int g_DebugLevel;
extern char *g_ReturnErrString;

#define RETURN_ERROR(debugLevel, fnName, err) \
{ \
	dsi_OnReturnError(err);\
	if(g_DebugLevel >= debugLevel)\
	{\
		dsi_PrintToConsole(g_ReturnErrString, #fnName, #err, " "); \
	}\
	return (err); \
}


// 0x0040aa40
TextureData* dtx_Alloc(DWORD baseWidth, DWORD baseHeight, DWORD bAlphaMasks, DWORD nMipmaps,
	DWORD *pAllocSize, DWORD *pTextureDataSize, DWORD *pAlphaDataSize)
{
	TextureData *pRet;
	TextureMipData *pMip;
	DWORD i, size, width, height, allocSize;
	DWORD textureDataSize, alphaDataSize;
	BYTE *pOutData, *pOutAlpha;

	alphaDataSize = 0;
	textureDataSize = 0;
	width = baseWidth;
	height = baseHeight;
	for(i=0; i < nMipmaps; i++)
	{
		size = width * height;
		textureDataSize += size;
		if(bAlphaMasks)
		{
			if(size > 1)
				size >>= 1;
			alphaDataSize += size;
		}

		width >>= 1;
		height >>= 1;
	}

	allocSize = sizeof(TextureData) + (nMipmaps-1)*sizeof(TextureMipData) + textureDataSize + alphaDataSize;
	pRet = (TextureData*)dalloc(allocSize);
	if(!pRet)
		return NULL;

	pRet->m_AllocSize = allocSize;
	pRet->m_pLinkData = pRet;
	pRet->m_Unknown_00 = 0;
	pRet->m_Header.m_nMipmaps = (WORD)nMipmaps;
	pRet->m_Header.m_IFlags = DTX_SECTIONSFIXED;
	pRet->m_Header.m_UserFlags = 0;
	pRet->m_Header.m_BaseWidth = (WORD)baseWidth;
	pRet->m_Header.m_BaseHeight = (WORD)baseHeight;
	pRet->m_Header.m_Version = CURRENT_DTX_VERSION;
	pRet->m_pSections = NULL;
	pRet->m_Header.m_nSections = 0;
	pRet->m_Header.m_Extra[2] = 0;
	pRet->m_Header.m_Extra[1] = 0;
	pRet->m_Header.m_Extra[0] = 0;

	// Setup the mipmap structures.
	pOutData = (BYTE*)&pRet->m_Mips[nMipmaps];
	pOutAlpha = bAlphaMasks ? pOutData + textureDataSize : NULL;
	width = baseWidth;
	height = baseHeight;
	for(i=0; i < nMipmaps; i++)
	{
		pMip = &pRet->m_Mips[i];

		size = width * height;
		pMip->m_Width = width;
		pMip->m_Height = height;
		pMip->m_Pitch = width;
		pMip->m_Data = pOutData;
		pOutData += size;
		pMip->m_AlphaData = pOutAlpha;
		if(bAlphaMasks)
		{
			if(size > 1)
				size >>= 1;
			pOutAlpha += size;
		}

		width >>= 1;
		height >>= 1;
	}

	if(pAllocSize) *pAllocSize = allocSize;
	if(pTextureDataSize) *pTextureDataSize = textureDataSize;
	if(pAlphaDataSize) *pAlphaDataSize = alphaDataSize;

	return pRet;
}


// 0x0040abf0. talon: near (the same instructions less one fill, two
// talon: register and order differences): the shipped code puts
// talon: &palHeader in %edi at the start (0x0040ac18) and forms
// talon: pSection->m_Data after the copy of the section header
// talon: (0x0040ae07); ours forms both where it uses them. One DtxPalette
// talon: local, or memcpy for the section header, changes nothing.
DRESULT dtx_Create(DStream *pStream, DtxPaletteMgr *pPalMgr, TextureData **ppOut, DWORD bLoadSections)
{
	DtxHeader hdr;
	DtxPalHeader palHeader;
	DWORD palColors[256];
	DtxSharedPalette *pPalette;
	TextureData *pRet;
	DWORD i, allocSize, textureDataSize, alphaDataSize;
	SectionHeader sectionHeader;
	DtxSection *pSection;
	BYTE *pData;

	pStream->Read(pStream, &hdr, sizeof(hdr));
	if(hdr.m_ResType != 0)
		RETURN_ERROR(1, dtx_Create, DE_INVALIDDATA);

	// Correct version and valid data?
	if(hdr.m_Version != CURRENT_DTX_VERSION)
		RETURN_ERROR(1, dtx_Create, DE_INVALIDVERSION);

	if(hdr.m_nMipmaps == 0 || hdr.m_nMipmaps > MAX_DTX_MIPMAPS)
		RETURN_ERROR(1, dtx_Create, DE_INVALIDDATA);

	// The palette.
	// talon: one read fills the header and the colours after it.
	pStream->Read(pStream, &palHeader, sizeof(DtxPalette));
	pPalette = pal_FindOrAddPalette(pPalMgr, &palHeader, palColors);
	if(!pPalette)
		RETURN_ERROR(1, dtx_Create, DE_MISSINGPALETTE);

	// Allocate it.
	pRet = dtx_Alloc(hdr.m_BaseWidth, hdr.m_BaseHeight, hdr.m_IFlags & DTX_ALPHAMASKS, hdr.m_nMipmaps,
		&allocSize, &textureDataSize, &alphaDataSize);
	if(!pRet)
		RETURN_ERROR(1, dtx_Create, DE_OUTOFMEMORY);

	pRet->m_pPalette = pPalette;
	pRet->m_pSharedTexture = NULL;
	memcpy(&pRet->m_Header, &hdr, sizeof(DtxHeader));

	// Read in the pixels, then the alpha masks.
	pData = (BYTE*)&pRet->m_Mips[hdr.m_nMipmaps];
	pStream->Read(pStream, pData, textureDataSize);
	if(hdr.m_IFlags & DTX_ALPHAMASKS)
	{
		pStream->Read(pStream, (hdr.m_IFlags & DTX_ALPHAMASKS) ? pData + textureDataSize : NULL, alphaDataSize);
	}

	// Read in the sections?
	if(hdr.m_IFlags & DTX_SECTIONSFIXED)
	{
		if(bLoadSections)
		{
			for(i=0; i < hdr.m_nSections; i++)
			{
				pStream->Read(pStream, &sectionHeader, sizeof(sectionHeader));
				pSection = (DtxSection*)dalloc((sizeof(DtxSection)-1) + sectionHeader.m_DataLen);
				pSection->m_Header = sectionHeader;
				pStream->Read(pStream, pSection->m_Data, sectionHeader.m_DataLen);
				pSection->m_pNext = pRet->m_pSections;
				pRet->m_pSections = pSection;
			}
		}
	}
	else
	{
		// Fix it...
		pRet->m_Header.m_IFlags |= DTX_SECTIONSFIXED;
		pRet->m_Header.m_nSections = 0;
	}

	// Check the error status.
	if(pStream->ErrorStatus(pStream) == DE_ERROR)
	{
		dtx_Destroy(pRet);
		RETURN_ERROR(1, dtx_Create, DE_INVALIDDATA);
	}

	*ppOut = pRet;
	return DE_OK;
}


// 0x0040b040
void dtx_Destroy(TextureData *pData)
{
	DWORD i;
	DtxSection *pCur, *pNext;

	if(pData)
	{
		if(pData->m_Header.m_IFlags & DTX_MIPSALLOCED)
		{
			for(i=0; i < pData->m_Header.m_nMipmaps; i++)
			{
				if(pData->m_Mips[i].m_Data)
					dfree(pData->m_Mips[i].m_Data);
			}
		}

		if(pData->m_Header.m_IFlags & DTX_ALPHAMASKSALLOCED)
		{
			for(i=0; i < pData->m_Header.m_nMipmaps; i++)
			{
				if(pData->m_Mips[i].m_AlphaData)
					dfree(pData->m_Mips[i].m_AlphaData);
			}
		}

		// Free the sections.
		pCur = pData->m_pSections;
		while(pCur)
		{
			pNext = pCur->m_pNext;
			dfree(pCur);
			pCur = pNext;
		}

		dfree(pData);
	}
}


// 0x0040b100 (no caller). talon: the function table has it inside the
// talon: 0x0040b040 row; its bytes are the shipped ones.
DRESULT dtx_Save(TextureData *pData, DtxPalette *pPalette, DStream *pStream)
{
	DtxHeader hdr;
	DtxSection *pSection;
	DWORD i, width, height, size, maskSize;

	// Count the sections.
	pData->m_Header.m_nSections = 0;
	for(pSection=pData->m_pSections; pSection; pSection=pSection->m_pNext)
		pData->m_Header.m_nSections++;

	pData->m_Header.m_ResType = 0;
	memcpy(&hdr, &pData->m_Header, sizeof(hdr));
	hdr.m_IFlags &= ~(DTX_MIPSALLOCED | DTX_ALPHAMASKSALLOCED);

	pStream->Write(pStream, &hdr, sizeof(hdr));
	pStream->Write(pStream, pPalette, sizeof(DtxPalette));

	width = pData->m_Header.m_BaseWidth;
	height = pData->m_Header.m_BaseHeight;
	for(i=0; i < pData->m_Header.m_nMipmaps; i++)
	{
		pStream->Write(pStream, pData->m_Mips[i].m_Data, width * height);
		width >>= 1;
		height >>= 1;
	}

	if(pData->m_Header.m_IFlags & DTX_ALPHAMASKS)
	{
		width = pData->m_Header.m_BaseWidth;
		height = pData->m_Header.m_BaseHeight;
		for(i=0; i < pData->m_Header.m_nMipmaps; i++)
		{
			size = width * height;
			maskSize = size;
			if(size > 1)
				maskSize = size >> 1;
			pStream->Write(pStream, pData->m_Mips[i].m_AlphaData, maskSize);
			width >>= 1;
			height >>= 1;
		}
	}

	for(pSection=pData->m_pSections; pSection; pSection=pSection->m_pNext)
	{
		pStream->Write(pStream, &pSection->m_Header, sizeof(pSection->m_Header));
		pStream->Write(pStream, pSection->m_Data, pSection->m_Header.m_DataLen);
	}

	if(pStream->ErrorStatus(pStream) == DE_ERROR)
		RETURN_ERROR(1, dtx_Save, DE_ERROR);

	return DE_OK;
}


// 0x0040b300
DtxSection* dtx_FindSection(TextureData *pData, char *pSectionType)
{
	DtxSection *pCur;

	for(pCur=pData->m_pSections; pCur; pCur=pCur->m_pNext)
	{
		if(strcmp(pCur->m_Header.m_Type, pSectionType) == 0)
		{
			return pCur;
		}
	}

	return NULL;
}


// 0x0040b360 (no caller)
DRESULT dtx_RemoveSection(TextureData *pData, DtxSection *pSection)
{
	DtxSection **ppPrev, *pCur;

	ppPrev = &pData->m_pSections;
	for(pCur=pData->m_pSections; pCur; pCur=pCur->m_pNext)
	{
		if(pCur == pSection)
		{
			*ppPrev = pCur->m_pNext;
			dfree(pSection);
			return DE_OK;
		}

		ppPrev = &pCur->m_pNext;
	}

	return DE_ERROR;
}
