//------------------------------------------------------------------
//
//	FILE	  : PrePlane.h
//
//	PURPOSE	  : Defines the CPrePlane class, the preprocessor's plane.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it: 0x30
// talon: bytes, no vtable, no constructor. The world's plane search
// talon: (0x0042a110..0x0042a2c0, PreWorld) does new(0x30), copies the
// talon: normal (three doubles) and the distance into +0x00..+0x1f, and
// talon: puts +0x20 into a CGLinkedList (a node pointer minus 0x20 is the
// talon: plane, 0x0042a157). Before that it compares the normal with
// talon: PVector::Equals (0x00405190, variance 0.01) and the distance with
// talon: DIFF and an epsilon (.data1 0x00460108).
// talon:
// talon: The 2001 class is "CPrePlane : public LTPlane, public CGLLNode"
// talon: with m_Index after it. The 1998 base is a plane of doubles; its
// talon: name is ours (PPlane). +0x28 is probably m_Index; the 1998 code
// talon: that writes it is not found yet.

#ifndef __PREPLANE_H__
#define __PREPLANE_H__

	#include "PreprocessorBase.h"
	#include "goodlinklist.h"


	// talon: name ours.
	class PPlane
	{
		public:

			PReal		DistTo(PVector &vec)	{ return m_Normal.Dot(vec) - m_Dist; }

			// talon: the argument is a copy (also SplitPoly<CPrePortal>,
			// talon: 0x004091b6, which is 1856 bytes only with it): a CPrePlane copy (CopyPortal,
			// talon: 0x0041703d; SplitPolySide's end, 0x004174e3) reads
			// talon: all eight DWORDs of the source plane before it writes
			// talon: one, and then copies the CGLLNode part through a base
			// talon: pointer that it tests for NULL (0x00417070). A plain
			// talon: copy, or an operator= with a reference, interleaves the
			// talon: reads and the writes and has no test.
			void		operator=(PPlane plane)	{ m_Normal = plane.m_Normal; m_Dist = plane.m_Dist; }

		public:

			PVector		m_Normal;		// +0x00
			PReal		m_Dist;			// +0x18
	};

	typedef char TALON_SIZE_PPlane[sizeof(PPlane) == 0x20 ? 1 : -1];


	class CPrePlane : public PPlane, public CGLLNode
	{
		public:

			// talon: +0x00..+0x1f: PPlane; +0x20: CGLLNode.
			DWORD		m_Index;		// talon: +0x28, 2001 name; the 1998 use is not found yet
	};

	typedef char TALON_SIZE_CPrePlane[sizeof(CPrePlane) == 0x30 ? 1 : -1];

#endif  // __PREPLANE_H__
