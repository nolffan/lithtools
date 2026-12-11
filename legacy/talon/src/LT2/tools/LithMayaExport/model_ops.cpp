// model_ops.cpp -- the LithTech 1.x model library's object 6
// (LithMayaExport.mll, 1999, 0x10005290..0x10007380): the model's
// allocation, its node lists, the transforms and the vertices of an
// animation at a time, the animations' bounds, the string list, the copy
// of an animation, and the save (LithTech 1's .abc, version 6).
//
// talon: no source of the 1999 library is known. The file name and all
// the function names are ours (LT2's model_save.cpp has mod_StartChunk and
// the Save functions of the classes, its descendants). The object starts
// at 0x10005290: object 5's template code ends at 0x10005284
// (CMoArray<>::_InitArray), and this object's .data is its copy of g_QNext
// (0x10019098) and the save's literals ("TransformInfo" .. "Header",
// 0x100190a4..0x10019113). Its .bss is DestroyModel's two counters
// (0x1001c648, 0x1001c64c) and the statics of the transforms
// (0x1001c654..0x1001c6fc).

#include "bdefs.h"
#include "model.h"
#include "model_ops.h"


// What all the models' node lists, and their other lists, take. DestroyModel
// subtracts a model's sizes; nothing in the image adds to them.
DWORD g_ModelNodeListMemory = 0;	// 0x1001c648
DWORD g_ModelDataMemory = 0;		// 0x1001c64c


static DWORD	model_CountNodes(ModelNode *pNode, BOOL bDeformationOnly);
static void		model_FillFlatNodeList(Model *pModel, ModelNode *pNode, DWORD *pCurIndex);
static void		model_FillDefNodeList(Model *pModel, ModelNode *pNode, DWORD *pCurIndex);
static void		model_FillAnimNodeList(ModelAnim *pAnim, AnimNode *pNode, DWORD *pCurIndex);
static void		model_FillAnimDefNodeList(ModelAnim *pAnim, AnimNode *pNode, DWORD *pCurIndex);
static DMatrix*	model_SetupNodeTransform(AnimNode *pNode1, AnimNode *pNode2, DMatrix *pParent, DMatrix *pMat);
static BOOL		model_CopyAnimNode(Model *pModel, ModelNode *pNode, ModelAnim *pAnim,
	AnimNode *pDest, AnimNode *pParent, AnimNode *pSrc);
static void		model_CalcBounds(Model *pModel);
static void		model_SaveGeometry(Model *pModel, CAbstractIO &file);
static void		model_SaveNode(ModelNode *pNode, CAbstractIO &file);
static void		model_SaveAnim(ModelAnim *pAnim, CAbstractIO &file);
static void		model_SaveAnimNode(AnimNode *pNode, CAbstractIO &file);
static DWORD	mod_StartChunk(CAbstractIO *pFile, const char *pName, DWORD prevChunk);


// The state of model_SetupNodeTransforms, for its recursion.
static Model	*g_pTransformModel;		// 0x1001c654
static DWORD	g_iTransformKey1;		// 0x1001c694
static DWORD	g_iTransformKey2;		// 0x1001c698
static float	g_TransformPercent;		// 0x1001c6ac
static DWORD	g_bTransformFlip;		// 0x1001c680: Model::m_Unknown_d4, for the root only



Model* CreateModel()
{
	return new Model;
}


void DestroyModel(Model *pModel)
{
	if(pModel)
	{
		g_ModelNodeListMemory -= pModel->m_NodeListMemory;
		g_ModelDataMemory -= pModel->m_DataMemory;
		delete pModel;
	}
}


void model_TermNode(ModelNode *pNode)
{
	DWORD i;

	if(pNode->m_DefVertices)
	{
		dfree(pNode->m_DefVertices);
		pNode->m_DefVertices = NULL;
	}

	pNode->m_nDefVertices = 0;

	if(pNode->m_Children)
	{
		for(i=0; i < pNode->m_nChildren; i++)
			model_TermNode(&pNode->m_Children[i]);

		dfree(pNode->m_Children);
	}
}


