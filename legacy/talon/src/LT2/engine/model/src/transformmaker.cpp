
#ifndef __PS2
#include <windows.h>
#endif
#include "bdefs.h"
#include "transformmaker.h"

// ------------------------------------------------------------------------
// talon: the TransformMaker of 2000, written from the two LithExport.dll
// images (AvP2 0x10027d50..0x10028920, NOLF 0x10055460..0x100564e0).
// TM_CACHED_ANIMS (transformmaker.h) selects NOLF's, a month newer.
// ------------------------------------------------------------------------

#define MAX_MODELPATH_LEN	64

#ifdef TM_CACHED_ANIMS
// NOLF's Recurse multiplies through this (.data 0x100c9e40).
static LTMatrix g_mTemp;
#endif


// ------------------------------------------------------------------------
// SetFromGVPStruct
// set up from a render packet
// ------------------------------------------------------------------------
void TransformMaker::SetupFromGVPStruct(GVPStruct *pStruct)
{
	uint32 i;

	for(i=0; i < pStruct->m_nAnims; i++)
	{
		m_Anims[i] = pStruct->m_Anims[i];
	}

	m_nAnims = pStruct->m_nAnims;
	m_pStartMat = &pStruct->m_BaseTransform;
	
}


LTBOOL TransformMaker::IsValid()
{
	uint32 i;
	Model *pModel;
	AnimTimeRef *pAnim;

	if(m_nAnims == 0 || m_nAnims > MAX_GVP_ANIMS)
		return LTFALSE;

	pModel = m_Anims[0].m_pModel;
	for(i=0; i < m_nAnims; i++)
	{
		pAnim = &m_Anims[i];

		if(!pAnim->IsValid() || pAnim->m_pModel != pModel)
			return LTFALSE;

		// Make sure the weight set is valid.
		if(i != 0)
		{
			if(pAnim->m_iWeightSet >= pModel->NumWeightSets())
				return LTFALSE;
		}
	}

	return LTTRUE;
}


#ifndef TM_CACHED_ANIMS
void TransformMaker::CopyTimes(TransformMaker &other)
{
	uint32 i;

	for(i=0; i < other.m_nAnims; i++)
	{
		m_Anims[i] = other.m_Anims[i];
	}

	m_nAnims = other.m_nAnims;
}
#endif


LTBOOL TransformMaker::SetupTransforms()
{
	if(!SetupCall())
		return LTFALSE;

	Recurse(m_pModel->GetRootNode()->GetNodeIndex(), m_pStartMat);
	return LTTRUE;
}


// Builds the path from iNode to the root, then sets up the nodes on it.
// NOLF's loop has no test (0x100556ed); AvP2's tests a constant
// (0x10027f5e).  The lines of NOLF's asserts are the function's + 0x10 and
// + 0x1e (0x10055706, 0x100557cb).
LTBOOL TransformMaker::GetNodeTransform(uint32 iNode)
{
	uint32 thePath[MAX_MODELPATH_LEN];

	if(!SetupCall())
		return LTFALSE;
	if(iNode >= m_pModel->NumNodes())
		return LTFALSE;
	m_iCurPath = 0;
#ifdef TM_CACHED_ANIMS
	for(;;)
#else
	while(1)
#endif
	{
		if(m_iCurPath >= MAX_MODELPATH_LEN)
		{
			ASSERT(LTFALSE);
			return LTFALSE;
		}

		thePath[m_iCurPath] = iNode;
		m_iCurPath++;

		iNode = m_pModel->GetNode(iNode)->GetParentNodeIndex();
		if(iNode == NODEPARENT_NONE)
			break;
	}

	m_pRecursePath = thePath;
	m_iCurPath--;
	ASSERT(m_pRecursePath[m_iCurPath] == m_pModel->GetRootNode()->GetNodeIndex());

	Recurse(m_pModel->GetRootNode()->GetNodeIndex(), m_pStartMat);
	return LTTRUE;
}


LTBOOL TransformMaker::SetupCall()
{
	AnimInfo *pAnim;
#ifdef TM_CACHED_ANIMS
	uint32 i;
#endif

	if(!IsValid())
		return LTFALSE;

	m_pRecursePath = LTNULL;
	m_pModel = m_Anims[0].m_pModel;

#ifdef TM_CACHED_ANIMS
	for(i=0; i < m_nAnims; i++)
	{
		if(i > 0)
			m_pWeightSets[i] = m_pModel->GetWeightSet(m_Anims[i].m_iWeightSet);

		m_pPrevAnims[i] = m_pModel->GetAnim(m_Anims[i].m_Prev.m_iAnim);
		m_pCurAnims[i] = m_pModel->GetAnim(m_Anims[i].m_Cur.m_iAnim);
	}
#endif

	if(!m_pStartMat)
	{
		Mat_Identity(&m_mIdent);
		m_pStartMat = &m_mIdent;
	}

	if(!m_pOutput)
	{
		m_pOutput = m_pModel->m_Transforms.GetArray();
	}

	pAnim = m_pModel->GetAnimInfo(m_Anims[0].m_Prev.m_iAnim);
	m_pNodeRelation = &pAnim->m_pChildInfo->m_Relation;

	return LTTRUE;
}


