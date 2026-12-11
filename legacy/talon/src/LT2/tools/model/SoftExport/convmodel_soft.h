// convmodel_soft.h -- the Softimage|3D scene to Model converter of the
// LithTech Softimage|3D model exporter (LithExport.dll, 2000).
//
// talon: the image's asserts name its source file
// (d:\proj\nolf\lt2\tools\model\softexport\convmodel_soft.cpp) and the
// members its code uses (m_pScene, pNode->m_Elem, pNode->m_CtrlVertices,
// pNode->m_ModelType, pNode->m_AnimNodes, pNode->m_Envelopes,
// pEnv->m_Weights, pPiece->m_Verts, pPiece->m_Tris). The class names and
// the other member names are ours: the image does not give them.
// The offsets are NOLF's debug image's (progress/LithExport-nolf_map.md);
// AvP2's release image uses the same ones.

#ifndef __CONVMODEL_SOFT_H__
#define __CONVMODEL_SOFT_H__

#include "bdefs.h"
#include "model.h"
#include <SAA.h>


// The exporter's helpers (SE_MessageBox ...).
#include "softutils.h"

// talon: set from the "DebugMode" registry value by init (NOLF .data
// 0x100c9e20; init passes its address to 0x100517f0). The name is ours.
extern BOOL g_bDebugMode;


// talon: the image's DEBUG helpers (NOLF 0x1000c1b0 and 0x1000c220):
// each call passes (the result, the expression's text, __LINE__), and the
// helper prints "DEBUG: '%s' returned %d (line %d)." when g_bDebugMode is
// set and the result is a failure (an SAA error: not 0; a BOOL: 0). The
// caller tests the result that the helper returns.
int		CheckSAAResult(int result, const char *pExpr, int line);
int		CheckBoolResult(int result, const char *pExpr, int line);

#define SAA_CHECK(x)	CheckSAAResult((x), #x, __LINE__)
#define BOOL_CHECK(x)	CheckBoolResult((x), #x, __LINE__)


class SoftNode;


// ------------------------------------------------------------------------
// ConvNode: the node of module "X" (convmodel.cpp), 0x118
// bytes. talon: its constructor NOLF 0x100091c0 (ModelNode(pModel), then
// m_iPiece = -1, m_Scale (1,1,1), m_AnimNodes.Init(0, 0)); its vtable
// 0x100c00a4: the destructor (0x10009b90), ModelNode's
// ChangeVertexReferences, AllocateSameKind and SetModel. Created by
// ConvModel::AllocateNodes (0x118 new at 0x10007015).
// ------------------------------------------------------------------------
class ConvNode : public ModelNode
{
public:

					// AvP2 0x10003390 (inline).
					ConvNode(Model *pModel) : ModelNode(pModel)
					{
						m_iPiece = (DWORD)-1;
						m_Scale.Init(1.0f, 1.0f, 1.0f);
						m_AnimNodes.Init(0, 0);
					}

					// AvP2 0x10003770 (inline), its deleting form 0x10003740.
	virtual			~ConvNode()
					{
						SetName(NULL);
					}

public:

	// The index of the node's piece, or -1 (0xb4).
	DWORD			m_iPiece;

	CMoArray<AnimNode*>	m_AnimNodes;	// 0xb8 (Append(pAnimNode), 0x1000f171)
	LTVector		m_Scale;		// 0xcc
	LTMatrix		m_Matrix;		// 0xd8 (talon: name ours)
};


// ------------------------------------------------------------------------
// ConvAnimNode: the animation node of module "X", 0x30 bytes: AnimNode
// and a vtable of its own (AvP2 0x1003421c). talon: the name is ours.
// ------------------------------------------------------------------------
class ConvAnimNode : public AnimNode
{
public:

						// AvP2 0x10003270 (inline).
						ConvAnimNode(ModelAnim *pAnim, AnimNode *pParent) : AnimNode(pAnim, pParent) {}

	// AvP2 0x100032c0 (inline).
	virtual AnimNode*	AllocateSameKind(ModelAnim *pAnim, AnimNode *pParent)
	{
		return new ConvAnimNode(pAnim, pParent);
	}
};


// ------------------------------------------------------------------------
// ConvAnim: a ModelAnim with one more function (AvP2 0x1000208d), which
// nothing calls. talon: the name is ours.
// ------------------------------------------------------------------------
class ConvAnim : public ModelAnim
{
public:

	// Adds a keyframe at time, in time order, unless there is one.
	void				AddKeyFrame(DWORD time);
};


// ------------------------------------------------------------------------
// ConvModel: the model of module "X" (convmodel.cpp), 0x2c4
// bytes: Model and a vtable of its own. talon: its constructor NOLF
// 0x10006bc0 (Model(&g_DefAlloc, &g_DefAlloc)), its vtable 0x100c001c
// (AvP2 0x10034200), 7 slots. The virtual functions' names are ours.
// ------------------------------------------------------------------------
class ConvModel : public Model
{
public:

