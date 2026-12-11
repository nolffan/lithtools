// model.cpp -- the LithTech 1.x model: its classes, and the removal of
// nodes with the transforms that it changes (LithMayaExport.mll, 1999).
//
// talon: written from the image: the fourth object, 0x100027c0..
// 0x100040b0 (its g_QNext copy is 0x1001907c, g_CV_DefaultDrawIndexedDist
// follows it; progress/LithMayaExport_map.md). The initializers of its
// static objects, its own functions with the static and inline functions
// that they call after them (quat_ConvertToMatrix, ApplyMatrixToKeyframes,
// MatMul, FindTransformMapByNode, ...), then the CMoArray template code
// that it brings in first (0x10003e60..0x100040b0). Many functions follow
// the 2000 model.cpp (src/LT2/tools/shared/model), which comes from this
// one; the names are taken from it where it has the same function, and
// are ours where it has not. The file name is ours.
//
// talon: two template functions in the object's range, Init of an array of
// 0x18-byte elements (0x100029b0) and _AllocateTArray of an array of
// 0x1c-byte elements (0x10002a40), are not here: only the next object
// calls them, so the code of this object that brought them in is code that
// the link removed, and nothing tells what it was.
//
// talon: near: RemoveNode (+9 bytes: in the shipped code, the CMoArray
// constructor calls _InitArray (0x10005270) and our build expands it. The
// scene's constructors (0x100010d0 ...) expand it as ours do, so the
// difference is the caller's inline budget, not the header),
// ApplyMatrixToKeyframes (-2 bytes: the order of the FPU
// operations of the three dot products).

#include "model.h"


// ------------------------------------------------------------------------
// Globals
// ------------------------------------------------------------------------

// 0x10019088, after the object's g_QNext copy: Model's constructor copies
// it into m_DrawIndexedDist. The name is the 2000 model.cpp's.
float g_CV_DefaultDrawIndexedDist = 500.0f;


// talon: five static objects with constructors and destructors
// (0x100027c0..0x100029b0: for each, a function that calls the
// initializer and registers the destructor with atexit). Nothing that the
// link kept uses them, so their types are only what their initializers and
// destructors show, and the element types and names are ours:
// - 0x1001c620 and 0x1001c5f0: a CMoArray (cache 5) of a type with no
//   destructor.
// - 0x1001c608: a CMoArray (cache 5) of CMoArrays (its destructor deletes
//   its 0xc-byte elements with their destructor, 0x10003e90).
// - 0x1001c630 and 0x1001c638: 8 bytes that the constructor and the
//   destructor set to 0 (the destructor +4 first).
// The .bss places them in another order (0x1001c5f0, 0x1001c608,
// 0x1001c620, 0x1001c630, 0x1001c638) with gaps; VC6's .bss order is not
// the definition order.
class CUnknownPair
{
public:
				CUnknownPair() { m_Unknown_00 = 0; m_Unknown_04 = 0; }
				~CUnknownPair() { m_Unknown_04 = 0; m_Unknown_00 = 0; }

	DWORD		m_Unknown_00;
	DWORD		m_Unknown_04;
};

static CMoArray<DWORD>						g_Unknown_1001c620;
static CMoArray< CMoArray<DWORD> >			g_Unknown_1001c608;
static CUnknownPair							g_Unknown_1001c630;
static CUnknownPair							g_Unknown_1001c638;
static CMoArray<DWORD>						g_Unknown_1001c5f0;


// ------------------------------------------------------------------------
// Helpers
// ------------------------------------------------------------------------

// What RemoveNode keeps for each node, to change the node indices of the
// vertices and triangles: 12 bytes (0x10003940).
class TransformMap
{
public:
				TransformMap() {}

				TransformMap(ModelNode *pNode, DWORD transform)
				{
					m_ScratchData = pNode->m_ScratchData;
					m_OldTransform = m_NewTransform = transform;
				}

	DWORD		m_ScratchData;
	DWORD		m_OldTransform;
	DWORD		m_NewTransform;
};


// 0x10003d40
static TransformMap* FindTransformMapByNode(CMoArray<TransformMap> &tMap, ModelNode *pNode)
{
	DWORD i;
	for(i=0; i < tMap.GetSize(); i++)
	{
		if(tMap[i].m_ScratchData == pNode->m_ScratchData)
			return &tMap[i];
	}
	return NULL;
}

