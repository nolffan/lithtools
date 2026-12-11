// talon: streamsim.cpp: TProcessor.exe 0x00433d90..0x004342e0, after
// talon: RaySelecter's COMDATs and before TProcessor.cpp (the debug
// talon: Processor.exe has it at dbg 0x00439160..0x004396a0, before the
// talon: threads). No source of the 1998 module survives; the file name is
// talon: the 2001 one, whose streamsim_Open does the same with a class.
// talon: Written from the image. The names of the static functions and of
// talon: the two stream structures are ours.

#include <stdio.h>
#include <string.h>
#include "stdlithdefs.h"
#include "streamsim.h"


// ----------------------------------------------------------------------------- //
// File streams.
// ----------------------------------------------------------------------------- //

// talon: 0x24 bytes (0x004341ee).
typedef struct
{
	DStream		m_Stream;
	FILE		*m_pFile;		// +0x20
} SSFile;


// 0x00433d90.
static void ssfile_Read(DStream *pStream, void *pData, unsigned long size)
{
	if(size)
		fread(pData, size, 1, ((SSFile*)pStream)->m_pFile);
}

// 0x00433dd0.
static void ssfile_ReadString(DStream *pStream, char *pStr, unsigned long maxLen)
{
	WORD len;

	ssfile_Read(pStream, &len, sizeof(len));
	ssfile_Read(pStream, pStr, len);
	pStr[len] = 0;
}

// 0x00433e20.
static void ssfile_Write(DStream *pStream, void *pData, unsigned long size)
{
	if(size)
		fwrite(pData, size, 1, ((SSFile*)pStream)->m_pFile);
}

// 0x00433e60.
static void ssfile_WriteString(DStream *pStream, char *pStr)
{
	WORD len;

	len = (WORD)strlen(pStr);
	ssfile_Write(pStream, &len, sizeof(len));
	ssfile_Write(pStream, pStr, len);
}

// 0x00433ec0.
static void ssfile_SeekTo(DStream *pStream, unsigned long offset)
{
	fseek(((SSFile*)pStream)->m_pFile, offset, SEEK_SET);
}

// 0x00433ef0.
static unsigned long ssfile_GetPos(DStream *pStream)
{
	return ftell(((SSFile*)pStream)->m_pFile);
}

// 0x00433f10.
static int ssfile_ErrorStatus(DStream *pStream)
{
	return 0;
}


// ----------------------------------------------------------------------------- //
// Memory streams.
// ----------------------------------------------------------------------------- //

#define MEMSTREAM_GROW	300		// talon: 0x00433f50

// talon: 0x34 bytes (0x0043425a).
typedef struct
{
	DStream			m_Stream;
	unsigned char	*m_pData;		// +0x20
	unsigned long	m_Pos;			// +0x24
	unsigned long	m_AllocSize;	// +0x28
	unsigned long	m_Size;			// +0x2c
	int				m_bError;		// +0x30
} SSMem;


// 0x00433f20.
static void ssmem_SetSize(SSMem *pMem, unsigned long newSize)
{
	unsigned long newAlloc;
	unsigned char *pNewData;

	if(newSize > pMem->m_Size)
	{
		if(newSize < pMem->m_AllocSize)
		{
			pMem->m_Size = newSize;
		}
		else
		{
			newAlloc = pMem->m_AllocSize;
			do
			{
				newAlloc += MEMSTREAM_GROW;
			} while(newAlloc < newSize);

			pNewData = (unsigned char*)dalloc(newAlloc);
			memcpy(pNewData, pMem->m_pData, pMem->m_Size);

			if(pMem->m_pData)
			{
				dfree(pMem->m_pData);
				pMem->m_pData = NULL;
			}

			pMem->m_pData = pNewData;
			pMem->m_AllocSize = newAlloc;
			pMem->m_Size = newSize;
		}
	}
}

