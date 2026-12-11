// ExpScene.h -- the exporter's scene: what the builders read out of Maya,
// before it is converted to a LithTech model (LithMayaExport.mll, 1999).
//
// talon: written from the image (progress/LithMayaExport_map.md, objects
// 2 and 3). ExpScene.cpp has the classes' functions (0x100010d0..
// 0x10001930), ExpConvert.cpp the conversion to a model (0x10001930..
// 0x100027c0). No image gives a name of a class, a field or a file: they
// are ours. CExpString is exportutils.h's ExportString.

#ifndef __EXPSCENE_H__
#define __EXPSCENE_H__

#include "bdefs.h"
#include "exportutils.h"
#include "model.h"


class CExpNode;
class CExpAnimNode;


// A triangle of a mesh: 0x24 bytes. The geometry builder news them.
class CExpTri
{
public:
	DWORD			m_Indices[3];		// 0x00: into its node's m_Verts
	ModelTriUVs		m_UVs;				// 0x0c
};


// A node's transform at one key: 0x1c bytes. The animation builder news
// them.
class CExpTransform
{
public:
	DVector			m_Pos;				// 0x00
	DRotation		m_Rot;				// 0x0c
};


// A node of the scene: 0x38 bytes, a vtable (0x10016294) with the virtual
// destructor only. The scene has one, the root; the geometry builder news
// the others (0x10009c8b).
class CExpNode
{
public:
								CExpNode();				// 0x10001460
	virtual						~CExpNode();			// 0x10001590, its deleting form 0x10001570

	void						Term();					// 0x10001640

	ExportString				m_Name;					// 0x04
	DWORD						m_Flags;				// 0x0c: MNODE_ (model.h)
	CMoArray<CExpNode*>			m_Children;				// 0x10
	CMoArray<CExpTri*>			m_Tris;					// 0x1c
	CMoArray<DVector>			m_Verts;				// 0x28
	DWORD						m_iFirstVert;			// 0x34: the index of m_Verts[0] in the model (ConvertGeometry)
};


// A node's track in an animation: 0x30 bytes, no vtable. The animation
// has one, the root; the animation builder news the others (0x100081a1).
class CExpAnimNode
{
public:
								CExpAnimNode();			// 0x100010d0
								~CExpAnimNode();		// 0x100011c0

	void						Term();					// 0x10001260

	// Sets m_iNextChild to 0 in this node and the nodes under it
	// (0x10001340). The animation builder calls it before each key.
	void						ResetNextChild();

	CMoArray<CExpTransform*>	m_Transforms;			// 0x00: one for each key
	CMoArray<CMoArray<DVector>*>	m_VertFrames;		// 0x0c: the vertices at each key (MNODE_DEFORMATION)
	CExpAnimNode				*m_pParent;				// 0x18
	CExpNode					*m_pNode;				// 0x1c
	CMoArray<CExpAnimNode*>		m_Children;				// 0x20
	DWORD						m_iNextChild;			// 0x2c: the child that the next key reads (the animation builder, 0x10008573)
};


// An animation: 0x48 bytes, a vtable (0x10016290) with the virtual
// destructor only. The animation builder news it (0x10007dcd: its
// constructor is inline there).
class CExpAnim
{
public:
								CExpAnim() {}
	virtual						~CExpAnim();			// 0x10001370, its deleting form 0x10001440

	ExportString				m_Name;					// 0x04
	CMoArray<DWORD*>			m_Keys;					// 0x0c: the keys' times (ms)
	CExpAnimNode				m_RootNode;				// 0x18
};


// The scene: 0x48 bytes. The translator has it on the stack.
class CExpScene
{
public:
								CExpScene();			// 0x100016f0
								~CExpScene();			// 0x10001780

	void						Term();					// 0x100017f0

	// 0x10008080 (the animation builder's copy).
	CExpNode*					GetRoot()	{return m_pRoot;}

	CMoArray<CExpAnim*>			m_Anims;				// 0x00
	CExpNode					m_RootNode;				// 0x0c
	CExpNode					*m_pRoot;				// 0x44: &m_RootNode
};


// The conversion of a scene to a LithTech model (ExpConvert.cpp).

// Makes a model of the scene's geometry (and of no animation).
Model*	ConvertScene(CExpScene *pScene, BOOL bRemoveNodes);					// 0x10001930

// Adds the scene's animations to pModel. Returns 0, 1 (the scene's
// geometry is not pModel's) or 2 (an animation is not valid).
int		AddSceneAnimations(CExpScene *pScene, Model *pModel, BOOL bRemoveNodes);	// 0x10001d00

#endif  // __EXPSCENE_H__
