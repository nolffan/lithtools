//------------------------------------------------------------------
//
//	FILE	  : Threads.h
//
//	PURPOSE	  : Puts wrappers on the thread functions for a 
//              particular OS.
//
//	CREATED	  : 2nd May 1996
//
//------------------------------------------------------------------
// talon: the 2001 processor's Win\Threads.h (src/LT2/tools/PreProcessorNOLF),
// talon: as TProcessor.exe (1998-05-31) uses it: Threads.cpp is
// talon: 0x00434630..0x00434900. 1998 differs in one function:
// talon: thd_EnterCriticalSection returns nothing and does not test its
// talon: argument (0x00434680).

#ifndef __THREADS_H__
	#define __THREADS_H__

	#include <windows.h>


	// Defines....
	#define THREAD_ID			DWORD
	#define INVALID_THREAD_ID	0


	// Functions....

	// Initializes and returns the number of processors on this system.
	DWORD			thd_Init();						// 0x00434810
	void			thd_Term();						// 0x00434890

	void			thd_Sleep(DWORD nMilliseconds);	// 0x004348a0

	void*			thd_CreateCriticalSection();				// 0x00434630
	void			thd_DeleteCriticalSection( void *pCS );		// 0x00434660

	void			thd_EnterCriticalSection( void *pCS );		// 0x00434680
	void			thd_LeaveCriticalSection( void *pCS );		// 0x004346a0

	// Call this to start a new thread.
	// Returns INVALID_THREAD_ID if there is an error.
	THREAD_ID		thd_BeginThread( void (*pFn)(void *pData), void *pArg );	// 0x004346f0

	// Call this from inside the thread function before it exits.
	void			thd_EndThread();				// 0x00434770

	// Wait for a thread to finish.
	void			thd_WaitForFinish(THREAD_ID id);	// 0x00434790
	void			thd_WaitForMultipleToFinish(THREAD_ID *pIDs, DWORD nThreads);	// 0x004347b0

	// Ok, these aren't related to threads....
	void			thd_GetTimeString(char *pStr);	// 0x004348c0
	void			thd_GetDateString(char *pStr);	// 0x004348e0

#endif
