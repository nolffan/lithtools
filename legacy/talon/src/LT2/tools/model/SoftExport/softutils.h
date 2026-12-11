// softutils.h -- the message boxes, the options dialog, the log file and
// the status bar of the LithTech Softimage|3D model exporter
// (LithExport.dll, 2000).
//
// talon: no image gives the name of this file or of its functions: the
// names are ours, from what the code does. The functions are an object of
// their own: in AvP2's release image the COMDAT functions of the object
// before (softexport.cpp, 0x10025a10..0x10025a7b) are between init and
// these functions. That object sorts after softexport.cpp and before
// streamsim.cpp: "softutils" sorts there.

#ifndef __SOFTUTILS_H__
#define __SOFTUTILS_H__

class ExportString;


// The "DebugMode" setting (softexport.cpp; AvP2 0x1003a548, NOLF
// 0x100c9e20).
extern BOOL g_bDebugMode;


// The return values of SE_MessageBox.
#define SE_MB_OK		0
#define SE_MB_YES		1
#define SE_MB_NO		2


// Shows a message box ("SoftExport"), with an OK button or (bYesNo) with
// Yes and No buttons, and writes the text to the log. Returns SE_MB_OK,
// SE_MB_YES or SE_MB_NO.
// AvP2 0x10025a80, NOLF 0x10051180.
int SE_MessageBox(int bYesNo, const char *pFormat, ...);

// AvP2 0x10025b12, NOLF 0x10051270.
void SE_OutOfMemory();

// Shows the options dialog. Returns TRUE if the user clicked OK.
// AvP2 0x10025ea2, NOLF 0x100517f0.
BOOL SE_OptionsDialog(ExportString *pFilename, ExportString *pAnimName,
	int *pDebugMode, int *pForceOverwrite);

// The log file, c:\SE_Error.log.
// AvP2 0x10025eef and 0x10025f15, NOLF 0x10051890 and 0x100518f0.
void SE_CloseLog();
void SE_OpenLog();

// Writes to the log file, if it is open.
// AvP2 0x10025f36, NOLF 0x10051950.
void SE_DebugPrint(const char *pFormat, ...);

// Sets Softimage's status bar text and (bLog) writes it to the log.
// AvP2 0x10025f98, NOLF 0x100519f0.
void SE_StatusBar(int bLog, const char *pFormat, ...);


#endif  // __SOFTUTILS_H__
