//------------------------------------------------------------------
//
//	FILE	  : Processing.cpp
//
//	PURPOSE	  : The processing: the options, the loading and saving
//              of the .ed and .dat files, and DoProcessing, which
//              drives the whole pipeline.
//
//------------------------------------------------------------------

// talon: Processing.cpp: TProcessor.exe 0x0042f000..0x00432910
// talon: (progress/TProcessor_map.md). The 1998 assert names
// talon: F:\Proj\DE\DEdit\PreProcessor\Processing.cpp. Written from the
// talon: image, with the debug Processor.exe of os_ltdev (its twin starts
// talon: at dbg 0x00432240) and the 2001 Processing.cpp
// talon: (src/LT2/tools/PreProcessorNOLF) as the guides to the statements.
// talon: A name that neither source gives is ours, and its comment says so.
// talon:
// talon: The functions are in the image's order. After DoProcessing come
// talon: the static initializer of the globals (0x00432560) and the COMDAT
// talon: copies that this module emits first (0x004323b0..0x00432910). The
// talon: map's last row, DeleteAndClearArray<CBaseProp*> (0x00432910), is
// talon: PropList's: PropList.obj emits it first.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "stdlithdefs.h"
#include "lithexception.h"
#include "helpers.h"
#include "fileio.h"
#include "basetypes_de.h"
#include "Processing.h"
#include "EditRegion.h"
#include "EditBrush.h"
#include "EditPoly.h"
#include "EditObjects.h"
#include "PreWorld.h"
#include "PrePoly.h"
#include "PreSurface.h"
#include "BspGen.h"
#include "BspHullMaker.h"
#include "LightMapMaker.h"
#include "VisListBuilder.h"
#include "FindWorldModel.h"


// talon: the maximum of "numthreads" (0x0042f772). The 2001 name.
#define MAX_THREADS		40


// ------------------------------------------------------------------------ //
// Globals.
// ------------------------------------------------------------------------ //

// talon: 0x00459c30. The world's file title, for the log file's name.
// talon: The 2001 name.
char					g_InputFileTitle[256];

CProcessorGlobs			*g_pGlobs;						// 0x00459d30
FILE					*g_pLogFile;					// 0x00459d34; talon: the 2001 name

// talon: 0x00459d58. Constructed before g_StringHolder (the static
// talon: initializer, 0x00432560), so declared first here.
CMoArray<CEditBrush*>	g_ProblemBrushes;

// talon: 0x00459d38. The input region's strings (DoProcessing gives it
// talon: to the region, 0x00431b0b). The 2001 name.
CStringHolder			g_StringHolder;

CEditRegion				*g_InputRegion;					// 0x00459d54; talon: the 2001 name


// ------------------------------------------------------------------------ //
// Memory allocation (StdLith's dalloc and dfree).
// ------------------------------------------------------------------------ //

void* dalloc(unsigned long size)
{
	void *pRet;

	pRet = malloc((size_t)size);
	if(!pRet)
		throw CLithMemException();

	return pRet;
}


void dfree(void *ptr)
{
	free(ptr);
}


// talon: the dsys interface of dtxmgr's errors: nothing in 1998.
void dsi_PrintToConsole(char *pMsg, ...)
{
}


void dsi_OnReturnError(int err)
{
}


// ------------------------------------------------------------------------ //
// The options.
// ------------------------------------------------------------------------ //