void model_TermAnimNode(AnimNode *pNode)
{
	DWORD i;

	if(pNode->m_KeyFrames)
	{
		dfree(pNode->m_KeyFrames);
		pNode->m_KeyFrames = NULL;
	}

	if(pNode->m_pDefVertexData)
	{
		dfree(pNode->m_pDefVertexData);
		pNode->m_pDefVertexData = NULL;
	}

	if(pNode->m_Children)
	{
		for(i=0; i < pNode->m_pNode->m_nChildren; i++)
			model_TermAnimNode(&pNode->m_Children[i]);

		dfree(pNode->m_Children);
		pNode->m_Children = NULL;
	}
}


void model_SetupFlatNodeList(Model *pModel)
{
	DWORD size, curIndex;

	if(pModel->m_FlatNodeList)
	{
		dfree(pModel->m_FlatNodeList);
		pModel->m_FlatNodeList = NULL;
	}

	pModel->m_nNodes = model_CountNodes(&pModel->m_RootNode, FALSE);
	size = pModel->m_nNodes * sizeof(ModelNode*);
	pModel->m_FlatNodeList = (ModelNode**)dalloc(size);
	pModel->m_NodeListMemory += size;

	curIndex = 0;
	model_FillFlatNodeList(pModel, &pModel->m_RootNode, &curIndex);

	pModel->m_nDWordNodes = pModel->m_nNodes / 4;
	if(pModel->m_nNodes % 4)
		pModel->m_nDWordNodes++;
}


static DWORD model_CountNodes(ModelNode *pNode, BOOL bDeformationOnly)
{
	DWORD i, count;

	count = 1;
	if(bDeformationOnly && !(pNode->m_Flags & MNODE_DEFORMATION))
		count = 0;

	for(i=0; i < pNode->m_nChildren; i++)
		count += model_CountNodes(&pNode->m_Children[i], bDeformationOnly);

	return count;
}


static void model_FillFlatNodeList(Model *pModel, ModelNode *pNode, DWORD *pCurIndex)
{
	DWORD i;

	pNode->m_NodeIndex = (WORD)*pCurIndex;
	pModel->m_FlatNodeList[*pCurIndex] = pNode;
	++(*pCurIndex);

	for(i=0; i < pNode->m_nChildren; i++)
		model_FillFlatNodeList(pModel, &pNode->m_Children[i], pCurIndex);
}


// talon: the list has room for all the nodes (m_nNodes), not only the
// MNODE_DEFORMATION ones.
void model_Unknown_10005550(Model *pModel)
{
	DWORD size, curIndex;

	if(pModel->m_DefNodes)
	{
		dfree(pModel->m_DefNodes);
		pModel->m_DefNodes = NULL;
	}

	pModel->m_nDefNodes = model_CountNodes(&pModel->m_RootNode, TRUE);
	size = pModel->m_nNodes * sizeof(ModelNode*);
	pModel->m_DefNodes = (ModelNode**)dalloc(size);
	pModel->m_NodeListMemory += size;

	curIndex = 0;
	model_FillDefNodeList(pModel, &pModel->m_RootNode, &curIndex);
}


static void model_FillDefNodeList(Model *pModel, ModelNode *pNode, DWORD *pCurIndex)
{
	DWORD i;

	if(pNode->m_Flags & MNODE_DEFORMATION)
	{
		pModel->m_DefNodes[*pCurIndex] = pNode;
		++(*pCurIndex);
	}

	for(i=0; i < pNode->m_nChildren; i++)
		model_FillDefNodeList(pModel, &pNode->m_Children[i], pCurIndex);
}


void model_SetupAnimNodeList(Model *pModel, ModelAnim *pAnim)
{
	DWORD size, curIndex;

	if(pAnim->m_AnimNodes)
	{
		dfree(pAnim->m_AnimNodes);
		pAnim->m_AnimNodes = NULL;
	}

	size = pModel->m_nNodes * sizeof(AnimNode*);
	pAnim->m_AnimNodes = (AnimNode**)dalloc(size);
	pModel->m_DataMemory += size;

	curIndex = 0;
	model_FillAnimNodeList(pAnim, &pAnim->m_RootNode, &curIndex);
}


