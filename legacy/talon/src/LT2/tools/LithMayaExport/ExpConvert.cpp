// ExpConvert.cpp -- the conversion of the exporter's scene to a LithTech
// model, and of its animations (LithMayaExport.mll, 1999).
//
// talon: written from the image: the third object, 0x10001930..
// 0x100027c0 (its g_QNext copy is 0x10019068; progress/
// LithMayaExport_map.md). Its own functions, then the CMoArray template
// code that it brings in first (Insert 0x100026a0, _AllocateTArray
// 0x10002730). The file and function names are ours.

#include "ExpScene.h"


// 0x10019074, after the object's g_QNext copy: 8 bytes, {short 1, short 2,
// 0}. Nothing refers to them. talon: the type and the name are ours.
static WORD g_Unknown_10019074[4] = {1, 2, 0, 0};


void	ConvertNode(CExpNode *pNode, ModelNode *pModelNode);
void	SetupDefVertices(CExpNode *pNode, ModelNode *pModelNode);
void	ConvertGeometry(CExpNode *pNode, ModelNode *pModelNode, Model *pModel);
BOOL	CompareNodes(Model *pModel, ModelNode *pNode1, ModelNode *pNode2);
DWORD	CountNodeVerts(Model *pModel, DWORD iNode);
BOOL	BuildAnim(CExpScene *pScene, CExpAnim *pExpAnim, Model *pModel);
BOOL	BuildAnimNode(CExpAnim *pExpAnim, CExpAnimNode *pExpNode, AnimNode *pNode,
	AnimNode *pParent, ModelNode *pModelNode, ModelAnim *pAnim);
BOOL	BuildVertexAnim(CExpAnim *pExpAnim, CExpAnimNode *pExpNode, AnimNode *pNode);
BOOL	CopyTransforms(CExpAnim *pExpAnim, CExpAnimNode *pExpNode, AnimNode *pNode);


// ------------------------------------------------------------------------
// The geometry
// ------------------------------------------------------------------------

// 0x10001930
Model* ConvertScene(CExpScene *pScene, BOOL bRemoveNodes)
{
	Model *pModel;

	pModel = CreateModel();

	ConvertNode(pScene->m_pRoot, &pModel->m_RootNode);
	model_SetupFlatNodeList(pModel);
	ConvertGeometry(pScene->m_pRoot, &pModel->m_RootNode, pModel);
	SetupDefVertices(pScene->m_pRoot, &pModel->m_RootNode);

	if(bRemoveNodes)
		pModel->RemoveRemovableNodes();

	model_Unknown_10005550(pModel);
	model_Unknown_100057a0(pModel);
	model_Unknown_100045e0(pModel);
	model_BuildTriangleNormals(pModel);
	model_BuildVertexNormals(pModel);

	pModel->m_VertexStartNum = (WORD*)malloc(sizeof(WORD));
	pModel->m_VertexStartNum[0] = 0;

	return pModel;
}


// 0x100019c0: the node's name, flags and children.
void ConvertNode(CExpNode *pNode, ModelNode *pModelNode)
{
	DWORD i;

	pModelNode->m_pName = pNode->m_Name.Dup();
	pModelNode->m_Flags = (unsigned char)pNode->m_Flags;

	pModelNode->m_nChildren = pNode->m_Children.GetSize();
	pModelNode->m_Children = model_AllocNodes(pModelNode->m_nChildren);

	for(i=0; i < pModelNode->m_nChildren; i++)
		ConvertNode(pNode->m_Children[i], &pModelNode->m_Children[i]);
}


// 0x10001a20: a deformation node animates all its vertices.
void SetupDefVertices(CExpNode *pNode, ModelNode *pModelNode)
{
	DWORD i;

	for(i=0; i < pModelNode->m_nChildren; i++)
		SetupDefVertices(pNode->m_Children[i], &pModelNode->m_Children[i]);

	if(pModelNode->m_Flags & MNODE_DEFORMATION)
	{
		pModelNode->m_DefVertices = (WORD*)dalloc(pNode->m_Verts.GetSize() * sizeof(WORD));
		pModelNode->m_nDefVertices = pNode->m_Verts.GetSize();

		for(i=0; i < pModelNode->m_nDefVertices; i++)
			pModelNode->m_DefVertices[i] = (WORD)(pNode->m_iFirstVert + i);
	}
}


