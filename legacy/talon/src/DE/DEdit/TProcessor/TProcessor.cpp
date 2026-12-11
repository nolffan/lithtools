// talon: TProcessor.exe's console front end (0x4342e0..0x434630), written
// talon: from the image (progress/TProcessor_map.md). The file name is the
// talon: project's (F:\Proj\DE\DEdit\TProcessor); the function names are the 2001
// talon: processor's (src/LT2/tools/PreProcessor/ProcessorApp.cpp) where they
// talon: do the same thing.

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <conio.h>
#include "..\PreProcessor\Processing.h"


#define NUM_PROGRESS_STARS	50


// The progress stage being shown (-1: none), and its name.
static int g_iProgressStage = -1;
static const char *g_ProgressStageNames[] =
{
	"Generating BSP    ",
	"Lighting          ",
	"Generating Hulls  ",
	"Full Optimization ",
	"Setting Up        "
};

// How many stars the bar shows now.
static int g_nProgressStars;


DWORD ProcessorApp_GetTime()
{
	return timeGetTime();
}


void DrawStatusTextToScreen(const char *pMsg)
{
	printf("%s\r\n", pMsg);
}


void StartProgressStage(int iStage)
{
	printf("\n");
	g_nProgressStars = 0;
	g_iProgressStage = iStage;
	SetProgressBar(0.0f);
}


void EndProgressStage(int iStage, BOOL bUnknown)
{
	SetProgressBar(1.0f);
	g_iProgressStage = -1;
	printf("\n");
}


void SetProgressBar(float fPercent)
{
	char str[256];
	char *pPos;
	int nStars, i;

	if(g_iProgressStage < 0 || g_iProgressStage > 4)
		return;

	sprintf(str, "\r%s [", g_ProgressStageNames[g_iProgressStage]);
	pPos = &str[strlen(str)];

	nStars = (int)(fPercent * NUM_PROGRESS_STARS);
	if(nStars == g_nProgressStars)
		return;

	g_nProgressStars = nStars;
	for(i=0; i < nStars; i++)
		*pPos++ = '*';

	for(i=0; i < NUM_PROGRESS_STARS - nStars; i++)
		*pPos++ = ' ';

	pPos[1] = 0;
	pPos[0] = ']';
	printf(str);
}


DWORD AskQuestion(const char *pQuestion, DWORD type)
{
	char ch;

	if((type & QUES_YES) && (type & QUES_NO) && (type & QUES_CANCEL))
	{
		printf("%s (Yes/No/Cancel) ", pQuestion);
		for(;;)
		{
			ch = toupper(getch());
			if(ch == 'Y')
				return QUES_YES;
			else if(ch == 'N')
				return QUES_NO;
			else if(ch == 'C')
				return QUES_CANCEL;
		}
	}
	else
	{
		printf("%s (Yes/No) ", pQuestion);
		for(;;)
		{
			ch = toupper(getch());
			if(ch == 'Y')
				return QUES_YES;
			else if(ch == 'N')
				return QUES_NO;
		}
	}
}


int main(int argc, char **argv)
{
	CProcessorGlobs globs;

	printf("--- DirectEngine World Processor ---\n\n");

	if(argc <= 1)
	{
		printf("No world file specified.\n");
		return 0;
	}

	memset(&globs, 0, sizeof(globs));
	strcpy(globs.m_InputFile, argv[1]);
	sprintf(globs.m_OutputFile, "%s.dat", globs.m_InputFile);
	globs.m_Argv = &argv[2];
	globs.m_Argc = argc - 2;

	InitProcessOptions(&globs);
	DoProcessing(&globs);

	printf("\nPress a key to exit");
	while(!kbhit())
	{
	}
	printf("\n");

	return 1;
}
