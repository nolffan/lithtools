// LandExport.cpp -- LandExport.dll, the LithTech Softimage|3D terrain
// exporter (a custom effect: LandExport.cus names its init and cleanup).
// init reads the polygon meshes of the current scene through SAA.dll and
// saves them as brushes of a DEdit world (.ed).
//
// talon: the file name is not in the images (a release build has no
// assert text); the link order puts this object between geomroutines.cpp
// and ltengineobjects.cpp (progress/LandExport_map.md). The functions are
// in the order of the images (AvP2 0x10006760..0x10009070, NOLF
// 0x100064d0..0x10008de0: the same code, 0x290 bytes lower in NOLF); the
// names of the functions, the types and the locals are ours, except
// where the text of a check gives them (polies, nPolies, actualVertexPositions,
// nActualVertices, modelTexture, texWidth, texHeight, polyCtrlVerts,
// vertIndices, tVerts, nPolyVerts, wireType, pScene, pElem).

#include <windows.h>
#include <commdlg.h>

// talon: windows.h's GetProp is not CPropList's.
#undef GetProp

#include "bdefs.h"
#include <stdio.h>
#include <math.h>
#include "editregion.h"
#include "editpoly.h"
#include "editobjects.h"
#include "node_ops.h"
#include "fileio.h"
#include "helpers.h"
#include <SAA.h>


// talon: node_ops.cpp's, which node_ops.h does not declare.
extern BOOL g_bCheckNodes;
CEditBrush*	no_CreateNewBrush(CEditRegion *pRegion, CWorldNode *pParent);
void		no_InitializeNewNode(CEditRegion *pRegion, CWorldNode *pNode, CWorldNode *pParent);

// talon: the engine object classes of ltengineobjects.cpp.
extern ClassDef _Brush_Class__;
extern ClassDef _Terrain_Class__;


// talon: the values init returns and accepts. SAA_sceneInit's 3 (taken as
// success with SI_SUCCESS, 0x10008d55) and init's failure, 0x7c
// (0x1000904b), have no names in the images.
#define LE_SCENEINIT_OK		3
#define LE_INIT_FAILED		0x7c


// A material of the model and the texture space of its texture
// (0x238 bytes: CMoArray steps 0x238, 0x10006b3c).
class TextureInfo
{
public:
				TextureInfo()	{m_TextureName[0] = 0;}

	SAA_Elem	m_Material;			// 0x00
	LTVector	m_O, m_P, m_Q;		// 0x14
	char		m_TextureName[512];	// 0x38
};


// The text debug file (landexport.tmp) that init opens.
FILE *g_pDebugFile = NULL;


// AvP2 0x10006760. Each SAA call is checked through this: the text of the
// call is not used in the release build.
SI_Error CheckSAA(SI_Error err, char *pCall)
{
	return err;
}


// AvP2 0x10006770. The same for a condition.
BOOL CheckTrue(BOOL bVal, char *pTest)
{
	return !!bVal;
}


#define SAA_CHECK(x)	(CheckSAA((x), #x) == SI_SUCCESS)
#define LE_CHECK(x)		CheckTrue((x), #x)


// AvP2 0x10006780.
void ShowMessage(UINT type, char *pMsg, ...)
{
	char str[1024];
	va_list marker;

	va_start(marker, pMsg);
	vsprintf(str, pMsg, marker);
	va_end(marker);

	MessageBox(NULL, str, "LandExport", type);
}


// AvP2 0x100067d0. The rotation matrix of Softimage's XYZ angles, around
// pPivot (the origin if NULL).
void GetRotationMatrix(LTMatrix *pMat, LTVector *pRot, LTVector *pPivot)
{
	LTVector pivot, negPivot;
	LTMatrix mToPivot, mFromPivot;
	SAA_Vector saaRot;
	SAA_Matrix saaMat;
	int i, j;

	if(pPivot)
		pivot = *pPivot;
	else
		pivot.Init();

	negPivot = -pivot;

	mFromPivot.Identity();
	mFromPivot.SetTranslation(negPivot);

	mToPivot.Identity();
	mToPivot.SetTranslation(pivot);

	saaRot.x = pRot->x;
	saaRot.y = pRot->y;
	saaRot.z = pRot->z;
	SAA_matrixCreateXYZRotation(&saaRot, saaMat);

	for(i=0; i < 4; i++)
	{
		for(j=0; j < 4; j++)
		{
			pMat->m[i][j] = saaMat[j][i];
		}
	}

	*pMat = mFromPivot * *pMat * mToPivot;
}


