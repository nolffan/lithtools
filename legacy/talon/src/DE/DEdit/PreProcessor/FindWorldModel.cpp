//------------------------------------------------------------------
//
//	FILE	  : FindWorldModel.cpp
//
//	PURPOSE	  : Finds the brushes of the main world and the world
//              models, and reads the surface flags of the brushes.
//
//------------------------------------------------------------------
// talon: FindWorldModel.cpp: TProcessor.exe 0x00415210..0x00415b50,
// talon: written from the image. The debug Processor.exe of os_ltdev
// talon: (1998-05-01) has the same module at dbg 0x00418ca0..0x004196d0,
// talon: compiled by the same Intel compiler, with asserts: its assert names
// talon: "F:\Proj\DE\DEdit\PreProcessor\FindWorldModel.cpp" (line 72, dbg
// talon: 0x00419034). The names are the 2001 processor's
// talon: (src/LT2/tools/PreProcessor/FindWorldModel.cpp) where the function
// talon: does the same.
// talon:
// talon: The functions after 0x00415b50 are not this module's: the Math
// talon: class (GameMath.cpp, 0x00415b50..0x00415de0) and two matrix
// talon: functions (GeomRoutines.cpp, 0x00415de0..0x00416410). See those files.

#include <windows.h>
#include "stdlithdefs.h"
#include "EditRegion.h"
#include "EditBrush.h"
#include "EditObjects.h"
#include "PropList.h"
#include "FindWorldModel.h"


// talon: 0x00415210. Name the 2001 one.
static void RecurseAndAddMainBrushes(CWorldNode *pNode, CMoArray<CEditBrush*> &brushes)
{
	GPOS pos;

	if(pNode->GetType() == Node_Brush)
	{
		if(!(GetBrushType(pNode->AsBrush()) & SURF_NONEXISTENT))
			brushes.Append(pNode->AsBrush());
	}
	else if(pNode->GetType() == Node_Object)
	{
		return;
	}

	// Go into children.
	for(pos=pNode->m_Children; pos; )
		RecurseAndAddMainBrushes(pNode->m_Children.GetNext(pos), brushes);
}


// talon: 0x004152b0. Name the 2001 one. Portals and hull makers do not go
// talon: into a world model (the mask 0x2202, 0x004152ce).
static void GatherWorldModelBrushes(CWorldNode *pNode, CMoArray<CEditBrush*> &brushes)
{
	GPOS pos;

	if(pNode->GetType() == Node_Brush)
	{
		if(!(GetBrushType(pNode->AsBrush()) & (SURF_NONEXISTENT|SURF_PORTAL|SURF_HULLMAKER)))
			brushes.Append(pNode->AsBrush());
	}

	for(pos=pNode->m_Children; pos; )
		GatherWorldModelBrushes(pNode->m_Children.GetNext(pos), brushes);
}


// talon: 0x00415340. Name the 2001 one.
static void RecurseAndAddWorldModels(
	CEditRegion *pRegion,
	CWorldNode *pNode,
	CMoArray<CWorldModelDef*> &worldModels)
{
	CWorldModelDef *pDef;
	CBaseEditObj *pObj;
	CMoArray<CEditBrush*> brushes;

	if(pNode->GetType() == Node_Object)
	{
		pObj = pNode->AsObject();
		if(pNode->m_PropList.GetProp("Pos"))
		{
			GatherWorldModelBrushes(pNode, brushes);
			if(brushes > 0)
			{
				// Make a WorldModel out of the brushes.
				pDef = new CWorldModelDef;
				pDef->m_pObject = pObj;
				pDef->m_Brushes.CopyArray(brushes);
				pDef->m_iObject = pRegion->m_Objects.FindElement(pObj);
				ASSERT(pDef->m_iObject != BAD_INDEX);

				worldModels.Append(pDef);
				brushes.SetSize(0);
			}
		}
	}
	else
	{
		// Recurse into children.
		for(GPOS pos=pNode->m_Children; pos; )
			RecurseAndAddWorldModels(pRegion, pNode->m_Children.GetNext(pos), worldModels);
	}
}


