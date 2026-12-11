// talon: LightMapMaker.cpp: TProcessor.exe 0x004191e0..0x0041f510 (59 rows,
// talon: 25,392 bytes; progress/TProcessor_map.md). The 1998 assert names
// talon: F:\Proj\DE\DEdit\PreProcessor\LightMapMaker.cpp (the debug
// talon: Processor.exe of os_ltdev, dbg 0x0041d926: line 0x97 in Process).
// talon: The debug image's lightmap maker (dbg 0x0041d742..0x004203a0) is
// talon: Visual C++ code; its functions are in source order: the
// talon: constructor, Init, Term, 0x00419220's twin, Process, ...
// talon: Intel C/C++ puts the static functions and the COMDATs that they
// talon: call first (0x004191e0..0x00419830), then the members in source
// talon: order.
// talon:
// talon: The class and function names are the 2001 processor's
// talon: (src/LT2/tools/PreProcessor/LightMapMaker.cpp) where the 1998
// talon: function is clearly the same; else they are ours.
// talon:
// talon: The debug image's twins (one month older, so not always the same
// talon: code): LightPoly dbg 0x0041e7e8, LightVertex dbg 0x0041ec22,
// talon: CalcLightSample dbg 0x0041ed6e (out of line there),
// talon: GetLightMapSize dbg 0x0041f04d. Its LightPoly tests the surface
// talon: flag 0x1000 where TProcessor.exe tests 0x800. It has no twin of
// talon: ApplyLightToPoly, ClampMapValues, DownSample, ConvertMap or
// talon: LightmapToGouraud.

#include "PreWorld.h"
#include "PrePoly.h"
#include "PreSurface.h"
#include "PrePlane.h"
#include "Node.h"
#include "Processing.h"
#include "LightMapMaker.h"
#include "gettextureinfo.h"
#include "EditObjects.h"
#include "EditRegion.h"
#include <math.h>
#include "basetypes_de.h"
#include <string.h>


// talon: the macros of the 1998 API headers (src/DE/AppHeaders,
// talon: basetypes_de.h), which this file does not include.
#ifndef VEC_DOT
	#define VEC_DOT(v1, v2) ( (v1).x*(v2).x + (v1).y*(v2).y + (v1).z*(v2).z )
#endif
#ifndef VEC_EXPAND
	#define VEC_EXPAND(v) (v).x, (v).y, (v).z
#endif
#ifndef VEC_INIT
	#define VEC_INIT(v) (v).x = (v).y = (v).z = 0.0f;
#endif
#ifndef VEC_COPY
	#define VEC_COPY(dest, src) \
		{\
			(dest).x = (src).x; (dest).y = (src).y; (dest).z = (src).z;\
		}
#endif


// talon: 0x00424010 (PreWorld's object; the 2001 name and arguments,
// talon: PreSurface.cpp): empties each surface's poly list, then puts
// talon: each poly on its surface's list.
void BuildSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces, CGLinkedList<CPrePoly*> &polies);


// talon: 0x00419220. Makes an array of polies for each surface that has
// talon: polies. The name is ours. The debug image has it after Term
// talon: (dbg 0x0041d82b).
static void GetSurfacePolies(CPreWorld *pWorld, CMoArray<CPrePolyPtrArray*> &surfacePolies)
{
	GPOS				pos;
	CPreSurface			*pSurface;
	CPrePolyPtrArray	*pPolies;
	MPOS				polyPos;

	surfacePolies.SetCacheSize(200);
	BuildSurfacePolyLists(pWorld->m_Surfaces, pWorld->m_Polies);

	for(pos=pWorld->m_Surfaces; pos; )
	{
		pSurface = pWorld->m_Surfaces.GetNext(pos);

		if(pSurface->m_PolyList.GetSize() > 0)
		{
			pPolies = new CPrePolyPtrArray;
			pPolies->SetCacheSize(30);
			surfacePolies.Append(pPolies);

			for(polyPos=pSurface->m_PolyList.GetHeadPosition(); polyPos; )
			{
				pPolies->Append(pSurface->m_PolyList.GetNext(polyPos));
			}
		}
	}
}


// talon: 0x004193b0 (dbg 0x0041dcac, after Process). TRUE if pt is on
// talon: the inner side of each of the poly's edges. The name, the
// talon: arguments and the body are those of the 2001 InsideConvex
// talon: (pregeometry.cpp); in 1998 it is a static function of this file.
static BOOL InsideConvex(CPrePoly *pPoly, PVector &pt)
{
	DWORD		i, nextI;
	CPrePlane	edgePlane;
	PReal		edgeDot;

	for( i=0; i < pPoly->NumVerts(); i++ )
	{
		nextI = (i+1) % pPoly->NumVerts();

		edgePlane.m_Normal = pPoly->Normal().Cross(pPoly->Pt(i) - pPoly->Pt(nextI));
		edgePlane.m_Normal.Norm();
		edgePlane.m_Dist = VEC_DOT(edgePlane.m_Normal, pPoly->Pt(i));

		edgeDot = edgePlane.m_Normal.Dot(pt) - edgePlane.m_Dist;

		if( edgeDot < 0.0f )
			return FALSE;
	}

	return TRUE;
}


// talon: a part of a segment that IsSegmentBlocked must still push down
// talon: the tree (0x38 bytes: 0x0041962b). The names are ours (the 2001
// talon: processor has the same structure, LMMStackEntry).
struct LMMStackEntry
{
	NODEREF		m_pNode;		// Where the rest of the segment goes.
	NODEREF		m_pSplitNode;	// The node that split it (nothing reads it).
	PVector		m_vStart;
	PVector		m_vEnd;
};