void InitProcessOptions(CProcessorGlobs *pGlobs)
{
	int i;
	char *pArg;

	// talon: the order of the clears is the one that gives the image's
	// talon: store order (0x0042f0a4..0x0042f0d8); the source order is
	// talon: not known.
	pGlobs->m_bLightmapToGouraud = FALSE;
	pGlobs->m_bHullMakers = TRUE;
	pGlobs->m_bPortals = TRUE;
	pGlobs->m_bAllGouraud = FALSE;
	pGlobs->m_bAllLightmap = FALSE;
	pGlobs->m_bTextureFlags = FALSE;
	pGlobs->m_bSelectProblemBrushes = FALSE;
	pGlobs->m_LeakFile[0] = 0;
	pGlobs->m_bNewLightTest = FALSE;
	strcpy(pGlobs->m_ProjectDir, ".");

	for(i=0; i < (int)pGlobs->m_Argc; i++)
	{
		pArg = pGlobs->m_Argv[i];
		if(pArg[0] == '-' || pArg[0] == '+')
			pArg++;

		if(CHelpers::UpperStrcmp(pArg, "LeakFile"))
		{
			if(i+1 < (int)pGlobs->m_Argc)
				strncpy(pGlobs->m_LeakFile, pGlobs->m_Argv[i+1], 199);
		}
		else if(stricmp(pArg, "NewLightTest") == 0)
		{
			pGlobs->m_bNewLightTest = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "SelectProblemBrushes"))
		{
			pGlobs->m_bSelectProblemBrushes = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "TextureFlags"))
		{
			pGlobs->m_bTextureFlags = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "ProjectDir"))
		{
			if(i+1 < (int)pGlobs->m_Argc)
				strncpy(pGlobs->m_ProjectDir, pGlobs->m_Argv[i+1], 199);
		}
		else if(CHelpers::UpperStrcmp(pArg, "AllGouraud"))
		{
			pGlobs->m_bAllGouraud = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "AllLightmap"))
		{
			pGlobs->m_bAllLightmap = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "nohullmakers"))
		{
			pGlobs->m_bHullMakers = FALSE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "NoPortals"))
		{
			pGlobs->m_bPortals = FALSE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "LightmaptoGouraud"))
		{
			pGlobs->m_bLightmapToGouraud = TRUE;

			pGlobs->m_Unknown_338 = 20;
			if(i+1 < (int)pGlobs->m_Argc && isdigit(pGlobs->m_Argv[i+1][0]))
				pGlobs->m_Unknown_338 = atoi(pGlobs->m_Argv[i+1]);

			pGlobs->m_Unknown_33c = 3;
			if(i+2 < (int)pGlobs->m_Argc && isdigit(pGlobs->m_Argv[i+2][0]))
				pGlobs->m_Unknown_33c = atoi(pGlobs->m_Argv[i+2]);
		}
		else if(CHelpers::UpperStrcmp(pArg, "bsp"))
		{
			pGlobs->m_bBsp = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "replacetextures"))
		{
			pGlobs->m_bReplaceTextures = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "numthreads"))
		{
			if(i+1 < (int)pGlobs->m_Argc)
			{
				pGlobs->m_nThreads = atoi(pGlobs->m_Argv[i+1]);
				if((int)pGlobs->m_nThreads < 0)
					pGlobs->m_nThreads = 0;
				if((int)pGlobs->m_nThreads >= MAX_THREADS)
					pGlobs->m_nThreads = MAX_THREADS;
			}
		}
		else if(CHelpers::UpperStrcmp(pArg, "light"))
		{
			pGlobs->m_bLight = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "nocliplight"))
		{
			pGlobs->m_bClipLight = FALSE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "ambientlight"))
		{
			if(i+3 < (int)pGlobs->m_Argc)
			{
				pGlobs->m_AmbientLight.x = (float)atof(pGlobs->m_Argv[i+1]);
				pGlobs->m_AmbientLight.y = (float)atof(pGlobs->m_Argv[i+2]);
				pGlobs->m_AmbientLight.z = (float)atof(pGlobs->m_Argv[i+3]);
				VEC_CLAMP(pGlobs->m_AmbientLight, 0.0f, 255.0f);
			}
		}
		else if(CHelpers::UpperStrcmp(pArg, "unseen"))
		{
			pGlobs->m_bUnseen = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "skipdialog"))
		{
			pGlobs->m_bSkipDialog = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "optimize"))
		{
			pGlobs->m_bOptimize = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "fast"))
		{
			pGlobs->m_bFast = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "undersample"))
		{
			pGlobs->m_bUnderSample = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "onlylightverts"))
		{
			pGlobs->m_bVerticesOnly = TRUE;
		}
		else if(CHelpers::UpperStrcmp(pArg, "maxdetail"))
		{
			if(i+1 < (int)pGlobs->m_Argc)
				pGlobs->m_MaxDetail = atoi(pGlobs->m_Argv[i+1]);
		}
		else if(CHelpers::UpperStrcmp(pArg, "maxvisdetail"))
		{
			if(i+1 < (int)pGlobs->m_Argc)
				pGlobs->m_MaxVisDetail = atoi(pGlobs->m_Argv[i+1]);
		}
		else if(CHelpers::UpperStrcmp(pArg, "worstweight"))
		{
			if(i+1 < (int)pGlobs->m_Argc)
				pGlobs->m_WorstWeight = (float)atof(pGlobs->m_Argv[i+1]);
		}
		else if(CHelpers::UpperStrcmp(pArg, "splitweight"))
		{
			if(i+1 < (int)pGlobs->m_Argc)
			{
				pGlobs->m_SplitWeight = (float)atof(pGlobs->m_Argv[i+1]);
				pGlobs->m_BalanceWeight = 1.0f - pGlobs->m_SplitWeight;
			}
		}
		else if(CHelpers::UpperStrcmp(pArg, "logfile"))
		{
			pGlobs->m_bLogFile = TRUE;
		}
	}
}


