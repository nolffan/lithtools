// convmodel_soft.cpp -- reads a Softimage|3D scene through SAA.dll and
// builds a Model from it: geometry, texture coordinates, the node tree,
// animation keys and envelope weights.
//
// talon: NOLF's debug image 0x1000c1b0..0x10011910 (its templates after
// it), AvP2's 0x10004060..0x10007d40 (progress/LithExport-nolf_map.md).
// The lines of the SAA_CHECK and BOOL_CHECK calls and of the asserts are
// the images' __LINE__s: AvP2 pushes them as constants, NOLF adds their
// distance from the function's opening brace to its /ZI line variable.
// Each function must stay on its lines: its opening brace is on the line
// that the comment above it gives (the blank lines before a function
// keep it there).

#include "convmodel_soft.h"
#include "exportutils.h"


// NOLF 0x1000c1b0, AvP2 0x10004060.
int CheckSAAResult(int result, const char *pExpr, int line)
{
	if(result && g_bDebugMode)
		SE_MessageBox(0, "DEBUG: '%s' returned %d (line %d).", pExpr, result, line);

	return result;
}


// NOLF 0x1000c220, AvP2 0x10004092.
int CheckBoolResult(int result, const char *pExpr, int line)
{
	if(!result && g_bDebugMode)
		SE_MessageBox(0, "DEBUG: '%s' returned %d (line %d).", pExpr, result, line);

	return result;
}


// NOLF 0x1000c290, AvP2 0x100040c4. The brace: line 40.
BOOL GetCusvalString(SAA_CustomValueList cusvals, const char *pName, ExportString *pStr)
{
	char *pTempStr;
	int nStrLen;
	SI_Error err;

	err = SAA_CHECK(SAA_cusvalGetStringLength (cusvals, pName, &nStrLen));
	if(err)
		return FALSE;

	nStrLen++;
	pTempStr = new char[nStrLen];
	if(!pTempStr)
		return FALSE;

	memset(pTempStr, 0, nStrLen);
	SAA_CHECK(SAA_cusvalGetStringValue (cusvals, pName, nStrLen, pTempStr));
	*pStr = pTempStr;
	delete [] pTempStr;

	return TRUE;
}


// NOLF 0x1000c3e0, AvP2 0x10004189.
EnvVert* Envelope::FindVert(DWORD iVert)
{
	DWORD i;

	for(i=0; i < m_Weights.GetSize(); i++)
	{
		if(m_Weights[i].m_iVert == iVert)
			return &m_Weights[i];
	}

	return NULL;
}


// NOLF 0x1000c480, AvP2 0x100041e5.
void SoftNode::ChangeVertexReferences(PieceLOD *pPiece, uint32 iFrom, uint32 iTo)
{
	DWORD i, iWeight;
	Envelope *pEnv;
	EnvVert *pWeight;

	for(i=0; i < m_Envelopes.GetSize(); i++)
	{
		pEnv = m_Envelopes[i];
		if(((ModelPiece*)pPiece)->GetModel()->m_Pieces[pEnv->m_iPiece] != pPiece)
			continue;

		for(iWeight=0; iWeight < pEnv->m_Weights.GetSize(); iWeight++)
		{
			pWeight = &pEnv->m_Weights[iWeight];
			if(pWeight->m_iVert == iFrom)
				pWeight->m_iVert = iTo;

			if(pWeight->m_iVert > iFrom)
				pWeight->m_iVert--;
		}
	}
}


// NOLF 0x1000c5c0, AvP2 0x100042b9.
void SoftNode::SetupKeyframe(AnimNode *pAnimNode, LTMatrix mParent, DWORD iKeyframe)
{
	LTMatrix mGlobal, mInverse, mLocal;
	DWORD i;

	pAnimNode->m_KeyFrames[iKeyframe].ConvertToMatrix(mGlobal);
	Mat_InverseTransformation(&mParent, &mInverse);
	MatMul(&mLocal, &mInverse, &mGlobal);
	pAnimNode->m_KeyFrames[iKeyframe].ConvertFromMatrix(mLocal);

	for(i=0; i < pAnimNode->NumChildren(); i++)
	{
		GetChild(i)->SetupKeyframe(pAnimNode->GetChild(i), mGlobal, iKeyframe);
	}
}


// NOLF 0x1000c710, AvP2 0x1000438d.
void SoftNode::AddToList(CMoArray<SoftNode*> &list)
{
	DWORD i;

	list.Append(this);
	for(i=0; i < m_Children.GetSize(); i++)
	{
		GetChild(i)->AddToList(list);
	}
}


// NOLF 0x1000c7b0, AvP2 0x100043e9.
BOOL SoftNode::FindCtrlVertex(SAA_SubElem *pVert, DWORD *pIndex)
{
	DWORD i;

	for(i=0; i < m_CtrlVertices.GetSize(); i++)
	{
		if(memcmp(&m_CtrlVertices[i], pVert, sizeof(SAA_SubElem)) == 0)
		{
			*pIndex = i;
			return TRUE;
		}
	}

	return FALSE;
}


// NOLF 0x1000c860, AvP2 0x10004455.
BOOL ConvModel_Soft::ConvertScene(SAA_Scene *pScene, BOOL bAnimOnly, char *pAnimName)
{
	int startFrame;
	CMoArray<SAA_Elem> elements;
	int nElements;


	m_pScene = pScene;

	startFrame = 0;
	SAA_sceneGetPlayCtrlStartFrame(m_pScene, &startFrame);
	SAA_sceneSetPlayCtrlCurrentFrame(m_pScene, startFrame);

	if(SAA_sceneGetNbModels(m_pScene, &nElements) != SI_SUCCESS ||
		!elements.SetSize(nElements) ||
		SAA_sceneGetModels(m_pScene, nElements, elements.GetArray()) != SI_SUCCESS)
	{
		SE_MessageBox(0, "Unable to get elements in scene.");
		goto Error;
	}

	if(nElements == 0)
	{
		SE_MessageBox(0, "No models found in the scene.");
		goto Error;
	}

	SE_StatusBar(1, "Reading geometry...");
	if(!LoadNodes(elements))
		goto Error;

	SE_StatusBar(1, "Getting vertex weights...");
	if(!bAnimOnly && !GetVertexWeights())
		goto Error;

	SE_StatusBar(1, "Reading animation...");
	if(!ReadAnimation(pAnimName))
		goto Error;

	PrecalcNodeLists(TRUE);
	SetupGlobalTransforms(TRUE);
	ApplyNodeScales();
	ResetNodeScales();
	FlipAxisZ();

	if(!bAnimOnly && !SetupEnvelopeVerts())
		goto Error;

	MarkRemoveableNodes(GetRootSoftNode());

	SE_StatusBar(1, "Converting data...", 1);
	if(!ProcessModel(!bAnimOnly, TRUE))
	{
		SE_MessageBox(0, "Error converting model geometry.");
		goto Error;
	}

	return TRUE;

Error:;
	return FALSE;
}