// AvP2 0x100069a0. A model's transform from its translation, rotation and
// scaling.
void GetModelTransform(LTMatrix *pMat, LTVector *pTrans, LTVector *pRot, LTVector *pScale)
{
	LTMatrix mTrans, mRot, mScale;

	mTrans.Identity();
	mTrans.SetTranslation(*pTrans);

	GetRotationMatrix(&mRot, pRot, NULL);

	mScale.SetupScalingMatrix(*pScale);

	*pMat = mTrans * mScale * mRot;
}


// AvP2 0x10006b10.
TextureInfo* FindTexture(CMoArray<TextureInfo> &textures, SAA_Elem *pMaterial)
{
	DWORD i;

	for(i=0; i < textures.GetSize(); i++)
	{
		if(memcmp(&textures[i].m_Material, pMaterial, sizeof(SAA_Elem)) == 0)
			return &textures[i];
	}

	return NULL;
}


// AvP2 0x10006b70. Adds a brush of one polygon (the points in the
// opposite order) under pParent, with pTemplate's properties.
void AddBrush(CEditRegion *pRegion, CWorldNode *pParent, CWorldNode *pTemplate,
	LTVector *pPoints, DWORD nPoints)
{
	CEditBrush *pBrush;
	CEditPoly *pPoly;
	CBaseProp *pProp;
	CEditVert vert;
	char *pName;
	DWORD i;

	pBrush = no_CreateNewBrush(pRegion, NULL);
	no_AttachNode(pRegion, pBrush, pParent);

	pPoly = new CEditPoly(pBrush);
	pBrush->m_Polies.Append(pPoly);

	pBrush->m_PropList.CopyValues(&pTemplate->m_PropList);
	pName = pBrush->m_TypeName;
	strncpy(pName, pTemplate->m_TypeName, TYPENAME_LEN);
	pName[TYPENAME_LEN] = 0;

	for(i=0; i < nPoints; i++)
	{
		vert = pPoints[i];
		pBrush->m_Points.Append(vert);
		pPoly->m_Indices.Append((WORD)(nPoints - i - 1));
	}

	pProp = pBrush->m_PropList.GetProp("NoSnap");
	if(pProp && pProp->m_Type == PT_BOOL)
		((CBoolProp*)pProp)->m_Value = TRUE;

	pProp = pBrush->m_PropList.GetProp("LightMap");
	if(pProp && pProp->m_Type == PT_BOOL)
		((CBoolProp*)pProp)->m_Value = FALSE;

	pProp = pBrush->m_PropList.GetProp("Subdivide");
	if(pProp && pProp->m_Type == PT_BOOL)
		((CBoolProp*)pProp)->m_Value = FALSE;

	pPoly->UpdatePlane();
	pPoly->SetupBaseTextureSpace();
	pPoly->m_pTextureName = "";
}


