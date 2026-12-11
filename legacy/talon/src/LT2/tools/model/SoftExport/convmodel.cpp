// convmodel.cpp -- module "X" of the LithTech Softimage|3D model exporter
// (LithExport.dll, 2000): the exporter's Model class (ConvModel), its
// nodes, and the merging of a new animation into an existing model.
//
// talon: no image gives the name of this file or of anything in it: the
// names are ours, from what the code does. The object's place in the link
// order (after conparse.cpp, before convmodel_soft.cpp) and the
// converter's derived class (convmodel_soft.cpp's ConvModel_Soft) put it
// at "convmodel.cpp", which sorts there. Written from the two images:
// AvP2 0x100013e0..0x10002410 and its COMDATs to 0x10004060 (release,
// /Od), NOLF 0x10005c40..0x10007380 and its COMDATs (debug). The local
// variables' names are ours; AvP2's frames (cl 8447 /Od orders a scope's
// locals by a hash of their names) and NOLF's (declaration order) select
// them.

#include "bdefs.h"
#include "model.h"
#include "geomroutines.h"
#include "convmodel_soft.h"


// model_cleanup.cpp's (AvP2 0x1001ea10 and 0x1001e5dd).
void gn_CleanupGeometry(Model *pModel);
BOOL gn_BuildModelVertexNormals(Model *pModel);


static void FlipKeyTransforms(AnimNode *pAnimNode, DWORD iKeyFrame, LTMatrix mParent, BOOL bNoNormalize);
static void SetKeyFromGlobal(ModelNode *pNode, AnimNode *pAnimNode, LTMatrix mParent, DWORD iKeyFrame);
static BOOL CompareNodes(ModelNode *pNode1, ModelNode *pNode2);


// AvP2 0x100013e0, NOLF 0x10005c40. For each keyframe of each animation,
// turns the global transforms 180 degrees about z and negates their
// translations' z, and makes the keyframes from the result.
void ConvModel::FlipAxisZ()
{
	DWORD i, j, k;
	ModelAnim *pAnim;
	LTMatrix mIdent;
	LTVector vTrans;
	ModelNode *pNode;
	LTMatrix transform, mScaleMat;
	LTVector vScale, vZero;

	mIdent.Identity();

	for(i=0; i < NumAnims(); i++)
	{
		pAnim = GetAnim(i);

		for(j=0; j < pAnim->NumKeyFrames(); j++)
		{
			FlipKeyTransforms(pAnim->GetRootNode(), j, mIdent, FALSE);

			for(k=0; k < NumNodes(); k++)
			{
				pNode = GetNode(k);
				transform = pNode->GetGlobalTransform();

				transform.GetTranslation(vTrans);
				vTrans.z = -vTrans.z;
				vZero.Init(0.0f, 0.0f, 0.0f);
				transform.SetTranslation(vZero);

				vScale.Init(-1.0f, -1.0f, 1.0f);
				mScaleMat.SetupScalingMatrix(vScale);
				transform = mScaleMat * transform;

				transform.SetTranslation(vTrans);
				pNode->SetGlobalTransform(transform);
			}

			SetKeyFromGlobal(GetRootNode(), pAnim->GetRootNode(), mIdent, j);
		}
	}
}


// AvP2 0x100015f8, NOLF 0x10005f10: makes each node's global transform
// (for keyframe iKeyFrame) from its parent's, its keyframe and its scale.
static void FlipKeyTransforms(AnimNode *pAnimNode, DWORD iKeyFrame, LTMatrix mParent, BOOL bNoNormalize)
{
	NodeKeyFrame *pFrame;
	DWORD i;
	LTMatrix mScale;
	LTMatrix mGlobal;
	ConvNode *pNode;

	pNode = (ConvNode*)pAnimNode->m_pNode;
	pFrame = &pAnimNode->m_KeyFrames[iKeyFrame];

	pFrame->ConvertToMatrix(pNode->m_Matrix);
	mScale.SetupScalingMatrix(pNode->m_Scale);
	mGlobal = mParent * pNode->m_Matrix * mScale;

	if(!bNoNormalize)
		mGlobal.Normalize();

	pNode->SetGlobalTransform(mGlobal);

	for(i=0; i < pNode->m_Children.GetSize(); i++)
	{
		FlipKeyTransforms(pAnimNode->m_Children[i], iKeyFrame, mGlobal, bNoNormalize);
	}
}