// NOLF 0x1000cb80, AvP2 0x10004680.
BOOL ConvModel_Soft::AllocateNodes(CMoArray<ModelNode*, NoCache> &nodes, DWORD nNodes)
{
	DWORD i;

	if(!nodes.SetSizeInit2(nNodes, NULL))
		return FALSE;

	for(i=0; i < nNodes; i++)
	{
		nodes[i] = new SoftNode(this);
		if(!nodes[i])
		{
			DeleteAndClearArray(nodes);
			return FALSE;
		}
	}

	return TRUE;
}


// NOLF 0x1000ccd0, AvP2 0x10004764.
DWORD ConvModel_Soft::FindClosestVertex(SAA_DVector *pPos, CMoArray<SAA_DVector> &positions)
{
	DWORD i, iClosest;
	double closestDist, distSqr;
	double delta[3];

	iClosest = 0;
	closestDist = 1000000.0;
	for(i=0; i < positions.GetSize(); i++)
	{
		delta[0] = pPos->x - positions[i].x;
		delta[1] = pPos->y - positions[i].y;
		delta[2] = pPos->z - positions[i].z;
		distSqr = delta[0]*delta[0] + delta[1]*delta[1] + delta[2]*delta[2];
		if(distSqr < closestDist)
		{
			iClosest = i;
			closestDist = distSqr;
		}
	}

	return iClosest;
}













































// NOLF 0x1000ce00, AvP2 0x10004833. The brace: line 311.
BOOL ConvModel_Soft::LoadGeometry(SoftNode *pNode)
{
	CMoArray<SAA_SubElem> polies;
	CMoArray<SAA_SubElem> verts;
	CMoArray<int> vertIndices;
	int nPolies;
	int nVertices;
	float uRatio, vRatio, uStart, vStart;
	CMoArray<float> uCoords;
	CMoArray<float> vCoords;
	int uCropMin, uCropMax, vCropMin, vCropMax;
	int nWidth, nHeight;
	DWORD i, j;
	SAA_Elem modelTexture;
	SI_Error err;
	CMoArray<SAA_DVector> vertexPositions;
	int nActualVertices;
	CMoArray<SAA_DVector> actualVertexPositions;
	DWORD iVert;
	ModelPiece *pPiece;


	pPiece = GetPiece(pNode->m_iPiece);


	// Get the triangles, their vertices and the vertex positions.
	if(SAA_CHECK(SAA_modelGetNbTriangles(m_pScene, &pNode->m_Elem, SAA_GEOM_DEFORMED, 0, &nPolies)) ||
		!BOOL_CHECK(polies.SetSize(nPolies)) ||
		SAA_CHECK(SAA_modelGetTriangles(m_pScene, &pNode->m_Elem, SAA_GEOM_DEFORMED, 0, nPolies, polies.GetArray())) ||

		!BOOL_CHECK(verts.SetSize(nPolies * 3)) ||
		SAA_CHECK(SAA_triangleGetCtrlVertices(m_pScene, &pNode->m_Elem, SAA_GEOM_DEFORMED, 0, nPolies, polies.GetArray(), verts.GetArray())) ||

		!BOOL_CHECK(vertIndices.SetSize(nPolies * 3)) ||
		SAA_CHECK(SAA_ctrlVertexGetIndices(m_pScene, &pNode->m_Elem, nPolies * 3, verts.GetArray(), vertIndices.GetArray())) ||

		!BOOL_CHECK(uCoords.SetSize(nPolies * 3)) ||
		!BOOL_CHECK(vCoords.SetSize(nPolies * 3)) ||

		SAA_CHECK(SAA_modelGetNbTriVertices(m_pScene, &pNode->m_Elem, &nVertices)) ||
		!BOOL_CHECK(vertexPositions.SetSize(nVertices)) ||
		SAA_CHECK(SAA_modelGetTriVertices(m_pScene, &pNode->m_Elem, nVertices, vertexPositions.GetArray())) ||


		SAA_CHECK(SAA_modelGetNbVertices(m_pScene, &pNode->m_Elem, &nActualVertices)) ||
		!BOOL_CHECK(actualVertexPositions.SetSize(nActualVertices)) ||
		SAA_CHECK(SAA_modelGetVertices(m_pScene, &pNode->m_Elem, SAA_GEOM_DEFORMED, 0, nActualVertices, actualVertexPositions.GetArray())) ||

		!BOOL_CHECK(pNode->m_CtrlVertices.SetSize(nActualVertices)) ||
		SAA_CHECK(SAA_modelGetCtrlVertices(m_pScene, &pNode->m_Elem, SAA_GEOM_ORIGINAL, 0, nActualVertices, pNode->m_CtrlVertices.GetArray())))
	{
		SE_MessageBox(0, "Node %s: unable to get geometry.", pNode->GetName());
		return FALSE;
	}




	if(!BOOL_CHECK(pPiece->m_Tris.SetSize(nPolies)) ||
		!BOOL_CHECK(pPiece->m_Verts.SetSize(nActualVertices)))
	{
		SE_OutOfMemory();
		return FALSE;
	}






	// Each triangle vertex is the nearest of the model's vertices.
	for(i=0; i < pPiece->m_Tris.GetSize(); i++)
	{
		for(j=0; j < 3; j++)
		{
			iVert = vertIndices[i*3+j];
			if(iVert >= vertexPositions.GetSize())
			{
				SE_MessageBox(0, "Invalid vertex index (%d) on node %s.", iVert, pNode->GetName());
				return FALSE;
			}

			pPiece->m_Tris[i].m_Indices[2-j] = (unsigned short)FindClosestVertex(&vertexPositions[iVert], actualVertexPositions);
		}
	}

	ASSERT(pPiece->m_Verts.GetSize() == (DWORD)nActualVertices);
	for(i=0; i < pPiece->NumVerts(); i++)
	{
		pPiece->m_Verts[i].m_Vec.x = (float)actualVertexPositions[i].x;
		pPiece->m_Verts[i].m_Vec.y = (float)actualVertexPositions[i].y;
		pPiece->m_Verts[i].m_Vec.z = (float)actualVertexPositions[i].z;
	}




	// The texture coordinates, in the texture's crop rectangle.
	err = SAA_modelRelationGetT2DGlbElements(m_pScene, &pNode->m_Elem, 1, &modelTexture);
	if(err == SI_SUCCESS)
	{
		if(SAA_CHECK(SAA_triCtrlVertexGetGlobalUVTxtCoords(m_pScene, &pNode->m_Elem, nPolies * 3, verts.GetArray(), 1, &modelTexture, uCoords.GetArray(), vCoords.GetArray())) ||
			SAA_CHECK(SAA_texture2DGetCropMin(m_pScene, &modelTexture, &uCropMin, &vCropMin)) ||
			SAA_CHECK(SAA_texture2DGetCropMax(m_pScene, &modelTexture, &uCropMax, &vCropMax)))
		{
			SE_MessageBox(0, "Node %s: unable to get global texture coordinates.", pNode->GetName());
			return FALSE;
		}



		if(SAA_CHECK(SAA_texture2DSetCropMax(m_pScene, &modelTexture, 32767, 32767)) ||
			SAA_CHECK(SAA_texture2DGetCropMax(m_pScene, &modelTexture, &nWidth, &nHeight)) ||
			SAA_CHECK(SAA_texture2DSetCropMax(m_pScene, &modelTexture, uCropMax, vCropMax)))
		{
			SE_MessageBox(0, "Node %s: unable to get texture width and height.", pNode->GetName());
			return FALSE;
		}

		nWidth++;
		nHeight++;
		ASSERT(nHeight && nWidth);
		uRatio = (float)(uCropMax - uCropMin) / nWidth;
		vRatio = (float)(vCropMax - vCropMin) / nHeight;
		uStart = (float)uCropMin / nWidth;
		vStart = (float)vCropMin / nHeight;
	}
	else
	{
		uRatio = vRatio = 1.0f;
		uStart = vStart = 0.0f;
	}

	for(i=0; i < pPiece->m_Tris.GetSize(); i++)
	{
		for(j=0; j < 3; j++)
		{
			pPiece->m_Tris[i].m_UVs[2-j].tu = uRatio * uCoords[i*3+j] + uStart;
			pPiece->m_Tris[i].m_UVs[2-j].tv = vRatio * vCoords[i*3+j] + vStart;
		}
	}

	return TRUE;
}



