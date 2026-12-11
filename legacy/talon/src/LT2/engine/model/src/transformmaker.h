
#ifndef __TRANSFORMMAKER_H__
#define __TRANSFORMMAKER_H__


    #ifndef __LTBASEDEFS_H__
	#include "ltbasedefs.h"
    #endif

    #ifndef __MODEL_H__
	#include "model.h"
    #endif


	// talon: the NOLF image's (LITHEXPORT_NOLF, 2000-09) TransformMaker is a month
	// newer than the AvP2 image's (Release, 2000-08): it caches the weight
	// sets and the animations in SetupCall, it has no CopyTimes, and its
	// Recurse is a loop. AvP2's looks them up for each node.
	#ifdef LITHEXPORT_NOLF
		#define TM_CACHED_ANIMS
	#endif

	class TransformMaker
	{
	public:

						TransformMaker()
						{
							m_pStartMat = LTNULL;
							m_pOutput = LTNULL;
							m_NC = LTNULL;
							m_pNCUser = LTNULL;
							m_hNCObject = LTNULL;
							m_nAnims = 0;
						}

		// Copies m_Anims, m_nAnims, and sets m_pStartMat to GVPStruct::m_BaseTransform.
		void			SetupFromGVPStruct(GVPStruct *pStruct);

		LTBOOL			IsValid();

#ifndef TM_CACHED_ANIMS
		// Copies m_Anims and m_nAnims (AvP2 0x10027e60).
		void			CopyTimes(TransformMaker &other);
#endif

		LTBOOL			SetupTransforms();

		// Sets up the transforms of the nodes from the root to iNode only.
		LTBOOL			GetNodeTransform(uint32 iNode);


	// Set all these up before calling SetupTransforms or GetNodeTransform.
	public:

		// All the animations.
		AnimTimeRef		m_Anims[MAX_GVP_ANIMS];
		uint32			m_nAnims;

		LTMatrix		*m_pStartMat;	// If null, then identity is used.
		LTMatrix		*m_pOutput;		// Output list.. if null, then Model::m_Transforms is used.
		
		NodeControlFn	m_NC;			// Can be null.
		void			*m_pNCUser;
		HOBJECT			m_hNCObject;

		// If this is set, Recurse() uses this to determine which nodes it recurses into.
		// It starts at m_iCurPath and goes backwards until it reaches index 0.
		uint32			*m_pRecursePath;
		uint32			m_iCurPath;


	// Used internally.
	protected:

		LTBOOL			SetupCall();

		void			InitTransform(uint32 iAnim, uint32 iNode, LTRotation &outQuat, LTVector &outVec);
		void			InitTransformAdditive(uint32 iAnim, uint32 iNode, LTRotation &outQuat, LTVector &outVec);

		void			BlendTransform(uint32 iAnim, uint32 iNode);

		void			Recurse(uint32 iNode, LTMatrix *pParentT);


	protected:

		// Used as local variables so they don't add to the stack.
		CIRelation		*m_pCurRelation;
		LTMatrix		m_mCurRelation;
		CMoArray<CIRelation>	*m_pNodeRelation;

		LTMatrix		m_mTemp;
		
		LTRotation		m_Quat;
		LTVector		m_vTrans;

		Model			*m_pModel;

		LTMatrix		m_mIdent;

#ifdef TM_CACHED_ANIMS
		// NOLF's SetupCall looks these up once per call (0x10055890), at
		// 0x1e8, 0x208 and 0x228: each time ref's weight set (not the
		// first one's) and its two animations.
		WeightSet		*m_pWeightSets[MAX_GVP_ANIMS];
		ModelAnim		*m_pPrevAnims[MAX_GVP_ANIMS];
		ModelAnim		*m_pCurAnims[MAX_GVP_ANIMS];
#endif

	};


#endif

