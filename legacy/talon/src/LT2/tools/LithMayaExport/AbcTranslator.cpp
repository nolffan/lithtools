// AbcTranslator.cpp -- the "abc" file translator (LithMayaExport.mll, 1999):
// the class, and the helpers the geometry and animation builders share.
//
// talon: written from the image, 0x100074a0..0x10007d30
// (progress/LithMayaExport_map.md). The file, class and helper names are
// ours; IsMeshDeformation's name is the one its error message gives.

#include <maya/MStatus.h>
#include <maya/MString.h>
#include <maya/MFileObject.h>
#include <maya/MFnDagNode.h>
#include <maya/MGlobal.h>
#include <maya/MSelectionList.h>
#include <maya/MItSelectionList.h>
#include <stdio.h>
#include <string.h>
#include "stdlith.h"
#include "AbcTranslator.h"


// 0x1001c700: the indent of DebugPrintNode's lines.
static int g_nDebugIndent;

// 0x1001c704: set to zero by the constructor, read nowhere.
static int g_nUnknown_1001c704;


// 0x100074a0
CAbcTranslator::CAbcTranslator()
{
	g_nUnknown_1001c704 = 0;
}


// 0x10007530
CAbcTranslator::~CAbcTranslator()
{
}


// 0x10007590
void* CAbcTranslator::creator()
{
	return new CAbcTranslator;
}


// 0x100075f0: writes the scene, or its selection, as a LithTech model. The
// options string is the name of the animation.
// Near: the shipped code keeps zero in ebx (the EH states, the count and
// pModel tests, kSuccess) where ours uses immediates; the rest is the same.
MStatus CAbcTranslator::writer(const MFileObject &file, const MString &optionsString,
	FileAccessMode mode)
{
	MStatus stat;
	MString filename = file.fullName();
	BOOL bExportSelected = FALSE;
	char animName[2048];
	Model *pModel;

	if (mode == kExportActiveAccessMode)
		bExportSelected = TRUE;

	CExpScene scene;

	if (m_GeometryBuilder.Build(scene, bExportSelected))
	{
		if (scene.m_pRoot->m_Tris.GetSize() <= 0)
		{
			stat.perror("Error: no valid geometry was found");
		}
		else
		{
			CopyAnimName(animName, optionsString.asChar(), sizeof(animName));

			if (!m_AnimationBuilder.Build(&scene, animName, bExportSelected))
			{
				stat.perror("Unable to build animation");
			}
			else
			{
				pModel = ConvertScene(&scene, TRUE);
				if (!pModel)
				{
					stat.perror("Unable to convert geometry");
				}
				else
				{
					switch (AddSceneAnimations(&scene, pModel, TRUE))
					{
						case 1:
							stat.perror("Unable to add animation: geometry does not match");
							break;

						case 2:
							stat.perror("Unable to add animation: invalid animation");
							break;

						default:
							pModel->m_Unknown_d4 = 1;
							if (SaveModel(filename.asChar(), pModel))
								return MS::kSuccess;
							break;
					}
				}
			}
		}
	}

	return MS::kFailure;
}


// 0x10007780: copies the animation name out of the options string, without
// the ';' that may start it.
void CAbcTranslator::CopyAnimName(char *pDest, const char *pSrc, int maxLen)
{
	int len;

	if (!pDest || !pSrc)
		return;

	memset(pDest, 0, maxLen);

	len = strlen(pSrc);
	if ((int)strlen(pSrc) > maxLen)
		len = maxLen;

	if (len > 0)
	{
		if (*pSrc == ';')
		{
			len--;
			pSrc++;
			strncpy(pDest, pSrc, len);
		}
		else
		{
			strncpy(pDest, pSrc, len);
		}
	}

	pDest[maxLen - 1] = 0;
}


// 0x100077f0: a node whose name starts with "d_" is a mesh deformation.
BOOL IsMeshDeformation(MObject node)
{
	MStatus stat;
	MFnDagNode dagNode(node, &stat);
	const char *pName;

	if (!stat)
	{
		stat.perror("CAnimationBuilder::IsMeshDeformation(...) - Error Attaching MFnDagNode");
		return FALSE;
	}

	MString name = dagNode.name();
	pName = name.asChar();
	if (pName && strlen(pName) >= 2 && strncmp(pName, "d_", 2) == 0)
		return TRUE;

	return FALSE;
}


// 0x10007920: moves the DAG iterator to the first selected DAG node.
// Returns FALSE if nothing is selected or the iterator does not reach it.
BOOL FindSelectedNode(MItDag *pDagIt)
{
	MSelectionList selection;

	MGlobal::getActiveSelectionList(selection);
	MItSelectionList selIt(selection, MFn::kDagNode);

	if (!selection.isEmpty())
	{
		MObject selNode;
		selIt.getDependNode(selNode);

		while (!pDagIt->isDone())
		{
			if (pDagIt->item() == selNode)
				return TRUE;

			pDagIt->next();
		}
	}

	return FALSE;
}


// 0x10007aa0
BOOL CAbcTranslator::SaveModel(const char *pFilename, Model *pModel)
{
	CMoFileIO file;

	if (!file.Open(pFilename, "wb"))
		return FALSE;

	if (pModel)
	{
		SaveModelFile(pModel, file);
		DestroyModel(pModel);
	}

	file.Close();
	return TRUE;
}


// 0x10007b60: writes a node's name and type to the debugger.
void DebugPrintNode(MObject node)
{
	MFnDagNode dagNode(node);
	MString name = dagNode.name();
	MFn::Type type = node.apiType();
	const char *pName = name.asChar();
	char *pIndent, *pLine;

	pIndent = new char[g_nDebugIndent + 1];
	memset(pIndent, 0, g_nDebugIndent + 1);
	memset(pIndent, ' ', g_nDebugIndent);

	pLine = new char[strlen(pName) + g_nDebugIndent + 256];
	sprintf(pLine, "%s%s (%d)\r\n", pIndent, pName, type);
	OutputDebugString(pLine);

	delete pIndent;
	delete pLine;
}


// 0x10007ca0
void DebugIndent()
{
	g_nDebugIndent += 2;
}


// 0x10007cb0
void DebugUnindent()
{
	g_nDebugIndent -= 2;
	if (g_nDebugIndent < 0)
		g_nDebugIndent = 0;
}


// 0x10007cd0
bool CAbcTranslator::haveReadMethod() const
{
	return false;
}


// 0x10007ce0
bool CAbcTranslator::haveWriteMethod() const
{
	return true;
}


// 0x10007cf0
MString CAbcTranslator::defaultExtension() const
{
	return "abc";
}


// 0x10007ce0 (the same code as haveWriteMethod: the link folds the two)
bool CAbcTranslator::canBeOpened() const
{
	return true;
}


// 0x10007d20
MPxFileTranslator::MFileKind CAbcTranslator::identifyFile(const MFileObject &file,
	const char *buffer, short size) const
{
	return kNotMyFileType;
}