void TransformMaker::InitTransform(	uint32 iAnim,
									uint32 iNode,
									LTRotation &outQuat,
									LTVector &outVec)
{
	AnimTimeRef *pTimeRef;
#ifndef TM_CACHED_ANIMS
	ModelAnim *pAnims[2];
#endif
	AnimNode *pAnimNodes[2];
	NodeKeyFrame *pKeys[2];
	LTVector *pTrans1, *pTrans2;


	pTimeRef = &m_Anims[iAnim];

#ifdef TM_CACHED_ANIMS
	pAnimNodes[0] = m_pPrevAnims[iAnim]->m_AnimNodes[iNode];
	pAnimNodes[1] = m_pCurAnims[iAnim]->m_AnimNodes[iNode];
#else
	pAnims[0] = m_pModel->GetAnim(pTimeRef->m_Prev.m_iAnim);
	pAnims[1] = m_pModel->GetAnim(pTimeRef->m_Cur.m_iAnim);
	pAnimNodes[0] = pAnims[0]->m_AnimNodes[iNode];
	pAnimNodes[1] = pAnims[1]->m_AnimNodes[iNode];
#endif

	pKeys[0] = &pAnimNodes[0]->m_KeyFrames[pTimeRef->m_Prev.m_iFrame];
	pKeys[1] = &pAnimNodes[1]->m_KeyFrames[pTimeRef->m_Cur.m_iFrame];

	outQuat.Slerp(pKeys[0]->m_Quaternion, pKeys[1]->m_Quaternion, pTimeRef->m_Percent);
	outVec = pKeys[0]->m_Translation + (pKeys[1]->m_Translation - pKeys[0]->m_Translation) * pTimeRef->m_Percent;

	// Apply the per-animation translation.
	if(m_pModel->IsRootNode(iNode))
	{
		pTrans1 = &m_pModel->GetAnimInfo(pTimeRef->m_Prev.m_iAnim)->m_vTranslation;
		pTrans2 = &m_pModel->GetAnimInfo(pTimeRef->m_Cur.m_iAnim)->m_vTranslation;
		outVec += *pTrans1 + (*pTrans2 - *pTrans1) * pTimeRef->m_Percent;
	}
}


void TransformMaker::InitTransformAdditive( uint32 iAnim,
											uint32 iNode,
											LTRotation &outQuat,
											LTVector &outVec)
{
	AnimTimeRef *pTimeRef;
#ifndef TM_CACHED_ANIMS
	ModelAnim *pAnims[2];
#endif
	AnimNode *pAnimNodes[2];
	NodeKeyFrame *pKeys[2], *pBaseKey;


	pTimeRef = &m_Anims[iAnim];

#ifdef TM_CACHED_ANIMS
	pAnimNodes[0] = m_pPrevAnims[iAnim]->m_AnimNodes[iNode];
	pAnimNodes[1] = m_pCurAnims[iAnim]->m_AnimNodes[iNode];
#else
	pAnims[0] = m_pModel->GetAnim(pTimeRef->m_Prev.m_iAnim);
	pAnims[1] = m_pModel->GetAnim(pTimeRef->m_Cur.m_iAnim);
	pAnimNodes[0] = pAnims[0]->m_AnimNodes[iNode];
	pAnimNodes[1] = pAnims[1]->m_AnimNodes[iNode];
#endif

	pKeys[0] = &pAnimNodes[0]->m_KeyFrames[pTimeRef->m_Prev.m_iFrame];
	pKeys[1] = &pAnimNodes[1]->m_KeyFrames[pTimeRef->m_Cur.m_iFrame];
	pBaseKey = &pAnimNodes[0]->m_KeyFrames[0];

	outQuat.Slerp(pKeys[0]->m_Quaternion, pKeys[1]->m_Quaternion, pTimeRef->m_Percent);
	outVec = pKeys[0]->m_Translation + (pKeys[1]->m_Translation - pKeys[0]->m_Translation) * pTimeRef->m_Percent;

	//frame = base + offset
	//offset = ~base * frame
	outQuat = ~pBaseKey->m_Quaternion * outQuat;
	outVec = outVec - pBaseKey->m_Translation;
}


