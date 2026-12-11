// ------------------------------------------------------------------------
// model_load.cpp
// talon: the .abc loader of 2000, written from the two LithExport.dll
// images (AvP2 0x10020a90..0x10022430, NOLF 0x100491e0..0x1004b500): the
// same functions as the 2001 copy (ModelEdit's), without its STL child
// model remap, and with Model::SetupBlockAllocator.  The asserts are the
// NOLF image's (their lines are the offsets of its /ZI line variable).
// LITHEXPORT_NOLF selects the NOLF image's source where it differs.
// ------------------------------------------------------------------------
#include "bdefs.h"
#include "model.h"
#include "modelallocations.h"


// talon: the SDK's ltrotation.h has no stream functions for a rotation;
// simple_dalloc.cpp defines them, out of line.
void LTStream_Read(ILTStream *pStream, LTRotation &quat);

#ifdef _DEBUG
// The debug build counts the memory of the models (NOLF 0x1004b49f).
extern uint32 g_ModelMemory;
#endif


// ------------------------------------------------------------------------
// Seeks to the named chunk's data.  Each chunk is its name, then the offset
// of the next chunk (-1 for the last).
// ------------------------------------------------------------------------
LTBOOL mod_FindChunk(ILTStream *pStream, const char *pName)
{
	uint32 nextChunk;
	uint32 i;
	uint32 maxChunkCount;
	char readName[256];

	pStream->SeekTo(0);
	maxChunkCount = 512;
	for(i=0; i < maxChunkCount; i++)
	{
		pStream->ReadString(readName, sizeof(readName));
		pStream->Read(&nextChunk, sizeof(nextChunk));

		if(strcmp(pName, readName) == 0)
			return LTTRUE;

		if(nextChunk == (uint32)-1)
			return LTFALSE;

		pStream->SeekTo(nextChunk);
	}

	return LTFALSE;
}


// talon: the two functions below are in both images (AvP2 0x10020b2e,
// 0x10020ba2), and nothing calls them.  The names are ours.
Model* model_CreateModel()
{
	return new Model(&g_DefAlloc, &g_DefAlloc);
}

void model_DeleteModel(Model *pModel)
{
	if(pModel)
		delete pModel;
}


LTBOOL AnimNode::Load(ILTStream &file)
{
	uint32 i;
	AnimNode *pChild;


	ASSERT(!m_KeyFrames);
	if(!m_KeyFrames.SetSize2(m_pAnim->NumKeyFrames(), GetAlloc()))
		return LTFALSE;

	for(i=0; i < m_pAnim->NumKeyFrames(); i++)
	{
		file.Read(&m_KeyFrames[i], sizeof(NodeKeyFrame));
	}

	if(!m_Children.SetSizeInit4(m_pNode->NumChildren(), LTNULL, GetAlloc()))
		return LTFALSE;

	for(i=0; i < m_pNode->NumChildren(); i++)
	{
		pChild = LNew_2P(GetAlloc(), AnimNode, GetAnim(), this);
		if(!pChild)
			return LTFALSE;

		pChild->m_pNode = m_pNode->m_Children[i];
		if(!pChild->Load(file))
		{
			LDelete(GetAlloc(), pChild);
			DeleteAndClearArray2(m_Children, GetAlloc());
			return LTFALSE;
		}

		m_Children[i] = pChild;
	}

	return LTTRUE;
}


LTBOOL ModelAnim::Load(ILTStream &file)
{
	uint32 i, nKeyFrames;
	AnimKeyFrame *pKeyFrame;

	Term();

	if(!m_pModel->LoadString(file, m_pName))
		return LTFALSE;

	if(GetModel()->GetFileVersion() >= 11)
		file >> m_ModelEditWeightSet;

	if(GetModel()->GetFileVersion() >= 12)
		file >> m_InterpolationMS;

	file >> nKeyFrames;
	if(!m_KeyFrames.SetSize2(nKeyFrames, GetAlloc()))
		return LTFALSE;

	for(i=0; i < nKeyFrames; i++)
	{
		pKeyFrame = &m_KeyFrames[i];

		file >> pKeyFrame->m_Time;
		if(!m_pModel->LoadString(file, pKeyFrame->m_pString))
			return LTFALSE;
	}

	GetRootNode()->m_pNode = m_pModel->GetRootNode();
	if(GetRootNode()->Load(file))
		return PrecalcNodeLists(LTTRUE);

	return LTFALSE;
}