// 0x10003d80
static TransformMap* FindTransformMapByOldIndex(CMoArray<TransformMap> &tMap, DWORD index)
{
	DWORD i;
	for(i=0; i < tMap.GetSize(); i++)
	{
		if(tMap[i].m_OldTransform == index)
			return &tMap[i];
	}
	return NULL;
}


// 0x10003dc0: points each track of the tree at its node. The name is ours.
static void SetNodePointers(ModelNode *pNode, AnimNode *pAnimNode)
{
	DWORD i;

	pAnimNode->m_pNode = pNode;
	for(i=0; i < pNode->m_nChildren; i++)
	{
		SetNodePointers(&pNode->m_Children[i], &pAnimNode->m_Children[i]);
	}
}


// The columns of a matrix's 3x3. talon: the 1998 matrix_ops.h does not have
// it, and the 2001 ltmatrix.h keeps a Mat_GetBasisVectors "for backwards
// compatibility": the 1999 code had one. ApplyMatrixToKeyframes expands
// it. Where it was is not known; the body is ours, from the 2001 one.
INLINE_FN void Mat_GetBasisVectors(DMatrix *pMat, DVector *pRight, DVector *pUp, DVector *pForward)
{
	pRight->x = pMat->m[0][0];
	pRight->y = pMat->m[1][0];
	pRight->z = pMat->m[2][0];

	pUp->x = pMat->m[0][1];
	pUp->y = pMat->m[1][1];
	pUp->z = pMat->m[2][1];

	pForward->x = pMat->m[0][2];
	pForward->y = pMat->m[1][2];
	pForward->z = pMat->m[2][2];
}


// 0x100031a0: applies transform to pRoot's keyframe and changes its
// children's keyframes so that they end up the same as they were.
static void ApplyMatrixToKeyframes(AnimNode *pRoot, DMatrix transform, DWORD iKey)
{
	DMatrix outMat, myRot;
	DWORD i;
	AnimNode *pChild;
	DVector right, up, forward, pos;
	NodeKeyFrame *pKeyframe;

	// Apply it to the root.
	quat_ConvertToMatrix((float*)&pRoot->m_KeyFrames[iKey].m_Quaternion, myRot.m);
	MatMul(&outMat, &transform, &myRot);
	quat_ConvertFromMatrix((float*)&pRoot->m_KeyFrames[iKey].m_Quaternion, outMat.m);

	for(i=0; i < pRoot->m_pNode->m_nChildren; i++)
	{
		pChild = &pRoot->m_Children[i];
		pKeyframe = &pChild->m_KeyFrames[iKey];

		quat_ConvertToMatrix((float*)&pKeyframe->m_Quaternion, myRot.m);
		MatMul(&outMat, &transform, &myRot);
		quat_ConvertFromMatrix((float*)&pKeyframe->m_Quaternion, outMat.m);

		Mat_GetBasisVectors(&myRot, &right, &up, &forward);
		VEC_MULSCALAR(pos, right, pKeyframe->m_Translation.x);
		VEC_ADDSCALED(pos, pos, up, pKeyframe->m_Translation.y);
		VEC_ADDSCALED(pos, pos, forward, pKeyframe->m_Translation.z);

		Mat_GetBasisVectors(&outMat, &right, &up, &forward);
		pKeyframe->m_Translation.x = right.Dot(pos);
		pKeyframe->m_Translation.y = up.Dot(pos);
		pKeyframe->m_Translation.z = forward.Dot(pos);
	}
}


// ------------------------------------------------------------------------
// AnimKeyFrame
// ------------------------------------------------------------------------

// 0x10002a70
AnimKeyFrame::AnimKeyFrame()
{
	m_Time = 0;
	m_vMin.Init();
	m_vMax.Init();
	m_pString = "";
	m_Unknown_20 = 0;
	m_Unknown_24 = 0;
	m_Unknown_28 = 0;
}


// ------------------------------------------------------------------------
// ModelAnim
// ------------------------------------------------------------------------

// 0x10002aa0
ModelAnim::ModelAnim()
{
	m_pName = "";
	m_AnimTime = 0;
	m_vDims.Init();
	m_DefAnimNodes = NULL;
	m_vMin.Init();
	m_vMax.Init();
	m_Unknown_30 = 0;
	m_AnimNodes = NULL;
}


// 0x10002b20
ModelAnim::~ModelAnim()
{
	Term();
}


