//------------------------------------------------------------------
//
//	FILE	  : PreprocessorBase.h
//
//	PURPOSE	  : Defines all the base stuff for the preprocessor.
//
//	CREATED	  : December 10 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------
// talon: the file and its header are the 2001 processor's
// talon: (src/LT2/tools/PreProcessorNOLF/PreprocessorBase.h). It was made in
// talon: 1996, thus the 1998 processor has it too. The 1998 processor keeps
// talon: its geometry in doubles: CPreWorld's bounding box (+0x40..+0x6f)
// talon: and its translation (+0x130) are read with fldl (SaveFile,
// talon: 0x00425ef0), and CPreWorld::m_Points (+0x7c) has 0x18-byte
// talon: elements (CMoArray Insert, 0x0042c5d0). PReal is thus double.

#ifndef __PREPROCESSOR_BASE_H__
#define __PREPROCESSOR_BASE_H__

	#include "DVector.h"
	#include "stdlithdefs.h"		// talon: ASSERT before DynArray.h
	#include "DynArray.h"

	#ifdef PRE_FLOAT
		typedef float				PReal;
	#else
		typedef double				PReal;
	#endif

	typedef _CVector<PReal>		PVector;

	class PVertex : public _CVector<PReal>
	{
		public:
			void operator=(const PVertex &other) {_CVector<PReal>::operator=(other);}
	};

	typedef CMoArray<PVertex>	PVertexArray;

#endif  // __PREPROCESSOR_BASE_H__
