// ------------------------------------------------------------------------
// model_save.cpp
// tools
// create binary data from lta.
// talon: the .abc writer of 2000, written from the two LithExport.dll
// images (AvP2 0x10023140..0x100240d0, NOLF 0x1004cc00..0x1004e7e0): the
// chunks model_load reads, file version 12.  The local names give the AvP2
// image's frame slots (cl 8447 /Od orders a scope's locals by a hash of
// their names); the NOLF image gives their order.
// ------------------------------------------------------------------------
#include <windows.h>
#include "stdlith.h"
#include "model.h"
#include "sysstreamsim.h"
#include "modelallocations.h"

// talon: the SDK's ltrotation.h has no stream functions for a rotation;
// simple_dalloc.cpp defines them, out of line.
void LTStream_Write(ILTStream *pStream, LTRotation &quat);

uint32 mod_StartChunk(ILTStream *pStream, const char *pName, uint32 prevChunk);


LTBOOL AnimNode::Save(ILTStream &file)
{
	uint32 i;

	if(m_Children.GetSize() != m_pNode->m_Children.GetSize())
		return LTFALSE;

	for(i=0; i < m_pAnim->m_KeyFrames.GetSize(); i++)
	{
		file.Write(&m_KeyFrames[i], sizeof(NodeKeyFrame));
	}

	for(i=0; i < m_pNode->m_Children.GetSize(); i++)
	{
		if(!m_Children[i]->Save(file))
			return LTFALSE;
	}

	return LTTRUE;
}


LTBOOL ModelAnim::Save(ILTStream &file)
{
	uint32 i;
	AnimKeyFrame *pKeyFrame;

	file.WriteString(m_pName);
	file << m_ModelEditWeightSet;
	file << m_InterpolationMS;

	file.WriteVal(m_KeyFrames.GetSize());
	for(i=0; i < m_KeyFrames.GetSize(); i++)
	{
		pKeyFrame = &m_KeyFrames[i];

		file << pKeyFrame->m_Time;
		file.WriteString(pKeyFrame->m_pString);
	}

	return GetRootNode()->Save(file);
}


LTBOOL ModelNode::Save(ILTStream &file)
{
	uint32 i, j;

	file.WriteString(m_pName);
	file << m_NodeIndex;
	file << m_Flags;

	for(i=0; i < 4; i++)
	{
		for(j=0; j < 4; j++)
		{
			file << m_mGlobalTransform.m[i][j];
		}
	}

	file.WriteVal(m_Children.GetSize());
	for(i=0; i < m_Children; i++)
	{
		if(!m_Children[i]->Save(file))
			return LTFALSE;
	}

	return LTTRUE;
}


LTBOOL AnimInfo::Save(ILTStream &file)
{
	file << m_vDims.x << m_vDims.y << m_vDims.z;

	return m_pAnim ? m_pAnim->Save(file) : LTFALSE;
}


// Starts its own chunk (chunkPos is the previous one's).
LTBOOL Model::SaveAnimBindings(ILTStream &file, uint32 &chunkPos)
{
	uint32 i, j, nParentAnims;
	ChildInfo *pInfo;
	AnimInfo *pAnimInfo;

	chunkPos = mod_StartChunk(&file, "AnimBindings", chunkPos);

	for(i=0; i < NumChildModels(); i++)
	{
		pInfo = GetChildModel(i);

		if(pInfo->m_pModel)
		{
			nParentAnims = pInfo->m_pModel->CalcNumParentAnims();
			file << nParentAnims;

			for(j=0; j < nParentAnims; j++)
			{
				pAnimInfo = &m_Anims[pInfo->m_AnimOffset + j];

				if(pAnimInfo->m_pChildInfo->m_pParentModel != this)
					continue;

				file.WriteString(pAnimInfo->m_pAnim->GetName());
				file << pAnimInfo->m_vDims;
				file << pAnimInfo->m_vTranslation;
			}
		}
		else
		{
			file.WriteVal((uint32)0);
		}
	}

	return LTTRUE;
}