static void model_FillAnimNodeList(ModelAnim *pAnim, AnimNode *pNode, DWORD *pCurIndex)
{
	DWORD i;

	pAnim->m_AnimNodes[*pCurIndex] = pNode;
	++(*pCurIndex);

	for(i=0; i < pNode->m_pNode->m_nChildren; i++)
		model_FillAnimNodeList(pAnim, &pNode->m_Children[i], pCurIndex);
}


void model_Unknown_100056e0(Model *pModel, ModelAnim *pAnim)
{
	DWORD size, curIndex;

	if(pAnim->m_DefAnimNodes)
	{
		dfree(pAnim->m_DefAnimNodes);
		pAnim->m_DefAnimNodes = NULL;
	}

	size = pModel->m_nDefNodes * sizeof(AnimNode*);
	pAnim->m_DefAnimNodes = (AnimNode**)dalloc(size);
	pModel->m_DataMemory += size;

	curIndex = 0;
	model_FillAnimDefNodeList(pAnim, &pAnim->m_RootNode, &curIndex);
}


static void model_FillAnimDefNodeList(ModelAnim *pAnim, AnimNode *pNode, DWORD *pCurIndex)
{
	DWORD i;

	if(pNode->m_pNode->m_Flags & MNODE_DEFORMATION)
	{
		pAnim->m_DefAnimNodes[*pCurIndex] = pNode;
		++(*pCurIndex);
	}

	for(i=0; i < pNode->m_pNode->m_nChildren; i++)
		model_FillAnimDefNodeList(pAnim, &pNode->m_Children[i], pCurIndex);
}


void model_Unknown_100057a0(Model *pModel)
{
	DWORD size;

	if(pModel->m_Transforms)
	{
		dfree(pModel->m_Transforms);
		pModel->m_Transforms = NULL;
	}

	pModel->m_nTransforms = pModel->m_nNodes;
	size = pModel->m_nNodes * sizeof(DMatrix);
	pModel->m_Transforms = (DMatrix*)dalloc(size);
	pModel->m_DataMemory += size;
}


void model_SetupNodeTransforms(Model *pModel, ModelAnim *pAnim1, ModelAnim *pAnim2,
	DWORD iKey1, DWORD iKey2, float t, DMatrix *pMats)
{
	DMatrix identity;

	g_iTransformKey1 = iKey1;
	g_iTransformKey2 = iKey2;
	g_TransformPercent = t;
	g_bTransformFlip = pModel->m_Unknown_d4;
	g_pTransformModel = pModel;

	Mat_Identity(&identity);
	model_SetupNodeTransform(&pAnim1->m_RootNode, &pAnim2->m_RootNode, &identity, pMats);
}


// The rotation between two keyframes (the spherical interpolation of the
// quaternions).
static __inline void model_Slerp(float *pDest, float *pQ1, float *pQ2, float t)
{
	float rot1q[4];
	float omega, cosom, sinom;
	float scalerot0, scalerot1;
	int i;

	cosom = pQ1[0]*pQ2[0] + pQ1[1]*pQ2[1] + pQ1[2]*pQ2[2] + pQ1[3]*pQ2[3];

	if(cosom < 0.0f)
	{
		cosom = -cosom;
		for(i=0; i < 4; i++)
			rot1q[i] = -pQ2[i];
	}
	else
	{
		rot1q[0] = pQ2[0];
		rot1q[1] = pQ2[1];
		rot1q[2] = pQ2[2];
		rot1q[3] = pQ2[3];
	}

	if((1.0 - cosom) > 0.00001f)
	{
		omega = (float)acos(cosom);
		sinom = (float)sin(omega);
		scalerot0 = (float)sin((1.0 - t) * omega) / sinom;
		scalerot1 = (float)sin(t * omega) / sinom;
	}
	else
	{
		scalerot0 = 1.0f - t;
		scalerot1 = t;
	}

	for(i=0; i < 4; i++)
		pDest[i] = scalerot0 * pQ1[i] + scalerot1 * rot1q[i];
}