// AvP2 0x10001719, NOLF 0x100060a0: makes the keyframe iKeyFrame of each
// node from its global transform, relative to its parent's.
static void SetKeyFromGlobal(ModelNode *pNode, AnimNode *pAnimNode, LTMatrix mParent, DWORD iKeyFrame)
{
	LTMatrix mInverse;
	LTMatrix mLocal;
	DWORD i;

	Mat_InverseTransformation(&mParent, &mInverse);
	MatMul(&mLocal, &mInverse, &pNode->GetGlobalTransform());
	pAnimNode->m_KeyFrames[iKeyFrame].ConvertFromMatrix(mLocal);

	for(i=0; i < pAnimNode->NumChildren(); i++)
	{
		SetKeyFromGlobal(pNode->GetChild(i), pAnimNode->GetChild(i),
			pNode->GetGlobalTransform(), iKeyFrame);
	}
}


// AvP2 0x100017d0, NOLF 0x100061c0: as FlipAxisZ, about y.
void ConvModel::FlipAxisY()
{
	DWORD i, j, k;
	ModelAnim *pAnim;
	LTMatrix mIdent;
	LTVector vTrans;
	ModelNode *pNode;
	LTMatrix transform, mScaleMat;
	LTVector vScale, vZero;

	mIdent.Identity();

	for(i=0; i < NumAnims(); i++)
	{
		pAnim = GetAnim(i);

		for(j=0; j < pAnim->NumKeyFrames(); j++)
		{
			FlipKeyTransforms(pAnim->GetRootNode(), j, mIdent, FALSE);

			for(k=0; k < NumNodes(); k++)
			{
				pNode = GetNode(k);
				transform = pNode->GetGlobalTransform();

				transform.GetTranslation(vTrans);
				vTrans.y = -vTrans.y;
				vZero.Init(0.0f, 0.0f, 0.0f);
				transform.SetTranslation(vZero);

				vScale.Init(-1.0f, 1.0f, -1.0f);
				mScaleMat.SetupScalingMatrix(vScale);
				transform = mScaleMat * transform;

				transform.SetTranslation(vTrans);
				pNode->SetGlobalTransform(transform);
			}

			SetKeyFromGlobal(GetRootNode(), pAnim->GetRootNode(), mIdent, j);
		}
	}
}


// AvP2 0x100019e8, NOLF 0x10006490: as FlipAxisZ, about x.
void ConvModel::FlipAxisX()
{
	DWORD i, j, k;
	ModelAnim *pAnim;
	LTMatrix mIdent;
	LTVector vTrans;
	ModelNode *pNode;
	LTMatrix transform, mScaleMat;
	LTVector vScale, vZero;

	mIdent.Identity();

	for(i=0; i < NumAnims(); i++)
	{
		pAnim = GetAnim(i);

		for(j=0; j < pAnim->NumKeyFrames(); j++)
		{
			FlipKeyTransforms(pAnim->GetRootNode(), j, mIdent, FALSE);

			for(k=0; k < NumNodes(); k++)
			{
				pNode = GetNode(k);
				transform = pNode->GetGlobalTransform();

				transform.GetTranslation(vTrans);
				vTrans.x = -vTrans.x;
				vZero.Init(0.0f, 0.0f, 0.0f);
				transform.SetTranslation(vZero);

				vScale.Init(1.0f, -1.0f, -1.0f);
				mScaleMat.SetupScalingMatrix(vScale);
				transform = mScaleMat * transform;

				transform.SetTranslation(vTrans);
				pNode->SetGlobalTransform(transform);
			}

			SetKeyFromGlobal(GetRootNode(), pAnim->GetRootNode(), mIdent, j);
		}
	}
}


// AvP2 0x10001c00, NOLF 0x10006760.
void ConvModel::RemoveNodesNotIn(Model *pOther)
{
	DWORD i;
	ModelNode *pNode;

	for(i=0; i < m_FlatNodeList.GetSize(); i++)
	{
		pNode = m_FlatNodeList[i];
		if(!pOther->FindNode(pNode->GetName(), NULL))
		{
			if(RemoveNode(pNode))
				i--;
		}
	}
}


// AvP2 0x10001c77, NOLF 0x10006820.
int ConvModel::AddAnims(Model *pSrc)
{
	DWORD i;
	ModelAnim *pNewAnim;
	ModelAnim *pSrcAnim;
	ConvModel theTempModel;
	char newName[2048];

	// If the node trees differ, try the source without the nodes this
	// model doesn't have.
	if(!CompareNodes(pSrc->GetRootNode(), GetRootNode()))
	{
		theTempModel.CopyModel(pSrc);
		theTempModel.RemoveNodesNotIn(this);

		if(CompareNodes(theTempModel.GetRootNode(), GetRootNode()))
			pSrc = &theTempModel;
		else
			return 1;
	}

	for(i=0; i < pSrc->NumAnims(); i++)
	{
		pSrcAnim = pSrc->GetAnim(i);

		if(!MakeUniqueAnimName(pSrcAnim->GetName(), newName))
			return 2;

		pNewAnim = new ModelAnim(this);
		if(!pNewAnim->CopyAnim(pSrcAnim))
			return 2;

		pNewAnim->SetName(newName);
		AddAnimToSelf(pNewAnim);
	}

	return 0;
}


