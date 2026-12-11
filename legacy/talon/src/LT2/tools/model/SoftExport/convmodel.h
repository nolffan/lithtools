// convmodel.h -- module "X" of the LithTech Softimage|3D model exporter
// (LithExport.dll, 2000): the exporter's Model class (ConvModel), its
// nodes and its animation nodes. convmodel.cpp has their functions;
// convmodel_soft.h derives the converter's classes from them.
//
// talon: no image gives the name of this file or of its classes: the
// names are ours (convmodel.cpp tells why). The offsets are NOLF's debug
// image's (progress/LithExport-nolf_map.md); AvP2's release image uses
// the same ones.

#ifndef __CONVMODEL_H__
#define __CONVMODEL_H__

#include "bdefs.h"
#include "model.h"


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


#endif  // __CONVMODEL_H__
