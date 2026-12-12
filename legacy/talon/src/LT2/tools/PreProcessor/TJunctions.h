// talon: the T-junction fixer (TJunctions.cpp, 0x4479c0..; the name ours).

#ifndef __TJUNCTIONS_H__
#define __TJUNCTIONS_H__

	class CPreWorld;

	// The T-junction fixer (0x4479c0; built and destroyed by 0x43f810, its
	// destructor 0x43f960). FixTJunctions returns nothing (0x4488c9: eax is
	// not set on the way out) and never touches this; Processing.cpp's
	// declaration says BOOL.
	// Its lists' element type is not known (FixTJunctions never touches
	// them; the name is ours): their vtables (0x47578c, 0x47575c) are used
	// by nothing else, so it is no type the rest of Processor has
	// CMoArrays of (CMoArray<CPrePoly*>'s is 0x4746b8, CPreSubBsp::m_Polies's,
	// 0x433b02), though their entries are the same code.
	class CTJUnknown;

	// The element of m_Unknown_04 (the name is ours): a struct that holds
	// one CMoArray and has an implicit destructor. VC6 calls an implicit
	// destructor at a `p->~T()' site, so BaseDelete (0x442ce0),
	// _DeleteAndDestroyArray (0x442c20), InternalNiceSetSize (0x442a80) and
	// its ??_G (0x442e10) call it (0x4429a0); a CMoArray element is
	// expanded there. Its destructor is the same code as
	// ~CMoArray<CTJUnknown*> and stores that class's vtable, so the link
	// folds the two and there is no vtable of its own.
	struct CTJUnknownList
	{
		CMoArray<CTJUnknown*>			m_List;
	};

	class CTJunctionFixer
	{
	public:
		void								FixTJunctions(CPreWorld *pWorld, BOOL bSplitPolys);

		uint32								m_Unknown_00;
		CMoArray<CTJUnknownList>			m_Unknown_04;	// vtable 0x47578c
		CMoArray<CTJUnknown*>				m_Unknown_18;	// vtable 0x47575c
	};

#endif
