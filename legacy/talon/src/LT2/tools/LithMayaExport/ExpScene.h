// ExpScene.h -- the exporter's scene: what the builders read out of Maya,
// before it is converted to a LithTech model (LithMayaExport.mll, 1999).
//
// talon: a stand-in. The layouts are the image's (the constructor at
// 0x100016f0, the destructor at 0x10001780, the node's at 0x10001460 and
// 0x10001590), but the code at 0x10001000..0x10002730 that defines these
// classes is not written yet, and every name here is ours. Only what the
// written code uses is declared.

#ifndef __EXPSCENE_H__
#define __EXPSCENE_H__

#include <maya/MTypes.h>

// The LithTech 1.x model (the code at 0x10002be0.., not written yet).
class Model
{
public:
	unsigned char	m_Unknown_00[0xd4];
	DWORD			m_Unknown_d4;		// the writer sets it to 1 before the save
};

// A node of the scene: 0x38 bytes, with a vtable (0x10016294).
class CExpNode
{
public:
	virtual			~CExpNode();

	unsigned char	m_Unknown_04[0x1c];
	DWORD			m_nUnknown_20;		// the element count of an array at 0x1c
	unsigned char	m_Unknown_24[0x14];
};

// The scene: 0x48 bytes.
class CExpScene
{
public:
					CExpScene();
					~CExpScene();

	unsigned char	m_Unknown_00[0x0c];	// an array of the animations
	unsigned char	m_RootNode[0x38];	// a CExpNode
	CExpNode		*m_pRoot;			// 0x44: &m_RootNode
};

// The conversion of a scene to a LithTech model (the names ours).
Model*	ConvertScene(CExpScene *pScene, BOOL bUnknown);				// 0x10001930
int		AddSceneAnimations(CExpScene *pScene, Model *pModel, BOOL bUnknown);	// 0x10001d00
void	SaveModelFile(Model *pModel, class CAbstractIO &file);		// 0x100068a0
void	DestroyModel(Model *pModel);								// 0x100052f0

#endif  // __EXPSCENE_H__