#define LMM_STACK_SIZE	400		// talon: the frame is 0x57b4 bytes


// talon: 0x00419570 (a cdecl function; part C calls it, 0x0041d722,
// talon: 0x0041d932). TRUE if the segment from vStart to vEnd gets to
// talon: NODE_OUT in the tree under pNode. The name is ours (part C's
// talon: declaration); pWorld is not read.
// talon: near: 719 bytes, the shipped code is 703. The copies and the
// talon: tests are the same; the shipped code keeps vStart.x on the FPU
// talon: stack from the first dot product to the split point, ours loads it
// talon: again. We tried: the 2001 form with six PReal locals, the plane's
// talon: Dot of the point, the two forms of t and of the split point.
BOOL IsSegmentBlocked(CPreWorld *pWorld, NODEREF pNode, PVector vStart, PVector vEnd)
{
	LMMStackEntry	stack[LMM_STACK_SIZE], *pCur;
	PVector			start, end;
	PReal			dot1, dot2, t;
	BOOL			bFront;

	VEC_COPY(start, vStart);
	VEC_COPY(end, vEnd);

	pCur = stack;
	for(;;)
	{
		while(pNode == NODE_IN)
		{
			if(pCur == stack)
				return FALSE;

			--pCur;
			VEC_COPY(start, pCur->m_vStart);
			VEC_COPY(end, pCur->m_vEnd);
			pNode = pCur->m_pNode;
		}

		if(pNode == NODE_OUT)
			return TRUE;

		dot1 = start.Dot(pNode->m_pPlane->m_Normal) - pNode->m_pPlane->m_Dist;
		dot2 = end.Dot(pNode->m_pPlane->m_Normal) - pNode->m_pPlane->m_Dist;
		if(dot1 > -0.1 && dot2 > -0.1)
		{
			pNode = pNode->m_Sides[FrontSide];
		}
		else if(dot1 < 0.1 && dot2 < 0.1)
		{
			pNode = pNode->m_Sides[BackSide];
		}
		else
		{
			bFront = dot1 > 0.0;

			t = -(dot1 / (dot2 - dot1));
			pCur->m_vStart.x = (end.x - start.x) * t + start.x;
			pCur->m_vStart.y = (end.y - start.y) * t + start.y;
			pCur->m_vStart.z = (end.z - start.z) * t + start.z;
			pCur->m_pSplitNode = pNode;
			pCur->m_pNode = pNode->m_Sides[!bFront];
			VEC_COPY(pCur->m_vEnd, end);
			VEC_COPY(end, pCur->m_vStart);

			pNode = pNode->m_Sides[bFront];
			++pCur;
		}
	}
}


CLightMapMaker::CLightMapMaker()
{
	m_pWorld = NULL;
	m_pRegion = NULL;
}


BOOL CLightMapMaker::Init(CEditRegion *pRegion, CPreWorld *pWorld,
	BOOL bFullSample, CVector *pAmbientLight,
	BOOL bClipLight, void (*ProgressFn)(float fPercent))
{
	m_pWorld = pWorld;
	m_pRegion = pRegion;
	m_ProgressFn = ProgressFn;
	m_bClipLight = bClipLight;
	m_bFullSample = bFullSample;

	if(bFullSample)
	{
		m_Unknown_50 = m_Unknown_58 = -8.0;
	}
	else
	{
		m_Unknown_50 = 0.0;
		m_Unknown_58 = 0.0;
	}

	VEC_COPY(m_AmbientLight, *pAmbientLight);
	return TRUE;
}


// talon: the debug image (dbg 0x0041d801) has a loop of one pass over
// talon: m_LightMaps here.
void CLightMapMaker::Term()
{
	m_LightMaps[0].m_Map.Term();
	DeleteAndClearArray(m_LightDefs);
	m_ProgressFn = NULL;
}


