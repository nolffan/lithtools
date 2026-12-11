// talon: RaySelecter.cpp: TProcessor.exe 0x004334c0..0x00433d90
// talon: (progress/TProcessor_map.md). The name is the 2001 processor's file
// talon: that has ReplaceTextures (src/LT2/tools/PreProcessorNOLF/
// talon: RaySelecter.cpp); in 1998 the file has only the texture
// talon: replacement (the ray selection is not in TProcessor.exe). Written
// talon: from the image, with the 2001 code as the guide to statements and
// talon: names. The debug twin follows PropList (dbg 0x00438700).
// talon:
// talon: After the module's own functions come the COMDAT copies that it
// talon: emits first: DeleteAndClearArray<CMoArray<CTempSurface*> >
// talon: (0x00433b60), then CMoArray<CTempSurface*>'s Init (0x00433ba0),
// talon: Insert (0x00433bd0), SetSize (0x00433cc0), _InitArray
// talon: (0x00433d30), _DeleteAndDestroyArray (0x00433d50) and
// talon: _AllocateTArray (0x00433d70). 0x00433d90..0x004342e0 is another
// talon: module (streamsim.cpp).
// talon:
// talon: Differences from 2001: the planes are compared with double
// talon: constants (0.01 at 0x004612a0, -0.1 at 0x00461298); the world
// talon: models are the main world's m_WorldModels, and
// talon: ReplaceTexturesInWorld recurses into them; there is no test for
// talon: "textures\invisible.dtx".

#include <windows.h>
#include <string.h>
#include <math.h>
#include "stdlithdefs.h"
#include "basetypes_de.h"		// talon: VEC_SUB, VEC_CROSS, VEC_DOT (the 1998 forms)
#include "EditRegion.h"
#include "EditBrush.h"
#include "EditPoly.h"
#include "PreWorld.h"
#include "PrePoly.h"
#include "PrePlane.h"
#include "PreSurface.h"
#include "FindWorldModel.h"


// talon: 0x38 bytes (new 0x38, 0x00433a47).
class CTempSurface
{
	public:

		CEditBrush	*m_pBrush;		// +0x00
		CEditPoly	*m_pPoly;		// +0x04
		CPrePlane	m_Plane;		// +0x08
};


// 0x004334c0.
// talon: near. The shipped frame is 0x84 bytes and ours is 0x9c; the
// talon: shipped code keeps the counter in esi and the vertex pointer in
// talon: ebp, ours the opposite. The cause is not known.
BOOL IsPolyInsideSurface(CTempSurface *pSurface, CPrePoly *pPoly)
{
	DWORD i, j;
	CEditPoly *pEditPoly;
	CPrePlane edgePlane;
	PVector vTemp;
	PVertex testPt;

	pEditPoly = pSurface->m_pPoly;
	for(i=0; i < pEditPoly->NumVerts(); i++)
	{
		VEC_SUB(vTemp, pEditPoly->NextPt(i), pEditPoly->Pt(i));
		VEC_CROSS(edgePlane.m_Normal, vTemp, pEditPoly->Normal());
		edgePlane.m_Normal.Norm();
		edgePlane.m_Dist = VEC_DOT(edgePlane.m_Normal, pEditPoly->Pt(i));

		for(j=0; j < pPoly->NumVerts(); j++)
		{
			testPt = *(PVertex*)&pPoly->Pt(j);

			if(edgePlane.DistTo(testPt) < -0.1)
			{
				return FALSE;
			}
		}
	}

	return TRUE;
}


