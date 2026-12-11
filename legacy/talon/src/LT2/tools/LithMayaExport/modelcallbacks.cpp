// modelcallbacks.cpp -- the model's callback list (LithTech 1.x, 1999).
//
// talon: LT2's (src/LT2/tools/shared/model/modelcallbacks.cpp, written from
// ModelEdit's image), as the 1999 image has it: 0x10007380..0x10007430.

#include "modelcallbacks.h"


// What Notify walks: a registration has its callbacks at 0 and the next
// registration at 8; a callback is {fn, next}.
struct ModelCallback;

typedef void (*ModelCallbackFn)(CModelCallbackList *pList, void *pReg, unsigned long a1, void *a2);

struct ModelCallback
{
	ModelCallbackFn	m_Fn;
	ModelCallback	*m_pNext;
};

struct ModelCallbackReg
{
	ModelCallback		*m_pCallbacks;
	void				*m_pUser;
	ModelCallbackReg	*m_pNext;
};


// 0x10007380
CModelCallbackList::CModelCallbackList()
{
	Init(0);
}


// 0x10007390 (a jump to Term)
CModelCallbackList::~CModelCallbackList()
{
	Term();
}


// 0x100073a0
int CModelCallbackList::Init(void *pUser)
{
	m_pHead = 0;
	m_pUser = pUser;
	return 1;
}


// 0x100073c0
unsigned long CModelCallbackList::Term()
{
	unsigned long val = 1;
	return Notify(0, &val);
}


// 0x100073e0
unsigned long CModelCallbackList::Notify(unsigned long a1, void *a2)
{
	ModelCallbackReg *pReg, *pNext;
	ModelCallback *pCallback;

	for(pReg=(ModelCallbackReg*)m_pHead; pReg; pReg=pNext)
	{
		pNext = pReg->m_pNext;

		for(pCallback=pReg->m_pCallbacks; pCallback; pCallback=pCallback->m_pNext)
		{
			pCallback->m_Fn(this, pReg, a1, a2);
		}
	}

	return 0;
}
