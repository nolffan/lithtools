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

	// talon: the model's object (model.cpp) has the two conversions
	// (0x10003070, 0x10003590). VC6 /O2 expands an __inline function of this
	// size where it is called, but the image calls both in all their places:
	// they are not __inline.
	// - quat_ConvertToMatrix is after its first caller, UnrotateAnimNode
	//   (0x10002fd0), where VC6 puts a static function: it is static, in
	//   this header (only the model's object calls it).
	// - quat_ConvertFromMatrix is not static: the animation builder
	//   (0x10008875) calls the model object's copy, which reads the model
	//   object's g_QNext (0x1001907c). model.cpp defines it.
	// The bodies are the 2001 ones (src/LT2/sdkNOLF/inc/ltquatbase.cpp),
	// with sqrt for ltsqrtf.

	// Convert a quaternion to a matrix (0x10003070).
	static void quat_ConvertToMatrix(const float *pQuat, float mat[4][4])
	{
		float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

		// get the values for matrix calcuation...
		s = 2.0f / ((pQuat[0] * pQuat[0]) + (pQuat[1] * pQuat[1]) + 
			(pQuat[2] * pQuat[2]) + (pQuat[3] * pQuat[3]));

		xs = pQuat[0] * s;
		ys = pQuat[1] * s;
		zs = pQuat[2] * s;

		wx = pQuat[3] * xs;
		wy = pQuat[3] * ys;
		wz = pQuat[3] * zs;

		xx = pQuat[0] * xs;
		xy = pQuat[0] * ys;
		xz = pQuat[0] * zs;

		yy = pQuat[1] * ys;
		yz = pQuat[1] * zs;

		zz = pQuat[2] * zs;

		// Fill in matrix
		mat[0][0] = 1.0f - (yy + zz);
		mat[0][1] = xy - wz;
		mat[0][2] = xz + wy;
		
		mat[1][0] = xy + wz;
		mat[1][1] = 1.0f - (xx + zz);
		mat[1][2] = yz - wx;

		mat[2][0] = xz - wy;
		mat[2][1] = yz + wx;
		mat[2][2] = 1.0f - (xx + yy);

		mat[0][3] = mat[1][3] = mat[2][3] = mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
		mat[3][3] = 1.0f;
	}

	// Get a quaternion from a matrix (0x10003590: model.cpp).
	void quat_ConvertFromMatrix(float *pQuat, const float mat[4][4]);

	inline void quat_Identity(float *pQuat)
	{
		pQuat[0] = pQuat[1] = pQuat[2] = 0.0f;
		pQuat[3] = 1.0f;
	}

#endif  // __QUATBASE_H__
