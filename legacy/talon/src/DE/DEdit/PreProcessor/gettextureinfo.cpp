// talon: gettextureinfo.cpp: TProcessor.exe 0x00416860..0x00416f30 (the map
// talon: gives 0x00417010, but 0x00416f30 is LeafPortals.cpp's first
// talon: function). The name is the 2001 processor's
// talon: (src/LT2/tools/PreProcessor/gettextureinfo.cpp). ParseLightDefs
// talon: (0x00416860) and GetTextureInfo (0x00416ad0), then the COMDATs:
// talon: CMoArray<TLightDef*>::Insert (0x00416d60), the list's InsertBefore
// talon: and InsertAfter (0x00416e50, 0x00416e80) and TInfo's constructor
// talon: (0x00416ea0). The debug Processor.exe has an older copy
// talon: (dbg 0x0043d4f0..0x0043d6c0, at the end of the image).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PreWorld.h"
#include "PreSurface.h"
#include "Processing.h"
#include "basetypes_de.h"
#include "streamsim.h"
#include "dtxmgr.h"
#include "gettextureinfo.h"


// talon: Shared\conparse.cpp (0x0040a880..0x0040aa40).
int cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs);

// talon: the palette list that dtx_Create shares the palettes in
// talon: (0x0041fb70 makes it, 0x0041fbb0 frees it). The names are ours.
DtxPaletteMgr*	pal_CreatePaletteMgr();
void			pal_DeletePaletteMgr(DtxPaletteMgr *pMgr);


// talon: 0x00459bf0. Name ours.
DtxPaletteMgr *g_pPaletteMgr = NULL;


// Reads the texture lights in a LIGHTDEFS section, one command each:
//   <type> <u> <v> <radius> [<inner r g b>] [<outer r g b>]
// where type is center, dirlight or anything else for an omni light.
// talon: the name is the 2001 one (ours there too).
// talon: near, 624/624 bytes: only the frame differs. The shipped code has
// talon: args at esp+0x14, argBuffer at +0x8c, then nArgs, pCurPos and
// talon: pDef (+0x9ec..+0x9f4); ours puts argBuffer after the three
// talon: (+0x98). The declaration order, the names, a 2D argBuffer, a
// talon: nested block for the scalars and pDefs used in place of pCurPos
// talon: do not move it. A 4-aligned argBuffer (in a struct) moves it
// talon: before the scalars, but not to the shipped places.
static void ParseLightDefs(TInfo *pInfo, char *pDefs)
{
	char		*pCurPos;
	char		*args[PARSE_MAXARGS];
	char		argBuffer[PARSE_MAXARGS*PARSE_MAXARGLEN];
	int			nArgs;
	int			bMore;
	TLightDef	*pDef;

	pCurPos = pDefs;
	do
	{
		bMore = cp_Parse(pCurPos, &pCurPos, argBuffer, args, &nArgs);
		if(nArgs >= 4)
		{
			pDef = new TLightDef;

			pDef->m_bCentered = stricmp(args[0], "center") == 0;
			if(pDef->m_bCentered)
				pDef->m_bDirectional = FALSE;
			else
				pDef->m_bDirectional = stricmp(args[0], "dirlight") == 0;

			pDef->m_UOffset = atof(args[1]);
			pDef->m_VOffset = atof(args[2]);
			pDef->m_Radius = atof(args[3]);

			if(nArgs >= 7)
			{
				pDef->m_InnerColor.x = atof(args[4]);
				pDef->m_InnerColor.y = atof(args[5]);
				pDef->m_InnerColor.z = atof(args[6]);
			}

			if(nArgs >= 10)
			{
				pDef->m_OuterColor.x = atof(args[7]);
				pDef->m_OuterColor.y = atof(args[8]);
				pDef->m_OuterColor.z = atof(args[9]);
			}

			pInfo->m_LightDefs.Append(pDef);
		}
	}
	while(bMore);
}


// Builds the list of TInfos for the world's textures. Returns the number
// of surfaces that have one.
// talon: the 1998 function makes the palette list for dtx_Create, and
// talon: frees it at the end.
DWORD GetTextureInfo(CPreWorld *pWorld, CGLinkedList<TInfo*> &theList)
{
	GPOS			pos;
	CPreSurface		*pSurface;
	DWORD			nFlagsGotten;
	TInfo			*pFlags;
	char			fileName[256];
	DStream			*pStream;
	TextureData		*pData;
	DtxSection		*pSection;

	nFlagsGotten = 0;

	g_pPaletteMgr = pal_CreatePaletteMgr();

	for(pos=pWorld->m_Surfaces; pos; )
	{
		pSurface = pWorld->m_Surfaces.GetNext(pos);

		if(!pSurface->m_pTextureName)
			continue;

		pFlags = FindTInfo(theList, pSurface->m_pTextureName);
		if(pFlags)
		{
			++nFlagsGotten;
		}
		else
		{
			sprintf(fileName, "%s\\%s", g_pGlobs->m_ProjectDir, pSurface->m_pTextureName);

			pStream = streamsim_Open(fileName, "rb");
			if(pStream)
			{
				if(dtx_Create(pStream, g_pPaletteMgr, &pData, TRUE) == DE_OK)
				{
					pFlags = new TInfo;
					pFlags->m_Width = pData->m_Header.m_BaseWidth;
					pFlags->m_Height = pData->m_Header.m_BaseHeight;
					pFlags->m_pTextureName = (char*)pSurface->m_pTextureName;
					pFlags->m_Flags = (WORD)pData->m_Header.m_UserFlags;
					theList.Append(pFlags);

					if(pSection = dtx_FindSection(pData, "LIGHTDEFS"))
						ParseLightDefs(pFlags, pSection->m_Data);

					++nFlagsGotten;
					dtx_Destroy(pData);
				}

				streamsim_Close(pStream);
			}
		}
	}

	pal_DeletePaletteMgr(g_pPaletteMgr);
	g_pPaletteMgr = NULL;

	return nFlagsGotten;
}