// ------------------------------------------------------------------------ //
// The log and the status text.
// ------------------------------------------------------------------------ //

// Opens the log file, the first <world>_<n>.log not taken (0x0042f970).
void OpenLogFile()
{
	char	fileName[256];
	DWORD	i;

	if(g_pGlobs->m_bLogFile)
	{
		for(i=0; i < 5000; i++)
		{
			sprintf(fileName, "%s_%d.log", g_InputFileTitle, i);
			if(!fopen(fileName, "rt"))
				break;
		}

		sprintf(fileName, "%s_%d.log", g_InputFileTitle, i);
		g_pLogFile = fopen(fileName, "wt");
	}
}


// 0x0042fa10.
void CloseLogFile()
{
	if(g_pGlobs->m_bLogFile && g_pLogFile)
	{
		fclose(g_pLogFile);
		g_pLogFile = NULL;
	}
}


void DrawStatusText(const char *pMsg, ...)
{
	char msg[500];
	va_list marker;

	va_start(marker, pMsg);
	vsprintf(msg, pMsg, marker);
	va_end(marker);

	if(g_pLogFile)
	{
		fprintf(g_pLogFile, "%s\r\n", msg);
		fflush(g_pLogFile);
	}

	DrawStatusTextToScreen(msg);
}


// ------------------------------------------------------------------------ //
// The progress functions (0x0042faa0..0x0042fb20). talon: the names are
// the 2001 ones where the use is the same; else ours.
// ------------------------------------------------------------------------ //

// talon: the hulls' (BuildWorldHulls, 0x00430466).
void ProgressFn(float fPercent)
{
	SetProgressBar(fPercent);
}


// talon: the BSP's (MakeBsp, 0x00430219).
void BspProgressFn(CBspGen *pBspGen, float fPercent)
{
	SetProgressBar(fPercent);
}


// talon: the lighting's (LightWorld, 0x004303ad). Name ours.
void LightProgressFn(float fPercent)
{
	SetProgressBar(fPercent);
}


// talon: the PVS's (MakeWorldPVS, 0x0043051f).
void PVSProgressFn(float fPercent)
{
	SetProgressBar(fPercent);
}


// talon: 0x0042fb20. Its address is in the image's data; its use is not
// known yet. Name ours.
void UnknownProgressFn(float fPercent)
{
	SetProgressBar(fPercent);
}


// ------------------------------------------------------------------------ //
// The .ed file.
// ------------------------------------------------------------------------ //

// Removes the brushes with a detail level above MaxDetail (0x0042fb40;
// the name is the 2001 one). Their children go to the root.
void RemoveDetailBrushes(CEditRegion *pRegion)
{
	LPOS		pos, curPos;
	CEditBrush	*pBrush;
	GPOS		childPos;

	for(pos=pRegion->m_Brushes; pos; )
	{
		curPos = pos;
		pBrush = pRegion->m_Brushes.GetNext(pos);

		if(GetDetailLevel(pBrush) > g_pGlobs->m_MaxDetail)
		{
			for(childPos=pBrush->m_Children; childPos; )
				pRegion->DetachNode(pBrush->m_Children.GetNext(childPos), TRUE);

			pRegion->DetachNode(pBrush, FALSE);
			pRegion->m_Brushes.RemoveAt(curPos);
			delete pBrush;
		}
	}
}