// The rotation matrix of a quaternion. talon: quatbase.h's
// quat_ConvertToMatrix (0x10003070) has the same math, but object 4 calls
// it out of line and 0x100058d0 expands it: so this is a copy of it, an
// inline function of this file (the name ours).
static __inline void model_QuatToMatrix(const float *pQuat, float mat[4][4])
{
	float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

	s = 2.0f / ((pQuat[0] * pQuat[0]) + (pQuat[1] * pQuat[1]) +
		(pQuat[2] * pQuat[2]) + (pQuat[3] * pQuat[3]));

	xs = pQuat[0] * s;
	ys = pQuat[1] * s;
	zs = pQuat[2] * s;

	wx = pQuat[3] * xs;
	wy = pQuat[3] * ys;
	wz = pQuat[3] * zs;

	xx = pQuat[0] * xs;
	xy = pQuat[0] * ys;
	xz = pQuat[0] * zs;

	yy = pQuat[1] * ys;
	yz = pQuat[1] * zs;

	zz = pQuat[2] * zs;

	mat[0][0] = 1.0f - (yy + zz);
	mat[0][1] = xy - wz;
	mat[0][2] = xz + wy;

	mat[1][0] = xy + wz;
	mat[1][1] = 1.0f - (xx + zz);
	mat[1][2] = yz - wx;

	mat[2][0] = xz - wy;
	mat[2][1] = yz + wx;
	mat[2][2] = 1.0f - (xx + yy);

	mat[0][3] = mat[1][3] = mat[2][3] = mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
	mat[3][3] = 1.0f;
}


// Sets pMat to the node's transform (its parent's, pParent, times its
// own) and the next ones to its children's. Returns the matrix after the
// last child's.
static DMatrix* model_SetupNodeTransform(AnimNode *pNode1, AnimNode *pNode2, DMatrix *pParent, DMatrix *pMat)
{
	static NodeKeyFrame *pKey1, *pKey2;		// 0x1001c6a0, 0x1001c668
	static DRotation quat;					// 0x1001c658
	static DVector vScale;					// 0x1001c688
	static DVector vTranslation;			// 0x1001c6b0
	static DMatrix tempMat;					// 0x1001c6c0
	DMatrix mat;
	DMatrix *pNext;
	DWORD i;

	pKey1 = &pNode1->m_KeyFrames[g_iTransformKey1];
	pKey2 = &pNode2->m_KeyFrames[g_iTransformKey2];

	model_Slerp((float*)&quat, (float*)&pKey1->m_Quaternion, (float*)&pKey2->m_Quaternion, g_TransformPercent);
	model_QuatToMatrix((float*)&quat, mat.m);

	mat.m[0][3] = pKey1->m_Translation.x + (pKey2->m_Translation.x - pKey1->m_Translation.x) * g_TransformPercent;
	mat.m[1][3] = pKey1->m_Translation.y + (pKey2->m_Translation.y - pKey1->m_Translation.y) * g_TransformPercent;
	mat.m[2][3] = pKey1->m_Translation.z + (pKey2->m_Translation.z - pKey1->m_Translation.z) * g_TransformPercent;

	if(g_bTransformFlip)
	{
		mat.m[2][0] = -mat.m[2][0];
		mat.m[2][1] = -mat.m[2][1];
		mat.m[2][2] = -mat.m[2][2];
		mat.m[2][3] = -mat.m[2][3];
		g_bTransformFlip = FALSE;
	}

	MatMul(pMat, pParent, &mat);

	pNext = pMat + 1;
	for(i=0; i < pNode1->m_pNode->m_nChildren; i++)
		pNext = model_SetupNodeTransform(&pNode1->m_Children[i], &pNode2->m_Children[i], pMat, pNext);

	// The vertices of a deformation node are bytes: scale and translate
	// them first.
	if(pNode1->m_pNode->m_Flags & MNODE_DEFORMATION)
	{
		VEC_LERP(vScale, pNode1->m_DefScale, pNode2->m_DefScale, g_TransformPercent);
		VEC_LERP(vTranslation, pNode1->m_DefTranslation, pNode2->m_DefTranslation, g_TransformPercent);

		MAT_SET(mat,
			vScale.x, 0.0f, 0.0f, vTranslation.x,
			0.0f, vScale.y, 0.0f, vTranslation.y,
			0.0f, 0.0f, vScale.z, vTranslation.z,
			0.0f, 0.0f, 0.0f, 1.0f);

		MAT_COPY(tempMat, *pMat);
		MatMul(pMat, &tempMat, &mat);
	}

	return pNext;
}


