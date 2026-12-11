// ModelStandIn.cpp -- STAND-INS for the LithTech 1.x model library
// (LithMayaExport.mll, 1999), so that the plug-in links.
//
// talon: none of this is the shipped code. The image's objects 4 to 6
// (0x100027c0..0x10007380: progress/LithMayaExport_map.md) are still to
// write, and they replace this file, in its place in the project. Object 4
// is written (model.cpp): what is here is objects 5 and 6. model.h
// declares what the other objects call.

#include "model.h"


Model* CreateModel()
{
	return new Model;
}

void DestroyModel(Model *pModel)
{
	delete pModel;
}

void SaveModelFile(Model *pModel, CAbstractIO &file)
{
}

void model_TermNode(ModelNode *pNode)
{
}

void model_TermAnimNode(AnimNode *pNode)
{
}

ModelNode* model_AllocNodes(DWORD nNodes)
{
	return (ModelNode*)dalloc_z(nNodes * sizeof(ModelNode));
}

char* model_AddString(Model *pModel, const char *pStr)
{
	return (char*)pStr;
}

void model_SetupFlatNodeList(Model *pModel)
{
}

void model_Unknown_10005550(Model *pModel)
{
}

void model_Unknown_100057a0(Model *pModel)
{
}

void model_Unknown_100045e0(Model *pModel)
{
}

void model_BuildTriangleNormals(Model *pModel)
{
}

void model_BuildVertexNormals(Model *pModel)
{
}

void model_SetupAnimNodeList(Model *pModel, ModelAnim *pAnim)
{
}

void model_Unknown_100056e0(Model *pModel, ModelAnim *pAnim)
{
}

void model_GetAnimBounds(Model *pModel, ModelAnim *pAnim, DVector *pMin, DVector *pMax)
{
}

BOOL model_CopyAnim(Model *pModel, ModelAnim *pDest, ModelAnim *pSrc)
{
	return TRUE;
}