// talon: 0x0042fc50, empty: LoadEDFile calls it after RemoveDetailBrushes.
// talon: The 2001 processor calls a CheckRegion there (it is not in
// talon: NOLF's). Name ours.
void CheckRegion(CEditRegion *pRegion)
{
}


// Loads the ED file into g_InputRegion (0x0042fc60).
BOOL LoadEDFile()
{
	CMoFileIO			file;
	char				fileName[256];
	DWORD				version;
	RegionLoadStatus	status;

	sprintf(fileName, "%s.ed", g_pGlobs->m_InputFile);
	if(!file.Open(fileName, "rb"))
	{
		DrawStatusText("Can't open ED file: %s.", fileName);
		return FALSE;
	}

	status = g_InputRegion->LoadFile(file, &version);
	file.Close();

	g_pGlobs->m_nInputPolies = g_InputRegion->GetTotalNumPolies();
	g_pGlobs->m_nInputVertices = g_InputRegion->GetTotalNumPoints();
	g_pGlobs->m_nInputObjects = g_InputRegion->m_Objects.GetSize();

	if(status == REGIONLOAD_INVALIDFILEVERSION)
	{
		DrawStatusText("Invalid ED file version (%d).", version);
		return FALSE;
	}
	else if(status == REGIONLOAD_INVALIDFILE)
	{
		DrawStatusText("The ED file is corrupt (error code %d).", g_InputRegion->m_LoadErrorCode);
		return FALSE;
	}

	g_InputRegion->ClearSelections();
	RemoveDetailBrushes(g_InputRegion);
	CheckRegion(g_InputRegion);
	return TRUE;
}


// Saves the ED file (with the selections) over the input (0x0042fe60).
BOOL SaveEDFile()
{
	CMoFileIO	file;
	char		fileName[256];

	sprintf(fileName, "%s.ed", g_pGlobs->m_InputFile);
	if(file.Open(fileName, "wb"))
	{
		g_InputRegion->SaveFile(file, TRUE);
		return TRUE;
	}

	DrawStatusText("Can't open ED file %s for writing.", fileName);
	return FALSE;
}


// ------------------------------------------------------------------------ //
// The .dat file.
// ------------------------------------------------------------------------ //

// Loads the DAT file (0x0042ff70).
BOOL LoadDATFile(CPreWorld *pWorld, BOOL bWarn)
{
	CMoFileIO	file;
	DWORD		status;

	if(!file.Open(g_pGlobs->m_OutputFile, "rb"))
	{
		if(bWarn)
			DrawStatusText("Error loading %s.", g_pGlobs->m_OutputFile);

		return FALSE;
	}

	status = pWorld->LoadFile(file);
	if(status == 0)
	{
		file.Close();
		return TRUE;
	}

	file.Close();
	if(status == 1)
		DrawStatusText("DAT file %s is an invalid version.", g_pGlobs->m_OutputFile);
	else
		DrawStatusText("DAT file %s is corrupt.", g_pGlobs->m_OutputFile);

	return FALSE;
}


// Saves the DAT file (0x004300e0).
//
// talon: RETAIL BUG: answering No to "Try again?" returns TRUE
// talon: (0x0043015e), so DoProcessing goes on as if the file had been
// talon: written.
BOOL SaveDATFile(CPreWorld *pWorld)
{
	CMoFileIO	outFile;
	DWORD		response;

	while(TRUE)
	{
		if(outFile.Open(g_pGlobs->m_OutputFile, "wb"))
		{
			pWorld->SaveFile(outFile);
			break;
		}

		response = AskQuestion("Error opening output file.  Try again?", QUES_YES|QUES_NO|QUES_CANCEL);
		if(response == QUES_CANCEL)
			return FALSE;
		else if(response == QUES_NO)
			break;
	}

	return TRUE;
}


// ------------------------------------------------------------------------ //
// The stages.
// ------------------------------------------------------------------------ //

