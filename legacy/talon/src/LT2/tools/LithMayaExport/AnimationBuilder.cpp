// AnimationBuilder.cpp -- reads the animation of the scene: the key times
// of the transforms' translate and rotate curves, and each node's transform
// at each key (LithMayaExport.mll, 1999).
//
// talon: written from the image (progress/LithMayaExport_map.md, object
// 10), 0x10007d30..0x100099d0: its functions, then its COMDATs (GetRoot,
// 0x10008080, after the first function that calls it; the template code
// at the end).

#include <maya/MStatus.h>
#include <maya/MString.h>
#include <maya/MGlobal.h>
#include <maya/MTime.h>
#include <maya/MItDag.h>
#include <maya/MFnDagNode.h>
#include <maya/MFnDependencyNode.h>
#include <maya/MFnTransform.h>
#include <maya/MTransformationMatrix.h>
#include <maya/MMatrix.h>
#include <maya/MVector.h>
#include <maya/MFnMesh.h>
#include <maya/MFloatPointArray.h>
#include <maya/MFnAnimCurve.h>
#include <maya/MPlug.h>
#include <maya/MPlugArray.h>
#include "AbcTranslator.h"
#include "dmatrix.h"


// 0x10007d30
CAnimationBuilder::CAnimationBuilder()
{
}


// 0x10007d70
CAnimationBuilder::~CAnimationBuilder()
{
}


// 0x10007d80
BOOL CAnimationBuilder::Build(CExpScene *pScene, const char *pAnimName, BOOL bExportSelected)
{
	CExpAnim *pAnim;
	DWORD i;

	if (!pScene)
		return FALSE;

	GetKeyTimes(&m_KeyTimes, bExportSelected);

	pAnim = new CExpAnim;
	pAnim->m_Name = pAnimName;

	for (i=0; i < m_KeyTimes.length(); i++)
	{
		DWORD *pKey = new DWORD;
		*pKey = (DWORD)m_KeyTimes[i];
		pAnim->m_Keys.Append(pKey);
	}

	pScene->m_Anims.Append(pAnim);

	BuildAnimNodes(pScene, bExportSelected);

	for (i=0; i < m_KeyTimes.length(); i++)
	{
		MTime time(m_KeyTimes[i], MTime::kMilliseconds);

		MGlobal::viewFrame(time);
		pScene->m_Anims[pScene->m_Anims.GetSize() - 1]->m_RootNode.ResetNextChild();
		AddKeyFrame(pScene, bExportSelected);
	}

	return TRUE;
}


// 0x10007f60
BOOL CAnimationBuilder::BuildAnimNodes(CExpScene *pScene, BOOL bExportSelected)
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

	if (bExportSelected)
		FindSelectedNode(&dagIt);

	BuildAnimNode(NULL, pScene->GetRoot(), NULL, &pScene->m_Anims[0]->m_RootNode, dagIt.item());
	return TRUE;
}


// 0x10008090: a transform with a mesh under it has a node in the scene
// (the geometry builder made them in the same order). The first one is the
// root.
void CAnimationBuilder::BuildAnimNode(CExpNode *pNode, CExpNode *pRoot,
	CExpAnimNode *pAnimNode, CExpAnimNode *pAnimRoot, MObject node)
{
	MStatus stat;
	MFnDagNode dagNode(node, &stat);
	CExpAnimNode *pNewNode;
	MFn::Type type;
	int nChildren, i;

	if (!stat)
	{
		stat.perror("Attaching MFnDagNode");
		return;
	}

	type = node.apiType();
	nChildren = dagNode.childCount();

	if (type == MFn::kTransform)
	{
		for (i=0; i < nChildren; i++)
		{
			if (dagNode.child(i).apiType() == MFn::kMesh)
			{
				if (!pNode && pRoot)
				{
					pNode = pRoot;
					pAnimNode = pAnimRoot;
				}
				else
				{
					pNewNode = new CExpAnimNode;
					pNewNode->m_pParent = pAnimNode;
					pAnimNode->m_Children.Append(pNewNode);

					pNode = pNode->m_Children[i];
					pAnimNode = pNewNode;
				}
			}
		}
	}

	for (i=0; i < nChildren; i++)
		BuildAnimNode(pNode, pRoot, pAnimNode, pAnimRoot, dagNode.child(i));
}