// talon: 0x004199b0. The name is the 2001 one; the 1998 function lights
// talon: the vertices: each surface gets the average of its polies'
// talon: light, or each vertex is lit when the surface asks for it
// talon: (0x1000) or when "onlylightverts" is given.
// talon: near: 1296 bytes, the shipped code is 1286. The shipped code
// talon: makes the color vector in a temporary and copies it to a second
// talon: one before +=, as for an inline function that returns a vector.
// talon: We tried: a named local, = and total = total + ...
BOOL CLightMapMaker::Process()
{
	CMoArray<CPrePolyPtrArray*>	surfacePolies;
	CPrePolyPtrArray	*pPolies;
	CPrePoly			*pPoly;
	CFullLightMap		*pMap;
	GPOS				pos;
	PVector				total;
	CVector				color;
	DWORD				i, j, k, nSamples, iPoly;

	if(m_pWorld->m_RootNode == NODE_OUT)
		return FALSE;

	for(i=0; i < 2; i++)
		m_LightMaps[i].m_Map.SetSize(0x1000);

	m_pWorld->ClearPolyLightMaps();
	GetLightDefs();

	if(g_pGlobs->m_bVerticesOnly)
	{
		for(pos=m_pWorld->m_Polies; pos; )
		{
			pPoly = m_pWorld->m_Polies.GetNext(pos);

			for(i=0; i < pPoly->NumVerts(); i++)
				LightVertex(&pPoly->Vert(i));
		}
	}
	else
	{
		GetSurfacePolies(m_pWorld, surfacePolies);

		iPoly = 0;
		for(i=0; i < surfacePolies; i++)
		{
			pPolies = surfacePolies[i];

			nSamples = 0;
			total.Init(0.0f, 0.0f, 0.0f);

			if((*pPolies)[0]->GetSurface()->m_Flags & 0x10)
			{
				total.Init(255.0f, 255.0f, 255.0f);
				nSamples = 1;
			}
			else
			{
				for(j=0; j < pPolies->GetSize(); j++)
				{
					pMap = LightPoly((*pPolies)[j]);
					nSamples += pMap->m_Width * pMap->m_Height;
					total += PVector(m_PolyColor.x, m_PolyColor.y, m_PolyColor.z);

					if(m_ProgressFn)
						m_ProgressFn((float)iPoly / (float)m_pWorld->m_Polies.GetSize());

					iPoly++;
				}
			}

			color.x = (float)(total.x * (1.0f / nSamples));
			color.y = (float)(total.y * (1.0f / nSamples));
			color.z = (float)(total.z * (1.0f / nSamples));

			color.x = (color.x < 0.0f) ? 0.0f : ((color.x > 255.0f) ? 255.0f : color.x);
			color.y = (color.y < 0.0f) ? 0.0f : ((color.y > 255.0f) ? 255.0f : color.y);
			color.z = (color.z < 0.0f) ? 0.0f : ((color.z > 255.0f) ? 255.0f : color.z);

			for(j=0; j < pPolies->GetSize(); j++)
			{
				pPoly = (*pPolies)[j];

				if(pPoly->GetSurface()->m_Flags & 0x1000)
				{
					for(k=0; k < pPoly->NumVerts(); k++)
						LightVertex(&pPoly->Vert(k));
				}
				else
				{
					for(k=0; k < pPoly->NumVerts(); k++)
						VEC_COPY(pPoly->Vert(k).m_Color, color);
				}
			}
		}

		DeleteAndClearArray(surfacePolies);
	}

	Term();
	return TRUE;
}


// talon: 0x00419f10. The 2001 function, but for the position: 1998 puts
// talon: the light one unit out of the poly's plane (pos + the normal).
void CLightMapMaker::AddLightDef(TLightDef *pLightDef, PVector pos, CPrePoly *pPoly)
{
	CLightDef *pLight;

	pLight = new CLightDef;
	m_LightDefs.Append(pLight);

	pLight->m_Pos = pos + pPoly->Normal();
	pLight->m_Direction = pPoly->Normal();
	pLight->m_FOV = MATH_HALFPI;
	pLight->m_InnerColor = pLightDef->m_InnerColor;
	pLight->m_OuterColor = pLightDef->m_OuterColor;
	pLight->m_MaxDist = pLightDef->m_Radius;
	pLight->m_MaxDistSqr = pLight->m_MaxDist * pLight->m_MaxDist;
	pLight->m_bClip = TRUE;
	pLight->m_bDirectional = pLightDef->m_bDirectional;
}



// talon: the tiles of a texture light that GetTextureLights tries in each
// talon: direction (0x32, 0x0041a916). The 2001 name.
#define TEXTURE_LIGHT_ITERATIONS	50


// Makes a light for each texture light of each poly's texture: at the
// poly's center, or tiled across it as the texture is.
// talon: 0x0041a190 (dbg 0x0041de29, without the centered lights). The
// talon: 2001 function without the projection onto the poly's plane:
// talon: 1998 starts the tiles at the poly's texture origin
// talon: (FindTextureOrigin) and tests each point as it is.
// talon: near: 2448 bytes, the shipped code is 2485. The shipped code
// talon: copies GetCenter's result one more time before AddLightDef, it
// talon: stores the EH state at the end of four blocks (0x0041a922,
// talon: 0x0041a97f, 0x0041aadd, 0x0041aaf6) and it puts the failure
// talon: messages in a different order. We tried: the locals in the
// talon: blocks (worse), a named center local (worse).
void CLightMapMaker::GetTextureLights()
{
	CGLinkedList<TInfo*> texInfo;
	CPrePoly *pPoly;
	TInfo *pInfo;
	TLightDef *pDef;
	PVector polyO, vRowStart, vPos, vStepU, vStepV;
	PReal fU, fV;
	DWORD i, iU, iV, nLights;
	bool bHit, bAnyHit;
	GPOS pos;


	if(!GetTextureInfo(m_pWorld, texInfo))
	{
		DrawStatusText("** Unable to get texture lights.");
		DrawStatusText("** (Is project path set?)");
		return;
	}

	nLights = 0;
	for(pos=m_pWorld->m_Polies; pos; )
	{
		pPoly = m_pWorld->m_Polies.GetNext(pos);

		if(pPoly->GetSurface()->m_pTextureName &&
			(pInfo = FindTInfo(texInfo, pPoly->GetSurface()->m_pTextureName)))
		{
			pPoly->FindTextureOrigin(&polyO, FALSE);

			for(i=0; i < pInfo->m_LightDefs; i++)
			{
				pDef = pInfo->m_LightDefs[i];

				if(pDef->m_bCentered)
				{
					AddLightDef(pDef, pPoly->GetCenter(), pPoly);
					nLights++;
				}
				else
				{
					// Tile it across the poly as the texture is tiled.
					fU = pPoly->GetSurface()->P.Dot(polyO - pPoly->GetSurface()->m_TextureO);
					fV = pPoly->GetSurface()->Q.Dot(polyO - pPoly->GetSurface()->m_TextureO);

					// talon: (offset - f) + f, as both images have it
					// talon: (0x0041a3ff; dbg 0x0041dfaa).
					fU = fU + (pDef->m_UOffset - fU);
					fV = fV + (pDef->m_VOffset - fV);

					vRowStart = pPoly->GetSurface()->InverseP * fU + polyO + pPoly->GetSurface()->InverseQ * fV;
					vStepU = pPoly->GetSurface()->InverseP * (PReal)pInfo->m_Width;
					vStepV = pPoly->GetSurface()->InverseQ * (PReal)pInfo->m_Height;

					bAnyHit = false;
					for(iV=0; iV < TEXTURE_LIGHT_ITERATIONS; iV++)
					{
						vPos = vRowStart;
						bHit = false;
						for(iU=0; iU < TEXTURE_LIGHT_ITERATIONS; iU++)
						{
							if(InsideConvex(pPoly, vPos))
							{
								AddLightDef(pDef, vPos, pPoly);
								bHit = true;
								nLights++;
							}
							else if(bHit)
							{
								break;
							}

							vPos += vStepU;
						}

						bAnyHit |= bHit;
						if(bAnyHit && !bHit)
							break;

						vRowStart += vStepV;
					}
				}
			}
		}
	}

	DrawStatusText("Created %d texture lights.", nLights);
	GDeleteAndRemoveElements(texInfo);
}


