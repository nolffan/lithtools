// bdefs.h -- the header that each source file of LithMayaExport.mll
// (1999) includes first: StdLith, the vector and the quaternion
// definitions, dalloc.
//
// talon: the name is ours (LT2's tools have a bdefs.h of this kind). The
// evidence that such a header was there: each object of the image has a
// copy of quatbase.h's g_QNext, also the ones that do not use quaternions
// (the string class, the scene, modelcallbacks, simple_dalloc, the
// translator and the plug-in's entry points).

#ifndef __BDEFS_H__
#define __BDEFS_H__

	#include <math.h>
	#include <string.h>
	#include "stdlith.h"


	// From the 1998 basetypes_de.h (the Shogo source release's AppHeaders).
	#define INLINE_FN __inline

	#define DBOOL char
	#define DTRUE 1
	#define DFALSE 0
	#define DDWORD unsigned long

	#define DMIN(a,b) ((a) < (b) ? (a) : (b))
	#define DMAX(a,b) ((a) > (b) ? (a) : (b))

	#include "dvector.h"

	typedef struct DRotation_t
	{
		DRotation_t() {}

		DRotation_t(float x, float y, float z, float spin)
		{
			m_Vec.x = x;
			m_Vec.y = y;
			m_Vec.z = z;
			m_Spin = spin;
		}

		// <vector>, spin
		DVector	m_Vec;
		float	m_Spin;
	} DRotation;


	// talon: also from basetypes_de.h: the matrix macros, and its two
	// headers. They come before quatbase.h: VC6 emits the inline functions
	// of a header that a function calls after it, in the order of their
	// definitions, and model.cpp's ApplyMatrixToKeyframes (0x100031a0) has
	// MatMul (0x10003370) after it before quat_ConvertFromMatrix
	// (0x10003590).
	#define MAT_COPY(dest, src) \
		{\
		(dest).m[0][0] = (src).m[0][0];\
		(dest).m[0][1] = (src).m[0][1];\
		(dest).m[0][2] = (src).m[0][2];\
		(dest).m[0][3] = (src).m[0][3];\
													 \
		(dest).m[1][0] = (src).m[1][0];\
		(dest).m[1][1] = (src).m[1][1];\
		(dest).m[1][2] = (src).m[1][2];\
		(dest).m[1][3] = (src).m[1][3];\
													 \
		(dest).m[2][0] = (src).m[2][0];\
		(dest).m[2][1] = (src).m[2][1];\
		(dest).m[2][2] = (src).m[2][2];\
		(dest).m[2][3] = (src).m[2][3];\
													 \
		(dest).m[3][0] = (src).m[3][0];\
		(dest).m[3][1] = (src).m[3][1];\
		(dest).m[3][2] = (src).m[3][2];\
		(dest).m[3][3] = (src).m[3][3];\
		}

	#define MAT_SET(dest, \
		e00, e01, e02, e03,\
		e10, e11, e12, e13,\
		e20, e21, e22, e23,\
		e30, e31, e32, e33)\
		{\
		(dest).m[0][0] = e00; (dest).m[0][1] = e01; (dest).m[0][2] = e02; (dest).m[0][3] = e03;\
		(dest).m[1][0] = e10; (dest).m[1][1] = e11; (dest).m[1][2] = e12; (dest).m[1][3] = e13;\
		(dest).m[2][0] = e20; (dest).m[2][1] = e21; (dest).m[2][2] = e22; (dest).m[2][3] = e23;\
		(dest).m[3][0] = e30; (dest).m[3][1] = e31; (dest).m[3][2] = e32; (dest).m[3][3] = e33;\
		}

	#include "matrix_ops.h"
	#include "dlink.h"


	#include "quatbase.h"


	// simple_dalloc.cpp (0x10007430..0x100074a0).
	void*	dalloc(unsigned long size);
	void*	dalloc_z(unsigned long size);
	void	dfree(void *ptr);

#endif  // __BDEFS_H__
