// exportutils.h -- a small string class (LithMayaExport.mll, 1999).
//
// talon: the class of "S" in the 2000 Softimage|3D exporter
// (src/LT2/tools/model/SoftExport/exportutils.h: its names are ours, and
// this file uses the same ones). The 1999 image has three of its
// functions, the ones that something calls (0x10001000..0x100010d0); the
// link removed the others. Its object has no registry functions and no
// static initializer: the 2000 copy's registry settings came later.
//
// talon: retail bug: nothing sets m_bAllocated, so Clear() never frees
// the copy that operator= makes (0x10001030), as in 2000.

#ifndef __EXPORTUTILS_H__
#define __EXPORTUTILS_H__


// A string that owns a copy of its text.
class ExportString
{
public:

	// Inline (the scene's constructors, 0x10001460).
	ExportString()
	{
		m_bAllocated = FALSE;
		m_pStr = "";
	}

	// 0x10001430 (a jump to Clear).
	~ExportString()
	{
		Clear();
	}

	void			Clear();							// 0x10001000

	ExportString&	operator=(const char *pStr);		// 0x10001030

	// Returns a copy of the text (new[]).
	char*			Dup();								// 0x10001080

public:

	char	*m_pStr;
	BOOL	m_bAllocated;
};


#endif  // __EXPORTUTILS_H__