// 0x10001aa0: adds the node's vertices and triangles to the model's, and
// its children's.
//
// talon: retail bug: the model's old m_TriUVs is not freed (0x10001cb5).
void ConvertGeometry(CExpNode *pNode, ModelNode *pModelNode, Model *pModel)
{
	DWORD i, nOldTris, nNewTris, nOldVerts, nNewVerts;
	ModelVert *pVerts;
	ModelTri *pTris;
	ModelTriUVs *pUVs;
	CExpTri *pTri;

	nOldTris = pModel->m_nTris;
	nNewTris = pNode->m_Tris.GetSize() + nOldTris;
	nOldVerts = pModel->m_nVerts;
	nNewVerts = pNode->m_Verts.GetSize() + nOldVerts;

	pNode->m_iFirstVert = nOldVerts;

	// The vertices.
	pVerts = (ModelVert*)dalloc(nNewVerts * sizeof(ModelVert));
	memcpy(pVerts, pModel->m_Verts, nOldVerts * sizeof(ModelVert));

	for(i=0; i < pNode->m_Verts.GetSize(); i++)
	{
		pVerts[nOldVerts+i].m_Vec = pNode->m_Verts[i];
		pVerts[nOldVerts+i].m_iNode = (unsigned char)pModelNode->m_NodeIndex;
	}

	if(pModel->m_Verts)
		dfree(pModel->m_Verts);

	pModel->m_nNormalVerts = nNewVerts;
	pModel->m_nVerts = nNewVerts;
	pModel->m_Verts = pVerts;

	// The triangles.
	pTris = (ModelTri*)dalloc(nNewTris * sizeof(ModelTri));
	memcpy(pTris, pModel->m_Tris, nOldTris * sizeof(ModelTri));

	for(i=0; i < pNode->m_Tris.GetSize(); i++)
	{
		pTri = pNode->m_Tris[i];
		pTris[nOldTris+i].m_Indices[0] = (WORD)(pTri->m_Indices[0] + pNode->m_iFirstVert);
		pTris[nOldTris+i].m_Indices[1] = (WORD)(pTri->m_Indices[1] + pNode->m_iFirstVert);
		pTris[nOldTris+i].m_Indices[2] = (WORD)(pTri->m_Indices[2] + pNode->m_iFirstVert);
		pTris[nOldTris+i].m_iNode = (unsigned char)pModelNode->m_NodeIndex;
	}

	if(pModel->m_Tris)
		dfree(pModel->m_Tris);

	pModel->m_Tris = pTris;
	pModel->m_nTris = nNewTris;

	// Their texture coordinates.
	pUVs = (ModelTriUVs*)dalloc(nNewTris * sizeof(ModelTriUVs));
	memcpy(pUVs, pModel->m_TriUVs, nOldTris * sizeof(ModelTriUVs));

	for(i=0; i < pNode->m_Tris.GetSize(); i++)
	{
		pTri = pNode->m_Tris[i];
		pUVs[nOldTris+i].m_UVs[0] = pTri->m_UVs.m_UVs[0];
		pUVs[nOldTris+i].m_UVs[1] = pTri->m_UVs.m_UVs[1];
		pUVs[nOldTris+i].m_UVs[2] = pTri->m_UVs.m_UVs[2];
	}

	pModel->m_TriUVs = pUVs;

	for(i=0; i < pNode->m_Children.GetSize(); i++)
		ConvertGeometry(pNode->m_Children[i], &pModelNode->m_Children[i], pModel);
}


// ------------------------------------------------------------------------
// The animations
// ------------------------------------------------------------------------

// 0x10001d00
int AddSceneAnimations(CExpScene *pScene, Model *pModel, BOOL bRemoveNodes)
{
	Model *pTest, *pAnimModel;
	ModelAnim *pAnim;
	DWORD i;
	BOOL bSame;

	// Is the scene's geometry the model's?
	pTest = ConvertScene(pScene, bRemoveNodes);
	if(!pTest)
		return 1;

	bSame = CompareNodes(pTest, &pTest->m_RootNode, &pModel->m_RootNode);
	DestroyModel(pTest);
	if(!bSame)
		return 1;

	// Make the animations on a model of the scene with all its nodes.
	pAnimModel = ConvertScene(pScene, FALSE);
	if(!pAnimModel)
		return 1;

	for(i=0; i < pScene->m_Anims.GetSize(); i++)
	{
		if(!BuildAnim(pScene, pScene->m_Anims[i], pAnimModel))
		{
			DestroyModel(pAnimModel);
			return 2;
		}
	}

	if(bRemoveNodes)
		pAnimModel->RemoveRemovableNodes();

	// Copy them to the model.
	for(i=0; i < pScene->m_Anims.GetSize(); i++)
	{
		pAnim = new ModelAnim;
		pModel->m_Anims.Append(pAnim);
		model_CopyAnim(pModel, pAnim, pAnimModel->m_Anims[i]);
	}

	DestroyModel(pAnimModel);
	return 0;
}