void model_SetupDefVertices(Model *pModel, ModelAnim *pAnim1, ModelAnim *pAnim2,
	DWORD iKey1, DWORD iKey2, float t)
{
	DWORD i, nVerts;
	int fixedT;
	AnimNode *pNode1, *pNode2;
	ModelNode *pModelNode;
	unsigned char *pData1, *pData2;
	WORD *pIndex;
	ModelVert *pVert;

	for(i=0; i < pModel->m_nDefNodes; i++)
	{
		fixedT = (int)(t * 16384.0f);

		pNode1 = pAnim1->m_DefAnimNodes[i];
		pNode2 = pAnim2->m_DefAnimNodes[i];
		pModelNode = pNode1->m_pNode;

		nVerts = pModelNode->m_nDefVertices;
		pData1 = &pNode1->m_pDefVertexData[iKey1 * nVerts * 3];
		pData2 = &pNode2->m_pDefVertexData[iKey2 * pNode2->m_pNode->m_nDefVertices * 3];
		pIndex = pModelNode->m_DefVertices;

		while(nVerts--)
		{
			pVert = &pModel->m_Verts[*pIndex];

			pVert->m_Vec.x = (float)((int)(pData2[0] - pData1[0]) * fixedT + ((int)pData1[0] << 14)) * (1.0f / 16384.0f);
			pVert->m_Vec.y = (float)((int)(pData2[1] - pData1[1]) * fixedT + ((int)pData1[1] << 14)) * (1.0f / 16384.0f);
			pVert->m_Vec.z = (float)((int)(pData2[2] - pData1[2]) * fixedT + ((int)pData1[2] << 14)) * (1.0f / 16384.0f);

			pIndex++;
			pData1 += 3;
			pData2 += 3;
		}
	}
}


void model_AddFrameBounds(Model *pModel, ModelAnim *pAnim, DWORD iKey1, DWORD iKey2,
	float t, DVector *pMin, DVector *pMax)
{
	DWORD i;
	ModelVert *pVert;
	DVector vPos;

	model_SetupNodeTransforms(pModel, pAnim, pAnim, iKey1, iKey2, t, pModel->m_Transforms);
	model_SetupDefVertices(pModel, pAnim, pAnim, iKey1, iKey2, t);

	pVert = pModel->m_Verts;
	for(i=0; i < pModel->m_nVerts; i++)
	{
		MatVMul(&vPos, &pModel->m_Transforms[pVert->m_iNode], &pVert->m_Vec);

		VEC_MIN(*pMin, *pMin, vPos);
		VEC_MAX(*pMax, *pMax, vPos);

		pVert++;
	}
}


void model_GetAnimBounds(Model *pModel, ModelAnim *pAnim, DVector *pMin, DVector *pMax)
{
	DWORD i;
	float t;

	pMin->Init(100000.0f, 100000.0f, 100000.0f);
	VEC_NEGATE(*pMax, *pMin);

	if(pAnim->m_KeyFrames.GetSize() == 1)
	{
		model_AddFrameBounds(pModel, pAnim, 0, 0, 0.0f, pMin, pMax);
		return;
	}

	for(i=0; i < pAnim->m_KeyFrames.GetSize()-1; i++)
	{
		for(t=0.0f; t < 1.0f; t += 0.005f)
		{
			model_AddFrameBounds(pModel, pAnim, i, i+1, t, pMin, pMax);
		}
	}
}


char* model_AddString(Model *pModel, const char *pStr)
{
	ModelString *pString;
	DWORD size;

	for(pString=pModel->m_StringList; pString; pString=pString->m_pNext)
	{
		if(strcmp(pString->m_String, pStr) == 0)
			return pString->m_String;
	}

	size = strlen(pStr) + sizeof(ModelString);
	pString = (ModelString*)dalloc(size);
	pModel->m_DataMemory += size;

	pString->m_pNext = pModel->m_StringList;
	pModel->m_StringList = pString;

	strcpy(pString->m_String, pStr);
	return pString->m_String;
}


