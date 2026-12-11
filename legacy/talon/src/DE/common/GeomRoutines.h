//------------------------------------------------------------------
//
//	FILE	  : GeomRoutines.h
//
//	PURPOSE	  : Defines several useful templated geometry functions.
//
//------------------------------------------------------------------
// talon: F:\Proj\DE\common\GeomRoutines.h. The debug Processor.exe of
// talon: os_ltdev (1998-05-01) names it "..\..\common\GeomRoutines.h" in the
// talon: assert of g_GenerateNormal (dbg 0x00401000, line 125), so the
// talon: sources in DE\DEdit\Shared and DE\DEdit\PreProcessor include it as
// talon: "..\..\common\GeomRoutines.h". Only what the 1998 images show is
// talon: here; the 2001 copy (src/LT2/tools/shared/engine/geomroutines.h)
// talon: has more.
// talon:
// talon: MAX_POLYSIDE_POINTS is in a 2001 "geometry.h" that the 1998 tree
// talon: does not show; it is here (our choice of file) because
// talon: EditPlane.h and SplitPoly.h both use it.

#ifndef __GEOMROUTINES_H__
#define __GEOMROUTINES_H__

	#include "DVector.h"
	#include "stdlithdefs.h"	// talon: ASSERT, DWORD


	// talon: PolySide (BackSide 0, FrontSide 1, Intersect 2) is in the 1998
	// talon: API headers (basedefs_de.h). CEditPlane::GetPolySide
	// talon: (0x00410250) uses these values.
	#include "basedefs_de.h"

	// talon: g_EditPointDots (0x00459810) and g_EditPointSides
	// talon: (0x004599a0) are 0x190 bytes each: 100 entries.
	#ifndef MAX_POLYSIDE_POINTS
	#define MAX_POLYSIDE_POINTS		100
	#endif


	// ----------------------------------------------------------------------- //
	//
	//      Routine:        g_GenerateNormal
	//
	//      Purpose:        Generates the normal for the given polygon using
	//                      Newell's method.
	//
	// ----------------------------------------------------------------------- //
	// talon: 0x004010c0 for CBasePoly (CBasePoly::UpdatePlane, 0x00402670,
	// talon: is a jump to it); dbg 0x00401000. The counters are DWORDs: the
	// talon: loop compares them unsigned (`jb`, 0x004011fb) with the 16-bit
	// talon: vertex count.
	template<class P>
	void g_GenerateNormal( P *pPoly )
	{
		DWORD		prev, cur;


		ASSERT( pPoly->NumVerts() >= 3 );

		pPoly->Normal().Init();
		prev = pPoly->NumVerts()-1;
		for( cur=0; cur < pPoly->NumVerts(); cur++ )
		{
			pPoly->Normal().x +=	(pPoly->Pt(prev).y - pPoly->Pt(cur).y) *
									(pPoly->Pt(prev).z + pPoly->Pt(cur).z);

			pPoly->Normal().y +=	(pPoly->Pt(prev).z - pPoly->Pt(cur).z) *
									(pPoly->Pt(prev).x + pPoly->Pt(cur).x);

			pPoly->Normal().z +=	(pPoly->Pt(prev).x - pPoly->Pt(cur).x) *
									(pPoly->Pt(prev).y + pPoly->Pt(cur).y);

			prev = cur;
		}

		pPoly->Normal().Norm();
		pPoly->Dist() = pPoly->Normal().Dot( pPoly->Pt(0) );
	}

#endif  // __GEOMROUTINES_H__
