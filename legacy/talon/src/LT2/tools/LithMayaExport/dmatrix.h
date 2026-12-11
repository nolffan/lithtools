// dmatrix.h -- a 4x4 matrix of the vector's type (LithMayaExport.mll,
// 1999).
//
// talon: written from the image. The animation builder rotates a node's
// position with it (0x10008690): SetupRot is inline there one time and
// out of line (0x10009750) for the two other calls, with Apply
// (0x10009840). The two out-of-line copies are with the object's
// template code (0x10009740..0x100099d0), not after the function that
// uses them first (as ExpScene.h's GetRoot is, 0x10008080): so the class
// is a template, as DVector (dvector.h) is. The class, file and function
// names are ours; the code of the two functions is the code of LT2's
// LTMatrix::SetupRot and LTMatrix::Apply (sdkNOLF/inc/ltmatrix.h), with
// the same order of the stores (also the code of the 1998 matrix_ops.h's
// Mat_SetupRot).
//
// talon: near: in the shipped SetupRot, the stores of the identity row
// and column are after the rotation's stores. In ours, VC6 moves them to
// the start. The 1998 matrix_ops.h's DMatrix is a C struct, so it is not
// this class.

#ifndef __DMATRIX_H__
#define __DMATRIX_H__

	#include <math.h>

	template<class T>
	class _CMatrix
	{
	public:

		// Sets up a rotation around vVec by fRadians (0x10009750).
		void	SetupRot(_CVector<T> vVec, T fRadians);

		// Transforms vec (0x10009840).
		void	Apply(_CVector<T> &vec);

	public:

		T		m[4][4];
	};


	#define CMatrix	_CMatrix<float>


	template<class T>
	inline void _CMatrix<T>::SetupRot(_CVector<T> vVec, T fRadians)
	{
		T s, c, t;
		T tx, ty, tz;
		T sx, sy, sz;

		s = (T)sin(fRadians);
		c = (T)cos(fRadians);
		t = 1.0f - c;

		tx = t * vVec.x;	ty = t * vVec.y;	tz = t * vVec.z;
		sx = s * vVec.x;	sy = s * vVec.y;	sz = s * vVec.z;

		m[0][0] = tx*vVec.x + c;
		m[1][0] = tx*vVec.y + sz;
		m[2][0] = tx*vVec.z - sy;

		m[0][1] = tx*vVec.y - sz;
		m[1][1] = ty*vVec.y + c;
		m[2][1] = ty*vVec.z + sx;

		m[0][2] = tx*vVec.z + sy;
		m[1][2] = ty*vVec.z - sx;
		m[2][2] = tz*vVec.z + c;

		// Make the unfilled parts identity.
		m[3][0] = 0.0f; 	m[3][1] = 0.0f;		m[3][2] = 0.0f;
		m[0][3] = 0.0f;		m[1][3] = 0.0f;		m[2][3] = 0.0f;
		m[3][3] = 1.0f;
	}


	template<class T>
	inline void _CMatrix<T>::Apply(_CVector<T> &s)
	{
		T x, y, z;

		x = s.x*m[0][0] + s.y*m[0][1] + s.z*m[0][2] + m[0][3];
		y = s.x*m[1][0] + s.y*m[1][1] + s.z*m[1][2] + m[1][3];
		z = s.x*m[2][0] + s.y*m[2][1] + s.z*m[2][2] + m[2][3];

		s.x = x;
		s.y = y;
		s.z = z;
	}

#endif  // __DMATRIX_H__