						// AvP2 0x10002410 (inline: a COMDAT after convmodel.cpp's code).
						ConvModel() : Model(&g_DefAlloc, &g_DefAlloc) {}
						// AvP2 0x100037e0 (inline), its deleting form 0x10003800.
	virtual				~ConvModel() {}					// NOLF 0x10009d00

	// Slot 1 (NOLF 0x10006d40): PrecalcNodeLists, slot 4 for each
	// animation, then the normals.
	virtual BOOL		ProcessModel(BOOL bArg1, BOOL bArg2);

	// Slot 2 (NOLF 0x10006fb0): sizes the array and news a node for each
	// element (ConvNode here, SoftNode in ConvModel_Soft).
	virtual BOOL		AllocateNodes(CMoArray<ModelNode*, NoCache> &nodes, DWORD nNodes);

	// Slot 3 (NOLF 0x10007100): the same for 0x30-byte anim nodes.
	virtual BOOL		AllocateAnimNodes(CMoArray<AnimNode*, NoCache> &nodes, DWORD nNodes, ModelAnim *pAnim, AnimNode *pParent);

	// Slot 4 (NOLF 0x10006c20).
	virtual BOOL		ProcessAnim(DWORD iAnim);

	// Slot 5 (NOLF 0x10007250): the index of the node of a piece, or -1.
	virtual DWORD		FindPieceNodeIndex(DWORD iPiece);

	// Slot 6 (NOLF 0x100072e0): the node of a piece, or NULL.
	virtual ConvNode*	FindPieceNode(DWORD iPiece);

	// NOLF 0x10005c40: negates the nodes' z axis.
	void				FlipAxisZ();
	// AvP2 0x100017d0 and 0x100019e8 (nothing calls them).
	void				FlipAxisY();
	void				FlipAxisX();

	// AvP2 0x10001c77, NOLF 0x10006820: adds pSrc's animations to this
	// model. Returns 0, 1 (the geometry is different) or 2 (bad animation
	// data).
	int					AddAnims(Model *pSrc);

	// AvP2 0x10001c00: removes the nodes that pOther does not have.
	void				RemoveNodesNotIn(Model *pOther);
};


// ------------------------------------------------------------------------
// EnvVert: one vertex of an envelope, 0x20 bytes (the 0x20 stride of
// m_Weights, NOLF 0x10016e10). talon: m_iVert at 0 (compared with vertex
// indices, 0x1000c3e0, 0x1000c480), the weight at 4 (0x1000ff55), two
// LTVectors (the implicit constructor 0x100103a0 constructs two).
// ------------------------------------------------------------------------
struct EnvVert
{
	DWORD			m_iVert;
	float			m_Weight;
	LTVector		m_vLocal;	// 8
	LTVector		m_vModel;	// 0x14
};


// ------------------------------------------------------------------------
// Envelope: 0x14 bytes (the 0x14 new at NOLF 0x10010693). talon: no
// user-declared constructor or destructor: the implicit ones (0x10010400,
// 0x100104c0, and ??_G 0x10010450) are in .text after their first user
// (0x1000fb90), not in the COMDATs.
// ------------------------------------------------------------------------
class Envelope
{
public:

	// NOLF 0x1000c3e0: the vertex of the envelope with index iVert, or
	// NULL.
	EnvVert*			FindVert(DWORD iVert);

public:

	DWORD						m_iPiece;	// 0
	CMoArray<EnvVert, NoCache>	m_Weights;	// 4
};


// ------------------------------------------------------------------------
// SoftNode: 0x15c bytes (the 0x15c news at NOLF 0x1000cbe5 and in init).
// talon: its constructor NOLF 0x100126a0 (inline), its vtable 0x100c1350:
// the destructor 0x10012870 (its scalar deleting destructor), ChangeVertexReferences 0x1000c480, ModelNode's
// AllocateSameKind and SetModel.
// ------------------------------------------------------------------------
class SoftNode : public ConvNode
{
public:

						SoftNode(Model *pModel) : ConvNode(pModel) {}
	virtual				~SoftNode() {}	// talon: it sets the vtable (0x100128e0): declared

	virtual void		ChangeVertexReferences(PieceLOD *pPiece, uint32 iFrom, uint32 iTo);	// 0x1000c480

	SoftNode*			GetChild(uint32 index)	{return (SoftNode*)m_Children[index];}
	DWORD				NumEnvelopes()			{return m_Envelopes.GetSize();}		// 0x10012760
	Envelope*			GetEnvelope(DWORD i)	{return m_Envelopes[i];}			// 0x100127b0

