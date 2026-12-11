//------------------------------------------------------------------
//
//	FILE	  : conparse.cpp
//
//	PURPOSE	  : The console-string parser: it cuts a command string
//				into tokens.
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x0040a880..0x0040aa40: cp_GetNewToken, then
// talon: cp_Parse (gettextureinfo calls it, 0x004168af). The map had these
// talon: two functions inside BspHullMaker and dtxmgr; the module is
// talon: between them in the alphabetical order. No 1998 source: written
// talon: from the image. The 1998 tokenizer is older than the 2001 one
// talon: (src/LT2/tools/sharedNOLF/engine/conparse.cpp): no '%' escape and
// talon: no parentheses; one quote at the start of a token groups it up to
// talon: the next quote. The file name and the names of the functions are
// talon: the 2001 ones.

#include <ctype.h>


#define PARSE_MAXARGS		30	// 0x0040aa0a
#define PARSE_MAXARGLEN		80	// 0x0040a942

#define GNT_NOTOKEN			0
#define GNT_GOTTOKEN		1
#define GNT_GOTSEMICOLON	2


static int cp_GetNewToken(char **ppCurPos, char **ppTokenPos);


// 0x0040a880
static int cp_GetNewToken(char **ppCurPos, char **ppTokenPos)
{
	char *pToken;
	char bInQuotes;		// talon: name ours
	int curChar;

	bInQuotes = 0;

	// Skip spaces.
	while(**ppCurPos == ' ')
		(*ppCurPos)++;

	// Is there even a string?
	if(**ppCurPos == 0)
		return GNT_NOTOKEN;

	if(**ppCurPos == '\"')
	{
		(*ppCurPos)++;
		bInQuotes = 1;
	}

	pToken = *ppTokenPos;
	for(;;)
	{
		curChar = **ppCurPos;

		if((curChar == ';' || iscntrl(curChar)) && !bInQuotes)
		{
			**ppTokenPos = 0;
			++(*ppTokenPos);
			if(pToken[0] == 0)
			{
				++(*ppCurPos);
				return GNT_GOTSEMICOLON;
			}
			else
			{
				return GNT_GOTTOKEN;
			}
		}

		if(curChar == 0 || (curChar == ' ' && !bInQuotes))
		{
			break;
		}
		else if(curChar == '\"' && bInQuotes)
		{
			(*ppCurPos)++;
			break;
		}

		**ppTokenPos = (char)curChar;
		// talon: a token of 80 characters or more ends the parse.
		if((*ppTokenPos - pToken) >= PARSE_MAXARGLEN)
			return GNT_NOTOKEN;

		++(*ppTokenPos);
		++(*ppCurPos);
	}

	**ppTokenPos = 0;
	++(*ppTokenPos);
	if(pToken[0] != 0)
		return GNT_GOTTOKEN;
	else
		return GNT_NOTOKEN;
}


// 0x0040a9b0
int cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs)
{
	int status;
	char *pCurArgBufferPos, *pToken;
	char *pCurPos;

	pCurPos = pCommand;
	pCurArgBufferPos = argBuffer;
	*nArgs = 0;

	for(;;)
	{
		pToken = pCurArgBufferPos;
		status = cp_GetNewToken(&pCurPos, &pCurArgBufferPos);

		if(status == GNT_NOTOKEN)
		{
			// All done..
			return 0;
		}
		else if(status == GNT_GOTTOKEN)
		{
			argPointers[*nArgs] = pToken;

			++(*nArgs);
			if(*nArgs >= PARSE_MAXARGS)
				break;
		}
		else if(status == GNT_GOTSEMICOLON)
		{
			// Got a semicolon.. finish up and tell them that there are more.
			*pNewCommandPos = pCurPos;
			return 1;
		}
	}

	return 0;
}