// 0x10001f40: are the two node trees the same?
//
// talon: retail bug: it counts the vertices of both nodes in pModel, and
// the two nodes have the same index there, so the counts are always the
// same.
BOOL CompareNodes(Model *pModel, ModelNode *pNode1, ModelNode *pNode2)
{
	DWORD i;

	if(pNode1->m_nChildren != pNode2->m_nChildren)
		return FALSE;

	if(pNode1->m_NodeIndex != pNode2->m_NodeIndex)
		return FALSE;

	if(CountNodeVerts(pModel, pNode1->m_NodeIndex) != CountNodeVerts(pModel, pNode2->m_NodeIndex))
		return FALSE;

	for(i=0; i < pNode1->m_nChildren; i++)
	{
		if(!CompareNodes(pModel, &pNode1->m_Children[i], &pNode2->m_Children[i]))
			return FALSE;
	}

	return TRUE;
}


// 0x10001fe0: the number of the model's vertices on a node.
DWORD CountNodeVerts(Model *pModel, DWORD iNode)
{
	DWORD i, count;

	count = 0;
	for(i=0; i < pModel->m_nNormalVerts; i++)
	{
		if(pModel->m_Verts[i].m_iNode == iNode)
			count++;
	}

	return count;
}


// 0x10002020: adds an animation of the scene to the model.
BOOL BuildAnim(CExpScene *pScene, CExpAnim *pExpAnim, Model *pModel)
{
	ModelAnim *pAnim;
	DWORD i, firstTime;
	BOOL bRet;

	pAnim = new ModelAnim;
	pModel->m_Anims.Append(pAnim);

	pAnim->m_pName = model_AddString(pModel, pExpAnim->m_Name.m_pStr);

	// The keyframes, from time 0.
	pAnim->m_KeyFrames.SetSize(pExpAnim->m_Keys.GetSize());
	for(i=0; i < pExpAnim->m_Keys.GetSize(); i++)
		pAnim->m_KeyFrames[i].m_Time = *pExpAnim->m_Keys[i];

	if(pAnim->m_KeyFrames.GetSize() > 0)
	{
		firstTime = pAnim->m_KeyFrames[0].m_Time;
		for(i=0; i < pAnim->m_KeyFrames.GetSize(); i++)
			pAnim->m_KeyFrames[i].m_Time -= firstTime;

		pAnim->m_AnimTime = pAnim->m_KeyFrames.Last().m_Time;
	}

	bRet = BuildAnimNode(pExpAnim, &pExpAnim->m_RootNode, &pAnim->m_RootNode, NULL,
		&pModel->m_RootNode, pAnim);
	if(bRet)
	{
		model_SetupAnimNodeList(pModel, pAnim);
		model_Unknown_100056e0(pModel, pAnim);
		model_GetAnimBounds(pModel, pAnim, &pAnim->m_vMin, &pAnim->m_vMax);
		pAnim->m_vDims = (pAnim->m_vMax - pAnim->m_vMin) * 0.5f;
	}

	return bRet;
}


// 0x10002220: a node's track, and its children's.
BOOL BuildAnimNode(CExpAnim *pExpAnim, CExpAnimNode *pExpNode, AnimNode *pNode,
	AnimNode *pParent, ModelNode *pModelNode, ModelAnim *pAnim)
{
	DWORD i, nChildren;

	pNode->m_pDefVertexData = NULL;

	if(pExpNode->m_Children.GetSize() != pModelNode->m_nChildren)
		return FALSE;

	if(!(pExpNode->m_pNode->m_Flags & MNODE_DEFORMATION) && pExpNode->m_VertFrames.GetSize() > 0)
		return FALSE;

	pNode->m_pNode = pModelNode;
	pNode->m_pAnim = pAnim;
	pNode->m_pParent = pParent;

	if(!CopyTransforms(pExpAnim, pExpNode, pNode))
		return FALSE;

	if(pModelNode->m_Flags & MNODE_DEFORMATION)
	{
		if(!BuildVertexAnim(pExpAnim, pExpNode, pNode))
			return FALSE;
	}

	nChildren = pExpNode->m_Children.GetSize();
	pNode->m_Children = (AnimNode*)dalloc_z(nChildren * sizeof(AnimNode));

	for(i=0; i < nChildren; i++)
	{
		if(!BuildAnimNode(pExpAnim, pExpNode->m_Children[i], &pNode->m_Children[i],
			pNode, &pModelNode->m_Children[i], pAnim))
		{
			return FALSE;
		}
	}

	return TRUE;
}