	// NOLF 0x1000c5c0: sets the keyframe iKeyframe of pAnimNode and its
	// children relative to the parent transform.
	void				SetupKeyframe(AnimNode *pAnimNode, LTMatrix mParent, DWORD iKeyframe);

	// NOLF 0x1000c710: appends this node and all its children to list.
	void				AddToList(CMoArray<SoftNode*> &list);

	// NOLF 0x1000c7b0: the index of pVert in m_CtrlVertices.
	BOOL				FindCtrlVertex(SAA_SubElem *pVert, DWORD *pIndex);

public:

	SAA_EnvType					m_EnvType;		// 0x118
	SAA_ModelType				m_ModelType;	// 0x11c
	CMoArray<SAA_SubElem>		m_CtrlVertices;	// 0x120
	CMoArray<Envelope*>			m_Envelopes;	// 0x134
	SAA_Elem					m_Elem;			// 0x148
};


// ------------------------------------------------------------------------
// ConvModel_Soft: 0x2c8 bytes, a local of init (NOLF -0x374). talon: its
// constructor NOLF 0x10051030 (inline: ConvModel, then the vtable
// 0x100c27c8), its scalar deleting destructor 0x100510e0. The vtable is
// ConvModel's with slot 2 replaced (AllocateNodes, 0x1000cb80).
// ------------------------------------------------------------------------
class ConvModel_Soft : public ConvModel
{
public:

						ConvModel_Soft() {}

	// NOLF 0x1000c860: converts the scene into the model.
	BOOL				ConvertScene(SAA_Scene *pScene, BOOL bAnimOnly, char *pAnimName);

	virtual BOOL		AllocateNodes(CMoArray<ModelNode*, NoCache> &nodes, DWORD nNodes);	// 0x1000cb80

	SoftNode*			GetRootSoftNode()	{return (SoftNode*)GetRootNode();}
	SoftNode*			GetSoftNode(DWORD i)	{return (SoftNode*)GetNode(i);}	// 0x100129e0

	// NOLF 0x1000ccd0: the index of the position in positions nearest to
	// pPos.
	DWORD				FindClosestVertex(SAA_DVector *pPos, CMoArray<SAA_DVector> &positions);

	// NOLF 0x1000ce00: reads the geometry and texture coordinates of a
	// mesh node into its piece.
	BOOL				LoadGeometry(SoftNode *pNode);

	// The second half of convmodel_soft.cpp (NOLF 0x1000e0d0..0x10011910).
	BOOL				LoadNode(SAA_Elem *pElem, SoftNode *pNode, DWORD level);
	BOOL				LoadNodes(CMoArray<SAA_Elem> &elements);
	BOOL				ReadAnimation(char *pAnimName);
	BOOL				GetVertexWeights();
	void				SetupGlobalTransforms(BOOL bFlipZ);
	BOOL				SetupEnvelopeVerts();
	void				MarkRemoveableNodes(SoftNode *pNode);
	void				ApplyNodeScales();
	void				ResetNodeScales();

	// The other functions of that range (the names are ours).
	BOOL				FindKeyFrames(SoftNode *pNode, CMoArray<BOOL> &keyFrames, int startFrame, int endFrame);	// 0x1000ebd0
	BOOL				SetupAnimNodes(AnimNode *pAnimNode, SoftNode *pNode, DWORD nKeyframes);	// 0x1000f140
	BOOL				ReadTransforms(AnimNode *pAnimNode, SoftNode *pNode, DWORD iKeyframe);		// 0x1000f350
	BOOL				GetEnvelopes(SoftNode *pNode);												// 0x1000fb90
	BOOL				IsPieceEnveloped(DWORD iPiece);												// 0x10010510
	BOOL				SetDefaultEnvelopes();														// 0x100105e0
	void				SetupNodeTransforms(AnimNode *pAnimNode, DWORD iKeyframe, LTMatrix mParent, BOOL bNoNormalize);	// 0x10010910
	void				TransformPieceVerts(SoftNode *pNode);										// 0x10010ab0
	void				SetupEnvelopeVerts_R(SoftNode *pNode);										// 0x10010df0
	void				ApplyNodeScale(AnimNode *pAnimNode, LTMatrix mParent, DWORD iKeyframe);		// 0x10011280
	BOOL				BuildVertexWeights();														// 0x100115d0 (init calls it)

public:

	SAA_Scene			*m_pScene;		// 0x2c4
};


// NOLF 0x1000c290: reads a custom effect value (a .cus _SYMBOL) as a
// string.
class ExportString;
BOOL GetCusvalString(SAA_CustomValueList cusvals, const char *pName, ExportString *pStr);


#endif  // __CONVMODEL_SOFT_H__
