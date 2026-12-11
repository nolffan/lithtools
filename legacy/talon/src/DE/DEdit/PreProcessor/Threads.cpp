//------------------------------------------------------------------
//
//	FILE	  : Threads.cpp
//
//	PURPOSE	  : Implementation for the thread routines.
//
//	CREATED	  : 2nd May 1996
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x00434630..0x00434900 (14 rows, 720 bytes;
// talon: progress/TProcessor_map.md). The file is the 2001 processor's
// talon: Win\Threads.cpp (src/LT2/tools/PreProcessorNOLF); the debug
// talon: Processor.exe of os_ltdev has its twins at 0x004396b0..0x00439960.
// talon: The directory is ours.

#include <windows.h>
#include <process.h>
#include <sys/types.h>
#include <sys/timeb.h>
#include <time.h>
#include "Threads.h"


// talon: g_nProcessors is .data 0x004553a0, g_CurProcessor .bss 0x00459d80.
static DWORD g_nProcessors=1, g_CurProcessor=0;


void *thd_CreateCriticalSection()
{
	CRITICAL_SECTION		*pRet;

	pRet = new CRITICAL_SECTION;
	if( pRet )
		InitializeCriticalSection( pRet );

	return pRet;
}

void thd_DeleteCriticalSection( void *pCS )
{
	DeleteCriticalSection( (LPCRITICAL_SECTION)pCS );
	delete pCS;
}


// talon: 1998 has no NULL test and no return value (0x00434680).
void thd_EnterCriticalSection( void *pCS )
{
	EnterCriticalSection( (LPCRITICAL_SECTION)pCS );
}


void thd_LeaveCriticalSection( void *pCS )
{
	LeaveCriticalSection( (LPCRITICAL_SECTION)pCS );
}



// A ThreadStarter is passed into InternalThreadFn.
class CThreadStarter
{
	public:
		
		void (*pFn)(void *pData);
		void *pData;
};

static unsigned long WINAPI InternalThreadFn(void *pData)
{
	CThreadStarter	starter = *((CThreadStarter*)pData);
	delete (CThreadStarter*)pData;

	starter.pFn(starter.pData);
	return 0;
}


THREAD_ID thd_BeginThread(void (*pFn)(void *pData), void *pArg)
{
	HANDLE			handle;
	CThreadStarter	*pStarter;
	DWORD			threadID;

	pStarter = new CThreadStarter;
	pStarter->pFn = pFn;
	pStarter->pData = pArg;
	handle = CreateThread(NULL, 0, InternalThreadFn, pStarter, 0, (unsigned long *)&threadID);

	if(g_nProcessors > 1)
	{
		g_CurProcessor = (g_CurProcessor+1) % g_nProcessors;
	}

	return (DWORD)handle;
}

void thd_EndThread()
{
	ExitThread(0);
}


void thd_WaitForFinish(THREAD_ID id)
{
	WaitForSingleObject((HANDLE)id, INFINITE);
}


void thd_WaitForMultipleToFinish(THREAD_ID *pIDs, DWORD nThreads)
{
	HANDLE	*handles = new HANDLE[nThreads];
	DWORD	i;

	for(i=0; i < nThreads; i++)
		handles[i] = (HANDLE)pIDs[i];

	WaitForMultipleObjects(nThreads, handles, TRUE, INFINITE);
	delete [] handles;
}


DWORD thd_Init()
{
	SYSTEM_INFO		info;
	DWORD			i, nProcessors;

	GetSystemInfo(&info);
	g_nProcessors = nProcessors = info.dwNumberOfProcessors;
	
	for(i=0; i < nProcessors; i++)
		if(!(info.dwActiveProcessorMask & (1<<i)))
			--g_nProcessors;

	if(g_nProcessors == 0)
		g_nProcessors = 1;

	g_CurProcessor = 0;
	return g_nProcessors;
}


void thd_Term()
{
}


void thd_Sleep(DWORD nMilliseconds)
{
	Sleep(nMilliseconds);
}


void thd_GetTimeString(char *pStr)
{
	_tzset();
	_strtime(pStr);
}


void thd_GetDateString(char *pStr)
{
	_tzset();
	_strdate(pStr);
}
