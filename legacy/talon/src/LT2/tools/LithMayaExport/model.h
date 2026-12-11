// model.h -- the LithTech 1.x model (LithMayaExport.mll, 1999): the parts
// of the model library (objects 4 to 6, 0x100027c0..0x10007380) that the
// scene's conversion (ExpConvert.cpp) uses.
//
// talon: no source of the 1999 library is known. The class names are LT2's
// (src/LT2/tools/shared/model/model.h, its descendant); the field and
// function names are ours where LT2 has no equivalent. The offsets and
// sizes are the image's. Fields that the scene does not use are
// m_Unknown_xx: the model library's code tells what they are.

#ifndef __MODEL_H__
#define __MODEL_H__

#include "bdefs.h"


class Model;
class ModelNode;
class ModelAnim;
class AnimNode;


// The node flags (the scene's node flags, CExpNode::m_Flags, are the same).
#define MNODE_REMOVABLE		(1<<0)	// RemoveRemovableNodes removes it (0x10003e2d).
#define MNODE_DEFORMATION	(1<<2)	// Its vertices are animated (abc6.py's NODE_DEFORMATION).


// A vertex: 0x1c bytes (Model::m_Verts).
class ModelVert
{
public:
	DVector			m_Vec;				// 0x00: in its node's space
	unsigned char	m_Unknown_0c[0xb];
	unsigned char	m_iNode;			// 0x17: its node's index
	DWORD			m_Unknown_18;
};


// A triangle: 10 bytes (Model::m_Tris).
class ModelTri
{
public:
	WORD			m_Indices[3];		// 0x00: into Model::m_Verts
	unsigned char	m_Unknown_06[3];
	unsigned char	m_iNode;			// 0x09: its node's index
};


// The texture coordinates of a triangle's three corners: 0x18 bytes
// (Model::m_TriUVs; the scene's triangles have one, CExpTri::m_UVs).
struct UVPair
{
	float	u, v;
};

struct ModelTriUVs
{
	UVPair	m_UVs[3];
};


// A node's transform at one keyframe: 0x1c bytes.
class NodeKeyFrame
{
public:
	DVector			m_Translation;		// 0x00
	DRotation		m_Quaternion;		// 0x0c
};


// The keyframe of an animation: 0x2c bytes. Its constructor is the model
// library's (0x10002a70).
class AnimKeyFrame
{
public:
					AnimKeyFrame();		// 0x10002a70

	DWORD			m_Time;				// 0x00: in milliseconds
	unsigned char	m_Unknown_04[0x28];
};


// A node of the model: 0x38 bytes. Model has one (the root, 0x44); a node
// has its children in one array (dalloc'd: model_AllocNodes).
class ModelNode
{
public:
	char			*m_pName;			// 0x00
	unsigned char	m_Unknown_04[0x18];
	WORD			*m_DefVertices;		// 0x1c: the vertices it animates (MNODE_DEFORMATION)
	DWORD			m_nDefVertices;		// 0x20
	DWORD			m_Unknown_24;
	WORD			m_NodeIndex;		// 0x28
	unsigned char	m_Flags;			// 0x2a: MNODE_
	unsigned char	m_Unknown_2b;
	DWORD			m_Unknown_2c;
	ModelNode		*m_Children;		// 0x30
	DWORD			m_nChildren;		// 0x34
};


// The track of one node in one animation: 0x34 bytes. ModelAnim has one
// (the root, 0x44); a node has its children in one array (dalloc_z'd).
class AnimNode
{
public:
	ModelNode		*m_pNode;			// 0x00
	ModelAnim		*m_pAnim;			// 0x04
	unsigned char	*m_pDefVertexData;	// 0x08: 3 bytes for each animated vertex at each keyframe
	DWORD			m_Unknown_0c;
	DVector			m_DefScale;			// 0x10: a vertex is byte * m_DefScale + m_DefTranslation
	DVector			m_DefTranslation;	// 0x1c
	NodeKeyFrame	*m_KeyFrames;		// 0x28: one for each AnimKeyFrame
	AnimNode		*m_pParent;			// 0x2c
	AnimNode		*m_Children;		// 0x30: m_pNode->m_nChildren of them
};