// AvP2 0x10007030. Exports one model: one brush for each polygon (a
// fan of triangles if it is not flat), under a Terrain object.
BOOL ExportModel(CEditRegion *pRegion, SAA_Scene *pScene, SAA_Elem *pElem,
	char *pTerrainName, char *pBrushName)
{
	CMoArray<SAA_SubElem> polies;
	CMoArray<SAA_SubElem> triangles;			// talon: never used
	CMoArray<int> vertIndices;
	CMoArray<SAA_DVector> triVertexPositions;	// talon: never used
	CMoArray<SAA_DVector> actualVertexPositions;
	CMoArray<SAA_Elem> materials;
	CMoArray<TextureInfo> textures;
	TextureInfo newTexture;
	CMoArray<SAA_SubElem> polyCtrlVerts;
	CMoArray<LTVector> tVerts;
	SAA_WireType wireType;
	int nPolies, nActualVertices, nPolyVerts;
	int i, j;
	LTVector trans, rot, scale, zeroRot;
	LTMatrix mFlip, mTransform, mFinal, mTex, mRot;
	SAA_Elem modelTexture;
	char picName[512], fileTitle[512];
	int cropMinU, cropMinV, cropMaxU, cropMaxV;
	float uOffset, vOffset, uScale, vScale;
	int texWidth, texHeight;
	LTVector bbMin, bbMax;
	float pMag, qMag;
	TextureInfo *pTex;
	CEditBrush *pTemplate;
	CBaseEditObj *pTerrain;
	SAA_DVector *pPos;
	LTVector pos, normal, tri[3];
	LTVector corner1, corner2, corner3, v1, v2, v3;
	float dist;
	BOOL bPlanar;


	if(!SAA_CHECK(SAA_elementGetWireType(pScene, pElem, &wireType)))
		return FALSE;

	// Hidden models are not exported.
	if(wireType == SAA_WIR_HIDDEN)
		return TRUE;

	if(!(SAA_CHECK(SAA_meshGetNbPolygons(pScene, pElem, &nPolies)) &&
		LE_CHECK(polies.SetSize(nPolies)) &&
		SAA_CHECK(SAA_meshGetPolygons(pScene, pElem, SAA_GEOM_DEFORMED, 0, nPolies, polies.GetArray())) &&
		SAA_CHECK(SAA_modelGetNbVertices(pScene, pElem, &nActualVertices)) &&
		LE_CHECK(actualVertexPositions.SetSize(nActualVertices)) &&
		SAA_CHECK(SAA_modelGetVertices(pScene, pElem, SAA_GEOM_DEFORMED, 0, nActualVertices, actualVertexPositions.GetArray()))))
	{
		return FALSE;
	}

	// The model's transform, into LithTech's left-handed space.
	SAA_modelGetTranslation(pScene, pElem, SAA_COORDSYS_LOCAL, &trans.x, &trans.y, &trans.z);
	SAA_modelGetRotation(pScene, pElem, SAA_COORDSYS_LOCAL, &rot.x, &rot.y, &rot.z);
	SAA_modelGetScaling(pScene, pElem, SAA_COORDSYS_LOCAL, &scale.x, &scale.y, &scale.z);

	mFlip.SetupScalingMatrix(LTVector(1.0f, 1.0f, -1.0f));

	GetModelTransform(&mTransform, &trans, &rot, &scale);
	mFinal = mFlip * mTransform;

	// The materials of the polygons, and a texture for each material.
	materials.SetSize(nPolies);
	memset(materials.GetArray(), 0, sizeof(SAA_Elem) * materials.GetSize());
	SAA_triangleGetMaterials(pScene, pElem, nPolies, polies.GetArray(), materials.GetArray());

	for(i=0; i < (int)materials.GetSize(); i++)
	{
		if(!FindTexture(textures, &materials[i]))
		{
			newTexture.m_Material = materials[i];
			textures.Append(newTexture);
		}
	}

	for(i=0; i < (int)textures.GetSize(); i++)
	{
		pTex = &textures[i];

		if(SAA_materialRelationGetT2DLocElements(pScene, &pTex->m_Material, 1, &modelTexture) != SI_SUCCESS)
			continue;

		if(SAA_texture2DGetPicName(pScene, &modelTexture, sizeof(picName), picName) == SI_SUCCESS)
		{
			CHelpers::ExtractNames(picName, NULL, NULL, fileTitle, NULL);
			sprintf(pTex->m_TextureName, "tex\\land\\%s.dtx", fileTitle);
		}
		else
		{
			pTex->m_TextureName[0] = 0;
		}

		SAA_texture2DGetCropMin(pScene, &modelTexture, &cropMinU, &cropMinV);
		SAA_texture2DGetCropMax(pScene, &modelTexture, &cropMaxU, &cropMaxV);
		SAA_texture2DGetUOffset(pScene, &modelTexture, &uOffset);
		SAA_texture2DGetVOffset(pScene, &modelTexture, &vOffset);
		SAA_texture2DGetUScale(pScene, &modelTexture, &uScale);
		SAA_texture2DGetVScale(pScene, &modelTexture, &vScale);

		if(SAA_CHECK(SAA_texture2DSetCropMax(pScene, &modelTexture, 32767, 32767)) &&
			SAA_CHECK(SAA_texture2DGetCropMax(pScene, &modelTexture, &texWidth, &texHeight)))
		{
			texWidth++;
			texHeight++;

			// The texture space: the model's bounding box from above.
			mTex = mTransform;
			SAA_modelGetBoundingBox(pScene, pElem, &bbMin.x, &bbMin.y, &bbMin.z, &bbMax.x, &bbMax.y, &bbMax.z);

			corner1.Init(bbMin.x, bbMax.y, bbMax.z);
			corner2.Init(bbMax.x, bbMax.y, bbMax.z);
			corner3.Init(bbMin.x, bbMax.y, bbMin.z);
			MatVMul_H(&v1, &mTex, &corner1);
			MatVMul_H(&v2, &mTex, &corner2);
			MatVMul_H(&v3, &mTex, &corner3);
			pTex->m_O = v1;
			pTex->m_P = v2 - v1;
			pTex->m_Q = v1 - v3;

			zeroRot.Init();
			GetRotationMatrix(&mRot, &zeroRot, NULL);
			MatVMul_InPlace_H(&mRot, &pTex->m_O);
			MatVMul_InPlace_H(&mRot, &pTex->m_P);
			MatVMul_InPlace_H(&mRot, &pTex->m_Q);

			pTex->m_O += pTex->m_P * uOffset;
			pTex->m_O += pTex->m_Q * vOffset;
			pTex->m_P *= uScale;
			pTex->m_Q *= vScale;

			pMag = pTex->m_P.Mag();
			qMag = pTex->m_Q.Mag();
			pTex->m_P.Norm();
			pTex->m_Q.Norm();
			pTex->m_P /= pMag / texWidth;
			pTex->m_Q /= qMag / texHeight;
		}
		else
		{
			ShowMessage(MB_OK, "Unable to get texture dimensions.");
			return FALSE;
		}
	}

	// The brushes, under a Terrain object.
	pTemplate = no_CreateNewBrush(pRegion, NULL);
	SetupWorldNodeFromClass(&_Brush_Class__, NULL, pTemplate, pRegion, pBrushName);

	pTerrain = new CBaseEditObj;
	no_InitializeNewNode(pRegion, pTerrain, &pRegion->m_RootNode);
	SetupWorldNodeFromClass(&_Terrain_Class__, NULL, pTerrain, pRegion, pTerrainName);

	for(i=0; i < nPolies; i++)
	{
		if(!SAA_CHECK(SAA_polygonGetNbCtrlVertices(pScene, pElem, 1, &polies[i], &nPolyVerts)) ||
			!LE_CHECK(nPolyVerts >= 3) ||
			!LE_CHECK(polyCtrlVerts.SetSize(nPolyVerts)) ||
			!SAA_CHECK(SAA_polygonGetCtrlVertices(pScene, pElem, 1, &polies[i], &nPolyVerts, polyCtrlVerts.GetArray())) ||
			!LE_CHECK(vertIndices.SetSize(nPolyVerts)) ||
			!SAA_CHECK(SAA_ctrlVertexGetIndices(pScene, pElem, nPolyVerts, polyCtrlVerts.GetArray(), vertIndices.GetArray())) ||
			!LE_CHECK(tVerts.SetSize(nPolyVerts)))
		{
			no_DestroyNode(pRegion, pTemplate, FALSE);
			return FALSE;
		}

		for(j=0; j < nPolyVerts; j++)
		{
			pPos = &actualVertexPositions[vertIndices[j]];
			pos.x = (float)pPos->x;
			pos.y = (float)pPos->y;
			pos.z = (float)pPos->z;
			MatVMul_H(&tVerts[j], &mFinal, &pos);
		}

		normal = (tVerts[1] - tVerts[0]).Cross(tVerts[2] - tVerts[0]);
		normal.Norm();
		dist = normal.Dot(tVerts[0]);

		bPlanar = TRUE;
		for(j=3; j < nPolyVerts; j++)
		{
			if(fabs(normal.Dot(tVerts[j]) - dist) > 0.05f)
			{
				bPlanar = FALSE;
				break;
			}
		}

		if(bPlanar)
		{
			AddBrush(pRegion, pTerrain, pTemplate, tVerts.GetArray(), tVerts.GetSize());
		}
		else
		{
			// Not flat: a fan of triangles.
			tri[0] = tVerts[0];
			for(j=1; j < nPolyVerts-1; j++)
			{
				tri[1] = tVerts[j];
				tri[2] = tVerts[j+1];
				AddBrush(pRegion, pTerrain, pTemplate, tri, 3);
			}
		}
	}

	if(g_pDebugFile)
	{
		fprintf(g_pDebugFile, "%d\n", tVerts.GetSize());
		fprintf(g_pDebugFile, "%d\n", vertIndices.GetSize());

		for(i=0; i < (int)tVerts.GetSize(); i++)
			fprintf(g_pDebugFile, "%f %f %f ", tVerts[i].x, tVerts[i].y, tVerts[i].z);

		for(i=0; i < (int)vertIndices.GetSize(); i++)
			fprintf(g_pDebugFile, "%d ", vertIndices[i]);
	}

	no_DestroyNode(pRegion, pTemplate, FALSE);
	return TRUE;
}


