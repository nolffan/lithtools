// talon: the 1998 processor's interface to its front end, as TProcessor.exe
// talon: (1998-05-31) uses it. Written from the image (progress/TProcessor_map.md),
// talon: with the 2001 Processing.h (src/LT2/tools/PreProcessor) as the guide to
// talon: names. Only what the console front end (TProcessor.cpp) needs is here
// talon: yet; the Processing module will complete it.

#ifndef __PROCESSING_H__
#define __PROCESSING_H__

	#include <windows.h>


	// The options and results of one run. The front end clears it (972
	// bytes, 0x434561), fills in the first four fields and gives it to
	// InitProcessOptions and DoProcessing.
	class CProcessorGlobs
	{
	public:

		// These should be set by the caller.
		char	**m_Argv;			// the options after the world name
		DWORD	m_Argc;
		char	m_InputFile[200];	// the world, without .ed
		char	m_OutputFile[200];	// the DAT file (<world>.dat)

		// talon: the rest (0x198..0x3cc) is set by InitProcessOptions
		// talon: (0x42f090) and the processing; not laid out yet.
		DWORD	m_Unknown_198[141];
	};


	// ------------------------------------------------------ //
	// Functions the Processing module implements.
	// ------------------------------------------------------ //

	// Initializes the global structure from its m_Argv (0x42f090).
	void InitProcessOptions(CProcessorGlobs *pGlobs);

	// Does all the processing (0x431960).
	void DoProcessing(CProcessorGlobs *pGlobs);


	// ------------------------------------------------------ //
	// Functions the front end implements (TProcessor.cpp).
	// ------------------------------------------------------ //

	// talon: the names are the 2001 processor's.
	DWORD	ProcessorApp_GetTime();
	void	DrawStatusTextToScreen(const char *pMsg);

	// The progress stages (the names in TProcessor.cpp's table).
	#define PROGRESS_BSP			0
	#define PROGRESS_LIGHTING		1
	#define PROGRESS_HULLS			2
	#define PROGRESS_OPTIMIZATION	3
	#define PROGRESS_SETUP			4
	void	StartProgressStage(int iStage);
	void	EndProgressStage();
	void	SetProgressBar(float fPercent);

	// Question types and return values.
	#define QUES_YES		1
	#define QUES_NO			2
	#define QUES_CANCEL		4

	// Type is a combination of the above flags.
	// Returns one of the above flags.
	DWORD	AskQuestion(const char *pQuestion, DWORD type);

#endif