// An animation: 0x78 bytes. Its constructor is the model library's
// (0x10002aa0).
class ModelAnim
{
public:
									ModelAnim();		// 0x10002aa0

	char							*m_pName;			// 0x00: model_AddString's
	DWORD							m_AnimTime;			// 0x04: the last keyframe's time
	DVector							m_vDims;			// 0x08: half of the bounding box
	DWORD							m_Unknown_14;
	DVector							m_vMin;				// 0x18
	DVector							m_vMax;				// 0x24
	DWORD							m_Unknown_30;
	CMoArray<AnimKeyFrame, NoCache>	m_KeyFrames;		// 0x34 (0xc bytes: NoCache takes 4)
	DWORD							m_Unknown_40;
	AnimNode						m_RootNode;			// 0x44
};


// The model: 0x100 bytes (CreateModel's new, 0x100052a6). Its constructor
// (0x10002be0) and destructor (0x10002d90) are the model library's.
class Model
{
public:
									Model();			// 0x10002be0
									~Model();			// 0x10002d90

	// 0x10003e10: removes the MNODE_REMOVABLE nodes. Returns FALSE if one
	// can't be removed.
	BOOL							RemoveRemovableNodes();

	unsigned char					m_Unknown_00[0x44];
	ModelNode						m_RootNode;			// 0x44
	ModelNode						**m_FlatNodeList;	// 0x7c
	DWORD							m_nNodes;			// 0x80
	unsigned char					m_Unknown_84[0xc];
	DWORD							m_nVerts;			// 0x90
	ModelVert						*m_Verts;			// 0x94
	DWORD							m_nNormalVerts;		// 0x98: the full-detail vertices
	DWORD							m_nTris;			// 0x9c
	ModelTri						*m_Tris;			// 0xa0
	ModelTriUVs						*m_TriUVs;			// 0xa4: one for each triangle
	unsigned char					m_Unknown_a8[0x18];
	WORD							*m_VertexStartNum;	// 0xc0 (abc6.py's VertexStartNum)
	unsigned char					m_Unknown_c4[0x10];
	DWORD							m_Unknown_d4;		// the writer sets it to 1 before the save
	unsigned char					m_Unknown_d8[0x1c];
	CMoArray<ModelAnim*, NoCache>	m_Anims;			// 0xf4 (0xc bytes: NoCache takes 4)
};


// The model library's functions that the scene's conversion calls. All the
// names are ours.

Model*		CreateModel();												// 0x10005290: new Model
void		DestroyModel(Model *pModel);								// 0x100052f0
void		SaveModelFile(Model *pModel, CAbstractIO &file);			// 0x100068a0

// Allocates nNodes zeroed nodes, their names "" (dalloc).
ModelNode*	model_AllocNodes(DWORD nNodes);								// 0x10006570

// Returns the model's copy of a string.
char*		model_AddString(Model *pModel, const char *pStr);			// 0x100064c0

// What ConvertScene calls after the geometry, in this order. The names
// tell what each one seems to do; the model library's code tells more.
void		model_SetupFlatNodeList(Model *pModel);						// 0x10005410: m_FlatNodeList, m_nNodes
void		model_Unknown_10005550(Model *pModel);						// 0x84, 0x88
void		model_Unknown_100057a0(Model *pModel);						// 0xc4, 0xc8
void		model_Unknown_100045e0(Model *pModel);
void		model_BuildTriangleNormals(Model *pModel);					// 0x10004490
void		model_BuildVertexNormals(Model *pModel);					// 0x100041d0: 127.0, 1/127

// For each animation (BuildAnim, 0x10002020).
void		model_SetupAnimNodeList(Model *pModel, ModelAnim *pAnim);	// 0x10005620: the anim's 0x40
void		model_Unknown_100056e0(Model *pModel, ModelAnim *pAnim);	// the anim's 0x14
void		model_GetAnimBounds(Model *pModel, ModelAnim *pAnim, DVector *pMin, DVector *pMax);	// 0x10006400

// Copies pSrc's keyframes and tracks into pDest (AddSceneAnimations).
void		model_CopyAnim(Model *pModel, ModelAnim *pDest, ModelAnim *pSrc);	// 0x10006650

#endif  // __MODEL_H__
