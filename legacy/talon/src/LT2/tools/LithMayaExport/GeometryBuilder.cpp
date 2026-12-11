// GeometryBuilder.cpp -- reads the meshes of the scene: their points,
// triangles and UVs, under each transform (LithMayaExport.mll, 1999).
//
// talon: written from the image (progress/LithMayaExport_map.md, object
// 11), 0x100099d0..0x1000a4d0.

#include <maya/MStatus.h>
#include <maya/MString.h>
#include <maya/MGlobal.h>
#include <maya/MItDag.h>
#include <maya/MFnDagNode.h>
#include <maya/MFnTransform.h>
#include <maya/MFnMesh.h>
#include <maya/MFloatPointArray.h>
#include <maya/MItMeshPolygon.h>
#include "AbcTranslator.h"


// 0x100099d0
CGeometryBuilder::CGeometryBuilder()
{
}


// 0x10009a00
CGeometryBuilder::~CGeometryBuilder()
{
}


// 0x10009a10
BOOL CGeometryBuilder::Build(CExpScene &scene, BOOL bExportSelected)
{
	MStatus stat;
	MItDag dagIt(MItDag::kBreadthFirst, MFn::kInvalid, &stat);

	if (!stat)
	{
		stat.perror("Failure in DAG iterator setup");
		return FALSE;
	}

	if (dagIt.isDone())
		return FALSE;

	MGlobal::viewFrame(0.0);

	OutputDebugString("\r\n");
	OutputDebugString("Geometry **********************************************\r\n");
	OutputDebugString("\r\n");

	if (bExportSelected)
		FindSelectedNode(&dagIt);

	BuildNode(NULL, scene.GetRoot(), dagIt.item());
	return TRUE;
}


// 0x10009b40
void CGeometryBuilder::BuildNode(CExpNode *pNode, CExpNode *pRoot, MObject node)
{
	MStatus stat;
	MFnDagNode dagNode(node, &stat);
	CExpNode *pNewNode;
	MFn::Type type;
	int nChildren, i;
	const char *pName;

	if (!stat)
	{
		stat.perror("Attaching MFnDagNode");
		return;
	}

	MString name = dagNode.name();
	type = node.apiType();
	nChildren = dagNode.childCount();
	pName = name.asChar();

	DebugPrintNode(node);
	DebugIndent();

	if (type == MFn::kTransform)
	{
		for (i=0; i < nChildren; i++)
		{
			if (dagNode.child(i).apiType() == MFn::kMesh)
			{
				if (!pNode && pRoot)
				{
					pNode = pRoot;
				}
				else
				{
					pNewNode = new CExpNode;
					pNode->m_Children.Append(pNewNode);
					pNode = pNewNode;
				}

				pNode->m_Name = pName;
				AddMesh(pNode, node, dagNode.child(i));
			}
		}
	}

	for (i=0; i < nChildren; i++)
		BuildNode(pNode, pRoot, dagNode.child(i));

	DebugUnindent();
}


// 0x10009e50. The "d_" test is on the mesh, not on the transform.
// Near: the shipped code keeps a pointer to the UV's v (+0x20) and writes
// u at -4 from it; ours keeps a pointer to u (+0x1c).
BOOL CGeometryBuilder::AddMesh(CExpNode *pNode, MObject transform, MObject mesh)
{
	MStatus stat;
	UVPair *pUV;
	DWORD i;

	if (!AddPoints(pNode, transform, mesh))
		return FALSE;

	if (IsMeshDeformation(mesh))
		pNode->m_Flags = MNODE_DEFORMATION;
	else
		pNode->m_Flags = MNODE_TRIS;

	MItMeshPolygon polyIt(mesh);

	for (; !polyIt.isDone(); polyIt.next())
	{
		if (polyIt.polygonVertexCount() != 3)
		{
			stat.perror("Warning: Polygon found without exactly 3 vertices");
			continue;
		}

		CExpTri *pTri = new CExpTri;

		// The order of the vertices is reversed.
		for (i=0; i < 3; i++)
		{
			int index = polyIt.vertexIndex(i, &stat);

			if (stat != MS::kSuccess)
			{
				stat.perror("Warning: Unable to retrieve vertice index for polygon");
				break;
			}

			pTri->m_Indices[2 - i] = index;
		}

		for (i=0; i < 3; i++)
		{
			int uvIndex = 0;
			float u = 0.0f;
			float v = 0.0f;

			if (polyIt.getUVIndex(i, uvIndex, u, v) != MS::kSuccess)
			{
				stat.perror("Warning: Unable to retrieve UV coordinate index for polygon");
				break;
			}

			pUV = &pTri->m_UVs.m_UVs[2 - i];
			pUV->u = u;
			pUV->v = 1.0f - v;
		}

		pNode->m_Tris.Append(pTri);
	}

	return TRUE;
}


// 0x1000a150: the mesh's points, scaled by the transform's scale.
BOOL CGeometryBuilder::AddPoints(CExpNode *pNode, MObject transform, MObject mesh)
{
	MStatus stat;
	double scale[3];
	DVector vert;
	unsigned i;

	if (!pNode)
		return FALSE;

	MFnTransform fnTransform(transform, &stat);
	if (stat != MS::kSuccess)
		return FALSE;

	if (fnTransform.getScale(scale) != MS::kSuccess)
		return FALSE;

	MFnMesh fnMesh(mesh);
	MFloatPointArray points;

	stat = fnMesh.getPoints(points, MSpace::kObject);
	if (stat != MS::kSuccess)
		return FALSE;

	for (i=0; i < points.length(); i++)
	{
		vert.x = (float)(points[i].x * scale[0]);
		vert.y = (float)(points[i].y * scale[1]);
		vert.z = (float)(points[i].z * scale[2]);
		pNode->m_Verts.Append(vert);
	}

	return TRUE;
}
