#pragma warning (disable:4786)

#include "bdefs.h"
#include "modelallocations.h"
#include "model_cleanup.h"

// talon: 2000's has no std::ctype<unsigned short>::id initializer (it
// opens with the constructor, LithExport AvP2 0x10024410): no <string>.

static uint32 WordAlign(uint32 total);

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
ModelAllocations::ModelAllocations()
{
	Clear();
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void ModelAllocations::Clear()
{
	m_nKeyFrames = 0;
	m_nParentAnims = 0;
	m_nNodes = 0;
	m_nPieces = 0;
	m_nChildModels = 0;
	m_nTris = 0;
	m_nVerts = 0;
	m_nVertexWeights = 0;
	m_nLODs = 0;
	m_nSockets = 0;
	m_nWeightSets = 0;
	m_nStrings = 0;
	m_StringLengths = 0;
}


//-----------------------------------------------------------------------------
// InitFromModel (0x432d11)
// calculate the size of the model.
// talon: 2001's.  The LOD count is the model's (it gives up on a model with
// none, before clearing), and the strings are the animations', their
// keyframes', the nodes', the command string and the child model file names.
//-----------------------------------------------------------------------------
LTBOOL ModelAllocations::InitFromModel(Model *pModel)
{
	uint32 iAnim, iPiece, iLOD, iKey, iNode, iChild;
	ModelAnim *pAnim;
	ModelPiece *pPiece;
	ModelString *pString;
	PieceLOD *pLOD;
	ModelStringList tempStringList;
	
	if(pModel->NumLODs() < 1)
		return LTFALSE;

	Clear();

	m_nParentAnims = pModel->CalcNumParentAnims();
	m_nNodes = pModel->NumNodes();
	m_nPieces = pModel->NumPieces();
	m_nChildModels = pModel->NumChildModels();
	m_nLODs = pModel->NumLODs();
	m_nSockets = pModel->NumSockets();
	m_nWeightSets = pModel->NumWeightSets();
	m_nVertexWeights = pModel->CalcNumVertexWeights();
	
	// Count keyframes.
	for(iAnim=0; iAnim < m_nParentAnims; iAnim++)
	{
		pAnim = pModel->GetAnim(iAnim);
		m_nKeyFrames += pAnim->NumKeyFrames();
	}

	// Count geometry stuff.
	for(iPiece=0; iPiece < pModel->NumPieces(); iPiece++)
	{
		pPiece = pModel->GetPiece(iPiece);
		
		for(iLOD=0; iLOD < pPiece->NumLODs(); iLOD++)
		{
			pLOD = pPiece->GetLOD(iLOD);

			m_nTris += pLOD->m_Tris.GetSize();
			m_nVerts += pLOD->m_Verts.GetSize();
		}
	}

	// Count strings.
	for(iAnim=0; iAnim < m_nParentAnims; iAnim++)
	{
		pAnim = pModel->GetAnim(iAnim);
		
		tempStringList.AddString(pAnim->GetName());

		for(iKey=0; iKey < pAnim->NumKeyFrames(); iKey++)
			tempStringList.AddString(pAnim->m_KeyFrames[iKey].m_pString);
	}

	for(iNode=0; iNode < pModel->NumNodes(); iNode++)
		tempStringList.AddString(pModel->GetNode(iNode)->GetName());

	tempStringList.AddString(pModel->m_CommandString);

	for(iChild=1; iChild < pModel->NumChildModels(); iChild++)
		tempStringList.AddString(pModel->GetChildModel(iChild)->m_pFilename);

	// Tally it up...
	for(pString=tempStringList.m_StringList; pString; pString=pString->m_pNext)
	{
		++m_nStrings;
		m_StringLengths += strlen(pString->m_String);
	}

	return LTTRUE;
}


LTBOOL ModelAllocations::Load(ILTStream &str)
{
	str >> m_nKeyFrames;
	str >> m_nParentAnims;
	str >> m_nNodes;
	str >> m_nPieces;
	str >> m_nChildModels;
	str >> m_nTris;
	str >> m_nVerts;
	str >> m_nVertexWeights;
	str >> m_nLODs;
	str >> m_nSockets;
	str >> m_nWeightSets;
	str >> m_nStrings;
	str >> m_StringLengths;

	return str.ErrorStatus() == LT_OK;
}


LTBOOL ModelAllocations::Save(ILTStream &str)
{
	str << m_nKeyFrames;
	str << m_nParentAnims;
	str << m_nNodes;
	str << m_nPieces;
	str << m_nChildModels;
	str << m_nTris;
	str << m_nVerts;
	str << m_nVertexWeights;
	str << m_nLODs;
	str << m_nSockets;
	str << m_nWeightSets;
	str << m_nStrings;
	str << m_StringLengths;

	return str.ErrorStatus() == LT_OK;
}


//-----------------------------------------------------------------------------
// talon: 2000's (LithExport AvP2 0x10024986, NOLF 0x1004f800): the size of
// the block that a model of these counts needs, each element word aligned.
//-----------------------------------------------------------------------------
LTBOOL ModelAllocations::CalcAllocationSize(uint32 &size)
{
	uint32 nChildNodes;

	if(m_nLODs < 1)
		return LTFALSE;

	size = 0;
	nChildNodes = m_nNodes - 1;

	size += m_nStrings * WordAlign(sizeof(ModelString));					// All the strings.
	size += WordAlign(m_StringLengths + m_nStrings*3);
	size += WordAlign(sizeof(NodeKeyFrame)) * m_nKeyFrames * m_nNodes;		// AnimNode::m_KeyFrames.
	size += WordAlign(sizeof(AnimNode*)) * nChildNodes * m_nParentAnims;	// AnimNode::m_Children arrays.
	size += WordAlign(sizeof(AnimNode)) * nChildNodes * m_nParentAnims;		// AnimNodes.
	size += WordAlign(sizeof(AnimKeyFrame)) * m_nKeyFrames;					// ModelAnim::m_KeyFrames.
	size += WordAlign(sizeof(AnimNode*)) * m_nNodes * m_nParentAnims;		// ModelAnim::m_AnimNodes.
	size += WordAlign(sizeof(ModelNode*)) * nChildNodes;					// ModelNode::m_Children arrays.
	size += WordAlign(sizeof(ModelNode)) * nChildNodes;						// ModelNodes.
	size += WordAlign(sizeof(CIRelation)) * m_nChildModels * m_nNodes;		// ChildInfo::m_Relation.
	size += WordAlign(sizeof(ModelTri)) * m_nTris;							// PieceLOD::m_Tris.
	size += WordAlign(sizeof(ModelVert)) * m_nVerts;						// PieceLOD::m_Verts.
	size += WordAlign(sizeof(PieceLOD)) * (m_nLODs - 1) * m_nPieces;		// ModelPiece::m_LODs.
	size += WordAlign(sizeof(ModelPiece*)) * m_nPieces;						// Model::m_Pieces array.
	size += WordAlign(sizeof(ModelPiece)) * m_nPieces;						// Model::m_Pieces.
	size += WordAlign(sizeof(float)) * m_nWeightSets * m_nNodes;			// WeightSet::m_Weights.
	size += WordAlign(sizeof(WeightSet*)) * m_nWeightSets;					// Model::m_WeightSets array.
	size += WordAlign(sizeof(WeightSet)) * m_nWeightSets;					// Model::m_WeightSets.
	size += WordAlign(sizeof(ModelSocket*)) * m_nSockets;					// Model::m_Sockets array.
	size += WordAlign(sizeof(ModelSocket)) * m_nSockets;					// Model::m_Sockets.
	size += WordAlign(sizeof(float)) * (m_nLODs - 1);						// Model::m_LODs.
	size += WordAlign(sizeof(NewVertexWeight)) * m_nVertexWeights;			// Model::m_VertexWeights.
	size += WordAlign(sizeof(LTMatrix)) * m_nNodes;							// Model::m_Transforms.
	size += WordAlign(sizeof(ModelNode*)) * m_nNodes;						// Model::m_FlatNodeList.
	size += WordAlign(sizeof(ChildInfo)) * (m_nChildModels - 1);			// Model::m_ChildModels.
	size += WordAlign(sizeof(ModelAnim)) * m_nParentAnims;					// Model::m_Anims.

	return LTTRUE;
}


static uint32 WordAlign(uint32 total)
{
	return (total + 3) & ~3;
}


//-----------------------------------------------------------------------------
// talon: five functions of 2000 that follow in the same object (LithExport
// AvP2 0x10024d00..0x1002516b, NOLF 0x1004fca0..0x100502f0).  Nothing in
// the images calls the two that are not static; they merge the animations
// of one model into another.  All the names are ours.
//-----------------------------------------------------------------------------
static BOOL model_SameNodeTree(ModelNode *pNode1, ModelNode *pNode2);


// Removes the nodes of pModel that pOther does not have.
static void model_RemoveNodesNotIn(Model *pModel, Model *pOther)
{
	uint32 i;
	ModelNode *pNode;

	for(i=0; i < pModel->m_FlatNodeList.GetSize(); i++)
	{
		pNode = pModel->m_FlatNodeList[i];

		if(!pOther->FindNode(pNode->GetName()))
		{
			if(pModel->RemoveNode(pNode))
				--i;
		}
	}
}


// Moves each animation's keyframes to start at time 0, and sets up the
// model's relation to itself.
static BOOL model_ZeroAnimTimes(Model *pModel, uint32 iAnim)
{
	uint32 i, baseTime;
	ModelAnim *pAnim;
	AnimInfo *pInfo;
	AnimKeyFrame *pKey;

	pAnim = pModel->GetAnim(iAnim);
	pInfo = pModel->GetAnimInfo(iAnim);

	if(pAnim->m_KeyFrames.GetSize() > 0)
	{
		baseTime = pAnim->m_KeyFrames[0].m_Time;
		for(i=0; i < pAnim->m_KeyFrames.GetSize(); i++)
		{
			pKey = &pAnim->m_KeyFrames[i];
			pKey->m_Time -= baseTime;
		}
	}

	if(!pModel->SetupChildModelRelation(pModel->GetSelfChildModel(), pModel, LTFALSE))
		return LTFALSE;

	pAnim->PrecalcNodeLists(LTTRUE);
	return LTTRUE;
}


BOOL model_PrepareModel(Model *pModel, BOOL bRemoveRemovable)
{
	uint32 i;

	pModel->PrecalcNodeLists(LTTRUE);

	for(i=0; i < pModel->NumAnims(); i++)
	{
		if(!model_ZeroAnimTimes(pModel, i))
			return LTFALSE;
	}

	if(bRemoveRemovable)
		pModel->RemoveRemovableNodes();

	pModel->PrecalcNodeLists(LTTRUE);
	gn_CleanupGeometry(pModel);
	gn_BuildModelVertexNormals(pModel);
	return LTTRUE;
}


// Adds a copy of each animation of pSrc to pDest.  If the node trees are
// not the same, the animations come from a copy of pSrc with only pDest's
// nodes.  Returns 0, 1 if the trees can not be made the same, or 2 for an
// error.
DWORD model_MergeAnims(Model *pSrc, Model *pDest)
{
	uint32 i;
	ModelAnim *pAnim;
	ModelAnim *pSrcAnim;
	Model srcCopy;
	char newName[2048];

	if(!model_SameNodeTree(pSrc->GetRootNode(), pDest->GetRootNode()))
	{
		srcCopy.CopyModel(pSrc);
		model_RemoveNodesNotIn(&srcCopy, pDest);

		if(model_SameNodeTree(srcCopy.GetRootNode(), pDest->GetRootNode()))
			pSrc = &srcCopy;
		else
			return 1;
	}

	for(i=0; i < pSrc->NumAnims(); i++)
	{
		pSrcAnim = pSrc->GetAnim(i);

		if(!pDest->MakeUniqueAnimName(pSrcAnim->GetName(), newName))
			return 2;

		pAnim = new ModelAnim(pDest);
		if(!pAnim->CopyAnim(pSrcAnim))
			return 2;

		pAnim->SetName(newName);
		pDest->AddAnimToSelf(pAnim);
	}

	return 0;
}


// TRUE if the two node trees have the same shape.
static BOOL model_SameNodeTree(ModelNode *pNode1, ModelNode *pNode2)
{
	uint32 i;

	if(pNode1->NumChildren() != pNode2->NumChildren())
		return FALSE;

	for(i=0; i < pNode1->NumChildren(); i++)
	{
		if(!model_SameNodeTree(pNode1->m_Children[i], pNode2->m_Children[i]))
			return FALSE;
	}

	return TRUE;
}