// 0x10002b80
void ModelAnim::Term()
{
	m_KeyFrames.Term();

	if(m_DefAnimNodes)
	{
		dfree(m_DefAnimNodes);
		m_DefAnimNodes = NULL;
	}

	if(m_AnimNodes)
	{
		dfree(m_AnimNodes);
		m_AnimNodes = NULL;
	}

	model_TermAnimNode(&m_RootNode);
}


// ------------------------------------------------------------------------
// Model
// ------------------------------------------------------------------------

// 0x10002be0
Model::Model()
{
	m_Link.m_pData = this;
	m_pFilename = "";
	m_NodeListMemory = 0;
	m_DataMemory = 0;
	m_vMin.Init(2000.0f, 2000.0f, 2000.0f);
	m_vMax = -m_vMin;
	m_Unknown_30 = 0;
	m_Unknown_40 = 0;
	m_FlatNodeList = NULL;
	m_nNodes = 0;
	m_DefNodes = NULL;
	m_nDefNodes = 0;
	m_nDWordNodes = 0;
	m_Verts = NULL;
	m_nVerts = 0;
	m_nNormalVerts = 0;
	m_Tris = NULL;
	m_nTris = 0;
	m_Unknown_a8 = NULL;
	m_TriUVs = NULL;
	m_nLODs = 0;
	m_Unknown_b0 = 200.0f;
	m_Unknown_b4 = 7.0f;
	m_Unknown_b8 = 200000.0f;
	m_Unknown_bc = 0;
	m_DrawIndexedDist = g_CV_DefaultDrawIndexedDist;
	m_VertexStartNum = NULL;
	m_Transforms = NULL;
	m_nTransforms = 0;
	m_CommandString = "";
	m_StringList = NULL;
	m_Unknown_d4 = 1;
	m_TriStripDWords = NULL;
	m_nTriStripDWords = 0;
	m_TriStripWords = NULL;
	m_nTriStripWords = 0;
	m_TriStripTris = NULL;
	m_nTriStripTris = 0;
}


// 0x10002d90
Model::~Model()
{
	ModelString *pCur, *pNext;
	DWORD i;

	m_Callbacks.Term();

	for(i=0; i < m_Anims; i++)
	{
		if(m_Anims[i])
			delete m_Anims[i];
	}
	m_Anims.Term();

	model_TermNode(&m_RootNode);

	pCur = m_StringList;
	while(pCur)
	{
		pNext = pCur->m_pNext;
		dfree(pCur);
		pCur = pNext;
	}

	if(m_TriUVs)
		dfree(m_TriUVs);

	if(m_Unknown_a8)
		dfree(m_Unknown_a8);

	if(m_Verts)
		dfree(m_Verts);

	if(m_FlatNodeList)
		dfree(m_FlatNodeList);

	if(m_DefNodes)
		dfree(m_DefNodes);

	if(m_Tris)
		dfree(m_Tris);

	if(m_Transforms)
		dfree(m_Transforms);

	if(m_VertexStartNum)
		dfree(m_VertexStartNum);

	if(m_TriStripWords)
		dfree(m_TriStripWords);

	if(m_TriStripDWords)
		dfree(m_TriStripDWords);

	if(m_TriStripTris)
		dfree(m_TriStripTris);
}


// 0x10002f60
ModelNode* Model::FindParent(ModelNode *pNode, ModelNode *pRoot, DWORD *index)
{
	DWORD i;
	ModelNode *pTest;

	for(i=0; i < pRoot->m_nChildren; i++)
	{
		if(&pRoot->m_Children[i] == pNode)
		{
			if(index)
				*index = i;

			return pRoot;
		}

		pTest = FindParent(pNode, &pRoot->m_Children[i], index);
		if(pTest)
			return pTest;
	}

	return NULL;
}


// 0x10002fd0
void Model::UnrotateAnimNode(ModelAnim *pAnim, AnimNode *pAnimNode)
{
	DWORD j;
	DMatrix mat;
	NodeKeyFrame *pKeyframe;

	for(j=0; j < pAnim->m_KeyFrames; j++)
	{
		pKeyframe = &pAnimNode->m_KeyFrames[j];
		quat_ConvertToMatrix((float*)&pKeyframe->m_Quaternion, mat.m);

		// Apply this matrix to all the other nodes on this keyframe.
		ApplyMatrixToKeyframes(pAnimNode, mat, j);

		// Reset the root node's rotation.
		pKeyframe->m_Quaternion.m_Vec.x = pKeyframe->m_Quaternion.m_Vec.y = pKeyframe->m_Quaternion.m_Vec.z = 0.0f;
		pKeyframe->m_Quaternion.m_Spin = 1.0f;
	}
}


