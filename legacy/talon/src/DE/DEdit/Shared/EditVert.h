//------------------------------------------------------------------
//
//	FILE	  : EditVert.h
//
//	PURPOSE	  : Defines the CEditVert class.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it. It is 40
// talon: bytes: CBasePoly::Pt (0x00403790) indexes the brush's points with
// talon: index*5*8. TProcessor reads and writes only the position (the
// talon: brush's points in CEditBrush::LoadTBW, 0x0040b9c0, are three
// talon: 4-byte reads each). The other 28 bytes have the 2001 names
// talon: (src/LT2/tools/sharedNOLF/world/EditVert.h): the editor uses them,
// talon: the processor does not.

#ifndef __EDITVERT_H__
#define __EDITVERT_H__

	#include "DVector.h"
	#include "stdlithdefs.h"
	#include "dynarray.h"


	class CEditVert : public CVector
	{
	public:
						CEditVert() {}
						// talon: by reference: by value, MakeCap (0x0040d5f0) copies
						// talon: the temporaries in another order.
						CEditVert( CVector &vec ) : CVector(vec) {}

			void		operator = ( CEditVert other )	{ x=other.x; y=other.y; z=other.z; }
			void		operator = ( CVector other )	{ x=other.x; y=other.y; z=other.z; }

	public:
			CVector		m_Transformed;		// +0x0c: talon: 2001 name, not used here
			CVector		m_Projected;		// +0x18: talon: 2001 name, not used here
			DWORD		m_Unknown_24;		// talon: +0x24, not known yet (2001 has it too)
	};

	typedef char TALON_SIZE_CEditVert[sizeof(CEditVert) == 0x28 ? 1 : -1];


	typedef CMoArray<CEditVert>		CEditVertArray;

#endif  // __EDITVERT_H__
