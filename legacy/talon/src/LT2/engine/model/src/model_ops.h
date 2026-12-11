
// This module defines a bunch of operations on Models.
// Note: The C style in here is on its way out.  All these functions will wind
// up in the model classes.

#ifndef __MODEL_OPS_H__
#define __MODEL_OPS_H__


	// talon: 2000's (LithExport AvP2 0x10022ce0..0x10023100): no default
	// OBBs.
	void model_SetAnimTrans(Model *pModel, uint32 iAnim, LTVector *pNewTrans);
	void model_OffsetAnimTrans(Model *pModel, uint32 iAnim, LTVector *pOffset);
	void model_RotateAnim(Model *pModel, uint32 iAnim, LTVector *pRot);

	// Set the animation framerate.
	void model_SetAnimFramerate(Model *pModel, unsigned long iAnim, float framerate);

	void model_GetDimsFromBounding(LTVector *pvBoundMax, LTVector *pvBoundMin, LTVector *pvDims);

#endif  // __MODEL_OPS_H__