// 0x10003590 (quatbase.h). talon: VC6 puts the functions of a file in the
// order of their definitions, and a static or inline function after the
// first function that calls it. This one is after ApplyMatrixToKeyframes
// and MatMul, which come after UnrotateAnimNode: so it is defined here,
// after UnrotateAnimNode and before UnrotateNode.
void quat_ConvertFromMatrix(float *pQuat, const float mat[4][4])
{
	float diag, s;
	int i, j, k;

	
	diag = mat[0][0] + mat[1][1] + mat[2][2] + 1.0f; 

	if(diag < 0.00001f)
	{
		i = QX;
		if( mat[QY][QY] > mat[QX][QX] )
			i = QY;
		if( mat[QZ][QZ] > mat[i][i] )
			i = QZ;
		
		j = g_QNext[i];
		k = g_QNext[j];

		s = ( float )sqrt( mat[i][i] - ( mat[j][j] + mat[k][k] ) + 1.0f );

		pQuat[i] = s * 0.5f;
		s = 0.5f / s;
		pQuat[QW] = ( mat[k][j] - mat[j][k] ) * s;
		pQuat[j] = ( mat[j][i] + mat[i][j] ) * s;
		pQuat[k] = ( mat[k][i] + mat[i][k] ) * s;
		return;
	}
	else
	{
		s = (float)sqrt(diag);
	}
	
	pQuat[3] = s * 0.5f;
	s = 0.5f / s;

	pQuat[0] = (mat[2][1] - mat[1][2]) * s;
	pQuat[1] = (mat[0][2] - mat[2][0]) * s;
	pQuat[2] = (mat[1][0] - mat[0][1]) * s;
}


// 0x100036a0
void Model::UnrotateNode(ModelNode *pNode)
{
	DWORD i;
	ModelAnim *pAnim;

	for(i=0; i < m_Anims; i++)
	{
		pAnim = m_Anims[i];
		UnrotateAnimNode(pAnim, pAnim->m_AnimNodes[pNode->m_NodeIndex]);
	}
}


// 0x100036f0: moves the node's translation, in its parent's space, into
// its children's translations. The name is ours.
void Model::UntranslateAnimNode(ModelAnim *pAnim, AnimNode *pAnimNode)
{
	DWORD i, j;
	DVector pos;
	DMatrix mat;
	NodeKeyFrame *pKeyframe;

	for(j=0; j < pAnim->m_KeyFrames; j++)
	{
		pKeyframe = &pAnimNode->m_KeyFrames[j];

		pos = pKeyframe->m_Translation;
		quat_ConvertToMatrix((float*)&pKeyframe->m_Quaternion, mat.m);
		MatVMul_InPlace(&mat, &pos);

		pKeyframe->m_Translation.Init();

		for(i=0; i < pAnimNode->m_pNode->m_nChildren; i++)
		{
			pAnimNode->m_Children[i].m_KeyFrames[j].m_Translation += pos;
		}
	}
}


// 0x10003810. The name is ours.
void Model::UntranslateNode(ModelNode *pNode)
{
	DWORD i;
	ModelAnim *pAnim;

	for(i=0; i < m_Anims; i++)
	{
		pAnim = m_Anims[i];
		UntranslateAnimNode(pAnim, pAnim->m_AnimNodes[pNode->m_NodeIndex]);
	}
}


