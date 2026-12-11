// model.h -- the LithTech 1.x model (LithMayaExport.mll, 1999): the model
// library's classes (objects 4 to 6, 0x100027c0..0x10007380) and the
// functions that the scene's conversion (ExpConvert.cpp) and the builders
// use.
//
// talon: no source of the 1999 library is known. The class names are LT2's
// (src/LT2/tools/shared/model/model.h, its descendant); the field and
// function names are LT2's where LT2 has the same thing, and ours where it
// has not. The offsets and sizes are the image's. A field that no code of
// the image explains is m_Unknown_xx.

#ifndef __MODEL_H__
#define __MODEL_H__

#include "bdefs.h"
#include "modelcallbacks.h"


class Model;
class ModelNode;
class ModelAnim;
class AnimNode;


// The node flags (the scene's node flags, CExpNode::m_Flags, are the same).
#define MNODE_REMOVABLE		(1<<0)	// RemoveRemovableNodes removes it (0x10003e2d).
#define MNODE_TRIS			(1<<1)	// A mesh that does not deform (the geometry builder, 0x10009f0e; abc6.py's NODE_TRIS).
#define MNODE_DEFORMATION	(1<<2)	// Its vertices are animated (abc6.py's NODE_DEFORMATION).


// One string of the model (model_AddString, 0x100064c0): dalloc'd,
// strlen + 8 bytes, the newest first in Model::m_StringList.
struct ModelString
{
	ModelString		*m_pNext;			// 0x00
	char			m_String[4];		// 0x04
};


// A vertex: 0x1c bytes (Model::m_Verts).
class ModelVert
{
public:
	DVector			m_Vec;				// 0x00: in its node's space
	float			m_u, m_v;			// 0x0c: the TriStrips chunk writes them
	char			m_Normal[3];		// 0x14: compressed (x 127)
	unsigned char	m_iNode;			// 0x17: its node's index
	WORD			m_Replacements[2];	// 0x18: the LOD collapse targets
};


// A triangle: 10 bytes (Model::m_Tris).
class ModelTri
{
public:
	WORD			m_Indices[3];		// 0x00: into Model::m_Verts
	char			m_Normal[3];		// 0x06: compressed (x 127)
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
	DRotation		m_Quaternion;		// 0x0c: x, y, z (m_Vec), w (m_Spin)
};


// The keyframe of an animation: 0x2c bytes.
class AnimKeyFrame
{
public:
					AnimKeyFrame();		// 0x10002a70

	DWORD			m_Time;				// 0x00: in milliseconds
	DVector			m_vMin;				// 0x04: the bounding box
	DVector			m_vMax;				// 0x10
	char			*m_pString;			// 0x1c: the command string ("")
	unsigned char	m_Unknown_20;		// set to 0
	DWORD			m_Unknown_24;		// set to 0
	DWORD			m_Unknown_28;		// set to 0
};


// A node of the model: 0x38 bytes. Model has one (the root, 0x44); a node
// has its children in one array (dalloc'd: model_AllocNodes).
class ModelNode
{
public:
	// Inline (Model's constructor, 0x10002c0b). It does not set 0x24 and
	// 0x2c.
					ModelNode()
					{
						m_pName = "";
						m_vMin.Init();
						m_vMax.Init();
						m_DefVertices = NULL;
						m_nDefVertices = 0;
						m_NodeIndex = 0;
						m_Flags = 0;
						m_Children = NULL;
						m_nChildren = 0;
					}

	char			*m_pName;			// 0x00
	DVector			m_vMin;				// 0x04: the bounding box (the Nodes chunk)
	DVector			m_vMax;				// 0x10
	WORD			*m_DefVertices;		// 0x1c: the vertices it animates (MNODE_DEFORMATION)
	DWORD			m_nDefVertices;		// 0x20
	DWORD			m_Unknown_24;
	WORD			m_NodeIndex;		// 0x28
	unsigned char	m_Flags;			// 0x2a: MNODE_
	unsigned char	m_Unknown_2b;
	DWORD			m_ScratchData;		// 0x2c: RemoveNode's identifier of the node
	ModelNode		*m_Children;		// 0x30
	DWORD			m_nChildren;		// 0x34
};


