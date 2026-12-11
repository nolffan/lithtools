//------------------------------------------------------------------
//
//	FILE	  : DVector.h
//
//	PURPOSE	  : C++ vector class.
//
//------------------------------------------------------------------
// talon: F:\Proj\incs (the debug Processor.exe of os_ltdev has the asserts
// talon: "f:\proj\incs\../StdLith/DynArray.h", so the directory exists). The
// talon: file name and the template are from the LithTech SDK of 1998-12
// talon: (ltsdk242, data/api/DVector.h). Its "#define DVector _CVector<float>"
// talon: is not here: the 1998-04 API headers (src/DE/AppHeaders,
// talon: basetypes_de.h) have a C struct DVector, and their CTODVEC/DTOCVEC
// talon: macros name the C++ class CVector. Thus CVector is _CVector<float>.
// talon:
// talon: The shipped TProcessor.exe has these member functions out of line
// talon: (COMDAT copies), for float:
// talon:   0x004015b0  _CVector(T, T, T)
// talon:   0x004015d0  Norm(T)        (BasePoly's copy; "if mag == 0 return")
// talon:   0x00401620  Cross(_CVector<T>)  (ret 0x10: the result, then v)
// talon:   0x004016a0  Equals(_CVector<T>&, T)  (ret 8; the callers test
// talon:               %eax, so the return is a 32-bit BOOL, not DBOOL)
// talon: and for double (PVector, the processor's own type): the
// talon: constructor at 0x00405150 (BrushToWorld's copy) and others in
// talon: the Pre* code. The other members are inline everywhere.

#ifndef __DVECTOR_H__
#define __DVECTOR_H__

	#include <windows.h>	// talon: BOOL
	#include <math.h>


	// Defines....
	#ifndef ZERO
	#define	ZERO					0.0f
	#endif
	#ifndef ONE
	#define ONE						1.0f
	#endif
	#ifndef DIFF
	#define	DIFF(x,y)				( (x)<(y) ? ((y)-(x)) : ((x)-(y)) )
	#endif
	#ifndef ABS
	#define	ABS(x)					( (x)<0 ? (-(x)) : (x) )
	#endif


	template<class T>
	class _CVector
	{
		public:

							_CVector() {}
							_CVector(T mx, T my, T mz);

			// Member Functions
			void				Init(T px=0.0f, T py=0.0f, T pz=0.0f) { x = px; y = py; z = pz; }

			T					Mag() const { return (T)sqrt((x * x) + (y * y) + (z * z)); }
			T					MagSqr() const { return (x * x) + (y * y) + (z * z); }

			T					Dot(_CVector<T> v)	const { return (x * v.x) + (y * v.y) + (z * v.z); }

			void				Norm(T nVal = ONE);
			_CVector<T>			Cross( _CVector<T> v ) const;

			BOOL				Equals( _CVector<T> &v, T variance=ZERO ) const;

			// Operators
			// talon: by value, as the 2001 one; it returns a reference so that
			// talon: CBoundingBox::Init can chain it. The copies load the three
			// talon: floats first, then store z, y, x (0x004113ad..0x004113bc).
			_CVector<T>& operator	= (_CVector<T> v) { x = v.x; y = v.y; z = v.z; return *this; }

			_CVector<T> operator		- () const { return _CVector<T>(-x, -y, -z); }

			_CVector<T> operator		+ (_CVector<T> v) const { return _CVector<T>(x + v.x, y + v.y, z + v.z); }
			_CVector<T> operator		- (_CVector<T> v) const { return _CVector<T>(x - v.x, y - v.y, z - v.z); }
			_CVector<T> operator		* (_CVector<T> v) const { return _CVector<T>(x * v.x, y * v.y, z * v.z); }
			_CVector<T> operator		/ (_CVector<T> v) const { return _CVector<T>(x / v.x, y / v.y, z / v.z); }

			_CVector<T> operator		+ (T v) const { return _CVector<T>(x + v, y + v, z + v); }
			_CVector<T> operator		- (T v) const { return _CVector<T>(x - v, y - v, z - v); }
			_CVector<T> operator		* (T v) const { return _CVector<T>(x * v, y * v, z * v); }
			_CVector<T> operator		/ (T v) const { return _CVector<T>(x / v, y / v, z / v); }

			void operator			+= (_CVector<T> v) { x += v.x; y += v.y; z += v.z; }
			void operator			-= (_CVector<T> v) { x -= v.x; y -= v.y; z -= v.z; }
			void operator			*= (_CVector<T> v) { x *= v.x; y *= v.y; z *= v.z; }
			void operator			/= (_CVector<T> v) { x /= v.x; y /= v.y; z /= v.z; }

			void operator			+= (T v) { x += v; y += v; z += v; }
			void operator			-= (T v) { x -= v; y -= v; z -= v; }
			void operator			*= (T v) { x *= v; y *= v; z *= v; }
			void operator			/= (T v) { x /= v; y /= v; z /= v; }

			BOOL operator			== ( _CVector<T> &other ) { return ((x==other.x) && (y==other.y) && (z==other.z)); }
			BOOL operator			!= ( _CVector<T> &other ) { return ((x!=other.x) || (y!=other.y) || (z!=other.z)); }

			T   &operator		[] ( unsigned long i ) { return ((T*)this)[i]; }

			// Member Variables
			T	x;
			T	y;
			T	z;
	};


	// talon: 0x004015b0 (float). Out of line in the image, 104 calls.
	template<class T>
	_CVector<T>::_CVector(T mx, T my, T mz)
	{
		x=mx; y=my; z=mz;
	}


	// talon: 0x004016a0 (float). Each DIFF is a compare and a subtraction in
	// talon: the order the image shows (fcoms, then fsubp or fsubrp).
	template<class T>
	BOOL _CVector<T>::Equals( _CVector<T> &v, T variance ) const
	{
		return ((DIFF(x,v.x)<=variance) && (DIFF(y,v.y)<=variance) && (DIFF(z,v.z)<=variance));
	}


	// talon: 0x004015d0 (float).
	template<class T>
	void _CVector<T>::Norm( T nVal )
	{
		T inv;
		T mag = Mag();

		if (mag == 0.0f)
			return;

		inv = nVal / mag;
		x = x * inv;
		y = y * inv;
		z = z * inv;
	}


	// talon: 0x00401620 (float).
	template<class T>
	_CVector<T> _CVector<T>::Cross ( _CVector<T> v ) const
	{
		return _CVector<T>(
						((v.y * z) - (v.z * y)),
					   ((v.z * x) - (v.x * z)),
					   ((v.x * y) - (v.y * x))
						);
	}


	// The editor's vector type (CEditVert, CEditPlane, the polies' texture
	// vectors).
	typedef _CVector<float>		CVector;
	typedef float				CReal;

#endif  // __DVECTOR_H__