LTBOOL ModelNode::Load(ILTStream &file)
{
	uint32 i, j, nChildren;
	ModelNode *pChild;
	LTMatrix transform;

	if(!m_pModel->LoadString(file, m_pName))
		return LTFALSE;

	file >> m_NodeIndex;
	file >> m_Flags;

	for(i=0; i < 4; i++)
	{
		for(j=0; j < 4; j++)
		{
			file >> transform.m[i][j];
		}
	}

	SetGlobalTransform(transform);

	file >> nChildren;
	if(!m_Children.SetSizeInit4(nChildren, LTNULL, GetAlloc()))
		return LTFALSE;

	for(i=0; i < nChildren; i++)
	{
		pChild = LNew_1P(GetAlloc(), ModelNode, m_pModel);
		if(!pChild)
			return LTFALSE;

		if(!pChild->Load(file))
		{
			LDelete(GetAlloc(), pChild);
			DeleteAndClearArray2(m_Children, GetAlloc());
			return LTFALSE;
		}

		m_Children[i] = pChild;
	}

	return LTTRUE;
}


LTBOOL AnimInfo::Load(ILTStream &file)
{
	file >> m_vDims.x >> m_vDims.y >> m_vDims.z;

	return m_pAnim ? m_pAnim->Load(file) : LTFALSE;
}


// talon: the CIRelation is in both images (AvP2 0x1002109a, NOLF -0x24),
// and is not used.
LTBOOL ChildInfo::Load(ILTStream &file)
{
	uint32 i;
	CIRelation rel;

	if(!m_pParentModel)
		return LTFALSE;

	file >> m_SaveIndex;

	if(!m_Relation.SetSize2(m_pParentModel->NumNodes(), GetAlloc()))
		return LTFALSE;

	for(i=0; i < m_pParentModel->NumNodes(); i++)
	{
		file >> m_Relation[i].m_Pos;
		file >> m_Relation[i].m_Rot;
	}

	return LTTRUE;
}


LTBOOL PieceLOD::Load(ILTStream &file, uint32 &iCurWeight)
{
	uint32 i, j, nTris, nVerts;
	ModelVert *pVert;
	NewVertexWeight *pWeight;
	uint16 wTemp;

	file >> nTris;
	if(!m_Tris.SetSize2(nTris, GetAlloc()))
		return LTFALSE;

	for(i=0; i < nTris; i++)
	{
		for(j=0; j < 3; j++)
		{
			file >> m_Tris[i].m_UVs[j].tu >> m_Tris[i].m_UVs[j].tv;
			file >> m_Tris[i].m_Indices[j];
		}
	}

	file >> nVerts;
	if(!m_Verts.SetSize2(nVerts, GetAlloc()))
		return LTFALSE;

	for(i=0; i < nVerts; i++)
	{
		pVert = &m_Verts[i];

		file >> wTemp;
		pVert->m_nWeights = wTemp;
		file >> wTemp;
		pVert->m_iReplacement = wTemp;

		if(iCurWeight + pVert->m_nWeights > m_pModel->m_VertexWeights.GetSize())
			return LTFALSE;

		if(pVert->m_nWeights > 0)
		{
			pVert->m_Weights = &m_pModel->m_VertexWeights[iCurWeight];
			iCurWeight += pVert->m_nWeights;

			for(j=0; j < pVert->m_nWeights; j++)
			{
				pWeight = &pVert->m_Weights[j];

				file >> pWeight->m_iNode;
				file >> pWeight->m_Vec[0] >> pWeight->m_Vec[1] >> pWeight->m_Vec[2] >> pWeight->m_Vec[3];
			}
		}

		file >> pVert->m_Vec.x >> pVert->m_Vec.y >> pVert->m_Vec.z;
		file >> pVert->m_Normal.x >> pVert->m_Normal.y >> pVert->m_Normal.z;
	}

	return LTTRUE;
}


LTBOOL ModelPiece::Load(ILTStream &file, uint32 &iCurWeight)
{
	uint32 i;
	uint32 dummy;
	uint32 nLODs;
	uint16 tempWord;
	uint16 nOldLODs;

	file >> tempWord;
	m_iTexture = tempWord;

	file >> m_SpecularPower;
	file >> m_SpecularScale;

	if(GetModel()->GetFileVersion() >= 10)
		file >> m_LODWeight;

	// Old LOD info, skipped.
	file >> nOldLODs;
	for(i=0; i < nOldLODs; i++)
		file >> dummy;

	nLODs = GetModel()->NumLODs() - 1;
	if(!m_LODs.SetSize2(nLODs, GetAlloc()))
		return LTFALSE;

	for(i=0; i < nLODs; i++)
		m_LODs[i].Init(GetModel());

	if(file.ReadString(m_Name, sizeof(m_Name)) != LT_OK)
		return LTFALSE;

	if(!PieceLOD::Load(file, iCurWeight))
		return LTFALSE;

	for(i=0; i < nLODs; i++)
	{
		if(!m_LODs[i].Load(file, iCurWeight))
			return LTFALSE;
	}

	return LTTRUE;
}