// 0x10008320
BOOL CAnimationBuilder::AddKeyFrame(CExpScene *pScene, BOOL bExportSelected)
{
	DWORD iAnim;
	MStatus stat;
	MItDag dagIt(MItDag::kBreadthFirst, MFn::kInvalid, &stat);

	if (!stat)
	{
		stat.perror("Failure in DAG iterator setup");
		return FALSE;
	}

	if (dagIt.isDone())
		return FALSE;

	if (bExportSelected)
		FindSelectedNode(&dagIt);

	iAnim = pScene->m_Anims.GetSize() - 1;
	AddNodeKeyFrame(NULL, pScene->GetRoot(), NULL, &pScene->m_Anims[iAnim]->m_RootNode, dagIt.item());
	return TRUE;
}


// 0x10008440
void CAnimationBuilder::AddNodeKeyFrame(CExpNode *pNode, CExpNode *pRoot,
	CExpAnimNode *pAnimNode, CExpAnimNode *pAnimRoot, MObject node)
{
	MStatus stat;
	MFnDagNode dagNode(node, &stat);
	MFn::Type type;
	int nChildren, i;
	DWORD iChild;
	const char *pName;

	if (!stat)
	{
		stat.perror("Attaching MFnDagNode");
		return;
	}

	type = node.apiType();
	nChildren = dagNode.childCount();

	MString name = dagNode.name();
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
					pAnimNode = pAnimRoot;
				}
				else
				{
					iChild = pAnimNode->m_iNextChild++;
					pNode = pNode->m_Children[iChild];
					pAnimNode = pAnimNode->m_Children[iChild];
				}

				if (IsMeshDeformation(node))
					AddDeformation(pNode, pAnimNode, dagNode.child(i));
				else
					AddTransform(pNode, pAnimNode, node);
			}
		}
	}

	for (i=0; i < nChildren; i++)
		AddNodeKeyFrame(pNode, pRoot, pAnimNode, pAnimRoot, dagNode.child(i));

	DebugUnindent();
}


// 0x10008690: the transform's translation, rotated by its rotation
// (X, then Y, then Z), and its rotation as a quaternion.
// Near: the shipped code expands the first SetupRot and Apply only, and
// its expanded Apply adds the products in another order (z before y);
// ours expands SetupRot two times.
BOOL CAnimationBuilder::AddTransform(CExpNode *pNode, CExpAnimNode *pAnimNode, MObject node)
{
	MStatus stat;
	MFnTransform transform(node, &stat);
	CExpTransform *pTransform;
	double rot[3];
	MTransformationMatrix::RotationOrder order;
	float mat[4][4], temp;
	CMatrix mRot;

	if (stat != MS::kSuccess)
		return FALSE;

	pAnimNode->m_pNode = pNode;

	pTransform = new CExpTransform;
	quat_Identity((float*)&pTransform->m_Rot);
	pTransform->m_Pos.Init();

	MVector translation = transform.translation(MSpace::kObject);
	pTransform->m_Pos.x = (float)translation.x;
	pTransform->m_Pos.y = (float)translation.y;
	pTransform->m_Pos.z = (float)translation.z;

	MTransformationMatrix xform = transform.transformation();
	xform.getRotation(rot, order, MSpace::kObject);

	MMatrix rotMat = xform.asRotateMatrix();
	rotMat.get(mat);

	temp = mat[0][1]; mat[0][1] = mat[1][0]; mat[1][0] = temp;
	temp = mat[0][2]; mat[0][2] = mat[2][0]; mat[2][0] = temp;
	temp = mat[1][2]; mat[1][2] = mat[2][1]; mat[2][1] = temp;

	quat_ConvertFromMatrix((float*)&pTransform->m_Rot, mat);

	mRot.SetupRot(DVector(1.0f, 0.0f, 0.0f), (float)rot[0]);
	mRot.Apply(pTransform->m_Pos);
	mRot.SetupRot(DVector(0.0f, 1.0f, 0.0f), (float)rot[1]);
	mRot.Apply(pTransform->m_Pos);
	mRot.SetupRot(DVector(0.0f, 0.0f, 1.0f), (float)rot[2]);
	mRot.Apply(pTransform->m_Pos);

	pAnimNode->m_Transforms.Append(pTransform);
	return TRUE;
}


