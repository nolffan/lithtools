// simple_dalloc.cpp -- dalloc and dfree for the tools (LithTech 1.x, 1999).
//
// talon: LT2's (src/LT2/tools/shared/engine/simple_dalloc.cpp), as the 1999
// image has it: 0x10007430..0x100074a0, with dalloc_z (DEdit's 2001 copy
// has it too).

#include <malloc.h>
#include <string.h>


// 0x10007430
void* dalloc(unsigned long size)
{
	if(size == 0)
		return 0;
	else
		return malloc(size);
}


// 0x10007450
void* dalloc_z(unsigned long size)
{
	void *pRet;

	if(size == 0)
		return 0;

	pRet = malloc(size);
	if(pRet)
		memset(pRet, 0, size);

	return pRet;
}


// 0x10007490
void dfree(void *ptr)
{
	free(ptr);
}