LTBOOL WeightSet::Load(ILTStream &file)
{
	uint32 i, nWeights;

	if(file.ReadString(m_Name, sizeof(m_Name)) != LT_OK)
		return LTFALSE;

	file >> nWeights;
	if(!m_Weights.SetSize2(nWeights, GetAlloc()))
		return LTFALSE;

	for(i=0; i < nWeights; i++)
	{
		file >> m_Weights[i];
	}

	return LTTRUE;
}


LTBOOL Model::LoadString(ILTStream &file, char* &pStr)
{
	char tempStr[4096];

	if(file.ReadString(tempStr, sizeof(tempStr)) != LT_OK)
		return LTFALSE;

	pStr = AddString(tempStr);
	return LTTRUE;
}


LTBOOL Model::LoadAnimBindings(ModelLoadRequest *pRequest, ILTStream &file, LTBOOL bAllowUpdates)
{
	uint32 i, j, nAnimBindings, testIndex;
	ChildInfo *pInfo;
	AnimInfo *pAnimInfo;
	char animName[256];
	LTVector dims, trans;


	if(!mod_FindChunk(&file, "AnimBindings"))
		return LTFALSE;

	for(i=0; i < NumChildModels(); i++)
	{
		pInfo = GetChildModel(i);

		file >> nAnimBindings;

		// If the save index is wrong or the number of anims is wrong then the
		// bounding radii need to be marked as out of date.
		if(pInfo->m_pModel)
		{
			if(nAnimBindings != pInfo->m_pModel->CalcNumParentAnims() ||
				pInfo->GetSaveIndex() != pInfo->m_pModel->GetSaveIndex())
			{
				ASSERT(pInfo->m_pModel != this);
				pRequest->m_bSaveCountValid = LTFALSE;
			}
		}

		for(j=0; j < nAnimBindings; j++)
		{
			if(file.ReadString(animName, sizeof(animName)) != LT_OK)
				return LTFALSE;

			file >> dims;
			file >> trans;

			// The model didn't exist..
			if(!pInfo->m_pModel)
				continue;

			// Make sure the animation is where it should be (without the
			// assert, the compiler drops the test).
			pAnimInfo = FindAnimInfo(animName, pInfo->m_pModel, &testIndex);
			if(!pAnimInfo || testIndex != pInfo->m_AnimOffset + j)
			{
				ASSERT(pInfo->m_pModel != this);
			}
			if(!pAnimInfo)
				continue;

			pAnimInfo->m_vTranslation = trans;
		}
	}

	return LTTRUE;
}


LTBOOL Model::LoadSockets(ILTStream &file)
{
	uint32 i, nSockets;
	ModelSocket *pSocket;

	if(!mod_FindChunk(&file, "Sockets"))
		return LTFALSE;

	file >> nSockets;
	if(!m_Sockets.SetSizeInit4(nSockets, LTNULL, GetAlloc()))
		return LTFALSE;

	for(i=0; i < nSockets; i++)
	{
		pSocket = LNew(GetAlloc(), ModelSocket);
		if(!pSocket)
			return LTFALSE;

		m_Sockets[i] = pSocket;

		file >> pSocket->m_iNode;
		if(pSocket->m_iNode >= NumNodes())
			return LTFALSE;

		if(file.ReadString(pSocket->m_Name, sizeof(pSocket->m_Name)) != LT_OK)
			return LTFALSE;

		file >> pSocket->m_Rot;
		file >> pSocket->m_Pos;
	}

	return LTTRUE;
}


LTBOOL Model::LoadWeightSets(ILTStream &file)
{
	uint32 i, nSets;
	WeightSet *pSet;

	DeleteAndClearArray2(m_WeightSets, GetAlloc());

	file >> nSets;
	if(!m_WeightSets.SetSizeInit4(nSets, LTNULL, GetAlloc()))
		return LTFALSE;

	for(i=0; i < m_WeightSets; i++)
	{
		pSet = m_WeightSets[i] = LNew_1P(GetAlloc(), WeightSet, this);
		if(!pSet || !pSet->Load(file))
		{
			DeleteAndClearArray2(m_WeightSets, GetAlloc());
			return LTFALSE;
		}
	}

	return LTTRUE;
}