// ------------------------------------------------------------------------
// talon: the second half of the module (sx-conv2's): the node tree, the
// animation and the envelopes, NOLF 0x1000e0d0..0x10011863 (AvP2
// 0x100055a8..0x10007aa1), in the image's order.
//
// AvP2's release build pushes __LINE__ as a constant (NDEBUG has no
// asserts, but SAA_CHECK and BOOL_CHECK print the line), so each function
// is on the line the image gives: LoadNode's SAA_modelGetType check is
// line 477. The #line below holds the lines of this half fixed, whatever
// the length of the first half.
// ------------------------------------------------------------------------
#line 455
// ------------------------------------------------------------------------
// LoadNode (NOLF 0x1000e0d0, AvP2 0x100055a8)
// Reads the node pElem into pNode: its type, name and scale, the geometry
// of a mesh into a new piece, then its children (recursively).
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::LoadNode(SAA_Elem *pElem, SoftNode *pNode, DWORD level)
{
	char tempName[512];
	CMoArray<SAA_Elem> childElements;
	int nChildren;
	DWORD i;
	char *pTexToken;
	ModelPiece *pPiece;
	char szTex[2];


	// Copy the element.
	pNode->m_Elem = *pElem;

	// Get its envelope and model types.
	SAA_envelopeGetType(m_pScene, &pNode->m_Elem, &pNode->m_EnvType);

	if(SAA_CHECK(SAA_modelGetType(m_pScene, pElem, &pNode->m_ModelType)))
	{
		SE_MessageBox(0, "SAA_modelGetType failed.");
		return FALSE;
	}

	// Get its name.
	SAA_CHECK(SAA_elementGetName(m_pScene, pElem, sizeof(tempName)-1, tempName));
	pNode->SetName(tempName);
	pNode->m_Flags = 0;

	// Meshes get a piece.
	if(pNode->m_ModelType == SAA_MSMSH || pNode->m_ModelType == SAA_MFACE)
	{
		pNode->m_iPiece = m_Pieces.GetSize();

		pPiece = new ModelPiece(this);
		m_Pieces.Append(pPiece);
		pPiece->SetName(pNode->GetName());

		// A _zTex<n> token sets the texture.
		pTexToken = model_FindExporterToken(pPiece->GetName(), "Tex");
		if(pTexToken)
		{
			szTex[0] = pTexToken[3];
			szTex[1] = 0;
			pPiece->m_iTexture = atoi(szTex);
#ifdef LITHEXPORT_NOLF
			// talon: NOLF's build allows texture 0 or 1 (0x1000e340)...
			pPiece->m_iTexture = LTMIN(pPiece->m_iTexture, 1);
#else
			// ...and AvP2's, a month older, 0..3 (0x10005803).
			pPiece->m_iTexture = LTMIN(pPiece->m_iTexture, 3);
#endif
		}

		if(!LoadGeometry(pNode))
			return FALSE;
	}

	SAA_modelGetScaling(m_pScene, &pNode->m_Elem, SAA_COORDSYS_LOCAL,
		&pNode->m_Scale.x, &pNode->m_Scale.y, &pNode->m_Scale.z);

	// Print the tree into the log.
	for(i=0; i < level*2; i++)
		SE_DebugPrint(" ");

	SE_DebugPrint("- %s, mode: %s, type: %s, piece: %d\n",
		pNode->GetName(),
		(pNode->m_Flags & MNODE_REMOVABLE) ? "MNODE_REMOVEABLE" : "",
		pNode->m_ModelType == SAA_MNILL ? "SAA_MNILL" :
		pNode->m_ModelType == SAA_MPTCH ? "SAA_MPTCH" :
		pNode->m_ModelType == SAA_MFACE ? "SAA_MFACE" :
		pNode->m_ModelType == SAA_MSMSH ? "SAA_MSMSH" :
		pNode->m_ModelType == SAA_MJNT ? "SAA_MJNT" :
		pNode->m_ModelType == SAA_MSPLN ? "SAA_MSPLN" :
		pNode->m_ModelType == SAA_MMETA ? "SAA_MMETA" :
		pNode->m_ModelType == SAA_MBALL ? "SAA_MBALL" :
		pNode->m_ModelType == SAA_MNCRV ? "SAA_MNCRV" :
		pNode->m_ModelType == SAA_MNSRF ? "SAA_MNSRF" : "UNKNOWN",
		pNode->m_iPiece);

	if(pNode->m_iPiece != (DWORD)-1)
	{
		pPiece = GetPiece(pNode->m_iPiece);
		SE_DebugPrint("- Piece: tris: %d, verts: %d\n", pPiece->m_Tris.GetSize(), pPiece->m_Verts.GetSize());
	}

	// The children.
	if(SAA_CHECK(SAA_modelGetNbChildren (m_pScene, pElem, &nChildren)))
	{
		SE_MessageBox(0, "SAA_modelGetNbChildren failed on node %s.", pNode->GetName());
		return FALSE;
	}

	if(nChildren != 0)
	{
		// Make the child nodes and get their elements.
		if(!AllocateNodes(pNode->m_Children, nChildren) ||
			!BOOL_CHECK(childElements.SetSize(nChildren)) ||
			SAA_CHECK(SAA_modelGetChildren(m_pScene, pElem, nChildren, childElements.GetArray())))
		{
			SE_MessageBox(0, "Unable to get children for node %s.", pNode->GetName());
			return FALSE;
		}

		for(i=0; i < pNode->m_Children.GetSize(); i++)
		{
			if(!LoadNode(&childElements[i], pNode->GetChild(i), level+1))
				return FALSE;
		}
	}

	return TRUE;
}