// talon: the conversions between the float and the PReal vectors (the
// talon: shipped code constructs a temporary vector and copies it, as for
// talon: an inline function that returns a vector: 0x0041ad97,
// talon: 0x0041afb6), and the light of one light at a point.
// talon: the debug image has it out of line (dbg 0x0041fc83): a member of
// talon: the double vector that returns a CVector. Its name is not known;
// talon: the name is ours.
static inline CVector PVecToCVec(PVector &vec)
{
	return CVector((float)vec.x, (float)vec.y, (float)vec.z);
}


// talon: a copy of a double vector, made with the constructor (dbg
// talon: 0x0041eda5, 0x0041edc4; the shipped image copies each result two
// talon: times, as for a function that returns a new vector). The name and
// talon: the form are ours.
static inline PVector CopyPVec(PVector &vec)
{
	return PVector(vec.x, vec.y, vec.z);
}


// talon: the light that one light gives to a point (dbg 0x0041ed6e, a
// talon: static function; Intel C/C++ puts it inline in LightVertex). The
// talon: 2001 name. A directional light lights only the points in its
// talon: cone (m_FOV), more at the centre of the cone.
static inline CVector CalcLightSample(CLightDef *pLight, PVector &vPos, PReal distSqr)
{
	PVector	lightPos, lightDir, rayDir, color;
	PReal	dot, cosFOV, t, dist;

	if(pLight->m_bDirectional)
	{
		lightPos = CopyPVec(pLight->m_Pos);
		lightDir = CopyPVec(pLight->m_Direction);

		rayDir = vPos - lightPos;
		rayDir.Norm(1.0);

		dot = rayDir.Dot(lightDir);
		cosFOV = sin(MATH_HALFPI - pLight->m_FOV * 0.5);
		if(dot > cosFOV)
		{
			t = (dot - cosFOV) / (1.0 - cosFOV);
			dist = 1.0 - sqrt(distSqr) / pLight->m_MaxDist;

			color = (pLight->m_InnerColor * t + pLight->m_OuterColor * (1.0 - t)) * (pLight->m_BrightScale * dist);
			return PVecToCVec(color);
		}
		else
		{
			return CVector(0.0f, 0.0f, 0.0f);
		}
	}
	else
	{
		dist = 1.0 - sqrt(distSqr) / pLight->m_MaxDist;

		color = pLight->m_InnerColor * dist + pLight->m_OuterColor * (1.0 - dist);
		color *= pLight->m_BrightScale;
		return PVecToCVec(color);
	}
}


inline PVector ToPVector(CVector v)
{
	return PVector(v.x, v.y, v.z);
}


// talon: the rotation matrix of Euler angles (x pitch, y yaw, z roll). The
// talon: name is ours. The debug image has it as a function after the
// talon: lightmap maker (dbg 0x00420257, a thiscall on the angles); the
// talon: shipped image has it inline (0x0041b280..0x0041b4a0).
inline void SetupEulerMatrix(DVector angles, DMatrix &mat)
{
	float	cy, sy, cx, sx, cz, sz;

	cy = (float)cos(angles.y);
	sy = (float)sin(angles.y);
	cx = (float)cos(angles.x);
	sx = (float)sin(angles.x);
	cz = (float)cos(angles.z);
	sz = (float)sin(angles.z);

	mat.m[0][0] = cz*cy - sz*sx*sy;
	mat.m[0][1] = -sz*cx;
	mat.m[0][2] = -cz*sy - sz*sx*cy;
	mat.m[1][0] = sz*cy + cz*sx*sy;
	mat.m[1][1] = cz*cx;
	mat.m[1][2] = -sz*sy + cz*sx*cy;
	mat.m[2][0] = cx*sy;
	mat.m[2][1] = -sx;
	mat.m[2][2] = cx*cy;

	mat.m[3][2] = 0.0f;
	mat.m[3][1] = 0.0f;
	mat.m[3][0] = 0.0f;
	mat.m[2][3] = 0.0f;
	mat.m[1][3] = 0.0f;
	mat.m[0][3] = 0.0f;
	mat.m[3][3] = 1.0f;
}