DWORD GetRealProp(CPropList *pList, char *pName, DWORD defaultValue)
{
	CBaseProp	*pProp;

	pProp = pList->GetProp(pName);
	if(!pProp)
		return defaultValue;

	if(pProp->m_Type == PT_LONGINT || pProp->m_Type == PT_REAL)
	{
		return (DWORD)((CRealProp*)pProp)->m_Value;
	}
	else
	{
		return defaultValue;
	}
}


char GetBoolProp(CPropList *pList, const char *pName)
{
	CBoolProp *pProp;

	if(pProp = (CBoolProp*)pList->GetMatchingProp(pName, PT_BOOL))
		return pProp->m_Value;

	return false;
}


void GetMainWorldBrushes(CEditRegion *pRegion, CMoArray<CEditBrush*> &brushes)
{
	RecurseAndAddMainBrushes(&pRegion->m_RootNode, brushes);
}


void FindWorldModels(CEditRegion *pRegion, CMoArray<CWorldModelDef*> &worldModels)
{
	RecurseAndAddWorldModels(pRegion, &pRegion->m_RootNode, worldModels);
}


DWORD GetBrushType(CEditBrush *pBrush)
{
	CPropList *pList;
	DWORD brushType;

	pList = &pBrush->m_PropList;

	brushType = 0;
	if(GetBoolProp(pList, "Solid"))
		brushType |= SURF_SOLID;

	if(GetBoolProp(pList, "Nonexistant"))
		brushType |= SURF_NONEXISTENT;

	if(GetBoolProp(pList, "Invisible"))
		brushType |= SURF_INVISIBLE;

	if(GetBoolProp(pList, "Translucent"))
		brushType |= SURF_TRANSPARENT;

	if(GetBoolProp(pList, "SkyPortal"))
		brushType |= SURF_SKY;

	if(GetBoolProp(pList, "FullyBright"))
		brushType |= SURF_BRIGHT;

	if(GetBoolProp(pList, "FlatShade"))
		brushType |= SURF_FLATSHADE;

	if(GetBoolProp(pList, "GouraudShade"))
		brushType |= SURF_GOURAUDSHADE;

	if(GetBoolProp(pList, "LightMap"))
		brushType |= SURF_LIGHTMAP;

	if(!GetBoolProp(pList, "Subdivide"))
		brushType |= SURF_NOSUBDIV;

	if(GetBoolProp(pList, "HullMaker"))
		brushType |= SURF_HULLMAKER;

	if(GetBoolProp(pList, "AlwaysLightMap"))
		brushType |= SURF_ALWAYSLIGHTMAP;

	if(GetBoolProp(pList, "DirectionalLight"))
		brushType |= SURF_DIRECTIONALLIGHT;

	if(GetBoolProp(pList, "Portal"))
		brushType |= SURF_PORTAL;

	if(GetBoolProp(pList, "SkyPan"))
		brushType |= SURF_PANNINGSKY;

	// talon: a portal is only for the processor: it makes hulls and is not
	// talon: drawn or subdivided.
	if(brushType & SURF_PORTAL)
		brushType = SURF_PORTAL | SURF_HULLMAKER | SURF_INVISIBLE;

	return brushType;
}


DWORD GetBrushEffect(CEditBrush *pBrush)
{
	return GetRealProp(&pBrush->m_PropList, "Effect", 0);
}


DWORD GetBrushEffectParam(CEditBrush *pBrush)
{
	return GetRealProp(&pBrush->m_PropList, "EffectParam", 0);
}


DWORD GetDetailLevel(CEditBrush *pBrush)
{
	DWORD	val = GetRealProp(&pBrush->m_PropList, "DetailLevel", 0);

	if(val > MAX_SURFACE_DETAIL_LEVEL)
		val = MAX_SURFACE_DETAIL_LEVEL;

	return val;
}
