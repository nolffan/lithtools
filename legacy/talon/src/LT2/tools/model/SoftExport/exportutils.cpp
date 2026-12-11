// exportutils.cpp -- a small string class and the registry settings of the
// LithTech Softimage|3D model exporter (LithExport.dll, 2000).
//
// talon: no image gives the name of this file, or of anything in it: the
// names are ours, from what the code does (exportutils.h). Written from
// the two images: AvP2 0x1000c970..0x1000cd50 (release, /Od), NOLF
// 0x1001fb80..0x10020470 (debug).

#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "exportutils.h"


#ifdef _DEBUG
// NOLF 0x1001fb80. Only in the debug image, and nothing calls it.
void ExportDebugPrint(char *pFormat, ...)
{
	va_list marker;
	char buf[512];

	va_start(marker, pFormat);
	vsprintf(buf, pFormat, marker);
	OutputDebugString(buf);
	va_end(marker);
}
#endif


// ------------------------------------------------------------------------
// ExportString
// ------------------------------------------------------------------------

// AvP2 0x1000c970, NOLF 0x1001fc10.
void ExportString::Clear()
{
	if(m_bAllocated)
		delete [] m_pStr;

	m_pStr = "";
	m_bAllocated = FALSE;
}


// AvP2 0x1000c9ad, NOLF 0x1001fc90. Nothing calls it.
//
// talon: retail bug: it calls Clear() on members that are not yet set.
ExportString::ExportString(const char *pStr)
{
	Clear();
	m_pStr = new char[strlen(pStr) + 1];
	strcpy(m_pStr, pStr);
}


// AvP2 0x1000c9fc, NOLF 0x1001fd20.
ExportString& ExportString::operator=(const char *pStr)
{
	Clear();
	m_pStr = new char[strlen(pStr) + 1];
	strcpy(m_pStr, pStr);
	return *this;
}


// AvP2 0x1000ca4b, NOLF 0x1001fdb0.
ExportString& ExportString::operator=(const ExportString &other)
{
	return *this = other.m_pStr;
}


// AvP2 0x1000ca66, NOLF 0x1001fe00.
BOOL ExportString::operator==(const ExportString &other)
{
	return strcmp(other.m_pStr, m_pStr) == 0;
}


// AvP2 0x1000ca8c, NOLF 0x1001fe60.
char* ExportString::Dup()
{
	char *pRet;

	pRet = new char[strlen(m_pStr) + 1];
	if(pRet)
		strcpy(pRet, m_pStr);

	return pRet;
}


// ------------------------------------------------------------------------
// The registry
// ------------------------------------------------------------------------

// AvP2 0x1003a508 and 0x1003a510 (their initializer 0x1000cae0
// constructs both: one declaration).
static ExportString g_RegApp, g_RegVersion;


// AvP2 0x1000cb33, NOLF 0x10020020.
static BOOL ExportReg_OpenKey(HKEY hParent, const char *pName, HKEY *pKey)
{
	DWORD disposition;

	return RegCreateKeyEx(hParent, pName, 0, "", REG_OPTION_NON_VOLATILE,
		KEY_READ | KEY_WRITE, NULL, pKey, &disposition) == ERROR_SUCCESS;
}


// AvP2 0x1000cb66, NOLF 0x100200a0.
//
// talon: the keys it opens are never closed (a handle leak on each call).
static HKEY ExportReg_GetAppKey()
{
	HKEY hKey;

	hKey = HKEY_LOCAL_MACHINE;
	if(ExportReg_OpenKey(hKey, "Software", &hKey) &&
		ExportReg_OpenKey(hKey, "Monolith Productions", &hKey) &&
		ExportReg_OpenKey(hKey, g_RegApp, &hKey) &&
		ExportReg_OpenKey(hKey, g_RegVersion, &hKey))
	{
		return hKey;
	}

	return NULL;
}


// AvP2 0x1000cbec, NOLF 0x10020170.
void ExportReg_SetApp(const char *pApp, const char *pVersion)
{
	g_RegApp = pApp;
	g_RegVersion = pVersion;
}


// AvP2 0x1000cc0d, NOLF 0x100201d0.
static BOOL ExportReg_ReadString(const char *pName, char *pBuf, DWORD bufLen)
{
	HKEY hKey;
	DWORD type;

	pBuf[0] = 0;

	hKey = ExportReg_GetAppKey();
	if(!hKey)
		return FALSE;

	if(RegQueryValueEx(hKey, pName, NULL, &type, (BYTE*)pBuf, &bufLen) == ERROR_SUCCESS &&
		type == REG_SZ)
	{
		return TRUE;
	}

	return FALSE;
}


// AvP2 0x1000cc5e, NOLF 0x10020270.
BOOL ExportReg_GetString(const char *pName, ExportString &str)
{
	char buf[1024];

	if(ExportReg_ReadString(pName, buf, sizeof(buf)))
	{
		str = buf;
		return TRUE;
	}

	str = "";
	return FALSE;
}


// AvP2 0x1000ccac, NOLF 0x10020300.
BOOL ExportReg_SetString(const char *pName, const char *pValue)
{
	HKEY hKey;

	hKey = ExportReg_GetAppKey();
	if(!hKey)
		return FALSE;

	return RegSetValueEx(hKey, pName, 0, REG_SZ, (const BYTE*)pValue, strlen(pValue) + 1) == ERROR_SUCCESS;
}