// ------------------------------------------------------------------------
// Model::Load
// Every error goes to one place: Term(), then dRet (LT_ERROR, or the
// child model loader's error, or LT_INVALIDFILE for a child model with
// child models).  Retail bug kept: a failed m_LODs SetSize2 returns 0
// (LT_OK) without a Term (AvP2 0x10021b5e).
// ------------------------------------------------------------------------
LTRESULT Model::Load(ModelLoadRequest *pRequest)
{
	uint32 i, j, curOffset, nChildModels, nAnims, totalNumAnims;
	ModelAnim *pAnim;
	LTRESULT dRet, childResult;
	ModelLoadRequest myLoadRequest;
	ChildInfo *pChildModel;
	Model *pModel;
	ModelPiece *pPiece;
	uint32 nPieces;
	ModelNode *pErrNode;
	uint32 nVertexWeights, curWeight;
	ModelAllocations allocs;
	uint16 nLODs;
	uint8 dummyByte;



	// Make sure the request is valid.
	if(!pRequest->m_pFile ||
		(pRequest->m_bLoadChildModels && !pRequest->m_LoadChildFn))
	{
		ASSERT(LTFALSE);
		return LT_INVALIDPARAMS;
	}

	Term();

	ILTStream &file = *pRequest->m_pFile;
	dRet = LT_ERROR;

	if(!LoadHeader(file, allocs))
		goto Error;

	if(!LoadString(file, m_CommandString))
		goto Error;

	file >> m_GlobalRadius;

	// The LOD distances, after 62 reserved bytes.
	file >> nLODs;
	for(i=0; i < 62; i++)
		file >> dummyByte;

	if(!m_LODs.SetSize2(nLODs, GetAlloc()))
		return LTFALSE;

	for(i=0; i < nLODs; i++)
		file >> m_LODs[i].m_Dist;

	// Pieces.
	if(!mod_FindChunk(&file, "Pieces"))
		goto Error;

	file >> nVertexWeights;
	if(!m_VertexWeights.SetSize2(nVertexWeights, GetAlloc()))
		goto Error;

	file >> nPieces;
	if(!m_Pieces.SetSizeInit4(nPieces, LTNULL, GetAlloc()))
		goto Error;

	curWeight = 0;
	for(i=0; i < nPieces; i++)
	{
		pPiece = LNew_1P(GetAlloc(), ModelPiece, this);
		if(!pPiece)
		{
			Term();
			goto Error;
		}

		m_Pieces[i] = pPiece;
		if(!pPiece->Load(file, curWeight))
			goto Error;
	}

	// Nodes.
	if(!mod_FindChunk(&file, "Nodes"))
		goto Error;

	if(!GetRootNode()->Load(file))
		goto Error;

	if(!LoadWeightSets(file))
		goto Error;

	// (need the node lists for the name searches it does in here).
	if(!PrecalcNodeLists(LTTRUE))
		goto Error;

	// Child models.
	if(!mod_FindChunk(&file, "ChildModels"))
		goto Error;

	file >> nChildModels;

	// Must have at least one (for the model itself).
	if(nChildModels == 0 || nChildModels > MAX_CHILD_MODELS)
		goto Error;

	// Each child model is its file name (not for the first, which is the
	// model itself), then its ChildInfo.  The loader calls m_LoadChildFn to
	// get each child model:
	// - LT_OK: it loaded the child model (or gave none, when pModel is
	//   LTNULL).
	// - LT_NOCHANGE: it did not load it, and that is not an error.
	// - Any other value: an error, which Load returns.
	// A child model that has child models of its own is an error
	// (LT_INVALIDFILE).
	//
	// talon: the NOLF image's two asserts in this function are 0x87 lines
	// apart (0x1004a96d, 0x1004ad91); these comment lines keep that
	// distance.

	for(i=0; i < nChildModels; i++)
	{
		if(i == 0)
		{
			// Add ourselves as the first child model.
			pChildModel = &m_SelfChildModel;
			if(!InitChildInfo(0, pChildModel, this, "SELF"))
				goto Error;
		}
		else
		{
			if(!LoadString(file, myLoadRequest.m_pFilename))
				goto Error;

			myLoadRequest.m_LoadChildFn = pRequest->m_LoadChildFn;
			myLoadRequest.m_pFile = LTNULL;
			myLoadRequest.m_pLoadFnUserData = pRequest->m_pLoadFnUserData;
			myLoadRequest.m_bLoadChildModels = LTFALSE; //  Recursive loading is NOT supported.

			pModel = LTNULL;

			if(pRequest->m_bLoadChildModels)
				childResult = pRequest->m_LoadChildFn(&myLoadRequest, &pModel);
			else
				childResult = LT_NOCHANGE; // (don't load it)

			if(childResult == LT_OK || childResult == LT_NOCHANGE)
			{
				if(!pModel)
					pRequest->m_bAllChildrenLoaded = LTFALSE;

				// Make sure the child model doesn't have any child models.
				if(pModel && pModel->NumChildModels() > 1)
				{
					dRet = LT_INVALIDFILE;
					goto Error;
				}

				pChildModel = LNew(GetAlloc(), ChildInfo);
				if(!pChildModel)
					goto Error;

				ASSERT(i == m_nChildModels);
				m_ChildModels[i] = pChildModel;
				m_nChildModels++;

				if(!InitChildInfo(i, pChildModel, pModel, myLoadRequest.m_pFilename))
					goto Error;
			}
			else
			{
				dRet = childResult;
				goto Error;
			}
		}

		if(!pChildModel->Load(file))
			goto Error;

		pChildModel->m_bTreeValid = LTFALSE;
		if(pChildModel->m_pModel)
		{
			pChildModel->m_bTreeValid = VerifyChildModelTree(pChildModel->m_pModel, pErrNode);
		}
	}

	// Load animations.
	if(!mod_FindChunk(&file, "Animation"))
		goto Error;

	file >> nAnims;
	totalNumAnims = nAnims + CalcNumChildModelAnims(LTFALSE);
	if(!m_Anims.SetSize2(totalNumAnims, GetDefAlloc()))
		goto Error;

	for(i=0; i < nAnims; i++)
	{
		pAnim = LNew_1P(GetAlloc(), ModelAnim, this);
		if(!pAnim)
			goto Error;

		m_Anims[i].m_pAnim = pAnim;
		m_Anims[i].m_pChildInfo = &m_SelfChildModel;

		if(!m_Anims[i].Load(file))
		{
			LDelete(GetAlloc(), pAnim);
			goto Error;
		}
	}

	// Add the anims from child models to our list.
	curOffset = nAnims;
	for(i=0; i < NumChildModels(); i++)
	{
		pChildModel = m_ChildModels[i];

		if(pChildModel->m_pModel && pChildModel->m_pModel != this)
		{
			pChildModel->m_AnimOffset = curOffset;

			for(j=0; j < pChildModel->m_pModel->m_Anims.GetSize(); j++)
			{
				m_Anims[curOffset] = pChildModel->m_pModel->m_Anims[j];
				m_Anims[curOffset].m_pChildInfo = pChildModel;
				curOffset++;
			}
		}
	}

	// Load the animation bindings that exist.
	if(!LoadAnimBindings(pRequest, file, LTTRUE))
		goto Error;

	// Load sockets.
	if(!LoadSockets(file))
		goto Error;

	if(file.ErrorStatus() != LT_OK)
		goto Error;

	if(!PrecalcNodeLists(LTFALSE))
		goto Error;

	ParseCommandString();
	SetNodeParentOffsets();

	return LT_OK;

// Error conditions go here.
Error:
	Term();
	return dRet;
}


