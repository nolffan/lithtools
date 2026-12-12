
// ------------------------------------------------------------------------
// modelcallbacks.cpp (the name is ours: nothing in the image names this
// module or its class)
// talon: 2001's, written from the image (0x433084..0x43311c, between
// modelallocations and pixelformat by name): CModelCallbackList, Model's
// member at 0x14.  Its ctor is the first call in Model's (0x42aa15), its
// Term the first in Model::Term's (0x42ae02).  Nothing in ModelEdit
// registers a callback; the registration and callback records are read
// here only as far as Notify walks them.
// ------------------------------------------------------------------------
#include "bdefs.h"
#include "model.h"

// talon: no <string> for ModelEdit or LithExport: ModelEdit's module
// (0x4330a5..0x43311c) has no initializer (the one at 0x433084 is
// modelallocations', at the end of its code), and LithExport's 2000 copy
// has none (it starts with the constructor, AvP2 0x10025170). DEdit's
// build keeps the include it had.
#if !defined(LITHEXPORT) && !defined(MODEL_STANDALONE)
#include <string>
#endif


// What Notify walks (0x4330f0..0x43310b): a registration has its callbacks
// at 0 and the next registration at 8; a callback is {fn, next}.
struct ModelCallback;

typedef void (*ModelCallbackFn)(CModelCallbackList *pList, void *pReg, uint32 a1, void *a2);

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


// 0x4330a5
CModelCallbackList::CModelCallbackList()
{
	Init(LTNULL);
}


// 0x4330b3 (a jump to Term)
CModelCallbackList::~CModelCallbackList()
{
	Term();
}


// 0x4330b8
LTBOOL CModelCallbackList::Init(void *pUser)
{
	m_pHead = LTNULL;
	m_pUser = pUser;
	return LTTRUE;
}


// 0x4330c8
LTRESULT CModelCallbackList::Term()
{
	uint32 val = 1;
	return Notify(0, &val);
}


// 0x4330e0
LTRESULT CModelCallbackList::Notify(uint32 a1, void *a2)
{
	// talon: LithExport's AvP2 release frame (cl 8447 /Od orders the locals
	// by a hash of their names; AvP2 0x100251e1) gives the names.
	ModelCallbackReg *pCur, *pNext;
	ModelCallback *pCallback;

	for(pCur=(ModelCallbackReg*)m_pHead; pCur; pCur=pNext)
	{
		pNext = pCur->m_pNext;

#ifdef LITHEXPORT
		// talon: the 2000 copy walks the callbacks with a while (LithExport
		// AvP2 0x100251e1).
		pCallback = pCur->m_pCallbacks;
		while(pCallback)
		{
			pCallback->m_Fn(this, pCur, a1, a2);
			pCallback = pCallback->m_pNext;
		}
#else
		for(pCallback=pCur->m_pCallbacks; pCallback; pCallback=pCallback->m_pNext)
		{
			pCallback->m_Fn(this, pCur, a1, a2);
		}
#endif
	}

	return LT_OK;
}


#ifdef LITHEXPORT
// talon: two functions that only the 2000 copy has (LithExport.dll: AvP2
// 0x10025244 and 0x10025292, NOLF 0x100504f0 and 0x10050570, after
// Notify); ModelEdit's 2001 copy has neither. Nothing in LithExport calls
// them. The names are ours.

// Takes pReg out of the list (it doesn't free it).
void CModelCallbackList::RemoveRegistration(void *pReg)
{
	ModelCallbackReg **ppPrev;
	ModelCallbackReg *pCur;

	ppPrev = (ModelCallbackReg**)&m_pHead;
	for(pCur=(ModelCallbackReg*)m_pHead; pCur; pCur=pCur->m_pNext)
	{
		if(pCur == pReg)
		{
			*ppPrev = pCur->m_pNext;
			return;
		}

		ppPrev = &pCur->m_pNext;
	}
}


// The registration whose callback list is pCallbacks, or NULL.
void* CModelCallbackList::FindRegistration(void *pCallbacks)
{
	ModelCallbackReg *pCur;

	for(pCur=(ModelCallbackReg*)m_pHead; pCur; pCur=pCur->m_pNext)
	{
		if(pCur->m_pCallbacks == pCallbacks)
			return pCur;
	}

	return LTNULL;
}
#endif