// ------------------------------------------------------------------------
// Ends the previous chunk (writes the new chunk's offset into its "next"
// slot) and starts a new one: its name and a -1 "next" slot.  Returns
// where that slot is.
// ------------------------------------------------------------------------
uint32 mod_StartChunk(ILTStream *pStream, const char *pName, uint32 prevChunk)
{
	uint32 curPos, nextPos;

	if(prevChunk != (uint32)-1)
	{
		curPos = pStream->GetPos();
		pStream->SeekTo(prevChunk);
		*pStream << curPos;
		pStream->SeekTo(curPos);
	}

	pStream->WriteString((char*)pName);
	nextPos = pStream->GetPos();
	pStream->WriteVal((uint32)-1);

	return nextPos;
}


LTBOOL ChildInfo::Save(ILTStream &file)
{
	uint32 i;
	CIRelation rel;

	if(!m_pParentModel)
		return LTFALSE;

	file << m_SaveIndex;

	for(i=0; i < m_pParentModel->NumNodes(); i++)
	{
		if(i < m_Relation.GetSize())
		{
			file << m_Relation[i].m_Pos;
			file << m_Relation[i].m_Rot;
		}
		else
		{
			rel.m_Pos.Init(0.0f, 0.0f, 0.0f);
			rel.m_Rot.Init(0.0f, 0.0f, 0.0f, 1.0f);
			file << rel.m_Pos;
			file << rel.m_Rot;
		}
	}

	return LTTRUE;
}


LTBOOL PieceLOD::Save(ILTStream &file)
{
	ModelVert *pVert;
	uint32 i, j;

	file.WriteVal((uint32)m_Tris);
	for(i=0; i < m_Tris.GetSize(); i++)
	{
		for(j=0; j < 3; j++)
		{
			file << m_Tris[i].m_UVs[j].tu << m_Tris[i].m_UVs[j].tv;
			file << m_Tris[i].m_Indices[j];
		}
	}

	file.WriteVal(m_Verts.GetSize());
	for(i=0; i < m_Verts.GetSize(); i++)
	{
		pVert = &m_Verts[i];

		file.WriteVal(pVert->m_nWeights);
		file.WriteVal(pVert->m_iReplacement);

		for(j=0; j < pVert->m_nWeights; j++)
		{
			file << pVert->m_Weights[j].m_iNode;
			file << pVert->m_Weights[j].m_Vec[0] << pVert->m_Weights[j].m_Vec[1] << pVert->m_Weights[j].m_Vec[2] << pVert->m_Weights[j].m_Vec[3];
		}

		file << pVert->m_Vec.x << pVert->m_Vec.y << pVert->m_Vec.z;
		file << pVert->m_Normal.x << pVert->m_Normal.y << pVert->m_Normal.z;
	}

	return LTTRUE;
}


LTBOOL ModelPiece::Save(ILTStream &file)
{
	uint32 i;

	if(NumLODs() != GetModel()->NumLODs())
		return LTFALSE;

	file.WriteVal((uint16)m_iTexture);
	file << m_SpecularPower;
	file << m_SpecularScale;
	file << m_LODWeight;

	// No old LOD info.
	file.WriteVal((uint16)0);
	file.WriteString(m_Name);

	if(!PieceLOD::Save(file))
		return LTFALSE;

	for(i=0; i < m_LODs.GetSize(); i++)
	{
		if(!m_LODs[i].Save(file))
			return LTFALSE;
	}

	return LTTRUE;
}


LTBOOL WeightSet::Save(ILTStream &file)
{
	uint32 i;

	file.WriteString(m_Name);

	file.WriteVal(m_Weights.GetSize());
	for(i=0; i < m_Weights.GetSize(); i++)
	{
		file << m_Weights[i];
	}

	return LTTRUE;
}


