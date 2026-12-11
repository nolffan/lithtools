// exportutils.cpp -- a small string class (LithMayaExport.mll, 1999).
//
// talon: the image's first object, 0x10001000..0x100010d0 (its g_QNext
// copy is 0x10019050; the "" of Clear is the first .bss item,
// 0x1001c5e8). It is the code of the 2000 copy (src/LT2/tools/model/
// SoftExport/exportutils.cpp), which has the string class in an object of
// its own too. The file name is ours.

#include "bdefs.h"
#include "exportutils.h"


// 0x10001000
void ExportString::Clear()
{
	if(m_bAllocated)
		delete [] m_pStr;

	m_pStr = "";
	m_bAllocated = FALSE;
}


// 0x10001030
ExportString& ExportString::operator=(const char *pStr)
{
	Clear();
	m_pStr = new char[strlen(pStr) + 1];
	strcpy(m_pStr, pStr);
	return *this;
}


// 0x10001080
char* ExportString::Dup()
{
	char *pRet;

	pRet = new char[strlen(m_pStr) + 1];
	if(pRet)
		strcpy(pRet, m_pStr);

	return pRet;
}
