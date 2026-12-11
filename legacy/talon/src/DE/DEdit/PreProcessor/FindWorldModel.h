//------------------------------------------------------------------
//
//	FILE	  : FindWorldModel.h
//
//	PURPOSE	  : Finds the brushes of the main world and the world
//              models of an edit region, and reads the surface
//              flags of a brush.
//
//------------------------------------------------------------------
// talon: what FindWorldModel.cpp (TProcessor.exe 0x00415210..0x00415b50)
// talon: gives to the other modules, as the 1998 image has it. The file
// talon: name is the 2001 processor's (FindWorldModel.h). The names are
// talon: the 2001 ones where the 1998 function does the same; else they
// talon: are ours (see each one).

#ifndef __FINDWORLDMODEL_H__
#define __FINDWORLDMODEL_H__

	#include <windows.h>
	#include "dynarray.h"


	class CEditRegion;
	class CEditBrush;
	class CBaseEditObj;
	class CPropList;


	// talon: the surface flags that GetBrushType (0x00415610) sets. The
	// talon: names are the 2001 ones (de_world.h and FindWorldModel.cpp).
	#ifndef SURF_SOLID
	#define SURF_SOLID				(1<<0)		// "Solid"
	#define SURF_NONEXISTENT		(1<<1)		// "Nonexistant"
	#define SURF_INVISIBLE			(1<<2)		// "Invisible"
	#define SURF_TRANSPARENT		(1<<3)		// "Translucent"
	#define SURF_SKY				(1<<4)		// "SkyPortal"
	#define SURF_BRIGHT				(1<<5)		// "FullyBright"
	#define SURF_FLATSHADE			(1<<6)		// "FlatShade"
	#define SURF_LIGHTMAP			(1<<7)		// "LightMap"
	#define SURF_NOSUBDIV			(1<<8)		// not "Subdivide"
	#define SURF_HULLMAKER			(1<<9)		// "HullMaker"
	#define SURF_ALWAYSLIGHTMAP		(1<<10)		// "AlwaysLightMap"
	#define SURF_DIRECTIONALLIGHT	(1<<11)		// "DirectionalLight"
	#define SURF_GOURAUDSHADE		(1<<12)		// "GouraudShade"
	#define SURF_PORTAL				(1<<13)		// "Portal"
	#define SURF_PANNINGSKY			(1<<15)		// "SkyPan"
	#endif

	// talon: the limit of GetDetailLevel (0x00415892).
	#define MAX_SURFACE_DETAIL_LEVEL	100


	// talon: a world model: an object with brushes under it. 0x14 bytes
	// talon: (new 0x14, 0x00415450). The 2001 class has the same name,
	// talon: but other fields. The field names are ours.
	class CWorldModelDef
	{
		public:

			// talon: 0x00415ac0: only m_Brushes' constructor.
									CWorldModelDef()	{}

			CBaseEditObj			*m_pObject;		// +0x00: the object
			DWORD					m_iObject;		// +0x04: its index in the region's m_Objects
			CMoArray<CEditBrush*>	m_Brushes;		// +0x08: the brushes under it
	};

	typedef char TALON_SIZE_CWorldModelDef[sizeof(CWorldModelDef) == 0x14 ? 1 : -1];


	// talon: 0x004155c0. Puts the brushes of the main world (the brushes
	// talon: that are not under an object) into brushes. DoProcessing
	// talon: calls it (0x00431c79). Name ours.
	void	GetMainWorldBrushes(CEditRegion *pRegion, CMoArray<CEditBrush*> &brushes);

	// talon: 0x004155e0. Makes a CWorldModelDef for each object that has a
	// talon: "Pos" property and brushes under it (0x00430d76).
	void	FindWorldModels(CEditRegion *pRegion, CMoArray<CWorldModelDef*> &worldModels);

	// talon: 0x00415520 and 0x00415590. GetBoolProp is also called by
	// talon: PreBrush (0x00420a69). The 2001 GetRealProp is static.
	DWORD	GetRealProp(CPropList *pList, char *pName, DWORD defaultValue);
	char	GetBoolProp(CPropList *pList, const char *pName);

	// talon: 0x00415610. The SURF_ flags of the brush, from its bool
	// talon: properties (0x00430a71, 0x00433902).
	DWORD	GetBrushType(CEditBrush *pBrush);

	// talon: 0x00415810 and 0x00415840: the "Effect" and "EffectParam"
	// talon: properties of the brush, as numbers. Nothing calls them.
	// talon: Names ours.
	DWORD	GetBrushEffect(CEditBrush *pBrush);
	DWORD	GetBrushEffectParam(CEditBrush *pBrush);

	// talon: 0x00415870. The "DetailLevel" property of the brush, not more
	// talon: than MAX_SURFACE_DETAIL_LEVEL (0x0042fb8c, 0x00430b54).
	DWORD	GetDetailLevel(CEditBrush *pBrush);


#endif  // __FINDWORLDMODEL_H__
