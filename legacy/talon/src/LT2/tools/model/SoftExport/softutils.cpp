// softutils.cpp -- the message boxes, the options dialog, the log file and
// the status bar of the LithTech Softimage|3D model exporter
// (LithExport.dll, 2000).
//
// talon: the file name and the names in it are ours (softutils.h).
// Written from the two images: AvP2 0x10025a80..0x10026000 (release, /Od),
// NOLF 0x10051180..0x10051ab0 (debug).

#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <SAA.h>
#include "exportutils.h"
#include "softutils.h"
#include "resource.h"


// The options dialog's values, while it is open.
static int			*g_pDebugMode;
static int			*g_pForceOverwrite;
static ExportString	*g_pFilename;
static ExportString	*g_pAnimName;

static HINSTANCE	g_hInstance;

// c:\SE_Error.log
static FILE			*g_pLogFile = NULL;


// AvP2 0x10025a80, NOLF 0x10051180.
int SE_MessageBox(int bYesNo, const char *pFormat, ...)
{
	UINT type;
	int result;
	va_list args;
	char msg[1024];

	if(!bYesNo)
		type = MB_OK;
	else
		type = MB_YESNO;

	va_start(args, pFormat);
	vsprintf(msg, pFormat, args);
	va_end(args);

	SE_DebugPrint("MessageBox: %s", msg);

	result = MessageBox(NULL, msg, "SoftExport", type);
	if(result == IDOK)
		return SE_MB_OK;
	else if(result == IDYES)
		return SE_MB_YES;
	else
		return SE_MB_NO;
}


// AvP2 0x10025b12, NOLF 0x10051270.
void SE_OutOfMemory()
{
	SE_MessageBox(0, "Out of memory.");
}


// AvP2 0x10025b26, NOLF 0x100512c0.
BOOL WINAPI DllMain(HINSTANCE hInstance, DWORD dwReason, LPVOID lpReserved)
{
	g_hInstance = hInstance;
	return TRUE;
}


// AvP2 0x10025b3a, NOLF 0x10051300.
static BOOL CALLBACK SE_OptionsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HWND hFilename, hAnim, hDebug, hCheckForce;
	WORD dwId;
	OPENFILENAME ofn;
	char filter[1024];
	char *pFilter;
	char theFileName[512];
	char theText[512];

	hFilename = GetDlgItem(hDlg, IDC_FILENAME);
	hAnim = GetDlgItem(hDlg, IDC_ANIMNAME);
	hDebug = GetDlgItem(hDlg, IDC_DEBUGMODE);
	hCheckForce = GetDlgItem(hDlg, IDC_FORCEOVERWRITE);

	switch(msg)
	{
		case WM_INITDIALOG:
		{
			SetWindowText(hFilename, *g_pFilename);
			SetWindowText(hAnim, *g_pAnimName);
			SendMessage(hDebug, BM_SETCHECK, *g_pDebugMode, 0);
			SendMessage(hCheckForce, BM_SETCHECK, *g_pForceOverwrite, 0);
			return TRUE;
		}

		case WM_COMMAND:
		{
			dwId = LOWORD(wParam);
			if(dwId == IDOK)
			{
				GetWindowText(hFilename, theText, sizeof(theText));
				*g_pFilename = theText;
				GetWindowText(hAnim, theText, sizeof(theText));
				*g_pAnimName = theText;
				*g_pDebugMode = SendMessage(hDebug, BM_GETCHECK, 0, 0);
				*g_pForceOverwrite = SendMessage(hCheckForce, BM_GETCHECK, 0, 0);
				EndDialog(hDlg, IDOK);
			}
			else if(dwId == IDCANCEL)
			{
				EndDialog(hDlg, IDCANCEL);
			}
			else if(dwId == IDC_BROWSE)
			{
				pFilter = filter;
				strcpy(pFilter, "ABC Files (*.abc)");
				pFilter += strlen(pFilter) + 1;
				strcpy(pFilter, "*.abc");
				pFilter += strlen(pFilter) + 1;
				strcpy(pFilter, "All Files (*.*)");
				pFilter += strlen(pFilter) + 1;
				strcpy(pFilter, "*.*");
				pFilter += strlen(pFilter) + 1;
				*pFilter = 0;

				GetWindowText(hFilename, theFileName, sizeof(theFileName));

				memset(&ofn, 0, sizeof(ofn));
				ofn.lStructSize = sizeof(ofn);
				ofn.lpstrFilter = filter;
				ofn.nFilterIndex = 1;
				ofn.lpstrFile = theFileName;
				ofn.nMaxFile = sizeof(theFileName);
				ofn.lpstrTitle = "Select file...";
				ofn.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST;
				ofn.lpstrDefExt = "abc";
				if(GetSaveFileName(&ofn))
				{
					SetWindowText(hFilename, ofn.lpstrFile);
				}
			}

			return TRUE;
		}
	}

	return FALSE;
}


// AvP2 0x10025ea2, NOLF 0x100517f0.
BOOL SE_OptionsDialog(ExportString *pFilename, ExportString *pAnimName,
	int *pDebugMode, int *pForceOverwrite)
{
	g_pFilename = pFilename;
	g_pAnimName = pAnimName;
	g_pDebugMode = pDebugMode;
	g_pForceOverwrite = pForceOverwrite;

	if(DialogBoxParam(g_hInstance, MAKEINTRESOURCE(IDD_OPTIONS), NULL,
		SE_OptionsDlgProc, 0) == IDOK)
	{
		return TRUE;
	}

	return FALSE;
}


// AvP2 0x10025eef, NOLF 0x10051890.
void SE_CloseLog()
{
	if(g_pLogFile)
	{
		fclose(g_pLogFile);
		g_pLogFile = NULL;
	}
}


// AvP2 0x10025f15, NOLF 0x100518f0.
void SE_OpenLog()
{
	SE_CloseLog();
	g_pLogFile = fopen("c:\\SE_Error.log", "wt");
}


// AvP2 0x10025f36, NOLF 0x10051950.
void SE_DebugPrint(const char *pFormat, ...)
{
	va_list args;
	char buf[4096];

	if(g_pLogFile)
	{
		va_start(args, pFormat);
		vsprintf(buf, pFormat, args);
		va_end(args);

		fprintf(g_pLogFile, "%s", buf);
	}
}


// AvP2 0x10025f98, NOLF 0x100519f0.
void SE_StatusBar(int bLog, const char *pFormat, ...)
{
	va_list args;
	char msg[4096];

	va_start(args, pFormat);
	vsprintf(msg, pFormat, args);
	va_end(args);

	SAA_statusBarSet(msg, 1);

	if(bLog)
		SE_DebugPrint("StatusBar: %s\n", msg);
}