ModelNode* model_AllocNodes(DWORD nNodes)
{
	ModelNode *pNodes;
	int i;

	pNodes = (ModelNode*)dalloc(nNodes * sizeof(ModelNode));
	memset(pNodes, 0, nNodes * sizeof(ModelNode));

	for(i=0; i < (int)nNodes; i++)
		pNodes[i].m_pName = "";

	return pNodes;
}


void model_RemoveLODVertices(Model *pModel)
{
	ModelVert *pNewVerts;

	if(pModel->m_nVerts != pModel->m_nNormalVerts)
	{
		pNewVerts = (ModelVert*)dalloc(pModel->m_nNormalVerts * sizeof(ModelVert));
		memcpy(pNewVerts, pModel->m_Verts, pModel->m_nNormalVerts * sizeof(ModelVert));
		dfree(pModel->m_Verts);
		pModel->m_Verts = pNewVerts;
		pModel->m_nVerts = pModel->m_nNormalVerts;
	}

	pModel->m_nLODs = 0;
}


BOOL model_CopyAnim(Model *pModel, ModelAnim *pDest, ModelAnim *pSrc)
{
	DWORD i;

	pDest->Term();

	pDest->m_pName = model_AddString(pModel, pSrc->m_pName);
	pDest->m_AnimTime = pSrc->m_AnimTime;

	pDest->m_KeyFrames.SetSize(pSrc->m_KeyFrames.GetSize());
	for(i=0; i < pSrc->m_KeyFrames.GetSize(); i++)
	{
		pDest->m_KeyFrames[i] = pSrc->m_KeyFrames[i];
		pDest->m_KeyFrames[i].m_pString = model_AddString(pModel, pSrc->m_KeyFrames[i].m_pString);
	}

	VEC_COPY(pDest->m_vMin, pSrc->m_vMin);
	VEC_COPY(pDest->m_vMax, pSrc->m_vMax);
	VEC_COPY(pDest->m_vDims, pSrc->m_vDims);

	if(model_CopyAnimNode(pModel, &pModel->m_RootNode, pDest, &pDest->m_RootNode, NULL, &pSrc->m_RootNode))
	{
		model_SetupAnimNodeList(pModel, pDest);
		model_Unknown_100056e0(pModel, pDest);
		return TRUE;
	}

	return FALSE;
}


static BOOL model_CopyAnimNode(Model *pModel, ModelNode *pNode, ModelAnim *pAnim,
	AnimNode *pDest, AnimNode *pParent, AnimNode *pSrc)
{
	DWORD i, size;

	*pDest = *pSrc;
	pDest->m_pNode = pNode;
	pDest->m_pAnim = pAnim;
	pDest->m_pParent = pParent;

	size = pNode->m_nDefVertices * pAnim->m_KeyFrames.GetSize() * 3;
	pDest->m_pDefVertexData = (unsigned char*)dalloc(size);
	memcpy(pDest->m_pDefVertexData, pSrc->m_pDefVertexData, size);

	size = pAnim->m_KeyFrames.GetSize() * sizeof(NodeKeyFrame);
	pDest->m_KeyFrames = (NodeKeyFrame*)dalloc(size);
	memcpy(pDest->m_KeyFrames, pSrc->m_KeyFrames, size);

	pDest->m_Children = (AnimNode*)dalloc_z(pSrc->m_pNode->m_nChildren * sizeof(AnimNode));
	for(i=0; i < pSrc->m_pNode->m_nChildren; i++)
	{
		if(!model_CopyAnimNode(pModel, &pNode->m_Children[i], pAnim, &pDest->m_Children[i], pDest, &pSrc->m_Children[i]))
			return FALSE;
	}

	return TRUE;
}


// ------------------------------------------------------------------------
// The save: LithTech 1's .abc, version 6 (plugins/blender/
// io_scene_lithtech/lithtech/abc6.py and tools/lithrez/core/src/abc6.cpp
// read and write it).
// ------------------------------------------------------------------------

