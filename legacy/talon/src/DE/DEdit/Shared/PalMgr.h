//------------------------------------------------------------------
//
//	FILE	  : PalMgr.h
//
//	PURPOSE	  : Keeps one copy of each DTX palette, so that the
//				textures with the same palette share it.
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x0041fb30..0x0041fd10 and the debug Processor.exe
// talon: dbg 0x00420f80.. (after node_ops.cpp's COMDAT copies, before
// talon: PreBrush). No assert and no string names the file or the
// talon: functions: the file name and the names are ours (the type names
// talon: and pal_FindOrAddPalette are dtxmgr.h's, also ours). The object is
// talon: between node_ops.cpp and PreBrush.cpp in both images, whose object
// talon: order is alphabetical, so its name sorts between them.
// talon:
// talon: gettextureinfo makes and frees the manager (0x00416ae3,
// talon: 0x00416b07; it keeps it in the global 0x00459bf0); dtx_Create
// talon: looks up each palette that it reads (0x0040ac79) and keeps the
// talon: result in the texture (+0x38).

#ifndef __PALMGR_H__
#define __PALMGR_H__

	#include "dlink.h"


	#define PALMGR_NUMBUCKETS	30		// talon: the hash is the first key DWORD mod 30 (0x0041fc37)
	#define PALMGR_NUMCOLORS	256		// talon: 0x400 bytes (0x0041fb3c)


	// talon: 0x418 bytes (dalloc 0x0041fc9b).
	struct DtxSharedPalette
	{
		DLink	m_Link;						// +0x00: m_pData is the palette itself
		DWORD	m_Unknown_0c;				// talon: +0x0c, 0 (memset); not known yet
		DWORD	m_Key[2];					// +0x10: DtxPalHeader's
		DWORD	m_Colors[PALMGR_NUMCOLORS];	// +0x18
	};

	// talon: 0x16c bytes (dalloc 0x0041fb74).
	struct DtxPaletteMgr
	{
		DLink	m_Buckets[PALMGR_NUMBUCKETS];	// +0x000
		DWORD	m_nPalettes;					// +0x168
	};


	// talon: the palette's header, in dtxmgr.h: two DWORDs, the key.
	struct DtxPalHeader_t;


	DtxPaletteMgr*		pal_CreatePaletteMgr();							// 0x0041fb70
	void				pal_DeletePaletteMgr(DtxPaletteMgr *pMgr);		// 0x0041fbb0

	// talon: 0x0041fc10. Returns the palette with the same key and colors,
	// talon: or adds a copy of them. NULL if there is no manager.
	DtxSharedPalette*	pal_FindOrAddPalette(DtxPaletteMgr *pMgr, struct DtxPalHeader_t *pHeader, DWORD *pColors);

#endif  // __PALMGR_H__
