//------------------------------------------------------------------
//
//	FILE	  : PreSurface.h
//
//	PURPOSE	  : Defines the CPreSurface class: the texture and the
//              plane that a set of polies share.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it. The file
// talon: name and the names are the 2001 processor's (PreSurface.h), where
// talon: the 1998 field is clearly the same. Its size, 0xc0, is in the
// talon: `new` calls (0x004064a0 in BspGen, 0x004262a0 in the world load,
// talon: 0x004307a0 in Processing), each followed by the constructor
// talon: 0x00423f20. The world load (0x004262a0, from 0x00426ac4) reads
// talon: the fields in file order. The surfaces go on CPreWorld::m_Surfaces
// talon: (+0x2c) with the list's AddTail (0x0042e870), thus the CGLLNode
// talon: base is at +0.

#ifndef __PRESURFACE_H__
#define __PRESURFACE_H__

	#include "PreprocessorBase.h"
	#include "GoodLinkList.h"
	#include "MultiLinkList.h"


	class CPrePlane;
	class CPrePoly;


	class CPreSurface : public CGLLNode
	{
		public:

							CPreSurface();		// 0x00423f20

			// talon: 0x00423fc0. FALSE for sky and hull maker surfaces,
			// talon: and for a SURF_NOSUBDIV surface that is not light
			// talon: mapped. BspGen calls it (0x00408669, 0x004087ca). The
			// talon: name is the 2001 one (CPreSurface::ShouldSubdivide, same
			// talon: tests).
			BOOL			ShouldSubdivide() const;
			BOOL			IsDetail() const;	// 0x00423ff0

		public:

			// talon: +0x08. 8 bytes: the count, then the head. Its
			// talon: destructor (0x00406ed0) only clears the two; its
			// talon: GetNext (0x00406ee0) gives the data at +8 of a link.
			// talon: The type is the 2001 one; check it against the 1998
			// talon: MultiLinkList.h when that is laid out.
			CMultiLinkList<CPrePoly*>	m_PolyList;

			PVector			m_TextureO;		// +0x10 (load: three floats, 0x00426af3..)
			PVector			P, Q;			// +0x28, +0x40 (load: 0x00426b43.., 0x00426b93..)

			// talon: +0x58, the surface's user (a named portal; the .dat
			// talon: load sets it, 0x0042728b). The constructor clears it.
			// talon: Name ours.
			struct PreSurfaceUser	*m_pUser;
			// talon: +0x5c is padding, not a member: the copy of a surface in
			// talon: BspGen (0x00406806..0x00406821) copies +0x58, then +0x60.

			// talon: +0x60, +0x78: CPrePoly::FindTextureOrigin (0x00422c97)
			// talon: gives P and +0x60, then Q and +0x78, to AdjustForVec
			// talon: (0x00422550), as 2001 gives P, InverseP, Q, InverseQ.
			// talon: BspGen's MinimizeNodePolySize puts the split plane at
			// talon: PolyO + InverseP*maxX (0x004078a0) and PolyO +
			// talon: InverseQ*maxY (0x004076f4).
			PVector			InverseP, InverseQ;

			// talon: +0x90. Three floats, read after Q (0x00426be3..0x00426c32,
			// talon: stored as DWORDs). Name ours.
			// talon: a vector: the copy of a surface in BspGen
			// talon: (0x00406884..0x004068a2) reads the three, then writes them.
			CVector			m_Unknown_90;

			const char		*m_pTextureName;	// +0x9c (0x00426c7b: from CPreWorld::m_TextureNames)
			CPrePlane		*m_pPlane;			// +0xa0 (0x00426cb0: the plane of the index read)
			// talon: +0xa4. The constructor clears it; the load reads it
			// talon: last (0x00426dc5). The 2001 constructor clears
			// talon: m_TextureFlags at the same place in its order.
			WORD			m_TextureFlags;
			// talon: +0xa6, the SURF_ flags of FindWorldModel.h (ShouldSubdivide, 0x00423fc0;
			// talon: LightMapMaker tests 0x10, 0x00419ac0; BspGen tests SURF_SKY,
			// talon: 0x00407fad, and SURF_HULLMAKER, 0x00407333).
			WORD			m_Flags;
			// talon: +0xa8, the index of the surface among the used ones
			// talon: (TagUsedSurfaces, 0x00429c15; the .dat save writes it
			// talon: for each poly, 0x00428688). The 2001 name.
			DWORD			m_UseIndex;
			BYTE			m_bDetail;			// +0xac (0x00426cdd; the 2001 order: m_bDetail, then m_Ambient)
			BYTE			m_Ambient[3];		// +0xad..+0xaf (the constructor clears them, 0x00423f79..)
			// talon: +0xb0, TRUE if a poly or a surface user uses the
			// talon: surface (TagUsedSurfaces, 0x00429b22..0x00429bc5; the
			// talon: .dat save skips the others, 0x00428428). The copy in
			// talon: BspGen copies it (0x00406921). The 2001 name.
			BYTE			m_bUsed;
			const char		*m_Unknown_b4;		// talon: +0xb4, a string of CPreWorld::m_StringHolder (0x00426d78); name not known yet
			const char		*m_Unknown_b8;		// talon: +0xb8, a string of CPreWorld::m_StringHolder (0x00426da8); name not known yet
			// talon: +0xbc is padding: the copy in BspGen ends at +0xb8.
	};

	typedef char TALON_SIZE_CPreSurface[sizeof(CPreSurface) == 0xc0 ? 1 : -1];

#endif  // __PRESURFACE_H__
