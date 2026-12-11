// model_ops.h -- the functions of the LithTech 1.x model library's objects
// 5 and 6 (LithMayaExport.mll, 1999: model_cleanup.cpp, model_ops.cpp)
// that model.h does not declare. model.h's model_Unknown_10005550 (the
// MNODE_DEFORMATION node list, Model::m_DefNodes), model_Unknown_100056e0
// (its tracks, ModelAnim::m_DefAnimNodes), model_Unknown_100057a0 (the
// transforms, Model::m_Transforms) and model_Unknown_100045e0 (the
// geometry's cleanup) are theirs too.
//
// talon: no source of the 1999 library is known. All the names are ours;
// the comments give the image's addresses.

#ifndef __MODEL_OPS_H__
#define __MODEL_OPS_H__

#include "model.h"


// model_cleanup.cpp (object 5): model.h declares its functions.

// model_ops.cpp (object 6).

// Frees a node's vertex list and its children (~Model, RemoveNode).
void		model_TermNode(ModelNode *pNode);							// 0x10005330

// Frees a track's keyframes, its vertex data and its children
// (ModelAnim's Term).
void		model_TermAnimNode(AnimNode *pNode);						// 0x10005390

// The transform of each node at a time between two keyframes, the
// keyframe iKey1 of pAnim1 and iKey2 of pAnim2. pMats has one for each
// node, in the order of the flat node list (0x100057f0).
void		model_SetupNodeTransforms(Model *pModel, ModelAnim *pAnim1, ModelAnim *pAnim2,
	DWORD iKey1, DWORD iKey2, float t, DMatrix *pMats);

// The vertices of the MNODE_DEFORMATION nodes at the same time
// (0x10006150).
void		model_SetupDefVertices(Model *pModel, ModelAnim *pAnim1, ModelAnim *pAnim2,
	DWORD iKey1, DWORD iKey2, float t);

// Adds the bounds of the model's vertices at the time to pMin and pMax
// (0x100062a0).
void		model_AddFrameBounds(Model *pModel, ModelAnim *pAnim, DWORD iKey1, DWORD iKey2,
	float t, DVector *pMin, DVector *pMax);

// Removes the vertices after the full-detail ones (0x100065c0).
void		model_RemoveLODVertices(Model *pModel);

#endif  // __MODEL_OPS_H__