// The track of one node in one animation: 0x34 bytes. ModelAnim has one
// (the root, 0x44); a node has its children in one array (dalloc_z'd).
class AnimNode
{
public:
	// Inline (ModelAnim's constructor, 0x10002ac4).
					AnimNode()
					{
						m_pNode = NULL;
						m_pAnim = NULL;
						m_pDefVertexData = NULL;
						m_Unknown_0c = 0;
						m_DefScale.Init();
						m_DefTranslation.Init();
						m_KeyFrames = NULL;
						m_pParent = NULL;
						m_Children = NULL;
					}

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


// An animation: 0x78 bytes.
class ModelAnim
{
public:
									ModelAnim();		// 0x10002aa0
									~ModelAnim();		// 0x10002b20

	void							Term();				// 0x10002b80

	char							*m_pName;			// 0x00: model_AddString's
	DWORD							m_AnimTime;			// 0x04: the last keyframe's time
	DVector							m_vDims;			// 0x08: half of the bounding box (AnimDims)
	AnimNode						**m_DefAnimNodes;	// 0x14: the nodes with MNODE_DEFORMATION (dalloc: 0x100056e0)
	DVector							m_vMin;				// 0x18
	DVector							m_vMax;				// 0x24
	DWORD							m_Unknown_30;		// set to 0
	CMoArray<AnimKeyFrame, NoCache>	m_KeyFrames;		// 0x34 (0xc bytes: NoCache takes 4)
	AnimNode						**m_AnimNodes;		// 0x40: one for each node, by index (dalloc: 0x10005620)
	AnimNode						m_RootNode;			// 0x44
};


// The model: 0x100 bytes (CreateModel's new, 0x100052a6).
class Model
{
public:
									Model();			// 0x10002be0
									~Model();			// 0x10002d90

	ModelNode*						FindParent(ModelNode *pNode, ModelNode *pRoot, DWORD *index);	// 0x10002f60
	void							UnrotateAnimNode(ModelAnim *pAnim, AnimNode *pAnimNode);		// 0x10002fd0
	void							UnrotateNode(ModelNode *pNode);									// 0x100036a0
	void							UntranslateAnimNode(ModelAnim *pAnim, AnimNode *pAnimNode);		// 0x100036f0
	void							UntranslateNode(ModelNode *pNode);								// 0x10003810
	BOOL							RemoveNode(ModelNode *pNode);									// 0x10003860

	// 0x10003e10: removes the MNODE_REMOVABLE nodes. Returns FALSE if one
	// can't be removed.
	BOOL							RemoveRemovableNodes();