// talon: 0x0041abb0. Makes the light definitions of the texture lights
// talon: and of the Light and DirLight objects, and reads the
// talon: GlobalDirLight object.
// talon: near: size and instructions exact (2624/692); the shipped frame
// talon: is 8 bytes bigger (0x204), and in the Rotation block the shipped
// talon: code keeps cos(y) and cos(x)*cos(y) as doubles and copies the
// talon: angles two times. We tried: the matrix as a return value (worse),
// talon: the angles without the local copy.
void CLightMapMaker::GetLightDefs()
{
	DWORD			i;
	CBaseEditObj	*pObject;
	CPropList		*pPropList;
	CLightDef		*pLight;
	CBaseProp		*pProp;
	DMatrix			mat;
	DVector			vAngles;

	VEC_INIT(m_GlobalInnerColor);
	VEC_INIT(m_GlobalOuterColor);
	VEC_INIT(m_GlobalPos);

	GetTextureLights();

	for(i=0; i < m_pRegion->m_Objects.GetSize(); i++)
	{
		pObject = m_pRegion->m_Objects[i];
		pPropList = &pObject->m_PropList;

		if((strcmp(pObject->m_TypeName, "Light") == 0) ||
			(strcmp(pObject->m_TypeName, "DirLight") == 0))
		{
			pLight = new CLightDef;
			m_LightDefs.Append(pLight);

			pLight->m_bDirectional = (strcmp(pObject->m_TypeName, "DirLight") == 0);

			// LightColor maps to InnerColor.
			if(pProp = pPropList->GetProp("LightColor"))
			{
				pLight->m_InnerColor = ToPVector(((CColorProp*)pProp)->m_Vector);
			}
			if(pProp = pPropList->GetProp("InnerColor"))
			{
				pLight->m_InnerColor = ToPVector(((CColorProp*)pProp)->m_Vector);
			}
			if(pProp = pPropList->GetProp("OuterColor"))
			{
				pLight->m_OuterColor = ToPVector(((CColorProp*)pProp)->m_Vector);
			}
			if(pProp = pPropList->GetProp("Pos"))
			{
				pLight->m_Pos = ToPVector(((CVectorProp*)pProp)->m_Vector);
			}

			if((pProp = pPropList->GetProp("Rotation")) && pProp->m_Type == PT_ROTATION)
			{
				vAngles = ((CRotationProp*)pProp)->m_Rotation.m_Vec;
				SetupEulerMatrix(vAngles, mat);
				pLight->m_Direction.x = mat.m[2][0];
				pLight->m_Direction.y = mat.m[2][1];
				pLight->m_Direction.z = mat.m[2][2];
			}

			if((pProp = pPropList->GetProp("ClipLight")) && pProp->m_Type == PT_BOOL)
			{
				pLight->m_bClip = ((CBoolProp*)pProp)->m_Value;
			}

			if((pProp = pPropList->GetProp("FOV")) && pProp->m_Type == PT_REAL)
			{
				pLight->m_FOV = (((CRealProp*)pProp)->m_Value / 360.0f) * MATH_CIRCLE;
			}

			if((pProp = pPropList->GetProp("LightRadius")) && pProp->m_Type == PT_REAL)
			{
				pLight->m_MaxDist = ((CRealProp*)pProp)->m_Value;
			}

			if((pProp = pPropList->GetProp("BrightScale")) && pProp->m_Type == PT_REAL)
			{
				pLight->m_BrightScale = ((CRealProp*)pProp)->m_Value;
			}

			pLight->m_MaxDistSqr = pLight->m_MaxDist * pLight->m_MaxDist;
		}
		else if(strcmp(pObject->m_TypeName, "GlobalDirLight") == 0)
		{
			if(pProp = pPropList->GetProp("InnerColor"))
			{
				VEC_COPY(m_GlobalInnerColor, ((CColorProp*)pProp)->m_Vector);
			}
			if(pProp = pPropList->GetProp("OuterColor"))
			{
				VEC_COPY(m_GlobalOuterColor, ((CColorProp*)pProp)->m_Vector);
			}
			if(pProp = pPropList->GetProp("Pos"))
			{
				VEC_COPY(m_GlobalPos, ((CVectorProp*)pProp)->m_Vector);
			}

			// The light points from its position to the world's center.
			m_GlobalDir = PVecToCVec(m_pWorld->GetCenter()) - m_GlobalPos;
			m_GlobalDir.Norm();
		}
	}
}