// AvP2 0x10008ce0.
extern "C" _CUS_EXTERN SI_Error init(SAA_CustomContext context)
{
	CEditRegion region;
	CMoArray<SAA_Elem> models;
	CMoFileIO outFile;
	SAA_Scene scene;
	int nModels;
	OPENFILENAME ofn;
	char filter[256];
	char fileName[256];
	char terrainName[128];
	char brushName[128];
	char *pFilename;
	DWORD i;
	SI_Error err;

	g_bCheckNodes = FALSE;

	err = SAA_sceneInit();
	if(err != LE_SCENEINIT_OK && err != SI_SUCCESS)
		goto Failed;

	if(SAA_sceneGetCurrent(&scene) != SI_SUCCESS)
	{
		ShowMessage(MB_OK, "SAA_sceneGetCurrent failed.");
		goto Failed;
	}

	if(SAA_sceneGetNbModels(&scene, &nModels) != SI_SUCCESS ||
		!models.SetSize(nModels) ||
		SAA_sceneGetModels(&scene, nModels, models.GetArray()) != SI_SUCCESS)
	{
		ShowMessage(MB_OK, "No models in scene.");
		goto Failed;
	}

	strcpy(filter, "ED Files (*.ed)");
	filter[strlen(filter)+1] = 0;
	strcpy(fileName, "SomeFile.ed");

	memset(&ofn, 0, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.lpstrFilter = filter;
	ofn.nFilterIndex = 1;
	ofn.lpstrFile = fileName;
	ofn.nMaxFile = sizeof(fileName);
	ofn.lpstrTitle = "Select file...";
	ofn.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST;
	ofn.lpstrDefExt = "ed";
	if(!GetSaveFileName(&ofn))
		goto Failed;

	pFilename = ofn.lpstrFile;

	g_pDebugFile = fopen("landexport.tmp", "wt");

	for(i=0; i < models; i++)
	{
		sprintf(terrainName, "Terrain%d", i);
		sprintf(brushName, "Brush%d", region.m_Brushes.GetSize());
		ExportModel(&region, &scene, &models[i], terrainName, brushName);
	}

	if(g_pDebugFile)
	{
		fclose(g_pDebugFile);
		g_pDebugFile = NULL;
	}

	if(outFile.Open(pFilename, "wb"))
	{
		region.SaveFile(outFile, FALSE);
		outFile.Close();
		return SI_SUCCESS;
	}
	else
	{
		ShowMessage(MB_OK, "Unable to open %s for writing.", pFilename);
	}

Failed:
	return LE_INIT_FAILED;
}


// AvP2 0x10009060.
extern "C" _CUS_EXTERN SI_Error cleanup(SAA_CustomContext context)
{
	return SI_SUCCESS;
}