LTBOOL Model::SaveSockets(ILTStream &file)
{
	uint32 i;
	ModelSocket *pSocket;

	file.WriteVal(NumSockets());
	for(i=0; i < NumSockets(); i++)
	{
		pSocket = GetSocket(i);

		file << pSocket->m_iNode;
		file.WriteString(pSocket->m_Name);
		file << pSocket->m_Rot;
		file << pSocket->m_Pos;
	}

	return LTTRUE;
}


LTBOOL Model::SaveWeightSets(ILTStream &file)
{
	uint32 i;

	file.WriteVal(NumWeightSets());
	for(i=0; i < NumWeightSets(); i++)
	{
		if(!GetWeightSet(i)->Save(file))
			return LTFALSE;
	}

	return LTTRUE;
}


// (the name is ours: Save's body)
LTBOOL Model::SaveToStream(ILTStream &file)
{
	uint32 i, lastChunkPos;
	ChildInfo *pChildModel;
	AnimInfo *pAnim;
	ModelAllocations allocs;


	// Our save index changes with each save.  (It is how a model that
	// binds this one as a child model sees that its animation bindings are
	// out of date.)
	// talon: NOLF's assert below is on the function's line + 0xc.
	SetSaveIndex(GetSaveIndex() + 1);
	ASSERT(m_CommandString);

	lastChunkPos = (uint32)-1;
	lastChunkPos = mod_StartChunk(&file, "Header", lastChunkPos);
	file.WriteVal((uint32)12);

	if(!allocs.InitFromModel(this) || !allocs.Save(file))
		return LTFALSE;

	file.WriteString(m_CommandString);
	file << m_GlobalRadius;

	// The LOD distances, after 62 reserved bytes.
	file.WriteVal((uint16)m_LODs.GetSize());
	for(i=0; i < 62; i++)
		file.WriteVal((uint8)0);

	for(i=0; i < m_LODs.GetSize(); i++)
		file << m_LODs[i].m_Dist;

	// Pieces.
	lastChunkPos = mod_StartChunk(&file, "Pieces", lastChunkPos);
	file.WriteVal(CalcNumVertexWeights());
	file.WriteVal(NumPieces());
	for(i=0; i < NumPieces(); i++)
	{
		if(!GetPiece(i)->Save(file))
			return LTFALSE;
	}

	// Nodes.
	lastChunkPos = mod_StartChunk(&file, "Nodes", lastChunkPos);
	if(!GetRootNode()->Save(file))
		return LTFALSE;

	if(!SaveWeightSets(file))
		return LTFALSE;

	// Child models.
	lastChunkPos = mod_StartChunk(&file, "ChildModels", lastChunkPos);
	file.WriteVal(NumChildModels());
	for(i=0; i < NumChildModels(); i++)
	{
		pChildModel = GetChildModel(i);

		// The first is the model itself: it has no file name.
		if(i == 0)
		{
		}
		else
		{
			file.WriteString(pChildModel->m_pFilename);
		}

		if(!pChildModel->Save(file))
			return LTFALSE;
	}

	// Animations.
	lastChunkPos = mod_StartChunk(&file, "Animation", lastChunkPos);
	file.WriteVal(CalcNumParentAnims());
	for(i=0; i < m_Anims.GetSize(); i++)
	{
		pAnim = GetAnimInfo(i);

		if(pAnim->GetAnimOwner() == this)
		{
			if(!pAnim->Save(file))
				return LTFALSE;
		}
	}

	// Sockets and animation bindings.
	lastChunkPos = mod_StartChunk(&file, "Sockets", lastChunkPos);
	if(!SaveSockets(file))
		return LTFALSE;

	if(!SaveAnimBindings(file, lastChunkPos))
		return LTFALSE;

	return file.ErrorStatus() == LT_OK;
}


