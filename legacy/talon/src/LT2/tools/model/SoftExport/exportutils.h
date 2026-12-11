// exportutils.h -- a small string class and the registry settings of the
// LithTech Softimage|3D model exporter (LithExport.dll, 2000).
//
// talon: no image gives the name of this file, of the class or of the
// functions: the names are ours, from what the code does. The object's
// place in the link order (after convmodel_soft.cpp, before
// genltstream.cpp) is the only evidence of its file name; "exportutils"
// sorts there. AvP2 0x1000c970..0x1000cd50, NOLF 0x1001fb80..0x10020470
// (progress/LithExport-avp2_map.md, module "S").

#ifndef __EXPORTUTILS_H__
#define __EXPORTUTILS_H__

#ifndef _WINDOWS_
#include <windows.h>
#endif


// A string that owns a copy of its text.
//
// talon: retail bug: nothing sets m_bAllocated, so Clear() never frees
// the copy that operator= and the char* constructor make (both images:
// AvP2 0x1000c9fc, NOLF 0x1001fd20).
class ExportString
{
public:

	// AvP2 0x1000cd00 (inline).
	ExportString()
	{
		m_bAllocated = FALSE;
		m_pStr = "";
	}

	// AvP2 0x1000c9ad.
	ExportString(const char *pStr);

	// AvP2 0x1000cd30 (inline).
	~ExportString()
	{
		Clear();
	}

	void			Clear();

	ExportString&	operator=(const char *pStr);
	ExportString&	operator=(const ExportString &other);
	BOOL			operator==(const ExportString &other);

	// Returns a copy of the text (new[]).
	char*			Dup();

	// AvP2: folded with other getters (0x10003a30).
	operator char*()	{return m_pStr;}

public:

	char	*m_pStr;
	BOOL	m_bAllocated;
};


// Sets the application and version keys under
// HKEY_LOCAL_MACHINE\Software\Monolith Productions.
void ExportReg_SetApp(const char *pApp, const char *pVersion);

// Reads a REG_SZ value of the application's key into str. If it can't,
// str is "" and the return is FALSE.
BOOL ExportReg_GetString(const char *pName, ExportString &str);

// Writes a REG_SZ value of the application's key.
BOOL ExportReg_SetString(const char *pName, const char *pValue);


#endif  // __EXPORTUTILS_H__