void SaveModelFile(Model *pModel, CAbstractIO &file)
{
	DWORD chunkPos, i;

	chunkPos = mod_StartChunk(&file, "Header", (DWORD)-1);
	file.WriteString("MonolithExport Model File v6");
	file.WriteString(pModel->m_CommandString);

	chunkPos = mod_StartChunk(&file, "Geometry", chunkPos);
	model_CalcBounds(pModel);
	file << pModel->m_vMin.x << pModel->m_vMin.y << pModel->m_vMin.z;
	file << pModel->m_vMax.x << pModel->m_vMax.y << pModel->m_vMax.z;
	model_SaveGeometry(pModel, file);

	chunkPos = mod_StartChunk(&file, "Nodes", chunkPos);
	model_SaveNode(&pModel->m_RootNode, file);

	chunkPos = mod_StartChunk(&file, "Animation", chunkPos);
	file << pModel->m_Anims.GetSize();
	for(i=0; i < pModel->m_Anims.GetSize(); i++)
		model_SaveAnim(pModel->m_Anims[i], file);

	chunkPos = mod_StartChunk(&file, "AnimDims", chunkPos);
	for(i=0; i < pModel->m_Anims.GetSize(); i++)
	{
		file << pModel->m_Anims[i]->m_vDims.x;
		file << pModel->m_Anims[i]->m_vDims.y;
		file << pModel->m_Anims[i]->m_vDims.z;
	}

	if(pModel->m_TriStripDWords)
	{
		chunkPos = mod_StartChunk(&file, "TriStrips", chunkPos);

		file << pModel->m_nTriStripWords;
		file.Write(pModel->m_TriStripWords, pModel->m_nTriStripWords * sizeof(WORD));

		file << pModel->m_nTriStripDWords;
		file.Write(pModel->m_TriStripDWords, pModel->m_nTriStripDWords * sizeof(DWORD));

		file << pModel->m_nTriStripTris;
		for(i=0; i < pModel->m_nTriStripTris; i++)
			file << (WORD)(pModel->m_TriStripTris[i] - pModel->m_Tris);

		for(i=0; i < pModel->m_nNormalVerts; i++)
		{
			file << pModel->m_Verts[i].m_u;
			file << pModel->m_Verts[i].m_v;
		}
	}

	chunkPos = mod_StartChunk(&file, "TransformInfo", chunkPos);
	file << pModel->m_Unknown_d4;
	file << (DWORD)0;
}


// The animations' bounds.
static void model_CalcBounds(Model *pModel)
{
	DWORD i;
	ModelAnim *pAnim;

	pModel->m_vMin.Init(500000.0f, 500000.0f, 500000.0f);
	pModel->m_vMax.Init(-500000.0f, -500000.0f, -500000.0f);

	for(i=0; i < pModel->m_Anims.GetSize(); i++)
	{
		pAnim = pModel->m_Anims[i];

		if(pAnim->m_vMin.x < pModel->m_vMin.x)
			pModel->m_vMin.x = pAnim->m_vMin.x;
		if(pAnim->m_vMin.y < pModel->m_vMin.y)
			pModel->m_vMin.y = pAnim->m_vMin.y;
		if(pAnim->m_vMin.z < pModel->m_vMin.z)
			pModel->m_vMin.z = pAnim->m_vMin.z;

		if(pAnim->m_vMax.x > pModel->m_vMax.x)
			pModel->m_vMax.x = pAnim->m_vMax.x;
		if(pAnim->m_vMax.y > pModel->m_vMax.y)
			pModel->m_vMax.y = pAnim->m_vMax.y;
		if(pAnim->m_vMax.z > pModel->m_vMax.z)
			pModel->m_vMax.z = pAnim->m_vMax.z;
	}
}