// 0x004336e0.
BOOL MatchSurface(CTempSurface *pSurface, CPrePoly *pPoly)
{
	CPrePlane *pPlane, diffPlane;

	pPlane = pPoly->m_pSurface->m_pPlane;

	// Are the planes the same?
	diffPlane.m_Normal.x = (PReal)fabs(pPlane->m_Normal.x - pSurface->m_Plane.m_Normal.x);
	diffPlane.m_Normal.y = (PReal)fabs(pPlane->m_Normal.y - pSurface->m_Plane.m_Normal.y);
	diffPlane.m_Normal.z = (PReal)fabs(pPlane->m_Normal.z - pSurface->m_Plane.m_Normal.z);
	diffPlane.m_Dist = (PReal)fabs(pPlane->m_Dist - pSurface->m_Plane.m_Dist);

	if(diffPlane.m_Normal.x < 0.01 && diffPlane.m_Normal.y < 0.01 &&
		diffPlane.m_Normal.z < 0.01 && diffPlane.m_Dist < 0.01)
	{
		return IsPolyInsideSurface(pSurface, pPoly);
	}
	else
	{
		return FALSE;
	}
}


// 0x00433790.
CTempSurface* MatchSurface(CMoArray<CTempSurface*> &surfaces, CPrePoly *pPoly)
{
	DWORD i;

	for(i=0; i < surfaces.GetSize(); i++)
	{
		if(MatchSurface(surfaces[i], pPoly))
			return surfaces[i];
	}

	return NULL;
}


// 0x004337f0.
int ReplaceTexturesInWorld(CMoArray<CTempSurface*> &surfaces, CPreWorld *pWorld)
{
	int nReplaced;
	DWORD i;
	GPOS pos;
	CPrePoly *pPoly;
	CTempSurface *pTempSurface;


	nReplaced = 0;

	// Go thru each poly in the world.
	for(pos=pWorld->m_Polies; pos; )
	{
		pPoly = pWorld->m_Polies.GetNext(pos);
		pTempSurface = MatchSurface(surfaces, pPoly);
		if(pTempSurface)
		{
			if(strcmp(pTempSurface->m_pPoly->m_pTextureName, pPoly->m_pSurface->m_pTextureName) != 0 ||
				pTempSurface->m_pPoly->m_SurfaceFlags != pPoly->m_pSurface->m_Flags)
			{
				pPoly->m_pSurface->m_pTextureName = pWorld->m_StringHolder.AddString(pTempSurface->m_pPoly->m_pTextureName);
				pPoly->m_pSurface->m_Flags = (WORD)GetBrushType(pTempSurface->m_pBrush) | pTempSurface->m_pPoly->m_SurfaceFlags;
				++nReplaced;
			}
		}
	}

	for(i=0; i < pWorld->m_WorldModels; i++)
	{
		nReplaced += ReplaceTexturesInWorld(surfaces, pWorld->m_WorldModels[i]);
	}

	return nReplaced;
}


// 0x00433990.
int ReplaceTextures(CEditRegion *pRegion, CPreWorld *pWorld)
{
	int nReplaced;
	DWORD iPoly;
	CEditBrush *pBrush;
	CMoArray<CTempSurface*> surfaces;
	CTempSurface *pTempSurface;
	LPOS brushPos;


	// Build the surface list.
	surfaces.SetCacheSize(3000);
	for(brushPos=pRegion->m_Brushes; brushPos; )
	{
		pBrush = pRegion->m_Brushes.GetNext(brushPos);

		for(iPoly=0; iPoly < pBrush->m_Polies; iPoly++)
		{
			pTempSurface = new CTempSurface;
			pTempSurface->m_pPoly = pBrush->m_Polies[iPoly];
			pTempSurface->m_pBrush = pBrush;
			pTempSurface->m_Plane.m_Normal.x = pBrush->m_Polies[iPoly]->Normal().x;
			pTempSurface->m_Plane.m_Normal.y = pBrush->m_Polies[iPoly]->Normal().y;
			pTempSurface->m_Plane.m_Normal.z = pBrush->m_Polies[iPoly]->Normal().z;
			pTempSurface->m_Plane.m_Dist = pBrush->m_Polies[iPoly]->Dist();

			surfaces.Append(pTempSurface);
		}
	}

	nReplaced = ReplaceTexturesInWorld(surfaces, pWorld);

	DeleteAndClearArray(surfaces);
	return nReplaced;
}