// talon: 0x0041b5f0. The name is ours (dbg twin 0x0041e7e8).
// talon: near. Differences that stay: (1) the shipped code clears
// talon: m_PolyColor in the order z, y, x (Init and VEC_INIT give x, y, z);
// talon: (2) SetSize compares with "cmp 0xc(%esi),%eax", ours loads the
// talon: size into ecx first; (3) the test of the surface ambient bytes
// talon: reads each byte into dl and the coloured path reads them again,
// talon: ours keeps byte 0 zero-extended in a register; (4) the shipped
// talon: full-bright path folds n * 255.0f into one product. Because of
// talon: these, the frame slots are at different offsets.
CFullLightMap* CLightMapMaker::LightPoly(CPrePoly *pPoly)
{
	DWORD		i, width, height;
	CVector		color, fullBright;
	float		t;

	m_Unknown_a8 = 0;
	m_PolyColor.Init(0.0f, 0.0f, 0.0f);

	GetLightMapSize(pPoly->m_LMWidth, pPoly->m_LMHeight, width, height);

	if(m_bFullSample)
		m_pLightMap = &m_LightMaps[0];
	else
		m_pLightMap = &m_LightMaps[1];

	m_pLightMap->SetSize(width, height);

	if(pPoly->GetSurface()->m_Ambient[0] != 0 ||
		pPoly->GetSurface()->m_Ambient[1] != 0 ||
		pPoly->GetSurface()->m_Ambient[2] != 0 ||
		(pPoly->GetSurface()->m_Flags & 0x800))
	{
		color.x = (float)pPoly->GetSurface()->m_Ambient[0] + m_AmbientLight.x;
		color.y = (float)pPoly->GetSurface()->m_Ambient[1] + m_AmbientLight.y;
		color.z = (float)pPoly->GetSurface()->m_Ambient[2] + m_AmbientLight.z;

		if(pPoly->GetSurface()->m_Flags & 0x800)
		{
			t = (-m_GlobalDir.Dot(PVecToCVec(pPoly->GetSurface()->m_pPlane->m_Normal)) + 1.0f) * 0.5f;
			color += m_GlobalInnerColor * t + m_GlobalOuterColor * (1.0f - t);
		}

		VEC_CLAMP(color, 0.0f, 255.0f);

		// talon: the poly's colour goes into m_PolyColor two times. See
		// talon: RETAIL_BUGS.md.
		m_PolyColor += color * (float)(width * height);
		m_pLightMap->ColorFill(color);
		m_PolyColor += color * (float)(width * height);
	}
	else
	{
		m_pLightMap->ColorFill(m_AmbientLight);
		m_PolyColor += m_AmbientLight * (float)(width * height);

		if(pPoly->GetSurface()->m_Flags & 0x20)
		{
			fullBright.Init(255.0f, 255.0f, 255.0f);
			m_PolyColor = fullBright * (float)(width * height);
			m_pLightMap->ColorFill(fullBright);
		}
		else
		{
			for(i=0; i < m_LightDefs; i++)
			{
				if(LightTouchesPoly(m_LightDefs[i], pPoly))
					ApplyLightToPoly(m_LightDefs[i], pPoly, width, height);
			}
		}
	}

	ClampMapValues(m_pLightMap, width, height);

	if(pPoly->GetSurface()->m_Flags & 0x80)
	{
		if(m_bFullSample)
			DownSample(m_pLightMap, &m_LightMaps[1]);

		ConvertMap(&m_LightMaps[1], &pPoly->m_IndexList[0]);
	}

	return m_pLightMap;
}


void CLightMapMaker::LightVertex(CPolyVert *pVert)
{
	DWORD		i;
	CLightDef	*pLight;
	PReal		distSqr;

	VEC_COPY(pVert->m_Color, m_AmbientLight);

	for(i=0; i < m_LightDefs; i++)
	{
		pLight = m_LightDefs[i];

		distSqr = VEC_DISTSQR(pLight->m_Pos, pVert->m_Vec);
		if(distSqr < pLight->m_MaxDistSqr)
		{
			pVert->m_Color += CalcLightSample(pLight, pVert->m_Vec, distSqr);
		}
	}

	VEC_CLAMP(pVert->m_Color, 0.0f, 255.0f);
}


void CLightMapMaker::GetLightMapSize(DWORD lmWidth, DWORD lmHeight,
	DWORD &width, DWORD &height)
{
	width = lmWidth / 20 + 1;
	height = lmHeight / 20 + 1;

	if(m_bFullSample)
	{
		++width;
		++height;
	}
}


// talon: 0x0041c6c0 (2001 name). near. The shipped code keeps vPos as an
// talon: integer copy in the deepest frame slot, and copies the edge normal
// talon: with FP loads into three scalars before the Mag test. Named
// talon: temporaries and VEC_COPY forms gave more differences, not less.
BOOL CLightMapMaker::LightTouchesPoly(CLightDef *pLight, CPrePoly *pPoly)
{
	PVector		vPos;
	PReal		dist;
	DWORD		i;
	PPlane		edgePlane;

	vPos = pLight->m_Pos;
	dist = pPoly->GetSurface()->m_pPlane->DistTo(vPos);

	if(m_bClipLight && pLight->m_bClip)
	{
		if(dist <= 0.0)
			return FALSE;

		if(dist >= pLight->m_MaxDist)
			return FALSE;
	}

	for(i=0; i < pPoly->NumVerts(); i++)
	{
		PVector vEdgeNormal = (pPoly->NextPt(i) - pPoly->Pt(i)).Cross(pPoly->GetSurface()->m_pPlane->m_Normal);
		vEdgeNormal.Norm(1.0);
		edgePlane.m_Normal = vEdgeNormal;

		if(vEdgeNormal.Mag() > 0.5)
		{
			edgePlane.m_Dist = edgePlane.m_Normal.Dot(pPoly->Pt(i));
			if(vPos.Dot(edgePlane.m_Normal) - edgePlane.m_Dist < -pLight->m_MaxDist)
				return FALSE;
		}
	}

	return TRUE;
}


// talon: 0x00424090 (PreWorld's object). Like BuildSurfacePolyLists
// talon: (0x00424010), but it takes the surface list only; called after the
// talon: lightmap to gouraud pass. The name is ours.
void ClearSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces);


