//------------------------------------------------------------------
//
//	FILE	  : GeomRoutines.cpp
//
//	PURPOSE	  : Implementation for non-inlined GeomRoutines functions.
//
//	CREATED	  : 1st May 1996
//
//------------------------------------------------------------------
// talon: GeomRoutines.cpp: TProcessor.exe 0x00415de0..0x00416410, written
// talon: from the image. The file name is the 2001 one (src/LT2/tools/
// talon: sharedNOLF/engine/geomroutines.cpp, where the module also sorts
// talon: between FindWorldModel and gettextureflags), next to the 1998
// talon: GeomRoutines.h (DE\common). Its .data1 block is 0x0045f0a4..
// talon: 0x0045f0d0. Nothing in TProcessor.exe calls these functions.
// talon: The debug Processor.exe of os_ltdev (1998-05-01) has only the
// talon: first one (dbg 0x00419960, the same bytes): the second is newer.

#include "basetypes_de.h"	// talon: DVector, DRotation, DMatrix


// talon: 0x00415de0. A transform from a position, Euler angles (pitch,
// talon: yaw, roll: x, y, z) and a scale: the rotation is roll * yaw *
// talon: pitch, and the scale multiplies its columns. The function name
// talon: is ours (the 2001 gr_SetupTransformation has the same arguments,
// talon: with a quaternion).
void gr_SetupTransformationEuler(DVector *pPos, DVector *pAngles, DVector *pScale, DMatrix *pMat)
{
	float	cp, cy, cr, sp, sy, sr;

	cp = (float)cos(pAngles->x);
	cy = (float)cos(pAngles->y);
	cr = (float)cos(pAngles->z);
	sp = (float)sin(pAngles->x);
	sy = (float)sin(pAngles->y);
	sr = (float)sin(pAngles->z);

	pMat->m[0][0] = (cr*cy) * pScale->x;
	pMat->m[0][1] = (-sr*cp + cr*sy*sp) * pScale->y;
	pMat->m[0][2] = (sr*sp + cr*sy*cp) * pScale->z;

	pMat->m[1][0] = (sr*cy) * pScale->x;
	pMat->m[1][1] = (cr*cp + sr*sy*sp) * pScale->y;
	pMat->m[1][2] = (-cr*sp + sr*sy*cp) * pScale->z;

	pMat->m[2][0] = -sy * pScale->x;
	pMat->m[2][1] = (cy*sp) * pScale->y;
	pMat->m[2][2] = (cy*cp) * pScale->z;

	pMat->m[0][3] = pPos->x;
	pMat->m[1][3] = pPos->y;
	pMat->m[2][3] = pPos->z;

	pMat->m[3][0] = pMat->m[3][1] = pMat->m[3][2] = 0.0f;
	pMat->m[3][3] = 1.0f;
}


// talon: the quaternion's rotation matrix. The 2001 quat_ConvertToMatrix
// talon: (ltquatbase.cpp) with the matrix transposed. It is inline in
// talon: gr_SetupTransformation: written in that function's body, icl
// talon: 2.4 orders the x87 code differently (the stores of the matrix's
// talon: zeros and the first products), so it was a function of its own
// talon: in 1998 (here, or INLINE_FN in a header that we do not have).
static __inline void quat_ConvertToMatrix(float *pQuat, float mat[4][4])
{
	float	s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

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

	mat[0][0] = 1.0f - (yy + zz);
	mat[1][0] = xy - wz;
	mat[2][0] = xz + wy;

	mat[0][1] = xy + wz;
	mat[1][1] = 1.0f - (xx + zz);
	mat[2][1] = yz - wx;

	mat[0][2] = xz - wy;
	mat[1][2] = yz + wx;
	mat[2][2] = 1.0f - (xx + yy);

	mat[3][0] = mat[3][1] = mat[3][2] = mat[0][3] = mat[1][3] = mat[2][3] = 0.0f;
	mat[3][3] = 1.0f;
}


// talon: 0x00415fa0. The 2001 name and arguments. The rotation is the
// talon: quaternion's matrix (the 2001 quat_ConvertToMatrix, transposed),
// talon: and the scale matrix multiplies it from the left: the scale
// talon: multiplies its rows, not its columns as above.
void gr_SetupTransformation(DVector *pPos, DRotation *pRot, DVector *pScale, DMatrix *pMat)
{
	DMatrix	mRot, mScale;

	MAT_SET(mScale,
		pScale->x, 0.0f, 0.0f, 0.0f,
		0.0f, pScale->y, 0.0f, 0.0f,
		0.0f, 0.0f, pScale->z, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f);

	quat_ConvertToMatrix((float*)pRot, mRot.m);

	MatMul(pMat, &mScale, &mRot);

	pMat->m[0][3] = pPos->x;
	pMat->m[1][3] = pPos->y;
	pMat->m[2][3] = pPos->z;
}
