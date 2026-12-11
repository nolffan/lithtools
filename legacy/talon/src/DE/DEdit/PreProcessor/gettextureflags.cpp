// talon: gettextureflags.cpp: TProcessor.exe 0x00416410..0x00416860 (17 rows,
// talon: 1,104 bytes; progress/TProcessor_map.md). The name is the 2001
// talon: processor's (src/LT2/tools/PreProcessor/gettextureflags.cpp). Its
// talon: one function, GetTextureFlags (0x00416450), comes after the
// talon: COMDAT DeleteAndClearArray<CMoArray<TLightDef*> > (0x00416410).
// talon: The other COMDATs follow it: GDeleteAndRemoveElements (0x004165c0),
// talon: CMoArray<TLightDef*> (0x00416630..0x00416710), TInfo's scalar
// talon: deleting destructor and destructor (0x00416730, 0x00416760) and
// talon: FindTInfo (0x00416800, inline in gettextureinfo.h).

#include "PreWorld.h"
#include "PreSurface.h"
#include "Processing.h"
#include "gettextureinfo.h"
#include "gettextureflags.h"


// Applies the texture flags to the world's surfaces. Returns the number of
// surfaces it applied flags to.
// talon: 1998 has no ApplyTextureFlagsToWorld: the loop is in this
// talon: function, and there is one world (Processing calls it with the
// talon: main world). The flags go to CPreSurface+0xa4. FindTInfo is
// talon: defined after it, so it is not inline.
DWORD GetTextureFlags(CPreWorld *pWorld)
{
	CGLinkedList<TInfo*>	theList;
	DWORD					nFlagsGotten;
	GPOS					pos;
	CPreSurface				*pSurface;
	TInfo					*pInfo;

	if(GetTextureInfo(pWorld, theList) == 0)
	{
		DrawStatusText("** Couldn't find any textures.");
		DrawStatusText("** (Is project path set?)");
		return 0;
	}

	nFlagsGotten = 0;
	for(pos=pWorld->m_Surfaces; pos; )
	{
		pSurface = pWorld->m_Surfaces.GetNext(pos);

		// talon: `continue`, not an if block around the rest: the
		// talon: shipped loop is rotated (its test at the end, 0x0041650c).
		if(!pSurface->m_pTextureName)
			continue;

		pInfo = FindTInfo(theList, pSurface->m_pTextureName);
		if(pInfo)
		{
			pSurface->m_TextureFlags = pInfo->m_Flags;
			++nFlagsGotten;
		}
	}

	GDeleteAndRemoveElements(theList);
	DrawStatusText("Imported %d texture flags", nFlagsGotten);

	return nFlagsGotten;
}


// Find a TInfo in the list.
TInfo* FindTInfo(CGLinkedList<TInfo*> &theList, const char *pTextureName)
{
	GPOS pos;
	TInfo *pFlags;

	for(pos=theList; pos; )
	{
		pFlags = theList.GetNext(pos);

		if(CHelpers::UpperStrcmp(pTextureName, pFlags->m_pTextureName))
		{
			return pFlags;
		}
	}

	return NULL;
}
