// model_cleanup.cpp -- the LithTech 1.x model library's object 5
// (LithMayaExport.mll, 1999, 0x100040b0..0x10005290): the triangles' and
// the vertices' normals, and the cleanup of the geometry (the vertices of
// a lower detail, the duplicate vertices, the triangles with no area).
//
// talon: no source of the 1999 library is known. The file name is ours:
// LT2's model_cleanup.cpp (src/LT2/tools/model) is this file's descendant
// (its VertPolyAdjacency, gn_BuildVertexNormals, gn_RemoveDuplicateVertices
// and gn_RemoveedUpTriangles). All the function names are ours, or
// model.h's. The object starts at 0x100040b0: object 4's template code
// ends at 0x100040a7 (CMoArray<DVector>::Insert), and only this object's
// gn_RemoveDegenerateTris calls 0x100040b0 and 0x10004120. It ends with
// its template code (0x10004fc0..0x10005284). Its .data is its copy of
// g_QNext (0x1001908c), and nothing else: it has no literals and no .bss.

#include "bdefs.h"
#include "model.h"
#include "model_ops.h"


typedef struct VertPolyAdjacency_t
{
	CMoArray<ModelTri*>	m_Tris;
} VertPolyAdjacency;


static void gn_RemoveDuplicateVertices(Model *pModel);
static void gn_RemoveVertexRefs(DWORD iVert, Model *pModel);
static void gn_ReplaceVertexRefs(DWORD iFrom, DWORD iTo, Model *pModel);
static void gn_RemoveDefVertex(Model *pModel, DWORD iVert);
static void gn_RemoveDefVertexData(Model *pModel, ModelNode *pNode, DWORD iVert);
static void gn_RemoveDegenerateTris(Model *pModel);


// Sets the model's texture coordinates (malloc'd) to the array's.
void gn_SetTriUVs(CMoArray<ModelTriUVs> &uvs, Model *pModel)
{
	DWORD i, j;
	UVPair *pUV;

	if(pModel->m_TriUVs)
		free(pModel->m_TriUVs);

	pModel->m_TriUVs = (ModelTriUVs*)malloc(uvs.GetSize() * sizeof(ModelTriUVs));
	pUV = pModel->m_TriUVs->m_UVs;
	for(i=0; i < uvs.GetSize(); i++)
	{
		for(j=0; j < 3; j++)
		{
			pUV->u = uvs[i].m_UVs[j].u;
			pUV->v = uvs[i].m_UVs[j].v;
			pUV++;
		}
	}
}


// Sets the array to the model's texture coordinates.
void gn_GetTriUVs(CMoArray<ModelTriUVs> &uvs, Model *pModel)
{
	DWORD i, j;
	UVPair *pUV;

	uvs.SetSize(pModel->m_nTris);
	pUV = pModel->m_TriUVs->m_UVs;
	for(i=0; i < pModel->m_nTris; i++)
	{
		for(j=0; j < 3; j++)
		{
			uvs[i].m_UVs[j].u = pUV->u;
			uvs[i].m_UVs[j].v = pUV->v;
			pUV++;
		}
	}
}


// Each vertex's normal is the average of its triangles' normals
// (model_BuildTriangleNormals' first).
void model_BuildVertexNormals(Model *pModel)
{
	VertPolyAdjacency *pAdjacent;
	ModelTri *pTri;
	ModelVert *pVert;
	DVector vNormal;
	DWORD i, j;

	pAdjacent = new VertPolyAdjacency[pModel->m_nVerts];

	pTri = pModel->m_Tris;
	for(i=0; i < pModel->m_nTris; i++)
	{
		pAdjacent[pTri->m_Indices[0]].m_Tris.Append(pTri);
		pAdjacent[pTri->m_Indices[1]].m_Tris.Append(pTri);
		pAdjacent[pTri->m_Indices[2]].m_Tris.Append(pTri);
		pTri++;
	}

	pVert = pModel->m_Verts;
	for(i=0; i < pModel->m_nVerts; i++)
	{
		VEC_INIT(vNormal);
		for(j=0; j < pAdjacent[i].m_Tris.GetSize(); j++)
		{
			vNormal.x += (float)pAdjacent[i].m_Tris[j]->m_Normal[0] * (1.0f / 127.0f);
			vNormal.y += (float)pAdjacent[i].m_Tris[j]->m_Normal[1] * (1.0f / 127.0f);
			vNormal.z += (float)pAdjacent[i].m_Tris[j]->m_Normal[2] * (1.0f / 127.0f);
		}

		vNormal /= (float)pAdjacent[i].m_Tris.GetSize();
		vNormal.Norm();

		pVert->m_Normal[0] = (char)(vNormal.x * 127.0f);
		pVert->m_Normal[1] = (char)(vNormal.y * 127.0f);
		pVert->m_Normal[2] = (char)(vNormal.z * 127.0f);

		pVert++;
	}

	delete [] pAdjacent;
}


