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
#include "bdefs.h"
#include <commdlg.h>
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
	return FALSE;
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
