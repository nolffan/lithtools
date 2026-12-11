// modelcallbacks.h -- the model's callback list (LithTech 1.x, 1999).
//
// talon: the class of LT2's modelcallbacks.cpp (src/LT2/tools/shared/
// model), as the 1999 image has it (0x10007380..0x10007430). The model's
// constructor (0x10002be0) makes one (0x10007380). The names are ours.

#ifndef __MODELCALLBACKS_H__
#define __MODELCALLBACKS_H__

class CModelCallbackList
{
public:

					CModelCallbackList();			// 0x10007380: Init(0)
					~CModelCallbackList();			// 0x10007390

	int				Init(void *pUser);				// 0x100073a0
	unsigned long	Term();							// 0x100073c0: Notify(0, &1)
	unsigned long	Notify(unsigned long a1, void *a2);	// 0x100073e0

public:

	void			*m_pHead;
	void			*m_pUser;
};

#endif  // __MODELCALLBACKS_H__