// Makes the BSP (0x004301e0). talon: the names of the two flags are
// not known yet (CBspGen::GenerateBspTree).
BOOL MakeBsp(CPreWorld *pWorld, BOOL bUnknown1, BOOL bUnknown2)
{
	CBspGen		bspGen;
	DWORD		i;
	GPOS		pos;
	CPrePoly	*pPoly;

	StartProgressStage(PROGRESS_BSP);
	bspGen.m_ProgressFn = (void (*)(float))BspProgressFn;
	bspGen.GenerateBspTree(pWorld, bUnknown1, bUnknown2, g_pGlobs->m_nThreads);
	EndProgressStage(PROGRESS_BSP, FALSE);

	// Make all polies full brightness, so they're not required to light it.
	for(pos=pWorld->m_Polies; pos; )
	{
		pPoly = pWorld->m_Polies.GetNext(pos);

		for(i=0; i < pPoly->NumVerts(); i++)
		{
			VEC_SET(pPoly->m_BasePoly.m_Verts[i].m_Color, 255.0f, 255.0f, 255.0f);
		}
	}

	DrawStatusText("Num detail nodes: %d", pWorld->NumDetailNodes());
	return TRUE;
}


// Lights the world (0x00430350; the name is ours).
BOOL LightWorld(CEditRegion *pRegion, CPreWorld *pWorld)
{
	CLightMapMaker	lightMapMaker;

	StartProgressStage(PROGRESS_LIGHTING);
	lightMapMaker.Init(pRegion, pWorld, !g_pGlobs->m_bUnderSample, &g_pGlobs->m_AmbientLight,
		g_pGlobs->m_bClipLight, LightProgressFn);
	lightMapMaker.Process();
	EndProgressStage(PROGRESS_LIGHTING, FALSE);

	return TRUE;
}


// Makes the hulls (0x00430440; the name is the 2001 one).
void BuildWorldHulls(CPreWorld *pWorld, DWORD maxDetail)
{
	CHullInfo	info;

	StartProgressStage(PROGRESS_HULLS);
	// talon: the result goes through a char (setne, then sign
	// talon: extension, 0x00430473): a DBOOL variable. Name ours.
	DBOOL bError = MakeHulls(&info, pWorld, ProgressFn, maxDetail) != 0;
	if(bError)
		DrawStatusText("Error making hulls.");

	EndProgressStage(PROGRESS_HULLS, FALSE);
}


// Makes the PVS (0x004304b0; the name is the 2001 one).
BOOL MakeWorldPVS(CPreWorld *pWorld)
{
	PVSInfo		info;

	BuildWorldHulls(pWorld, g_pGlobs->m_MaxVisDetail);
	StartProgressStage(PROGRESS_OPTIMIZATION);

	memset(&info, 0, sizeof(info));
	info.m_pWorld = pWorld;
	info.m_ProgressFn = PVSProgressFn;
	info.m_bFast = g_pGlobs->m_bFast;
	info.m_nThreads = g_pGlobs->m_nThreads;

	DBOOL bError = MakePVS(&info) != 0;	// talon: as in BuildWorldHulls (0x00430542)
	if(bError)
	{
		DrawStatusText("Error making PVS.");
		return FALSE;
	}

	EndProgressStage(PROGRESS_OPTIMIZATION, FALSE);
	return TRUE;
}


// Makes the hulls and removes the polies that no leaf sees
// (0x004305d0; the name is ours).
void RemoveUnseenPolies(CPreWorld *pWorld)
{
	CUnseenPolyRemover	remover;

	BuildWorldHulls(pWorld, 100);
	g_pGlobs->m_nPoliesRemoved = remover.RemoveUnseenPolies(pWorld);
	DrawStatusText("Number of (unseen) polies removed: %d", g_pGlobs->m_nPoliesRemoved);
}


// Removes the hull makers' polies and surfaces (0x00430630; the name is
// ours).
void RemoveHullMakers(CPreWorld *pWorld)
{
	GPOS		pos;
	CPrePoly	*pPoly;
	CPreSurface	*pSurface;

	for(pos=pWorld->m_Polies; pos; )
	{
		pPoly = pWorld->m_Polies.GetNext(pos);

		if(pPoly->m_pSurface->m_Flags & SURF_HULLMAKER)
		{
			pWorld->m_Polies.RemoveAt(pPoly);
			DeletePoly(pPoly);
		}
	}

	for(pos=pWorld->m_Surfaces; pos; )
	{
		pSurface = pWorld->m_Surfaces.GetNext(pos);

		if(pSurface->m_Flags & SURF_HULLMAKER)
		{
			pWorld->m_Surfaces.RemoveAt(pSurface);
			delete pSurface;
		}
	}
}