// ------------------------------------------------------------------------
// LoadNodes (NOLF 0x1000ea70, AvP2 0x10005c9f)
// Finds the scene's top-level model and reads the tree from it.
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::LoadNodes(CMoArray<SAA_Elem> &elements)
{
	DWORD i;
	int nLevel;
	SI_Error status;
	SAA_Elem *pTop;


	// The top-level model is the one at level 0.
	pTop = NULL;
	for(i=0; i < elements; i++)
	{
		// talon: -1, so that a failed call does not look like level 0.
		nLevel = -1;
		status = SAA_CHECK(SAA_elementGetHierarchyLevel (m_pScene, &elements[i], &nLevel));
		if(status)
		{
			SE_MessageBox(0, "SAA_elementGetHeirarchyLevel returned %d.", status);
			return FALSE;
		}

		if(nLevel == 0)
		{
			pTop = &elements[i];
			break;
		}
	}

	if(!pTop)
	{
		SE_MessageBox(0, "Couldn't find top-level node.");
		return FALSE;
	}

	BOOL bRet = LoadNode(pTop, GetRootSoftNode(), 0);
	return bRet;
}



// ------------------------------------------------------------------------
// FindKeyFrames (NOLF 0x1000ebd0, AvP2 0x10005d84)
// Marks in keyFrames each frame (from startFrame) where one of pNode's
// rotation, translation or shape fcurves, or its children's, has a key.
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::FindKeyFrames(SoftNode *pNode, CMoArray<BOOL> &keyFrames, int startFrame, int endFrame)
{
	SI_Error status;
	SAA_Elem fcurves[7];
	SAA_Boolean bValid;
	int i, j;
	int nKeys;
	int iFrameNum;
	CMoArray<SAA_SubElem> keys;
	CMoArray<float> keyTimes;


	memset(fcurves, 0, sizeof(fcurves));
	status = SAA_modelFcurveGetRotation(m_pScene, &pNode->m_Elem, &fcurves[0], &fcurves[1], &fcurves[2]);
	status = SAA_modelFcurveGetTranslation(m_pScene, &pNode->m_Elem, &fcurves[3], &fcurves[4], &fcurves[5]);
	status = SAA_modelFcurveGetShapeInterpolation(m_pScene, &pNode->m_Elem, &fcurves[6]);

	for(i=0; i < 7; i++)
	{
		bValid = FALSE;
		SAA_elementIsValid(m_pScene, &fcurves[i], &bValid);
		if(!bValid)
			continue;

		nKeys = 0;
		SAA_fcurveGetNbKeys(m_pScene, &fcurves[i], &nKeys);
		if(nKeys != 0)
		{
			if(!keys.SetSize(nKeys) || !keyTimes.SetSize(nKeys))
			{
				SE_OutOfMemory();
				return FALSE;
			}

			SAA_fcurveGetKeys(m_pScene, &fcurves[i], nKeys, keys.GetArray());
			SAA_fcurveKeyGetTime(m_pScene, &fcurves[i], nKeys, keys.GetArray(), keyTimes.GetArray());

			for(j=0; j < nKeys; j++)
			{
				iFrameNum = 0;
				SAA_seconds2Frame(m_pScene, keyTimes[j], &iFrameNum);

				if(iFrameNum < startFrame)
					iFrameNum = startFrame;

				if(iFrameNum > endFrame)
					iFrameNum = endFrame;

				keyFrames[iFrameNum - startFrame] = TRUE;
			}
		}
	}

	for(i=0; i < (int)pNode->m_Children.GetSize(); i++)
	{
		if(!FindKeyFrames(pNode->GetChild(i), keyFrames, startFrame, endFrame))
			return FALSE;
	}

	return TRUE;
}


// talon: AvP2 pushes __LINE__ as a constant: the next function starts on
// the line the image gives.
#line 695
// ------------------------------------------------------------------------
// SetupAnimNodes (NOLF 0x1000f140, AvP2 0x10006187)
// Ties the anim node tree to the node tree and sizes the keyframes.
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::SetupAnimNodes(AnimNode *pAnimNode, SoftNode *pNode, DWORD nKeyframes)
{
	DWORD i;


	pAnimNode->m_pNode = pNode;

	// Each node has one anim node for each animation.
	if(!BOOL_CHECK(pNode->m_AnimNodes.Append(pAnimNode)) ||
		!BOOL_CHECK(pAnimNode->m_KeyFrames.SetSize(nKeyframes)))
	{
		SE_OutOfMemory();
		return FALSE;
	}

	for(i=0; i < nKeyframes; i++)
	{
		pAnimNode->m_KeyFrames[i].m_Translation.Init(0.0f, 0.0f, 0.0f);
		pAnimNode->m_KeyFrames[i].m_Quaternion.Init(0.0f, 0.0f, 0.0f, 1.0f);
	}

	// Make its children.
	if(!AllocateAnimNodes(pAnimNode->m_Children, pNode->m_Children.GetSize(), pAnimNode->GetAnim(), pAnimNode))
	{
		SE_OutOfMemory();
		return FALSE;
	}

	for(i=0; i < pNode->m_Children.GetSize(); i++)
	{
		if(!SetupAnimNodes(pAnimNode->GetChild(i), pNode->GetChild(i), nKeyframes))
			return FALSE;
	}

	return TRUE;
}