// 0x432a9a
// Fix for a bug in ModelEdit where it sometimes saves animations in an order
// different from animation bindings.
LTBOOL Model::ForceAnimOrder()
{
	CMoArray<AnimInfo,NoCache> newAnimList;
	uint32 i, iOut;

	if(!newAnimList.SetSize(m_Anims.GetSize()))
		return LTFALSE;

	// Make sure our animations are the first in the list.
	iOut = 0;
	for(i=0; i < m_Anims; i++)
	{
		if(m_Anims[i].IsParentModel())
		{
			newAnimList[iOut] = m_Anims[i];
			iOut++;
		}
	}

	for(i=0; i < m_Anims; i++)
	{
		if(!m_Anims[i].IsParentModel())
		{
			newAnimList[iOut] = m_Anims[i];
			iOut++;
		}
	}

	return m_Anims.CopyArray(newAnimList);
}


// ------------------------------------------------------------------------
// The NOLF image's debug build then saves the model again to memory, loads
// it into a model that counts its allocations, and asserts that the header's
// allocation size is enough (NOLF 0x1004e180).
// ------------------------------------------------------------------------
LTBOOL Model::Save(ILTStream &file)
{
	ModelLoadRequest request;

	ForceAnimOrder();
	if(!SaveToStream(file))
		return LTFALSE;

#ifdef _DEBUG
	ILTStream *pStream;
	LAllocCount allocCount(&g_DefAlloc);
	Model testModel(&allocCount, &g_DefAlloc);
	uint32 testAllocationSize;
	ModelAllocations allocs;

	pStream = streamsim_OpenMemStream(1024*1024);
	if(!pStream || !SaveToStream(*pStream))
	{
		if(pStream)
			pStream->Release();
		return LTFALSE;
	}

	pStream->SeekTo(0);
	request.m_pFile = pStream;
	request.m_bLoadChildModels = LTFALSE;
	if(testModel.Load(&request) != LT_OK)
	{
		pStream->Release();
		return LTFALSE;
	}

	pStream->Release();

	// The model that was loaded from the copy counted each allocation.
	// The header's counts of this model give the size of the block that the
	// engine allocates for it.  If the loaded model used more memory than
	// that, the counts (or the sizes CalcAllocationSize gives to them) are
	// wrong, and the engine's block would be too small.
	// talon: the NOLF image's asserts are on the function's lines + 0x2a,
	// + 0x2b and + 0x2c (0x1004e334); these comment lines keep that
	// distance from the function's first line.
	//
	ASSERT(allocs.InitFromModel(this));
	ASSERT(allocs.CalcAllocationSize(testAllocationSize));
	ASSERT(allocCount.m_TotalMemoryAllocated <= testAllocationSize);
#endif

	return LTTRUE;
}


// 0x432be4 (the name is ours)
// Copies pSrc into this model by saving it to memory and loading it back.
LTBOOL Model::CopyModel(Model *pSrc)
{
	LTBOOL bRet;
	ModelLoadRequest request;

	bRet = LTFALSE;
	request.m_pFile = streamsim_OpenMemStream(0xFFFF);
	if(request.m_pFile)
	{
		if(pSrc->Save(*request.m_pFile))
		{
			request.m_pFile->SeekTo(0);
			if(Load(&request) == LT_OK)
				bRet = LTTRUE;
		}

		request.m_pFile->Release();
	}

	return bRet;
}


// 0x432c40 (the name is ours)
// Copies pSrc into this animation the same way.
LTBOOL ModelAnim::CopyAnim(ModelAnim *pSrc)
{
	ILTStream *pStream;
	LTBOOL bRet;

	bRet = LTFALSE;
	pStream = streamsim_OpenMemStream(0xFFFF);
	if(pStream)
	{
		if(pSrc->Save(*pStream))
		{
			pStream->SeekTo(0);
			if(Load(*pStream))
				bRet = LTTRUE;
		}

		pStream->Release();
	}

	return bRet;
}