// talon: 0x00459c00. A flag for each sample of the light map that
// talon: ApplyLightToPoly lights: 1 when the sample had to move to get to
// talon: the poly's center, 2 when the light is not clipped. The static
// talon: initializer is 0x0041ee10, its exit function 0x0041ee40. The name
// talon: is ours.
CMoByteArray	g_SampleFlags;


// talon: 0x0041c990. Adds one light to each sample of the poly's light
// talon: map. When the lights clip, a sample that is in a wall moves to the
// talon: poly's center, 8 units at a time, until it is in the clear; then
// talon: the light gets to it only if nothing is between them. With
// talon: "NewLightTest", each sample that had to move gets the mean of its
// talon: neighbours that did not.
void CLightMapMaker::ApplyLightToPoly(CLightDef *pLight, CPrePoly *pPoly,
	DWORD width, DWORD height)
{
	PVector		lightPos, center, vPStep, vQStep, rowPos, pos, vStart, vDir;
	CVector		*pColor, color, sum;
	PReal		distSqr;
	DWORD		size, x, y, xStart, xEnd, yStart, yEnd, i, j, nSamples;
	float		scale;

	size = height * width;
	if(g_SampleFlags.GetSize() < size)
		g_SampleFlags.SetSize(size);

	memset(g_SampleFlags.GetArray(), 0, size);

	VEC_COPY(lightPos, pLight->m_Pos);
	center = pPoly->GetCenter();
	vQStep = pPoly->GetSurface()->InverseQ * 20.0;
	vPStep = pPoly->GetSurface()->InverseP * 20.0;
	// talon: the reference makes the compiler get &m_PolyO before the
	// talon: first product, as in the shipped code. The form is ours.
	PVector	&polyO = pPoly->m_PolyO;
	rowPos = polyO + pPoly->GetSurface()->InverseP * m_Unknown_50 +
		pPoly->GetSurface()->InverseQ * m_Unknown_58;

	pColor = m_pLightMap->m_Map.GetArray();
	for(y=0; y < height; y++)
	{
		pos = rowPos;
		for(x=0; x < width; x++)
		{
			distSqr = (lightPos - pos).MagSqr();
			if(distSqr < pLight->m_MaxDistSqr)
			{
				if(m_bClipLight && pLight->m_bClip)
				{
					vStart = pos;
					while(IsSegmentBlocked(m_pWorld, m_pWorld->m_RootNode, vStart, center))
					{
						g_SampleFlags[y*width + x] |= 1;

						vDir = center - vStart;
						if(vDir.MagSqr() < 62.41f)
						{
							vStart = center;
							break;
						}

						vDir.Norm();
						vStart += vDir * 8.0;
					}

					if(!IsSegmentBlocked(m_pWorld, m_pWorld->m_RootNode, vStart, lightPos))
					{
						color = CalcLightSample(pLight, pos, distSqr);
						*pColor += color;
						m_PolyColor += color;
						++m_Unknown_a8;
					}
				}
				else
				{
					g_SampleFlags[y*width + x] |= 2;

					color = CalcLightSample(pLight, pos, distSqr);
					*pColor += color;
					m_PolyColor += color;
					++m_Unknown_a8;
				}
			}

			pos += vPStep;
			pColor++;
		}

		rowPos += vQStep;
	}

	if(g_pGlobs->m_bNewLightTest)
	{
		for(y=0; y < height; y++)
		{
			for(x=0; x < width; x++)
			{
				if(g_SampleFlags[y*width + x] & 1)
				{
					nSamples = 0;
					VEC_INIT(sum);

					xStart = ((int)(x-1) > 0) ? x-1 : 0;
					xEnd = (x+1 < width) ? x+1 : width;
					yStart = ((int)(y-1) > 0) ? y-1 : 0;
					yEnd = (y+1 < height) ? y+1 : height;

					for(i=xStart; i < xEnd; i++)
					{
						for(j=yStart; j < yEnd; j++)
						{
							if(!(g_SampleFlags[j*width + i] & 1))
							{
								++nSamples;
								sum += m_pLightMap->m_Map[j*width + i];
							}
						}
					}

					if(nSamples)
					{
						scale = 1.0f / (float)nSamples;
						m_pLightMap->m_Map[y*width + x] = sum * scale;
					}
				}
			}
		}
	}
}


// talon: 0x0041e540.
void CLightMapMaker::ClampMapValues(CFullLightMap *pMap, DWORD nSamplesU, DWORD nSamplesV)
{
	DWORD u, v;
	CVector *pColor;

	for(u=0; u < nSamplesU; u++)
	{
		for(v=0; v < nSamplesV; v++)
		{
			pColor = &pMap->m_Map[pMap->m_Width*v + u];

			if(pColor->x > 255.0f)
				pColor->x = 255.0f;

			if(pColor->y > 255.0f)
				pColor->y = 255.0f;

			if(pColor->z > 255.0f)
				pColor->z = 255.0f;
		}
	}
}


// talon: 0x0041e5c0. Only calls MakeLightMapData.
void CLightMapMaker::ConvertMap(CFullLightMap *pIn, CPrePolyIndexList *pOut)
{
	MakeLightMapData(pIn, pOut);
}