// AvP2 0x10001ec4, NOLF 0x10006af0: TRUE if the two trees have the same
// shape.
static BOOL CompareNodes(ModelNode *pNode1, ModelNode *pNode2)
{
	DWORD i;

	if(pNode1->NumChildren() != pNode2->NumChildren())
		return FALSE;

	for(i=0; i < pNode1->NumChildren(); i++)
	{
		if(!CompareNodes(pNode1->m_Children[i], pNode2->m_Children[i]))
			return FALSE;
	}

	return TRUE;
}


// AvP2 0x10001f42, NOLF 0x10006c20: starts the animation's keyframes at
// time 0.
BOOL ConvModel::ProcessAnim(DWORD iAnim)
{
	DWORD i;
	DWORD startTime;
	ModelAnim *pAnim;
	AnimInfo *pInfo;

	pAnim = GetAnim(iAnim);
	pInfo = GetAnimInfo(iAnim);

	if(pAnim->m_KeyFrames.GetSize() > 0)
	{
		startTime = pAnim->m_KeyFrames[0].m_Time;
		for(i=0; i < pAnim->m_KeyFrames.GetSize(); i++)
		{
			pAnim->m_KeyFrames[i].m_Time -= startTime;
		}
	}

	if(!SetupChildModelRelation(GetSelfChildModel(), this, FALSE))
		return FALSE;

	pAnim->PrecalcNodeLists(TRUE);
	return TRUE;
}


// AvP2 0x10002001, NOLF 0x10006d40.
BOOL ConvModel::ProcessModel(BOOL bRemoveNodes, BOOL bCleanup)
{
	DWORD i;

	PrecalcNodeLists(TRUE);

	for(i=0; i < NumAnims(); i++)
	{
		if(!ProcessAnim(i))
			return FALSE;
	}

	if(bRemoveNodes)
		RemoveRemovableNodes();

	PrecalcNodeLists(TRUE);

	if(bCleanup)
		gn_CleanupGeometry(this);

	gn_BuildModelVertexNormals(this);
	return TRUE;
}


// AvP2 0x1000208d, NOLF 0x10006e30.
//
// talon: retail bug: the new keyframe is copied into the array and never
// deleted (a leak for each keyframe added).
void ConvAnim::AddKeyFrame(DWORD time)
{
	DWORD nKeys;
	AnimKeyFrame *pKey;
	DWORD j;

	nKeys = m_KeyFrames.GetSize();

	pKey = new AnimKeyFrame;
	pKey->m_Time = time;

	j = 0;
	while(j < nKeys && time > m_KeyFrames[j].m_Time)
		j++;

	if(j >= nKeys)
		m_KeyFrames.Append(*pKey);
	else if(time != m_KeyFrames[j].m_Time)
		m_KeyFrames.Insert(j, *pKey);
	else
		delete pKey;
}


// AvP2 0x10002198, NOLF 0x10006fb0.
BOOL ConvModel::AllocateNodes(CMoArray<ModelNode*, NoCache> &nodes, DWORD nNodes)
{
	DWORD i;

	if(!nodes.SetSizeInit2(nNodes, NULL))
		return FALSE;

	for(i=0; i < nNodes; i++)
	{
		nodes[i] = new ConvNode(this);
		if(!nodes[i])
		{
			DeleteAndClearArray(nodes);
			return FALSE;
		}
	}

	return TRUE;
}


// AvP2 0x1000227c, NOLF 0x10007100.
BOOL ConvModel::AllocateAnimNodes(CMoArray<AnimNode*, NoCache> &nodes, DWORD nNodes,
	ModelAnim *pAnim, AnimNode *pParent)
{
	DWORD i;

	if(!nodes.SetSizeInit2(nNodes, NULL))
		return FALSE;

	for(i=0; i < nNodes; i++)
	{
		nodes[i] = new ConvAnimNode(pAnim, pParent);
		if(!nodes[i])
		{
			DeleteAndClearArray(nodes);
			return FALSE;
		}
	}

	return TRUE;
}


// AvP2 0x10002361, NOLF 0x10007250.
DWORD ConvModel::FindPieceNodeIndex(DWORD iPiece)
{
	DWORD i;

	for(i=0; i < NumNodes(); i++)
	{
		if(((ConvNode*)GetNode(i))->m_iPiece == iPiece)
			return i;
	}

	return (DWORD)-1;
}


// AvP2 0x100023b0, NOLF 0x100072e0.
ConvNode* ConvModel::FindPieceNode(DWORD iPiece)
{
	DWORD i;
	ConvNode *pCurNode;

	for(i=0; i < NumNodes(); i++)
	{
		pCurNode = (ConvNode*)GetNode(i);
		if(pCurNode->m_iPiece == iPiece)
			return pCurNode;
	}

	return NULL;
}