void TransformMaker::BlendTransform(uint32 iAnim, uint32 iNode)
{
	LTRotation qTransform, qTemp;
	LTVector vTransform;
	float fPercent;

#ifdef TM_CACHED_ANIMS
	fPercent = m_pWeightSets[iAnim]->m_Weights[iNode];
#else
	fPercent = m_pModel->GetWeightSet(m_Anims[iAnim].m_iWeightSet)->m_Weights[iNode];
#endif

	// Can we be lazy?
	if(fPercent == 0.0f)
	{
	}
	else if(fPercent == 2.0f)
	{
		// Add the animation.
		InitTransformAdditive(iAnim, iNode, qTransform, vTransform);

		m_Quat = m_Quat * qTransform;
		m_vTrans = m_vTrans + vTransform;
	}
	else
	{
		InitTransform(iAnim, iNode, qTransform, vTransform);
		qTemp = m_Quat;
		m_Quat.Slerp(qTemp, qTransform, fPercent);
		m_vTrans = m_vTrans + (vTransform - m_vTrans) * fPercent;
	}
}


#ifdef TM_CACHED_ANIMS
// NOLF's: the last child is the loop's next node, not a call.
void TransformMaker::Recurse(uint32 iNode, LTMatrix *pParentT)
{
	uint32 i;
	LTMatrix *pMyGlobal;
	ModelNode *pNode;
	uint32 nLast;

	for(;;)
	{
		pMyGlobal = &m_pOutput[iNode];

		// Apply animation data (first one inits, the rest are blended in).
		InitTransform(0, iNode, m_Quat, m_vTrans);
		for(i=1; i < m_nAnims; i++)
		{
			BlendTransform(i, iNode);
		}

		pNode = m_pModel->GetNode(iNode);

		m_Quat.ConvertToMatrix(m_mTemp);

		// Use the offset from the parent if this node only uses rotation data
		// from the animation.
		if(pNode->m_Flags & MNODE_ROTATIONONLY)
		{
			m_mTemp.SetTranslation(pNode->m_vOffsetFromParent);
		}
		else
		{
			m_mTemp.SetTranslation(m_vTrans);
		}

		MatMul(&g_mTemp, pParentT, &m_mTemp);

		m_pCurRelation = &(*m_pNodeRelation)[iNode];
		m_pCurRelation->ConvertToMatrix(m_mCurRelation);

		MatMul(pMyGlobal, &g_mTemp, &m_mCurRelation);

		if(m_NC)
			m_NC(m_hNCObject, iNode, pMyGlobal, m_pNCUser);

		// Do the children..
		if(m_pRecursePath)
		{
			if(m_iCurPath > 0)
			{
				m_iCurPath--;
				iNode = m_pRecursePath[m_iCurPath];
				pParentT = pMyGlobal;
			}
			else
				return;
		}
		else
		{
			nLast = pNode->NumChildren();
			if(nLast)
			{
				nLast--;
				for(i=0; i < nLast; i++)
				{
					Recurse(pNode->m_Children[i]->GetNodeIndex(), pMyGlobal);
				}

				m_iCurPath = 1;
				iNode = pNode->m_Children[nLast]->GetNodeIndex();
				pParentT = pMyGlobal;
			}
			else
				return;
		}
	}
}
#else
// AvP2's: a call for each child.
void TransformMaker::Recurse(uint32 iNode, LTMatrix *pParentT)
{
	uint32 i;
	LTMatrix *pMyGlobal;
	ModelNode *pNode;

	pMyGlobal = &m_pOutput[iNode];
	*pMyGlobal = *pParentT;

	// Apply animation data (first one inits, the rest are blended in).
	InitTransform(0, iNode, m_Quat, m_vTrans);
	for(i=1; i < m_nAnims; i++)
	{
		BlendTransform(i, iNode);
	}

	pNode = m_pModel->GetNode(iNode);

	m_Quat.ConvertToMatrix(m_mTemp);

	// Use the offset from the parent if this node only uses rotation data
	// from the animation.
	if(pNode->m_Flags & MNODE_ROTATIONONLY)
	{
		m_mTemp.SetTranslation(pNode->m_vOffsetFromParent);
	}
	else
	{
		m_mTemp.SetTranslation(m_vTrans);
	}

	*pMyGlobal = *pMyGlobal * m_mTemp;

	m_pCurRelation = &(*m_pNodeRelation)[iNode];
	m_pCurRelation->ConvertToMatrix(m_mCurRelation);

	*pMyGlobal = *pMyGlobal * m_mCurRelation;

	if(m_NC)
		m_NC(m_hNCObject, iNode, pMyGlobal, m_pNCUser);

	// Do the children..
	if(m_pRecursePath)
	{
		if(m_iCurPath > 0)
		{
			m_iCurPath--;
			Recurse(m_pRecursePath[m_iCurPath], pMyGlobal);
		}
	}
	else
	{
		pNode = m_pModel->GetNode(iNode);
		for(i=0; i < pNode->NumChildren(); i++)
		{
			Recurse(pNode->m_Children[i]->GetNodeIndex(), pMyGlobal);
		}
	}
}
#endif
