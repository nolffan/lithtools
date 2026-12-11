//------------------------------------------------------------------
//
//	FILE	  : GameMath.cpp
//
//	PURPOSE	  : Math function implementations.
//
//	CREATED	  : 1st May 1996
//
//------------------------------------------------------------------
// talon: GameMath.cpp: TProcessor.exe 0x00415b50..0x00415de0, written from
// talon: the image. The debug Processor.exe of os_ltdev has the same code at
// talon: dbg 0x004196d0..0x00419960 (the same Intel compiler). The file
// talon: name is the later engine's (GameMath.cpp, src/Engine/runtime/
// talon: shared/src): the module sorts between FindWorldModel and
// talon: GeomRoutines, its static initializer (0x00415db0) comes before the
// talon: two matrix functions, and its .data1 block (0x0045f060..0x0045f0a4)
// talon: is apart from FindWorldModel's strings. Nothing in TProcessor.exe
// talon: calls ATan2.

#include "GameMath.h"


// talon: the 2001 macro (ltbasedefs.h). The 1998 DABS (basetypes_de.h)
// talon: tests a > 0; the image tests x < 0 (0x00415be6: the bits above
// talon: 0x80000000), as this one does.
#define LTABS(x)	(((x) < 0) ? -(x) : (x))


// Globals....
// talon: 0x00459be0, g_OctantLookup[x>0][y>0][|x|>|y|].
static unsigned char	g_OctantLookup[2][2][2];


Math	g_Math;

Math::Math()
{
	// Setup the octant table for the ATan2 function.
	// (g_OctantLookup[x>0][y>0][x>y]).
	g_OctantLookup[DTRUE][DTRUE][DTRUE]	= 0;
	g_OctantLookup[DTRUE][DTRUE][DFALSE]	= 1;
	g_OctantLookup[DFALSE][DTRUE][DFALSE]	= 2;
	g_OctantLookup[DFALSE][DTRUE][DTRUE]	= 3;
	g_OctantLookup[DFALSE][DFALSE][DTRUE]	= 4;
	g_OctantLookup[DFALSE][DFALSE][DFALSE]	= 5;
	g_OctantLookup[DTRUE][DFALSE][DFALSE]	= 6;
	g_OctantLookup[DTRUE][DFALSE][DTRUE]	= 7;
}


Math::~Math()
{
}


float Math::ATan2( float x, float y )
{
	float	answer;
	unsigned char	octant;


	// Check for these here to avoid divide-by-zeros.
	if( x == 0 )
	{
		if( y == 0 )
			return 0.0f;
		else if( y > 0 )
			return MATH_HALFPI;
		else
			return MATH_PI + MATH_HALFPI;
	}

	if( y == 0 )
	{
		if( x > 0 )
			return 0.0f;
		else
			return MATH_PI;
	}

	octant = g_OctantLookup[x>0][y>0][LTABS(x) > LTABS(y)];
	switch( octant )
	{
		case 0:
			answer = y/x;
			break;

		case 1:
			answer = 1 - x/y;
			break;

		case 2:
			answer = LTABS(x) / y;
			break;

		case 3:
			answer = 1 - y / LTABS(x);
			break;

		case 4:
			answer = y / x;
			break;

		case 5:
			answer = 1 - x / y;
			break;

		case 6:
			answer = x / LTABS(y);
			break;

		case 7:
			answer = 1 - LTABS(y) / x;
			break;
	}

	// Remap the answer to be between 0 and PI.
	answer += octant;
	answer = (answer * MATH_CIRCLE) / 8;

	return answer;
}