LTBOOL Model::LoadHeader(ILTStream &file, ModelAllocations &allocs)
{
	if(!mod_FindChunk(&file, "Header"))
		return LTFALSE;

	file >> m_FileVersion;

	if(m_FileVersion != 9 && m_FileVersion != 10 &&
		m_FileVersion != 11 && m_FileVersion != 12)
	{
		return LTFALSE;
	}

	if(!allocs.Load(file))
		return LTFALSE;

	return LTTRUE;
}


// ------------------------------------------------------------------------
// Reads the header and makes m_BlockAlloc, of the size the header asks
// for, the model's allocator.  Retail bug: a header whose sizes it cannot
// add up returns 0 (LT_OK) (AvP2 0x100223cd).
// ------------------------------------------------------------------------
LTRESULT Model::SetupBlockAllocator(ILTStream &file, LAlloc *pAlloc)
{
	ModelAllocations allocs;
	uint32 blockSize;

	if(!LoadHeader(file, allocs))
		return LT_INVALIDFILE;

	if(!allocs.CalcAllocationSize(blockSize))
		return LTFALSE;

	if(!m_BlockAlloc.Init(pAlloc, blockSize))
		return LT_OUTOFMEMORY;

	m_pAlloc = &m_BlockAlloc;
	m_StringList.SetAlloc(&m_BlockAlloc);
#ifdef _DEBUG
	g_ModelMemory += blockSize;
#endif
	return LT_OK;
}