	DLink							m_Link;				// 0x00: m_pData is the model
	char							*m_pFilename;		// 0x0c: ""
	DWORD							m_NodeListMemory;	// 0x10: the bytes of the flat and deformation node lists (0x10005410, 0x10005550)
	DWORD							m_DataMemory;		// 0x14: the bytes of the anim node lists, the transforms and the strings
	DVector							m_vMin;				// 0x18: the bounding box (Geometry; 0x10006be0)
	DVector							m_vMax;				// 0x24
	DWORD							m_Unknown_30;		// set to 0
	CModelCallbackList				m_Callbacks;		// 0x34
	DWORD							m_Unknown_3c;
	DWORD							m_Unknown_40;		// set to 0
	ModelNode						m_RootNode;			// 0x44
	ModelNode						**m_FlatNodeList;	// 0x7c
	DWORD							m_nNodes;			// 0x80
	ModelNode						**m_DefNodes;		// 0x84: the nodes with MNODE_DEFORMATION (0x10005550)
	DWORD							m_nDefNodes;		// 0x88
	DWORD							m_nDWordNodes;		// 0x8c: (m_nNodes + 3) / 4
	DWORD							m_nVerts;			// 0x90
	ModelVert						*m_Verts;			// 0x94
	DWORD							m_nNormalVerts;		// 0x98: the full-detail vertices
	DWORD							m_nTris;			// 0x9c
	ModelTri						*m_Tris;			// 0xa0
	ModelTriUVs						*m_TriUVs;			// 0xa4: one for each triangle
	void							*m_Unknown_a8;		// dfree'd by the destructor
	DWORD							m_nLODs;			// 0xac (Geometry: abc6.py's NumLODs)
	float							m_Unknown_b0;		// 200.0
	float							m_Unknown_b4;		// 7.0
	float							m_Unknown_b8;		// 200000.0
	DWORD							m_Unknown_bc;		// set to 0
	WORD							*m_VertexStartNum;	// 0xc0 (abc6.py's VertexStartNum: m_nLODs + 1 of them)
	DMatrix							*m_Transforms;		// 0xc4: one for each node (0x100057a0)
	DWORD							m_nTransforms;		// 0xc8
	char							*m_CommandString;	// 0xcc: the Header chunk's
	ModelString						*m_StringList;		// 0xd0: model_AddString's strings
	DWORD							m_Unknown_d4;		// 1: the TransformInfo chunk writes it; when set, the transforms negate the root's row 2
	float							m_DrawIndexedDist;	// 0xd8: g_CV_DefaultDrawIndexedDist
	DWORD							*m_TriStripDWords;	// 0xdc: the TriStrips chunk (only if not NULL)
	DWORD							m_nTriStripDWords;	// 0xe0
	WORD							*m_TriStripWords;	// 0xe4
	DWORD							m_nTriStripWords;	// 0xe8
	ModelTri						**m_TriStripTris;	// 0xec
	DWORD							m_nTriStripTris;	// 0xf0
	CMoArray<ModelAnim*, NoCache>	m_Anims;			// 0xf4 (0xc bytes: NoCache takes 4)
};


// The model library's functions that the other objects call. All the
// names are ours.

Model*		CreateModel();												// 0x10005290: new Model
void		DestroyModel(Model *pModel);								// 0x100052f0
void		SaveModelFile(Model *pModel, CAbstractIO &file);			// 0x100068a0

// Frees a node's animated vertex list and, recursively, its children.
void		model_TermNode(ModelNode *pNode);							// 0x10005330

// Frees a track's keyframes, vertex data and, recursively, its children.
void		model_TermAnimNode(AnimNode *pNode);						// 0x10005390

// Allocates nNodes zeroed nodes, their names "" (dalloc).
ModelNode*	model_AllocNodes(DWORD nNodes);								// 0x10006570

// Returns the model's copy of a string.
char*		model_AddString(Model *pModel, const char *pStr);			// 0x100064c0

// What ConvertScene and RemoveNode call after the geometry, in this order.
void		model_SetupFlatNodeList(Model *pModel);						// 0x10005410: m_FlatNodeList, m_nNodes, m_nDWordNodes
void		model_Unknown_10005550(Model *pModel);						// m_DefNodes, m_nDefNodes
void		model_Unknown_100057a0(Model *pModel);						// m_Transforms, m_nTransforms
void		model_Unknown_100045e0(Model *pModel);
void		model_BuildTriangleNormals(Model *pModel);					// 0x10004490
void		model_BuildVertexNormals(Model *pModel);					// 0x100041d0: 127.0, 1/127

// For each animation (BuildAnim, 0x10002020; RemoveNode).
void		model_SetupAnimNodeList(Model *pModel, ModelAnim *pAnim);	// 0x10005620: m_AnimNodes
void		model_Unknown_100056e0(Model *pModel, ModelAnim *pAnim);	// m_DefAnimNodes
void		model_GetAnimBounds(Model *pModel, ModelAnim *pAnim, DVector *pMin, DVector *pMax);	// 0x10006400

// Copies pSrc's keyframes and tracks into pDest (AddSceneAnimations).
BOOL		model_CopyAnim(Model *pModel, ModelAnim *pDest, ModelAnim *pSrc);	// 0x10006650

#endif  // __MODEL_H__