void model_BuildTriangleNormals(Model *pModel)
{
	DWORD i;
	ModelTri *pTri;
	DVector v1, v2, vNormal;

	pTri = pModel->m_Tris;
	for(i=0; i < pModel->m_nTris; i++)
	{
		ModelVert &p0 = pModel->m_Verts[pTri->m_Indices[0]];
		ModelVert &p1 = pModel->m_Verts[pTri->m_Indices[1]];
		ModelVert &p2 = pModel->m_Verts[pTri->m_Indices[2]];

		VEC_SUB(v1, p2.m_Vec, p0.m_Vec);
		VEC_SUB(v2, p1.m_Vec, p0.m_Vec);
		VEC_CROSS(vNormal, v1, v2);
		VEC_NORM(vNormal);

		pTri->m_Normal[0] = (char)(vNormal.x * 127.0f);
		pTri->m_Normal[1] = (char)(vNormal.y * 127.0f);
		pTri->m_Normal[2] = (char)(vNormal.z * 127.0f);

		pTri++;
	}
}


void model_Unknown_100045e0(Model *pModel)
{
	model_RemoveLODVertices(pModel);
	gn_RemoveDuplicateVertices(pModel);
	gn_RemoveDegenerateTris(pModel);
}


// Merges each vertex with another one at the same position on the same
// node. talon: 0x10004600. VEC_MAGSQR and the two separate stores at the
// end set the inline budget: with them, VC6 expands the constructor's
// Init (calls to SetSize 0x10005040 and _InitArray 0x10005270) and
// Remove, as the shipped code does.
static void gn_RemoveDuplicateVertices(Model *pModel)
{
	CMoArray<ModelVert> verts;
	DWORD i, j;
	float dist;
	DVector vTemp;

	verts.SetSize(pModel->m_nVerts);
	memcpy(verts.GetArray(), pModel->m_Verts, pModel->m_nVerts * sizeof(ModelVert));

	for(i=0; i < verts.GetSize(); i++)
	{
		for(j=0; j < verts.GetSize(); j++)
		{
			if(i == j)
				continue;

			if(verts[i].m_iNode == verts[j].m_iNode)
			{
				VEC_SUB(vTemp, verts[i].m_Vec, verts[j].m_Vec);
				dist = VEC_MAGSQR(vTemp);
				if(dist < 0.00001f)
				{
					// Replace i with j.
					verts.Remove(i);
					gn_RemoveDefVertex(pModel, i);
					gn_ReplaceVertexRefs(i, j, pModel);
					gn_RemoveVertexRefs(i, pModel);
					--i;
					break;
				}
			}
		}
	}

	if(pModel->m_Verts)
	{
		delete [] pModel->m_Verts;
		pModel->m_Verts = new ModelVert[verts.GetSize()];
		memcpy(pModel->m_Verts, verts.GetArray(), verts.GetSize() * sizeof(ModelVert));
		pModel->m_nNormalVerts = verts.GetSize();
		pModel->m_nVerts = verts.GetSize();
	}
}


// The vertex iVert is gone: the indices after it move down one.
static void gn_RemoveVertexRefs(DWORD iVert, Model *pModel)
{
	ModelTri *pTri, *pEnd;
	ModelNode *pNode;
	DWORD i, j;

	pTri = pModel->m_Tris;
	pEnd = &pTri[pModel->m_nTris];
	for(; pTri < pEnd; pTri++)
	{
		for(j=0; j < 3; j++)
		{
			if(pTri->m_Indices[j] > iVert)
				pTri->m_Indices[j]--;
		}
	}

	for(i=0; i < pModel->m_nNodes; i++)
	{
		pNode = pModel->m_FlatNodeList[i];

		for(j=0; j < pNode->m_nDefVertices; j++)
		{
			if(pNode->m_DefVertices[j] > iVert)
				pNode->m_DefVertices[j]--;
		}
	}
}