// 0x00433fd0.
static void ssmem_Read(DStream *pStream, void *pData, unsigned long size)
{
	SSMem *pMem = (SSMem*)pStream;

	if(pMem->m_bError == TRUE)
	{
		memset(pData, 0, size);
		return;
	}

	if(pMem->m_Pos + size > pMem->m_Size)
	{
		pMem->m_bError = TRUE;
		memset(pData, 0, size);
		return;
	}

	memcpy(pData, &pMem->m_pData[pMem->m_Pos], size);
	pMem->m_Pos += size;
}

// 0x00434060.
static void ssmem_ReadString(DStream *pStream, char *pStr, unsigned long maxLen)
{
	WORD len;

	ssmem_Read(pStream, &len, sizeof(len));
	if(len > maxLen)
	{
		((SSMem*)pStream)->m_bError = TRUE;
		pStr[0] = 0;
		return;
	}

	ssmem_Read(pStream, pStr, len);
	pStr[len] = 0;
}

// 0x004340d0.
static void ssmem_Write(DStream *pStream, void *pData, unsigned long size)
{
	SSMem *pMem = (SSMem*)pStream;

	ssmem_SetSize(pMem, pMem->m_Pos + size);
	memcpy(&pMem->m_pData[pMem->m_Pos], pData, size);
	pMem->m_Pos += size;
}

// 0x00434120.
static void ssmem_WriteString(DStream *pStream, char *pStr)
{
	WORD len;

	len = (WORD)strlen(pStr);
	ssmem_Write(pStream, &len, sizeof(len));
	ssmem_Write(pStream, pStr, len);
}

// 0x00434180.
static void ssmem_SeekTo(DStream *pStream, unsigned long offset)
{
	SSMem *pMem = (SSMem*)pStream;

	if(offset > pMem->m_Size)
		pMem->m_bError = TRUE;
	else
		pMem->m_Pos = offset;
}

// 0x004341a0.
static unsigned long ssmem_GetPos(DStream *pStream)
{
	return ((SSMem*)pStream)->m_Pos;
}

// 0x004341b0.
static int ssmem_ErrorStatus(DStream *pStream)
{
	return ((SSMem*)pStream)->m_bError;
}


// ----------------------------------------------------------------------------- //
// Interface functions.
// ----------------------------------------------------------------------------- //

DStream* streamsim_Open(const char *pFilename, const char *pAccess)
{
	FILE *fp;
	SSFile *pFile;

	fp = fopen(pFilename, pAccess);
	if(!fp)
		return NULL;

	pFile = (SSFile*)dalloc(sizeof(SSFile));
	pFile->m_pFile = fp;
	pFile->m_Stream.Read = ssfile_Read;
	pFile->m_Stream.ReadString = ssfile_ReadString;
	pFile->m_Stream.Write = ssfile_Write;
	pFile->m_Stream.WriteString = ssfile_WriteString;
	pFile->m_Stream.SeekTo = ssfile_SeekTo;
	pFile->m_Stream.GetPos = ssfile_GetPos;
	pFile->m_Stream.ErrorStatus = ssfile_ErrorStatus;
	return &pFile->m_Stream;
}


void streamsim_Close(DStream *pStream)
{
	fclose(((SSFile*)pStream)->m_pFile);
	dfree(pStream);
}


DStream* streamsim_OpenMemStream()
{
	SSMem *pMem;

	pMem = (SSMem*)dalloc(sizeof(SSMem));
	memset(pMem, 0, sizeof(SSMem));

	pMem->m_Stream.Read = ssmem_Read;
	pMem->m_Stream.ReadString = ssmem_ReadString;
	pMem->m_Stream.Write = ssmem_Write;
	pMem->m_Stream.WriteString = ssmem_WriteString;
	pMem->m_Stream.SeekTo = ssmem_SeekTo;
	pMem->m_Stream.GetPos = ssmem_GetPos;
	pMem->m_Stream.ErrorStatus = ssmem_ErrorStatus;
	return &pMem->m_Stream;
}


void streamsim_CloseMemStream(DStream *pStream)
{
	SSMem *pMem = (SSMem*)pStream;

	if(pMem->m_pData)
		dfree(pMem->m_pData);

	dfree(pMem);
}