// ------------------------------------------------------------------------
// ReadTransforms (NOLF 0x1000f350, AvP2 0x100062e8)
// Reads the current frame's local rotation and translation of pNode and
// its children into keyframe iKeyframe of their anim nodes.
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::ReadTransforms(AnimNode *pAnimNode, SoftNode *pNode, DWORD iKeyframe)
{
	SAA_Vector rot;
	SAA_Matrix mat;
	NodeKeyFrame *pKey;
	CMoArray<SAA_SubElem> polies;
	CMoArray<SAA_DVector> positions;
	LTMatrix mRotation;
	DWORD i, j;


	pKey = &pAnimNode->m_KeyFrames[iKeyframe];

	SAA_modelGetRotation(m_pScene, &pNode->m_Elem, SAA_COORDSYS_LOCAL, &rot.x, &rot.y, &rot.z);
	SAA_modelGetTranslation(m_pScene, &pNode->m_Elem, SAA_COORDSYS_LOCAL,
		&pKey->m_Translation.x, &pKey->m_Translation.y, &pKey->m_Translation.z);

	// Softimage's matrix is the transpose of ours.
	SAA_matrixCreateXYZRotation(&rot, mat);
	for(i=0; i < 4; i++)
	{
		for(j=0; j < 4; j++)
		{
			mRotation.m[i][j] = mat[j][i];
		}
	}

	pAnimNode->m_KeyFrames[iKeyframe].m_Quaternion.ConvertFromMatrix(mRotation);

	for(i=0; i < pAnimNode->m_Children.GetSize(); i++)
	{
		if(!ReadTransforms(pAnimNode->GetChild(i), pNode->GetChild(i), iKeyframe))
			return FALSE;
	}

	return TRUE;
}


// ------------------------------------------------------------------------
// ReadAnimation (NOLF 0x1000f660, AvP2 0x10006541)
// Makes an animation called pAnimName with a keyframe at each frame of
// the scene's play range where an fcurve has a key, and reads the nodes'
// transforms at each of them.
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::ReadAnimation(char *pAnimName)
{
	ModelAnim *pAnim;
	int nStartFrame, nEndFrame;
	int nFrames;
	CMoArray<BOOL> keyFrames;
	DWORD nAnimKeys;
	DWORD iCurKeyframe;
	DWORD i;
	float time;


	pAnim = new ModelAnim(this);
	if(!pAnim || !AddAnimToSelf(pAnim))
	{
		if(pAnim)
			delete pAnim;

		SE_OutOfMemory();
		return FALSE;
	}

	pAnim->SetName(pAnimName);
	pAnim->SetRootNode(new AnimNode(pAnim, NULL));

	// The frames to look at.
	nStartFrame = nEndFrame = 0;
	SAA_sceneGetPlayCtrlStartFrame(m_pScene, &nStartFrame);
	SAA_sceneGetPlayCtrlEndFrame(m_pScene, &nEndFrame);
	nFrames = nEndFrame - nStartFrame + 1;

	if(!keyFrames.SetSize(nFrames))
	{
		SE_OutOfMemory();
		return FALSE;
	}

	memset(keyFrames.GetArray(), 0, keyFrames.GetSize() * sizeof(BOOL));
	FindKeyFrames(GetRootSoftNode(), keyFrames, nStartFrame, nEndFrame);

	// There is always at least one keyframe.
	nAnimKeys = 0;
	for(i=0; i < keyFrames; i++)
	{
		if(keyFrames[i])
			nAnimKeys++;
	}

	if(nAnimKeys == 0)
	{
		nAnimKeys = 1;
		keyFrames[0] = TRUE;
	}

	if(!pAnim->m_KeyFrames.SetSize(nAnimKeys))
	{
		SE_OutOfMemory();
		return FALSE;
	}

	if(!SetupAnimNodes(pAnim->GetRootNode(), GetRootSoftNode(), nAnimKeys))
		return FALSE;

	// Read the transforms at each keyframe.
	iCurKeyframe = 0;
	for(i=0; i < keyFrames; i++)
	{
		if(!keyFrames[i])
			continue;

		time = 0.0f;
		SAA_frame2Seconds(m_pScene, i + nStartFrame, &time);
		pAnim->m_KeyFrames[iCurKeyframe].m_Time = (uint32)(time * 1000.0f);

		SAA_sceneSetPlayCtrlCurrentFrame(m_pScene, i + nStartFrame);
		if(!ReadTransforms(pAnim->GetRootNode(), GetRootSoftNode(), iCurKeyframe))
			return FALSE;

		iCurKeyframe++;
	}

	return TRUE;
}