// The references to the vertex iFrom go to iTo.
static void gn_ReplaceVertexRefs(DWORD iFrom, DWORD iTo, Model *pModel)
{
	ModelTri *pTri, *pEnd;
	ModelNode *pNode;
	DWORD i, j;

	pTri = pModel->m_Tris;
	pEnd = &pTri[pModel->m_nTris];
	for(; pTri < pEnd; pTri++)
	{
		for(j=0; j < 3; j++)
		{
			if(pTri->m_Indices[j] == iFrom)
				pTri->m_Indices[j] = (WORD)iTo;
		}
	}

	for(i=0; i < pModel->m_nNodes; i++)
	{
		pNode = pModel->m_FlatNodeList[i];

		for(j=0; j < pNode->m_nDefVertices; j++)
		{
			if(pNode->m_DefVertices[j] == iFrom)
				pNode->m_DefVertices[j] = (WORD)iTo;
		}
	}
}


// Removes the vertex iVert from the MNODE_DEFORMATION nodes' lists and
// from their tracks.
static void gn_RemoveDefVertex(Model *pModel, DWORD iVert)
{
	DWORD iAnim, i, j;
	ModelNode *pNode;

	for(iAnim=0; iAnim < pModel->m_Anims.GetSize(); iAnim++)
	{
		for(i=0; i < pModel->m_nDefNodes; i++)
		{
			pNode = pModel->m_DefNodes[i];

			for(j=0; j < pNode->m_nDefVertices; j++)
			{
				if(pNode->m_DefVertices[j] == iVert)
				{
					gn_RemoveDefVertexData(pModel, pNode, iVert);
					memmove(&pNode->m_DefVertices[j], &pNode->m_DefVertices[j+1],
						(pNode->m_nDefVertices - j - 1) * sizeof(WORD));
					pNode->m_nDefVertices--;
					j--;
				}
			}
		}
	}
}


// Removes the vertex iVert's data from each track of pNode.
static void gn_RemoveDefVertexData(Model *pModel, ModelNode *pNode, DWORD iVert)
{
	AnimNode *pAnimNode;
	DWORD iAnim, i;
	unsigned char *pNewData;
	ModelAnim *pAnim;
	DWORD iKey, j;
	unsigned char *pIn, *pOut;

	for(iAnim=0; iAnim < pModel->m_Anims.GetSize(); iAnim++)
	{
		pAnim = pModel->m_Anims[iAnim];

		for(i=0; i < pModel->m_nDefNodes; i++)
		{
			pAnimNode = pAnim->m_DefAnimNodes[i];
			if(pAnimNode->m_pNode == pNode)
			{
				pNewData = (unsigned char*)dalloc((pNode->m_nDefVertices - 1) * pAnim->m_KeyFrames.GetSize() * 3);

				for(iKey=0; iKey < pAnim->m_KeyFrames.GetSize(); iKey++)
				{
					pIn = &pAnimNode->m_pDefVertexData[iKey * pNode->m_nDefVertices * 3];
					pOut = &pNewData[iKey * (pNode->m_nDefVertices - 1) * 3];

					for(j=0; j < pNode->m_nDefVertices; j++)
					{
						if(pNode->m_DefVertices[j] != iVert)
						{
							memcpy(pOut, pIn, 3);
							pOut += 3;
						}

						pIn += 3;
					}
				}

				dfree(pAnimNode->m_pDefVertexData);
				pAnimNode->m_pDefVertexData = pNewData;
			}
		}
	}
}


// Removes the triangles that have two corners on the same vertex.
static void gn_RemoveDegenerateTris(Model *pModel)
{
	CMoArray<ModelTri> tris;
	CMoArray<ModelTriUVs> uvs;
	ModelTri *pTri;
	DWORD i;

	if(pModel->m_Tris)
	{
		tris.SetSize(pModel->m_nTris);
		memcpy(tris.GetArray(), pModel->m_Tris, pModel->m_nTris * sizeof(ModelTri));
		gn_GetTriUVs(uvs, pModel);

		for(i=0; i < tris.GetSize(); i++)
		{
			pTri = &tris[i];

			if(pTri->m_Indices[0] == pTri->m_Indices[1] || pTri->m_Indices[0] == pTri->m_Indices[2] ||
				pTri->m_Indices[1] == pTri->m_Indices[2])
			{
				uvs.Remove(i);
				tris.Remove(i);
				--i;
			}
		}

		gn_SetTriUVs(uvs, pModel);

		delete [] pModel->m_Tris;
		pModel->m_Tris = new ModelTri[tris.GetSize()];
		memcpy(pModel->m_Tris, tris.GetArray(), tris.GetSize() * sizeof(ModelTri));
		pModel->m_nTris = tris.GetSize();
	}
}
