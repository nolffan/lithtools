//------------------------------------------------------------------
//
//	FILE	  : GameMath.h
//
//	PURPOSE	  : Defines the Math class, which contains tons of
//              useful math routines!
//
//	CREATED	  : 1st May 1996
//
//------------------------------------------------------------------
// talon: the 1998 Math class, as TProcessor.exe (1998-05-31) has it: a
// talon: constructor that fills the octant table (0x00415b50), an empty
// talon: destructor (0x00415b90) and ATan2 (0x00415ba0). The names are the
// talon: later engine's (GameMath.h of the 2001 engine). The directory
// talon: (DE\common, with GeomRoutines.h) is our choice: no 1998 string
// talon: gives it.

#ifndef __GAMEMATH_H__
	#define __GAMEMATH_H__

	#include "basetypes_de.h"	// talon: MATH_PI, MATH_HALFPI, MATH_CIRCLE


	class Math
	{
		public:

			// Constructor
							Math();

			// Destructor
							~Math();

			// Returns from 0 to CIRCLE (NOT -PI to PI).
			static float	ATan2( float x, float y );
	};


	// talon: 0x00459be8. Its static initializer is 0x00415db0.
	extern Math g_Math;

#endif  // __GAMEMATH_H__