// 0x10002320: a deformation node's vertices at each key, compressed to
// three bytes each.
//
// talon: retail bug: CopyTransforms has already allocated m_KeyFrames;
// this allocates it again and does not free the first (0x100025b1).
BOOL BuildVertexAnim(CExpAnim *pExpAnim, CExpAnimNode *pExpNode, AnimNode *pNode)
{
	DVector vMin, vMax, vRange, vInvScale, vOffset;
	CMoArray<DVector> *pFrame;
	DVector *pVert;
	unsigned char *pOut;
	DWORD i, j, nKeys;

	vMin.Init(100000.0f, 100000.0f, 100000.0f);
	vMax.Init(-100000.0f, -100000.0f, -100000.0f);

	for(i=0; i < pExpNode->m_VertFrames.GetSize(); i++)
	{
		pFrame = pExpNode->m_VertFrames[i];
		for(j=0; j < pFrame->GetSize(); j++)
		{
			pVert = &(*pFrame)[j];

			if(pVert->x <= vMin.x)
				vMin.x = pVert->x;
			if(pVert->y <= vMin.y)
				vMin.y = pVert->y;
			if(pVert->z <= vMin.z)
				vMin.z = pVert->z;

			if(pVert->x >= vMax.x)
				vMax.x = pVert->x;
			if(pVert->y >= vMax.y)
				vMax.y = pVert->y;
			if(pVert->z >= vMax.z)
				vMax.z = pVert->z;
		}
	}

	vRange = vMax - vMin;
	pNode->m_DefScale = vRange * (1.0f / 255.0f);
	pNode->m_DefTranslation = vMin;

	vInvScale.x = 255.9f / vRange.x;
	vInvScale.y = 255.9f / vRange.y;
	vInvScale.z = 255.9f / vRange.z;
	vOffset = -vMin;

	nKeys = pExpAnim->m_Keys.GetSize();
	if(pExpNode->m_VertFrames.GetSize() != nKeys)
		return FALSE;

	pOut = (unsigned char*)dalloc(pExpNode->m_pNode->m_Verts.GetSize() * nKeys * 3);
	pNode->m_pDefVertexData = pOut;

	for(i=0; i < nKeys; i++)
	{
		if(pExpNode->m_VertFrames[i]->GetSize() != pExpNode->m_pNode->m_Verts.GetSize())
			return FALSE;

		for(j=0; j < pExpNode->m_pNode->m_Verts.GetSize(); j++)
		{
			pVert = &(*pExpNode->m_VertFrames[i])[j];

			pOut[0] = (unsigned char)((pVert->x + vOffset.x) * vInvScale.x);
			pOut[1] = (unsigned char)((pVert->y + vOffset.y) * vInvScale.y);
			pOut[2] = (unsigned char)((pVert->z + vOffset.z) * vInvScale.z);
			pOut += 3;
		}
	}

	pNode->m_KeyFrames = (NodeKeyFrame*)dalloc(nKeys * sizeof(NodeKeyFrame));
	for(i=0; i < nKeys; i++)
	{
		pNode->m_KeyFrames[i].m_Translation.Init();
		VEC_INIT(pNode->m_KeyFrames[i].m_Quaternion.m_Vec);
		pNode->m_KeyFrames[i].m_Quaternion.m_Spin = 1.0f;
	}

	return TRUE;
}


// 0x10002600: the node's transform at each key.
BOOL CopyTransforms(CExpAnim *pExpAnim, CExpAnimNode *pExpNode, AnimNode *pNode)
{
	DWORD i, nKeys;

	nKeys = pExpAnim->m_Keys.GetSize();
	if(pExpNode->m_Transforms.GetSize() != nKeys)
		return FALSE;

	pNode->m_KeyFrames = (NodeKeyFrame*)dalloc(nKeys * sizeof(NodeKeyFrame));
	for(i=0; i < nKeys; i++)
	{
		pNode->m_KeyFrames[i].m_Translation = pExpNode->m_Transforms[i]->m_Pos;
		pNode->m_KeyFrames[i].m_Quaternion = pExpNode->m_Transforms[i]->m_Rot;
	}

	return TRUE;
}