// 0x10003860
BOOL Model::RemoveNode(ModelNode *pNode)
{
	ModelAnim *pAnim;
	DWORD i, j, nodeIndex;
	AnimNode *pAnimNode, *pParentAnimNode, *pNewAnimNodes;
	ModelNode *pParent, *pNewNodes;
	CMoArray<TransformMap> tMap;
	TransformMap *pMap;


	// Must be a null node and can't be the root node.
	if(!pNode ||
		pNode == &m_RootNode ||
		(pNode->m_Flags & ~MNODE_REMOVABLE))
	{
		return FALSE;
	}

	pParent = FindParent(pNode, &m_RootNode, &nodeIndex);
	if(!pParent)
		return FALSE;

	UntranslateNode(pNode);
	UnrotateNode(pNode);


	// Backup the old transform indices of the nodes.
	for(i=0; i < m_nNodes; i++)
	{
		m_FlatNodeList[i]->m_ScratchData = (unsigned char)i; // Give it its identifier.
		tMap.Append(TransformMap(m_FlatNodeList[i], m_FlatNodeList[i]->m_NodeIndex));
	}


	// Update the AnimNode trees.
	for(i=0; i < m_Anims; i++)
	{
		pAnim = m_Anims[i];
		pAnimNode = pAnim->m_AnimNodes[pNode->m_NodeIndex];
		pParentAnimNode = pAnim->m_AnimNodes[pParent->m_NodeIndex];

		// Redo the children's parent pointers.
		for(j=0; j < pNode->m_nChildren; j++)
		{
			pAnimNode->m_Children[j].m_pParent = pParentAnimNode;
		}

		// Add the node's children to its parent's.
		pNewAnimNodes = (AnimNode*)dalloc(sizeof(AnimNode) * (pParent->m_nChildren + pNode->m_nChildren));
		memcpy(pNewAnimNodes, pParentAnimNode->m_Children, sizeof(AnimNode) * pParent->m_nChildren);
		memcpy(&pNewAnimNodes[pParent->m_nChildren], pAnimNode->m_Children, sizeof(AnimNode) * pNode->m_nChildren);
		dfree(pParentAnimNode->m_Children);
		pParentAnimNode->m_Children = pNewAnimNodes;

		// Remove the node from its parent's list.
		memmove(&pNewAnimNodes[nodeIndex], &pNewAnimNodes[nodeIndex+1],
			sizeof(AnimNode) * (pParent->m_nChildren + pNode->m_nChildren) - sizeof(AnimNode) * (nodeIndex+1));
	}

	// Add its children to its parent.
	pNewNodes = (ModelNode*)dalloc(sizeof(ModelNode) * (pParent->m_nChildren + pNode->m_nChildren));
	memcpy(pNewNodes, pParent->m_Children, sizeof(ModelNode) * pParent->m_nChildren);
	memcpy(&pNewNodes[pParent->m_nChildren], pNode->m_Children, sizeof(ModelNode) * pNode->m_nChildren);
	dfree(pParent->m_Children);
	pParent->m_Children = pNewNodes;

	pNode = &pParent->m_Children[nodeIndex];
	pParent->m_nChildren += pNode->m_nChildren;

	// Clear its list (but don't actually delete them since they're in the parent now).
	dfree(pNode->m_Children);
	pNode->m_Children = NULL;
	model_TermNode(pNode);

	// Remove the node itself from its parent.
	memmove(&pParent->m_Children[nodeIndex], &pParent->m_Children[nodeIndex+1],
		sizeof(ModelNode) * pParent->m_nChildren - sizeof(ModelNode) * (nodeIndex+1));
	--pParent->m_nChildren;


	// Redo the node lists.
	for(i=0; i < m_Anims; i++)
	{
		SetNodePointers(&m_RootNode, &m_Anims[i]->m_RootNode);
	}

	model_SetupFlatNodeList(this);
	model_Unknown_10005550(this);
	model_Unknown_100057a0(this);

	for(i=0; i < m_Anims; i++)
	{
		model_SetupAnimNodeList(this, m_Anims[i]);
		model_Unknown_100056e0(this, m_Anims[i]);
	}


	// Finish the transform map.
	for(i=0; i < m_nNodes; i++)
	{
		pMap = FindTransformMapByNode(tMap, m_FlatNodeList[i]);
		if(pMap)
		{
			pMap->m_NewTransform = m_FlatNodeList[i]->m_NodeIndex;
		}
	}


	// Now remap the vertex and triangle node indices.
	for(i=0; i < m_nVerts; i++)
	{
		pMap = FindTransformMapByOldIndex(tMap, m_Verts[i].m_iNode);
		if(pMap)
		{
			m_Verts[i].m_iNode = (unsigned char)pMap->m_NewTransform;
		}
	}

	for(i=0; i < m_nTris; i++)
	{
		pMap = FindTransformMapByOldIndex(tMap, m_Tris[i].m_iNode);
		if(pMap)
		{
			m_Tris[i].m_iNode = (unsigned char)pMap->m_NewTransform;
		}
	}

	return TRUE;
}


// 0x10003e10
BOOL Model::RemoveRemovableNodes()
{
	DWORD i;
	ModelNode *pNode;

	for(i=0; i < m_nNodes; i++)
	{
		pNode = m_FlatNodeList[i];

		if(pNode != &m_RootNode && (pNode->m_Flags & MNODE_REMOVABLE))
		{
			if(!RemoveNode(pNode))
				return FALSE;

			// Start iteration over..
			i = (DWORD)-1;
		}
	}

	return TRUE;
}