// talon: 0x0041e5f0. Averages each 2x2 of samples.
void CLightMapMaker::DownSample(CFullLightMap *pIn, CFullLightMap *pOut)
{
	DWORD x, y;
	CVector *pDest, *pRow, *pNextRow;

	pOut->SetSize(pIn->m_Width - 1, pIn->m_Height - 1);

	pDest = pOut->m_Map.GetArray();
	for(y=0; y < pOut->m_Height; y++)
	{
		pRow = &pIn->m_Map[pIn->m_Width * y];
		pNextRow = &pIn->m_Map[pIn->m_Width * (y+1)];

		for(x=0; x < pOut->m_Width; x++)
		{
			*pDest = (pRow[0] + pNextRow[0] + pRow[1] + pNextRow[1]) * 0.25f;
			pDest++;
			pRow++;
			pNextRow++;
		}
	}
}


// talon: 0x0041e820. Makes the poly's 16-bit (5-6-5) light map from the
// talon: samples. The name is ours.
void CLightMapMaker::MakeLightMapData(CFullLightMap *pIn, CPrePolyIndexList *pOut)
{
	DWORD x, y, width, height;
	CVector *pColor;
	WORD *pData;

	width = pIn->m_Width;
	height = pIn->m_Height;
	pOut->m_Unknown_00 = width;
	pOut->m_Unknown_04 = height;
	pOut->m_Indices.SetSize(width * height);

	pData = pOut->m_Indices.GetArray();
	pColor = pIn->m_Map.GetArray();
	for(y=0; y < pOut->m_Unknown_04; y++)
	{
		for(x=0; x < pOut->m_Unknown_00; x++)
		{
			*pData = (WORD)(((((int)pColor->x) >> 3) << 11) | ((((int)pColor->y) >> 2) << 5) | (((int)pColor->z) >> 3));
			pColor++;
			pData++;
		}
	}
}


// talon: 0x0041f230. "LightmaptoGouraud": a lightmapped surface (not
// talon: AlwaysLightMap) becomes gouraud shaded when its light maps have
// talon: little contrast (each colour's range is less than
// talon: g_pGlobs->m_Unknown_338) or are small (less than
// talon: g_pGlobs->m_Unknown_33c samples on a side). Its polies lose
// talon: their light maps. Returns the number of polies changed
// talon: (Processing, 0x0043200e: "Changed %d polies to gouraud"). The
// talon: name is ours.
DWORD LightmapToGouraud(CPreWorld *pWorld)
{
	GPOS		pos;
	MPOS		polyPos;
	CPreSurface	*pSurface;
	CPrePoly	*pPoly;
	WORD		maxColor[3], minColor[3], color[3], *pData;
	DWORD		maxHeight, maxWidth, nPixels, i, nChanged;
	bool		bGouraud;

	BuildSurfacePolyLists(pWorld->m_Surfaces, pWorld->m_Polies);

	nChanged = 0;
	pos = pWorld->m_Surfaces.GetHeadPosition();
	for(;;)
	{
		if(!pos)
			break;

		pSurface = pWorld->m_Surfaces.GetNext(pos);

		if(!(pSurface->m_Flags & 0x80) || (pSurface->m_Flags & 0x400))
			continue;

		maxHeight = 0;
		maxColor[0] = 0;
		maxColor[1] = 0;
		maxColor[2] = 0;
		maxWidth = 0;
		minColor[0] = minColor[1] = minColor[2] = 0xFFFF;

		for(polyPos=pSurface->m_PolyList.GetHeadPosition(); polyPos; )
		{
			pPoly = pSurface->m_PolyList.GetNext(polyPos);

			if(maxWidth <= pPoly->m_IndexList[0].m_Unknown_00)
				maxWidth = pPoly->m_IndexList[0].m_Unknown_00;

			if(maxHeight <= pPoly->m_IndexList[0].m_Unknown_04)
				maxHeight = pPoly->m_IndexList[0].m_Unknown_04;

			nPixels = pPoly->m_IndexList[0].m_Unknown_00 * pPoly->m_IndexList[0].m_Unknown_04;
			pData = pPoly->m_IndexList[0].m_Indices.GetArray();
			while(nPixels--)
			{
				color[0] = (*pData & 0xF800) >> 8;
				color[1] = (*pData & 0x7E0) >> 3;
				color[2] = (*pData & 0x1F) << 3;

				for(i=0; i < 3; i++)
				{
					if(color[i] < minColor[i])
						minColor[i] = color[i];

					if(color[i] > maxColor[i])
						maxColor[i] = color[i];
				}

				pData++;
			}
		}

		if((maxColor[0] - minColor[0]) < (int)g_pGlobs->m_Unknown_338 &&
			(maxColor[1] - minColor[1]) < (int)g_pGlobs->m_Unknown_338 &&
			(maxColor[2] - minColor[2]) < (int)g_pGlobs->m_Unknown_338)
			bGouraud = true;
		else
			bGouraud = false;

		if(maxWidth < g_pGlobs->m_Unknown_33c || maxHeight < g_pGlobs->m_Unknown_33c)
			bGouraud |= 1;

		if(bGouraud)
		{
			pSurface->m_Flags &= ~0x80;
			pSurface->m_Flags |= 0x1000;

			for(polyPos=pSurface->m_PolyList.GetHeadPosition(); polyPos; )
			{
				pPoly = pSurface->m_PolyList.GetNext(polyPos);

				pPoly->m_IndexList[0].m_Unknown_04 = 0;
				pPoly->m_IndexList[0].m_Unknown_00 = 0;
				pPoly->m_IndexList[0].m_Indices.SetSize(0);
				++nChanged;
			}
		}
	}

	ClearSurfacePolyLists(pWorld->m_Surfaces);
	return nChanged;
}
