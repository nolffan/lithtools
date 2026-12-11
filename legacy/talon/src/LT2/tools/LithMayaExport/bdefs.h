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


	#include "quatbase.h"


	// simple_dalloc.cpp (0x10007430..0x100074a0).
	void*	dalloc(unsigned long size);
	void*	dalloc_z(unsigned long size);
	void	dfree(void *ptr);

#endif  // __BDEFS_H__