// 0x10008b10: the mesh's points, in world space.
// Near: in the expanded Insert of the loop, the shipped code calls
// _DeleteAndDestroyArray (0x10009980); ours expands it.
BOOL CAnimationBuilder::AddDeformation(CExpNode *pNode, CExpAnimNode *pAnimNode, MObject mesh)
{
	MStatus stat;
	MFnMesh fnMesh(mesh);
	MFloatPointArray points;
	CMoArray<DVector> *pVerts;
	unsigned i;

	stat = fnMesh.getPoints(points, MSpace::kWorld);
	if (stat != MS::kSuccess)
		return FALSE;

	pAnimNode->m_pNode = pNode;

	pVerts = new CMoArray<DVector>;

	for (i=0; i < points.length(); i++)
	{
		DVector vert;

		vert.x = points[i].x;
		vert.y = points[i].y;
		vert.z = points[i].z;
		pVerts->Append(vert);
	}

	pAnimNode->m_VertFrames.Append(pVerts);
	return TRUE;
}


// 0x10008ed0
BOOL CAnimationBuilder::GetKeyTimes(MDoubleArray *pTimes, BOOL bExportSelected)
{
	if (!pTimes)
		return FALSE;

	pTimes->clear();
	pTimes->append(0.0);

	MStatus stat;
	MItDag dagIt(MItDag::kBreadthFirst, MFn::kInvalid, &stat);

	if (!stat)
	{
		stat.perror("Failure in DAG iterator setup");
		return FALSE;
	}

	if (bExportSelected)
		FindSelectedNode(&dagIt);

	while (!dagIt.isDone())
	{
		MObject node = dagIt.item();

		if (node.apiType() == MFn::kTransform)
		{
			AddCurveKeyTimes(node, "translateX", pTimes);
			AddCurveKeyTimes(node, "translateY", pTimes);
			AddCurveKeyTimes(node, "translateZ", pTimes);
			AddCurveKeyTimes(node, "rotateX", pTimes);
			AddCurveKeyTimes(node, "rotateY", pTimes);
			AddCurveKeyTimes(node, "rotateZ", pTimes);
		}

		dagIt.next();
	}

	if (pTimes->length() == 0)
		pTimes->append(1.0);

	return TRUE;
}


// 0x10009170
void CAnimationBuilder::AddCurveKeyTimes(MObject node, MString attrName, MDoubleArray *pTimes)
{
	MStatus stat;

	MObject curve = FindAnimCurve(node, attrName, &stat);
	if (stat == MS::kSuccess)
		AddKeyTimes(curve, pTimes);
}


// 0x10009250
void CAnimationBuilder::AddKeyTimes(MObject curve, MDoubleArray *pTimes)
{
	MStatus stat;
	unsigned i, j;
	double time;
	BOOL bAdded;

	if (!pTimes)
		return;

	MFnAnimCurve animCurve(curve, &stat);
	if (stat != MS::kSuccess)
		return;

	for (i=0; i < animCurve.numKeyframes(); i++)
	{
		MTime keyTime(animCurve.time(i).as(MTime::kMilliseconds));
		keyTime.unit();

		bAdded = FALSE;
		for (j=0; j < pTimes->length(); j++)
		{
			time = (*pTimes)[j];

			if (keyTime.value() == time)
			{
				bAdded = TRUE;
				break;
			}

			if (keyTime.value() < time)
			{
				pTimes->insert(keyTime.value(), j);
				bAdded = TRUE;
				break;
			}
		}

		if (!bAdded)
			pTimes->append(keyTime.value());
	}
}


// 0x10009410: the anim curve that drives the attribute attrName of node.
MObject CAnimationBuilder::FindAnimCurve(MObject node, MString attrName, MStatus *pStatus)
{
	MStatus stat;
	MFnDependencyNode depNode(node, &stat);
	unsigned i;

	if (stat != MS::kSuccess)
	{
		if (pStatus)
			*pStatus = MS::kFailure;
		return MObject();
	}

	MObject attr;
	attr = depNode.attribute(attrName, &stat);
	if (stat != MS::kSuccess)
	{
		if (pStatus)
			*pStatus = MS::kFailure;
		return MObject();
	}

	MPlug plug(node, attr);
	MPlugArray plugs;

	if (!plug.connectedTo(plugs, true, false))
	{
		if (pStatus)
			*pStatus = MS::kFailure;
		return MObject();
	}

	for (i=0; i < plugs.length(); i++)
	{
		MObject source = plugs[i].node();

		if (source.hasFn(MFn::kAnimCurve))
		{
			if (pStatus)
				*pStatus = MS::kSuccess;
			return source;
		}
	}

	if (pStatus)
		*pStatus = MS::kFailure;
	return MObject();
}