// talon: AvP2 pushes __LINE__ as a constant: the next function starts on
// the line the image gives.
#line 889
// ------------------------------------------------------------------------
// GetEnvelopes (NOLF 0x1000fb90, AvP2 0x10006907)
// For each skeleton node that envelopes pNode's mesh, reads the weights
// of the mesh's vertices into a new Envelope of the skeleton node. Then
// does the same for pNode's children.
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::GetEnvelopes(SoftNode *pNode)
{
	CMoArray<SoftNode*> skelNodes;
	CMoArray<SAA_SubElem> skelVerts;
	CMoArray<SAA_SubElem> verts;
	DWORD i, j;
	SI_Error err;
	SoftNode *pSkel;
	CMoArray<float> weights;
	int nVertices;
	CMoArray<SoftNode*> nodes;
	Envelope *pEnv;
	EnvVert weight;
	float fMinWeight = 0.05f;


	// Only a mesh with a global flexible envelope has weights (the other
	// envelope types are not exported).
	if(pNode->m_iPiece != (DWORD)-1 && pNode->m_EnvType == SAA_ENVTYPE_FLXGLB)
	{
		// Try each node of the tree as a skeleton: the call fails, or
		// gives no vertices, for a node that does not envelope this
		// mesh.
		nodes.Term();
		GetRootSoftNode()->AddToList(nodes);

		for(i=0; i < nodes; i++)
		{
			pSkel = nodes[i];

			// Get the vertices and their weights.
			if(SAA_envelopeGetNbCtrlVertices(m_pScene, &pSkel->m_Elem, 1, &pNode->m_Elem, &nVertices) != SI_SUCCESS ||
				nVertices == 0 ||
				!BOOL_CHECK(verts.SetSize(nVertices)) ||
				!BOOL_CHECK(weights.SetSize(nVertices)) ||
				SAA_CHECK(SAA_envelopeGetCtrlVertices(m_pScene, &pSkel->m_Elem, 1, &pNode->m_Elem, &nVertices, verts.GetArray())))
			{
				continue;
			}

			// The weights are for the skeleton's anim nodes.
			assert(pNode->m_AnimNodes.GetSize() == pSkel->m_AnimNodes.GetSize());

			err = SAA_ctrlVertexGetEnvelopeWeights(m_pScene, &pSkel->m_Elem, &pNode->m_Elem, nVertices, verts.GetArray(), weights.GetArray());
			if(err == SI_SUCCESS)
			{
				pEnv = new Envelope;
				if(!pEnv)
				{
					SE_OutOfMemory();
					return FALSE;
				}

				pEnv->m_iPiece = pNode->m_iPiece;

				// Keep the vertices it weights more than a little.
				for(j=0; j < weights.GetSize(); j++)
				{
					if(pNode->FindCtrlVertex(&verts[j], &weight.m_iVert))
					{
						weight.m_Weight = weights[j] / 100.0f;
						if(weight.m_Weight > fMinWeight)
						{
							if(!pEnv->m_Weights.Append(weight))
							{
								SE_OutOfMemory();
								return FALSE;
							}
						}
					}
					else
					{
						SE_MessageBox(0, "Unable to match envelope vertex on node %s.", pNode->GetName());
					}
				}

				if(pEnv->m_Weights.GetSize() > 0)
				{
					if(!pSkel->m_Envelopes.Append(pEnv))
					{
						SE_OutOfMemory();
						return FALSE;
					}

					SE_DebugPrint("Envelope %s bound to %s.\n", pNode->GetName(), pSkel->GetName());
				}
				else
				{
					delete pEnv;
				}
			}
		}
	}

	for(i=0; i < pNode->m_Children.GetSize(); i++)
	{
		if(!GetEnvelopes(pNode->GetChild(i)))
			return FALSE;
	}

	return TRUE;
}


// ------------------------------------------------------------------------
// IsPieceEnveloped (NOLF 0x10010510, AvP2 0x10006f81)
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::IsPieceEnveloped(DWORD iPiece)
{
	DWORD i, j;
	SoftNode *pNode;
	Envelope *pEnv;


	for(i=0; i < NumNodes(); i++)
	{
		pNode = GetSoftNode(i);
		for(j=0; j < pNode->NumEnvelopes(); j++)
		{
			pEnv = pNode->GetEnvelope(j);
			if(pEnv->m_iPiece == iPiece)
				return TRUE;
		}
	}

	return FALSE;
}

// ------------------------------------------------------------------------
// SetDefaultEnvelopes (NOLF 0x100105e0, AvP2 0x10006f81)
// Weights each piece that no envelope covers 100% to its own node.
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::SetDefaultEnvelopes()
{
	DWORD i, j;
	ModelPiece *pPiece;
	SoftNode *pNode;
	Envelope *pEnv;


	for(i=0; i < NumPieces(); i++)
	{
		pPiece = GetPiece(i);
		if(!IsPieceEnveloped(i))
		{
			pNode = (SoftNode*)FindPieceNode(i);
			if(pNode)
			{
				SE_DebugPrint("Piece %s not enveloped, weighting 100%% to its node.\n", pPiece->GetName());

				pEnv = new Envelope;
				if(!pEnv)
					return FALSE;

				// One weight of 1 for each vertex of the piece.
				pEnv->m_iPiece = i;

				if(!BOOL_CHECK(pNode->m_Envelopes.Append(pEnv)) ||
					!BOOL_CHECK(pEnv->m_Weights.SetSize(pPiece->m_Verts.GetSize())))
				{
					delete pEnv;
					return FALSE;
				}

				for(j=0; j < pEnv->m_Weights.GetSize(); j++)
				{
					pEnv->m_Weights[j].m_iVert = j;
					pEnv->m_Weights[j].m_Weight = 1.0f;
				}
			}
			else
			{
				SE_DebugPrint("WARNING: Piece %s not enveloped and has no node.  It won't have animation.\n", pPiece->GetName());
			}
		}
	}

	return TRUE;
}


// ------------------------------------------------------------------------
// GetVertexWeights (NOLF 0x10010890, AvP2 0x10007146)
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::GetVertexWeights()
{
	PrecalcNodeLists(TRUE);

	GetEnvelopes(GetRootSoftNode());
	if(!SetDefaultEnvelopes())
		return FALSE;

	return TRUE;
}



// ------------------------------------------------------------------------
// SetupNodeTransforms (NOLF 0x10010910, AvP2 0x10007181)
// Sets the global transform of each node from keyframe iKeyframe of the
// anim node tree: the parent's transform, the keyframe, then the node's
// scale. Unless bNoNormalize, the scale is taken out again.
// ------------------------------------------------------------------------
void ConvModel_Soft::SetupNodeTransforms(AnimNode *pAnimNode, DWORD iKeyframe, LTMatrix mParent, BOOL bNoNormalize)
{
	NodeKeyFrame *pFrame;
	DWORD i;
	LTMatrix mScale, mGlobal;
	ConvNode *pNode;


	pNode = (ConvNode*)pAnimNode->m_pNode;

	pFrame = &pAnimNode->m_KeyFrames[iKeyframe];
	pFrame->ConvertToMatrix(pNode->m_Matrix);

	mScale.SetupScalingMatrix(pNode->m_Scale);
	mGlobal = mParent * pNode->m_Matrix * mScale;
	if(!bNoNormalize)
		mGlobal.Normalize();

	pNode->SetGlobalTransform(mGlobal);

	for(i=0; i < pNode->m_Children.GetSize(); i++)
	{
		SetupNodeTransforms(pAnimNode->GetChild(i), iKeyframe, mGlobal, bNoNormalize);
	}
}


