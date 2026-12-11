// quatbase.h -- the quaternion indices and the g_QNext table of the
// LithTech 1.x model library (LithMayaExport.mll, 1999).
//
// talon: the name of the file is ours. In 1999, g_QNext was a static array
// in a header: each of the image's twelve objects that includes it has a
// copy at the start of its .data (0x10019050 .. 0x100193cc), and
// quat_ConvertFromMatrix (0x10003590) reads the copy of its own object
// (0x1001907c). In 2001 it moved to ltquatbase.cpp (src/LT2/sdk/inc).
// The definitions are ltquatbase.h's of 2001.

#ifndef __QUATBASE_H__
#define __QUATBASE_H__

	#define QX	0
	#define QY	1
	#define QZ  2
	#define QW  3

	static int g_QNext[3] = { QY, QZ, QX };

	// Convert a quaternion to a matrix (0x10003070).
	void quat_ConvertToMatrix(const float *pQuat, float mat[4][4]);

	// Get a quaternion from a matrix (0x10003590).
	void quat_ConvertFromMatrix(float *pQuat, const float mat[4][4]);

	inline void quat_Identity(float *pQuat)
	{
		pQuat[0] = pQuat[1] = pQuat[2] = 0.0f;
		pQuat[3] = 1.0f;
	}

#endif  // __QUATBASE_H__
