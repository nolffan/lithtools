// ExpScene.cpp -- the exporter's scene and its conversion to a LithTech
// model (LithMayaExport.mll, 1999).
//
// talon: STAND-INS, so that the plug-in links. None of this is the
// shipped code: the image's 0x10001000..0x100074a0 (the scene classes, the
// conversion, and the LithTech 1.x model library: progress/
// LithMayaExport_map.md) is still to write, and it replaces this file.

#include "ExpScene.h"
#include "stdlith.h"

CExpNode::~CExpNode()
{
}

CExpScene::CExpScene()
{
	m_pRoot = (CExpNode*)m_RootNode;
}

CExpScene::~CExpScene()
{
}

Model* ConvertScene(CExpScene *pScene, BOOL bUnknown)
{
	return NULL;
}

int AddSceneAnimations(CExpScene *pScene, Model *pModel, BOOL bUnknown)
{
	return 2;
}

void SaveModelFile(Model *pModel, CAbstractIO &file)
{
}

void DestroyModel(Model *pModel)
{
}