// ------------------------------------------------------------------------
// TransformPieceVerts (NOLF 0x10010ab0, AvP2 0x100072a8)
// Moves each node's piece from the node's space into the model's.
// ------------------------------------------------------------------------
void ConvModel_Soft::TransformPieceVerts(SoftNode *pNode)
{
	DWORD i;
	ModelPiece *pPiece;


	if(pNode->m_iPiece != (DWORD)-1)
	{
		pPiece = GetPiece(pNode->m_iPiece);
		for(i=0; i < pPiece->m_Verts; i++)
		{
			MatVMul_InPlace_H(&pNode->GetGlobalTransform(), &pPiece->m_Verts[i].m_Vec);
		}
	}

	for(i=0; i < pNode->m_Children.GetSize(); i++)
	{
		TransformPieceVerts(pNode->GetChild(i));
	}
}


// ------------------------------------------------------------------------
// SetupGlobalTransforms (NOLF 0x10010d20, AvP2 0x10007355)
// Sets the nodes' global transforms from the first frame of the first
// animation (mirrored in Z if bFlipZ) and moves the pieces with them.
// ------------------------------------------------------------------------
void ConvModel_Soft::SetupGlobalTransforms(BOOL bFlipZ)
{
	LTMatrix matrix;
	ModelAnim *pAnim;


	if(!NumAnims())
		return;

	matrix.Identity();
	if(bFlipZ)
		matrix.m[2][2] = -1.0f;

	pAnim = GetAnim(0);
	SetupNodeTransforms(pAnim->GetRootNode(), 0, matrix, TRUE);
	TransformPieceVerts(GetRootSoftNode());
}


// ------------------------------------------------------------------------
// SetupEnvelopeVerts_R (NOLF 0x10010df0, AvP2 0x100073cd)
// Stores each envelope vertex in the model's space and in its skeleton
// node's space.
// ------------------------------------------------------------------------
void ConvModel_Soft::SetupEnvelopeVerts_R(SoftNode *pNode)
{
	DWORD i, j;
	ModelPiece *pEnvPiece;
	Envelope *pEnv;
	EnvVert *pVert;


	for(i=0; i < pNode->m_Envelopes; i++)
	{
		pEnv = pNode->m_Envelopes[i];
		pEnvPiece = GetPiece(pEnv->m_iPiece);

		for(j=0; j < pEnv->m_Weights; j++)
		{
			pVert = &pEnv->m_Weights[j];
			pVert->m_vModel = pEnvPiece->m_Verts[pVert->m_iVert].m_Vec;
			MatVMul_H(&pVert->m_vLocal, &pNode->GetInvGlobalTransform(), &pVert->m_vModel);
		}
	}

	for(i=0; i < pNode->m_Children.GetSize(); i++)
	{
		SetupEnvelopeVerts_R(pNode->GetChild(i));
	}
}


// ------------------------------------------------------------------------
// SetupEnvelopeVerts (NOLF 0x100110c0, AvP2 0x100074e9)
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::SetupEnvelopeVerts()
{
	LTMatrix matrix;
	ModelAnim *pAnim;


	if(m_Anims.GetSize() > 0)
	{
		pAnim = GetAnim(0);
		matrix.Identity();
		SetupNodeTransforms(pAnim->GetRootNode(), 0, matrix, FALSE);
		SetupEnvelopeVerts_R(GetRootSoftNode());
	}

	return TRUE;
}


// ------------------------------------------------------------------------
// MarkRemoveableNodes (NOLF 0x10011180, AvP2 0x1000755b)
// A node without envelopes can be removed, unless its name has the _zN
// token.
// ------------------------------------------------------------------------
void ConvModel_Soft::MarkRemoveableNodes(SoftNode *pNode)
{
	DWORD i;
	char *pName;


	if(pNode->m_Envelopes.GetSize() == 0)
	{
		pName = pNode->GetName();
		if(model_FindExporterToken(pNode->GetName(), "N"))
			SE_DebugPrint("Node %s marked with token 'N', not removing.\n", pNode->GetName());
		else
			pNode->m_Flags |= MNODE_REMOVABLE;
	}

	for(i=0; i < pNode->m_Children.GetSize(); i++)
	{
		MarkRemoveableNodes(pNode->GetChild(i));
	}
}


// ------------------------------------------------------------------------
// ApplyNodeScale (NOLF 0x10011280, AvP2 0x10007601)
// Puts the node scales into keyframe iKeyframe of the anim node tree.
// ------------------------------------------------------------------------
void ConvModel_Soft::ApplyNodeScale(AnimNode *pAnimNode, LTMatrix mParent, DWORD iKeyframe)
{
	LTMatrix mKeyframe, mScale, mNoScale;
	ConvNode *pNode;
	DWORD i;


	pNode = (ConvNode*)pAnimNode->m_pNode;
	mScale.SetupScalingMatrix(pNode->m_Scale);

	pAnimNode->m_KeyFrames[iKeyframe].ConvertToMatrix(mKeyframe);
	mKeyframe = mParent * mKeyframe * mScale;

	mNoScale = mKeyframe;
	mNoScale.Normalize();
	pAnimNode->m_KeyFrames[iKeyframe].ConvertFromMatrix(mNoScale);

	for(i=0; i < pAnimNode->NumChildren(); i++)
	{
		ApplyNodeScale(pAnimNode->GetChild(i), mKeyframe, iKeyframe);
	}
}


// ------------------------------------------------------------------------
// ApplyNodeScales (NOLF 0x10011410, AvP2 0x10007719)
// ------------------------------------------------------------------------
void ConvModel_Soft::ApplyNodeScales()
{
	DWORD i, j;
	ModelAnim *pAnim;
	LTMatrix matrix;


	for(i=0; i < NumAnims(); i++)
	{
		pAnim = GetAnim(i);
		matrix.Identity();

		for(j=0; j < pAnim->NumKeyFrames(); j++)
		{
			ApplyNodeScale(pAnim->GetRootNode(), matrix, j);
			GetRootSoftNode()->SetupKeyframe(pAnim->GetRootNode(), matrix, j);
		}
	}
}


// ------------------------------------------------------------------------
// ResetNodeScales (NOLF 0x10011530, AvP2 0x100077d9)
// ------------------------------------------------------------------------
void ConvModel_Soft::ResetNodeScales()
{
	DWORD i;


	for(i=0; i < NumNodes(); i++)
	{
		GetSoftNode(i)->m_Scale.Init(1.0f, 1.0f, 1.0f);
	}
}