static void model_SaveGeometry(Model *pModel, CAbstractIO &file)
{
	DWORD i, j;
	ModelTri *pTri;
	UVPair *pUV;
	ModelVert *pVert;

	file << pModel->m_nLODs;
	file.Write(pModel->m_VertexStartNum, (pModel->m_nLODs + 1) * sizeof(WORD));

	file << pModel->m_nTris;
	pTri = pModel->m_Tris;
	pUV = pModel->m_TriUVs->m_UVs;
	for(i=0; i < pModel->m_nTris; i++)
	{
		for(j=0; j < 3; j++)
		{
			file << pUV->u << pUV->v;
			pUV++;
		}

		file << pTri->m_Indices[0] << pTri->m_Indices[1] << pTri->m_Indices[2];
		file << (BYTE)pTri->m_Normal[0] << (BYTE)pTri->m_Normal[1] << (BYTE)pTri->m_Normal[2];

		pTri++;
	}

	file << pModel->m_nVerts << pModel->m_nNormalVerts;
	pVert = pModel->m_Verts;
	for(i=0; i < pModel->m_nVerts; i++)
	{
		file << pVert->m_Vec.x << pVert->m_Vec.y << pVert->m_Vec.z;
		file << (BYTE)pVert->m_Normal[0] << (BYTE)pVert->m_Normal[1] << (BYTE)pVert->m_Normal[2];
		file << pVert->m_iNode;
		file << pVert->m_Replacements[0] << pVert->m_Replacements[1];

		pVert++;
	}
}


static void model_SaveNode(ModelNode *pNode, CAbstractIO &file)
{
	DWORD i;

	file << pNode->m_vMin.x << pNode->m_vMin.y << pNode->m_vMin.z;
	file << pNode->m_vMax.x << pNode->m_vMax.y << pNode->m_vMax.z;
	file.WriteString(pNode->m_pName);
	file << pNode->m_NodeIndex;
	file << pNode->m_Flags;
	file << pNode->m_nDefVertices;
	file.Write(pNode->m_DefVertices, pNode->m_nDefVertices * sizeof(WORD));
	file << pNode->m_nChildren;

	for(i=0; i < pNode->m_nChildren; i++)
		model_SaveNode(&pNode->m_Children[i], file);
}


static void model_SaveAnim(ModelAnim *pAnim, CAbstractIO &file)
{
	DWORD i;
	AnimKeyFrame *pKeyFrame;

	file.WriteString(pAnim->m_pName);
	file << pAnim->m_AnimTime;
	file << pAnim->m_vMin.x << pAnim->m_vMin.y << pAnim->m_vMin.z;
	file << pAnim->m_vMax.x << pAnim->m_vMax.y << pAnim->m_vMax.z;

	file << pAnim->m_KeyFrames.GetSize();
	for(i=0; i < pAnim->m_KeyFrames.GetSize(); i++)
	{
		pKeyFrame = &pAnim->m_KeyFrames[i];

		file << pKeyFrame->m_Time;
		file << pKeyFrame->m_vMin.x << pKeyFrame->m_vMin.y << pKeyFrame->m_vMin.z;
		file << pKeyFrame->m_vMax.x << pKeyFrame->m_vMax.y << pKeyFrame->m_vMax.z;
		file.WriteString(pKeyFrame->m_pString);
	}

	model_SaveAnimNode(&pAnim->m_RootNode, file);
}


static void model_SaveAnimNode(AnimNode *pNode, CAbstractIO &file)
{
	DWORD i;

	for(i=0; i < pNode->m_pAnim->m_KeyFrames.GetSize(); i++)
		file.Write(&pNode->m_KeyFrames[i], sizeof(NodeKeyFrame));

	file.Write(pNode->m_pDefVertexData, pNode->m_pNode->m_nDefVertices * pNode->m_pAnim->m_KeyFrames.GetSize() * 3);

	file << pNode->m_DefScale.x << pNode->m_DefScale.y << pNode->m_DefScale.z;
	file << pNode->m_DefTranslation.x << pNode->m_DefTranslation.y << pNode->m_DefTranslation.z;

	for(i=0; i < pNode->m_pNode->m_nChildren; i++)
		model_SaveAnimNode(&pNode->m_Children[i], file);
}


// Ends the previous chunk (writes the new chunk's offset into its "next"
// slot) and starts a new one: its name and a -1 "next" slot. Returns
// where that slot is.
static DWORD mod_StartChunk(CAbstractIO *pFile, const char *pName, DWORD prevChunk)
{
	DWORD curPos, nextPos;

	if(prevChunk != (DWORD)-1)
	{
		curPos = pFile->GetCurPos();
		pFile->SeekTo(prevChunk);
		*pFile << curPos;
		pFile->SeekTo(curPos);
	}

	pFile->WriteString((char*)pName);
	nextPos = pFile->GetCurPos();
	*pFile << (DWORD)-1;

	return nextPos;
}
