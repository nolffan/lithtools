// talon: the 1998 processor's interface to its front end and the
// talon: processing's items that more than one module uses, as TProcessor.exe
// talon: (1998-05-31) has them. Written from the image
// talon: (progress/TProcessor_map.md), with the 2001 Processing.h
// talon: (src/LT2/tools/PreProcessorNOLF) as the guide to names.
// talon: Processing.cpp is 0x0042f000..0x00432950: dalloc (0x0042f000) is
// talon: its first function.

#ifndef __PROCESSING_H__
#define __PROCESSING_H__

	#include <windows.h>
	#include "DVector.h"
	#include "DynArray.h"


	class CEditBrush;


	// The options and results of one run. The front end clears it (972
	// bytes, 0x434561), fills in the first four fields and gives it to
	// InitProcessOptions and DoProcessing.
	// talon: InitProcessOptions (0x0042f090) sets the defaults, then reads
	// talon: each argument (a leading '-' or '+' is skipped) and compares it
	// talon: with the option names: CHelpers::UpperStrcmp (0x0043a7d0) for
	// talon: all but "NewLightTest", which uses the C library's compare
	// talon: (0x0044ab00). A name is from the 2001 processor where the option
	// talon: is the same; else it is ours, from the option's name.
	class CProcessorGlobs
	{
	public:

		// These should be set by the caller.
		char	**m_Argv;			// +0x000: the options after the world name
		DWORD	m_Argc;				// +0x004
		char	m_InputFile[200];	// +0x008: the world, without .ed
		char	m_OutputFile[200];	// +0x0d0: the DAT file (<world>.dat)

		BOOL	m_bNewLightTest;	// +0x198: "NewLightTest"; talon: name ours
		char	m_ProjectDir[200];	// +0x19c: "ProjectDir <dir>" (strncpy 199); default "."
		BOOL	m_bTextureFlags;			// +0x264: "TextureFlags"
		BOOL	m_bSelectProblemBrushes;	// +0x268: "SelectProblemBrushes"
		char	m_LeakFile[200];	// +0x26c: "LeakFile <file>" (strncpy 199)

		// talon: +0x334. "LightmaptoGouraud [a [b]]": sets the flag, then
		// talon: +0x338 to 20 and +0x33c to 3, each replaced by the next
		// talon: argument if that starts with a digit. The names are ours;
		// talon: what the two numbers do is not known yet.
		BOOL	m_bLightmapToGouraud;
		DWORD	m_Unknown_338;		// talon: +0x338, the first number (default 20)
		DWORD	m_Unknown_33c;		// talon: +0x33c, the second number (default 3)

		BOOL	m_bPortals;			// +0x340: TRUE; cleared by "NoPortals"
		BOOL	m_bHullMakers;		// +0x344: TRUE; cleared by "nohullmakers"; talon: name ours
		BOOL	m_bAllGouraud;		// +0x348: "AllGouraud"; talon: name ours
		BOOL	m_bAllLightmap;		// +0x34c: "AllLightmap"; talon: name ours
		BOOL	m_bReplaceTextures;	// +0x350: "replacetextures"
		BOOL	m_bBsp;				// +0x354: "bsp"
		BOOL	m_bUnseen;			// +0x358: "unseen"; talon: name ours (MakeBsp gets !m_bUnseen, 0x00431dab)

		// talon: +0x35c. "splitweight <w>" sets m_SplitWeight to w and
		// talon: m_BalanceWeight to 1 - w (0x0042f47a). Floats in 1998.
		float	m_SplitWeight, m_BalanceWeight;
		float	m_WorstWeight;		// +0x364: "worstweight <w>"; talon: name ours

		BOOL	m_bLight;			// +0x368: "light"

		// talon: +0x36c. "nocliplight" clears it, but nothing sets it:
		// talon: InitProcessOptions does not, and the front end clears the
		// talon: whole structure. See RETAIL_BUGS.md (if recorded).
		BOOL	m_bClipLight;

		BOOL	m_bUnderSample;		// +0x370: "undersample"; talon: name ours
		BOOL	m_bVerticesOnly;	// +0x374: "onlylightverts"

		// talon: +0x378. "ambientlight <r> <g> <b>", each clamped to
		// talon: 0..255 (0x0042f5c0). Three floats: LightMapMaker::Init
		// talon: copies them as one vector (0x0041992f). Name ours.
		CVector	m_AmbientLight;

		BOOL	m_bOptimize;		// +0x384: "optimize"
		BOOL	m_bFast;			// +0x388: "fast"
		DWORD	m_MaxDetail;		// +0x38c: "maxdetail <n>"
		DWORD	m_MaxVisDetail;		// +0x390: "maxvisdetail <n>"; talon: name ours
		BOOL	m_bLogFile;			// +0x394: "logfile"
		DWORD	m_nThreads;			// +0x398: "numthreads <n>", clamped to 0..40
		BOOL	m_bSkipDialog;		// +0x39c: "skipdialog"

		// The processor will fill these in.
		// talon: in the order GetWorldStats (0x00431220) and the end of
		// talon: DoProcessing (0x004312a0) use; the names are the 2001 ones.
		DWORD	m_nInputPolies;		// +0x3a0 (CEditRegion, 0x00413f40)
		DWORD	m_nInputVertices;	// +0x3a4 (CEditRegion, 0x00413f70)
		DWORD	m_nInputObjects;	// +0x3a8
		DWORD	m_nPoliesRemoved;	// +0x3ac: the unseen polies removed (0x00434900)
		DWORD	m_nOutputPolies;	// +0x3b0
		DWORD	m_nOutputVertices;	// +0x3b4
		DWORD	m_TreeDepth;		// +0x3b8
		DWORD	m_VisListMemory;	// +0x3bc
		DWORD	m_nLeaves;			// +0x3c0
		DWORD	m_nVisibleLeaves;	// +0x3c4
		DWORD	m_nLightMapNodes;	// +0x3c8: "Number of light map nodes: %d"; talon: name ours
	};

	typedef char TALON_SIZE_CProcessorGlobs[sizeof(CProcessorGlobs) == 0x3cc ? 1 : -1];


	// talon: 0x00459d30. DoProcessing sets it; BspGen, gettextureinfo and
	// talon: LightMapMaker read it.
	extern CProcessorGlobs *g_pGlobs;

	// talon: 0x00459d58. Processing's static initializer (0x00432560)
	// talon: makes it; PreBrush (0x00420c14..0x00420d73) adds to it; DoProcessing
	// talon: reads its count (0x00431cdf). The name and the element type are
	// talon: the 2001 ones.
	extern CMoArray<CEditBrush*>	g_ProblemBrushes;


	// ------------------------------------------------------ //
	// Functions the Processing module implements.
	// ------------------------------------------------------ //

	// Initializes the global structure from its m_Argv (0x42f090).
	void InitProcessOptions(CProcessorGlobs *pGlobs);

	// Does all the processing (0x431960).
	void DoProcessing(CProcessorGlobs *pGlobs);

	// talon: 0x0042fa40. Formats the message, writes it to the log, and
	// talon: gives it to DrawStatusTextToScreen. BrushToWorld, BspGen,
	// talon: BspHullMaker, LeakFile, LightMapMaker, PreBrush and
	// talon: gettextureflags call it.
	void DrawStatusText(const char *pMsg, ...);

	// talon: dalloc (0x0042f000) and dfree (0x0042f050) are declared in
	// talon: StdLith's stdlithdefs.h. dalloc sets a flag (0x00459fe8, which
	// talon: DoProcessing reads, 0x0043235c) before it throws.

	// talon: the dsys interface that dtxmgr's errors call: both do
	// talon: nothing in TProcessor.exe. The names are the 2001 ones
	// talon: (bdefs.h).
	void dsi_PrintToConsole(char *pMsg, ...);	// 0x0042f070
	void dsi_OnReturnError(int err);			// 0x0042f080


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

	// talon: Processing gives two arguments (0x00430250: push, push;
	// talon: 0x004303e6: 1 and 0), as the 2001 EndProgressStage(int iStage,
	// talon: BOOL); the front end (0x00434350) does not use them. The
	// talon: name of the second is ours.
	void	EndProgressStage(int iStage, BOOL bUnknown);
	void	SetProgressBar(float fPercent);

	// Question types and return values.
	#define QUES_YES		1
	#define QUES_NO			2
	#define QUES_CANCEL		4

	// Type is a combination of the above flags.
	// Returns one of the above flags.
	DWORD	AskQuestion(const char *pQuestion, DWORD type);

#endif