// ------------------------------------------------------------------------
// BuildVertexWeights (NOLF 0x100115d0, AvP2 0x10007846; init calls it)
// Fills the model's vertex weights from the envelopes: for each vertex of
// each piece, one weight for each envelope vertex that names it.
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::BuildVertexWeights()
{
	DWORD iEnvelope, iWeight;
	DWORD iPiece, iNode, iVert;
	DWORD iCurWeight;
	DWORD nWeights;
	ModelPiece *pPiece;
	SoftNode *pNode;
	Envelope *pEnvelope;
	EnvVert *pSrc;
	NewVertexWeight *pWeight;
	ModelVert *pVert;


	nWeights = 0;
	for(iNode=0; iNode < NumNodes(); iNode++)
	{
		pNode = GetSoftNode(iNode);
		for(iEnvelope=0; iEnvelope < pNode->NumEnvelopes(); iEnvelope++)
		{
			pEnvelope = pNode->GetEnvelope(iEnvelope);
			nWeights += pEnvelope->m_Weights.GetSize();
		}
	}

	if(!m_VertexWeights.SetSize(nWeights))
		return FALSE;

	iCurWeight = 0;
	for(iPiece=0; iPiece < NumPieces(); iPiece++)
	{
		pPiece = GetPiece(iPiece);
		for(iVert=0; iVert < pPiece->NumVerts(); iVert++)
		{
			pVert = &pPiece->m_Verts[iVert];
			pVert->m_Weights = &m_VertexWeights[iCurWeight];
			pVert->m_nWeights = 0;

			for(iNode=0; iNode < NumNodes(); iNode++)
			{
				pNode = GetSoftNode(iNode);
				for(iEnvelope=0; iEnvelope < pNode->NumEnvelopes(); iEnvelope++)
				{
					pEnvelope = pNode->GetEnvelope(iEnvelope);
					if(pEnvelope->m_iPiece != iPiece)
						continue;

					for(iWeight=0; iWeight < pEnvelope->m_Weights; iWeight++)
					{
						pSrc = &pEnvelope->m_Weights[iWeight];
						if(pSrc->m_iVert != iVert)
							continue;

						pWeight = &m_VertexWeights[iCurWeight];
						pWeight->m_Vec[0] = pSrc->m_vLocal.x * pSrc->m_Weight;
						pWeight->m_Vec[1] = pSrc->m_vLocal.y * pSrc->m_Weight;
						pWeight->m_Vec[2] = pSrc->m_vLocal.z * pSrc->m_Weight;
						pWeight->m_Vec[3] = pSrc->m_Weight;
						pWeight->m_iNode = iNode;

						iCurWeight++;
						pVert->m_nWeights++;
					}
				}
			}
		}
	}

	return TRUE;
}


// ------------------------------------------------------------------------
// talon: stand-ins for other parts' functions, so that this half links
// alone. They are not the image's code: the merge deletes this block.
// ------------------------------------------------------------------------
BOOL g_bDebugMode = FALSE;
int CheckSAAResult(int result, const char *pExpr, int line) {return result;}
int CheckBoolResult(int result, const char *pExpr, int line) {return result;}
int SE_MessageBox(int bYesNo, const char *pFormat, ...) {return 0;}
void SE_OutOfMemory() {}
void SE_DebugPrint(const char *pFormat, ...) {}
BOOL ConvModel_Soft::LoadGeometry(SoftNode *pNode) {return FALSE;}
BOOL ConvModel_Soft::AllocateNodes(CMoArray<ModelNode*, NoCache> &nodes, DWORD nNodes) {return FALSE;}
void SoftNode::AddToList(CMoArray<SoftNode*> &list) {}
BOOL SoftNode::FindCtrlVertex(SAA_SubElem *pVert, DWORD *pIndex) {return FALSE;}
void SoftNode::SetupKeyframe(AnimNode *pAnimNode, LTMatrix mParent, DWORD iKeyframe) {}


// ------------------------------------------------------------------------
// talon: stand-ins for other parts' functions (sx-conv2's half of this
// file, module "X" and softexport.cpp), so that the DLL links. Delete this
// block at the merge.
// ------------------------------------------------------------------------
BOOL ConvModel_Soft::LoadNodes(CMoArray<SAA_Elem> &elements) {return FALSE;}
BOOL ConvModel_Soft::ReadAnimation(char *pAnimName) {return FALSE;}
BOOL ConvModel_Soft::GetVertexWeights() {return FALSE;}
void ConvModel_Soft::SetupGlobalTransforms(BOOL bFlipZ) {}
BOOL ConvModel_Soft::SetupEnvelopeVerts() {return FALSE;}
void ConvModel_Soft::MarkRemoveableNodes(SoftNode *pNode) {}
void ConvModel_Soft::ApplyNodeScales() {}
void ConvModel_Soft::ResetNodeScales() {}
ConvNode::ConvNode(Model *pModel) : ModelNode(pModel) {}
ConvNode::~ConvNode() {}
void ConvNode::ChangeVertexReferences(PieceLOD *pPiece, uint32 iFrom, uint32 iTo) {}
ConvModel::ConvModel() {}
ConvModel::~ConvModel() {}
BOOL ConvModel::ProcessModel(BOOL bArg1, BOOL bArg2) {return FALSE;}
BOOL ConvModel::AllocateNodes(CMoArray<ModelNode*, NoCache> &nodes, DWORD nNodes) {return FALSE;}
BOOL ConvModel::AllocateAnimNodes(CMoArray<AnimNode*, NoCache> &nodes, DWORD nNodes, ModelAnim *pAnim, AnimNode *pParent) {return FALSE;}
BOOL ConvModel::ProcessAnim(DWORD iAnim) {return FALSE;}
DWORD ConvModel::FindPieceNodeIndex(DWORD iPiece) {return (DWORD)-1;}
ConvNode* ConvModel::FindPieceNode(DWORD iPiece) {return NULL;}
void ConvModel::FlipAxisZ() {}
BOOL g_bDebugMode = FALSE;
int SE_MessageBox(int bYesNo, const char *pFormat, ...) {return 0;}
ExportString& ExportString::operator=(const char *pStr) {return *this;}
void SE_OutOfMemory() {}
void SE_StatusBar(int bLog, const char *pFormat, ...) {}
