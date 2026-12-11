//------------------------------------------------------------------
//
//	FILE	  : dtxmgr.h
//
//	PURPOSE	  : The DTX texture: its structures and the functions
//				that load, save and free it.
//
//------------------------------------------------------------------
// talon: the 1998 DTX code as TProcessor.exe (1998-05-31) has it (dtxmgr.cpp,
// talon: 0x0040aa40..0x0040b3a0). No 1998 source: written from the image,
// talon: with the 2001 dtxmgr (src/LT2/tools/sharedNOLF/engine) as the guide
// talon: to names. A 1998 texture has 8-bit pixels with a palette of 256
// talon: colours, and can have a 4-bit alpha mask for each mipmap. The
// talon: names that the 2001 code does not give are ours (the comments say
// talon: so).

#ifndef __DTXMGR_H__
#define __DTXMGR_H__

	#include "de_codes.h"
	#include "stdlithdefs.h"
	#include "streamsim.h"


	#define CURRENT_DTX_VERSION		-2		// 0x0040ab16, 0x0040ac2e
	#define MAX_DTX_MIPMAPS			15		// talon: 0x0040ac47; name ours

	// m_IFlags.
	#define DTX_ALPHAMASKS			(1<<1)	// talon: name ours: a 4-bit alpha mask follows the pixels (0x0040aca3)
	#define DTX_MIPSALLOCED			(1<<2)	// The mipmaps are dalloc'd one by one (0x0040b055)
	#define DTX_SECTIONSFIXED		(1<<3)	// 0x0040ab07
	#define DTX_ALPHAMASKSALLOCED	(1<<4)	// talon: name ours (0x0040b08f)


	// talon: the 1998 stream (DStream, a C structure of function
	// talon: pointers) is in streamsim.h.


	// talon: the palette that dtx_Create reads (0x408 bytes): two DWORDs,
	// talon: then 256 colours. 0x0041fc10 keeps one copy of each palette
	// talon: (a hash of 30 lists on the first DWORD). Names ours.
	typedef struct DtxPalHeader_t
	{
		DWORD	m_Key[2];			// talon: compared by 0x0041fc10
	} DtxPalHeader;

	typedef struct DtxPalette_t
	{
		DtxPalHeader	m_Header;		// +0x000
		DWORD			m_Colors[256];	// +0x008
	} DtxPalette;

	struct DtxPaletteMgr;		// talon: name ours (the global at 0x00459bf0)
	struct DtxSharedPalette;	// talon: name ours (0x418 bytes)

	// talon: 0x0041fc10. Name ours.
	DtxSharedPalette* pal_FindOrAddPalette(DtxPaletteMgr *pMgr, DtxPalHeader *pHeader, DWORD *pColors);


	typedef struct DtxHeader_t
	{
		DWORD	m_ResType;			// +0x00: 0 is a DTX
		int		m_Version;			// +0x04: CURRENT_DTX_VERSION
		WORD	m_BaseWidth;		// +0x08
		WORD	m_BaseHeight;		// +0x0a
		WORD	m_nMipmaps;			// +0x0c
		WORD	m_nSections;		// +0x0e
		DWORD	m_IFlags;			// +0x10: DTX_ flags
		DWORD	m_UserFlags;		// +0x14: gettextureinfo reads it (0x00416c6f)
		DWORD	m_Extra[3];			// +0x18
	} DtxHeader;

	typedef struct SectionHeader_t
	{
		char	m_Type[15];			// +0x00
		char	m_Name[10];			// +0x0f
		DWORD	m_DataLen;			// +0x1c
	} SectionHeader;

	typedef struct DtxSection_t
	{
		SectionHeader		m_Header;	// +0x00
		struct DtxSection_t	*m_pNext;	// +0x20
		char				m_Data[1];	// +0x24
	} DtxSection;

	typedef struct TextureMipData_t
	{
		DWORD	m_Width;			// +0x00
		DWORD	m_Height;			// +0x04
		DWORD	m_Pitch;			// +0x08
		BYTE	*m_Data;			// +0x0c
		BYTE	*m_AlphaData;		// +0x10: talon: name ours
	} TextureMipData;

	typedef struct TextureData_t
	{
		DWORD				m_Unknown_00;	// talon: +0x00, 0 in dtx_Alloc; not known yet
		DtxHeader			m_Header;		// +0x04
		void				*m_pLinkNext;	// talon: +0x28: the DLink (dlink.h) of 2001's TextureData,
		void				*m_pLinkPrev;	// talon: +0x2c: not set here
		void				*m_pLinkData;	// talon: +0x30: the texture (dtx_Alloc)
		DWORD				m_AllocSize;	// +0x34
		DtxSharedPalette	*m_pPalette;	// +0x38: talon: name ours
		DtxSection			*m_pSections;	// +0x3c
		void				*m_pSharedTexture;	// +0x40: 0 in dtx_Create
		DWORD				m_Unknown_44;	// talon: +0x44, not known yet
		TextureMipData		m_Mips[1];		// +0x48: m_nMipmaps of them, then the pixels and the alpha masks
	} TextureData;


	// talon: the image's order. All are cdecl.
	TextureData*	dtx_Alloc(DWORD baseWidth, DWORD baseHeight, DWORD bAlphaMasks, DWORD nMipmaps,
		DWORD *pAllocSize, DWORD *pTextureDataSize, DWORD *pAlphaDataSize);	// 0x0040aa40
	DRESULT			dtx_Create(DStream *pStream, DtxPaletteMgr *pPalMgr, TextureData **ppOut, DWORD bLoadSections);	// 0x0040abf0 (gettextureinfo 0x00416be7)
	void			dtx_Destroy(TextureData *pData);										// 0x0040b040
	DRESULT			dtx_Save(TextureData *pData, DtxPalette *pPalette, DStream *pStream);	// 0x0040b100 (no caller)
	DtxSection*		dtx_FindSection(TextureData *pData, char *pSectionType);				// 0x0040b300
	DRESULT			dtx_RemoveSection(TextureData *pData, DtxSection *pSection);			// 0x0040b360 (no caller)

#endif  // __DTXMGR_H__
