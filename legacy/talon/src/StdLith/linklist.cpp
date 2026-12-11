// talon: The linked lists' shared struct bank (linklist.h). TProcessor.exe
// talon: has the bank at 0x459ec0 and its reference count at 0x459edc, in
// talon: the uninitialized data, between the library objects' data that
// talon: 0x438a00 and 0x43a790 use (the struct bank's code, 0x438fa0, is
// talon: between them too): so a StdLith object has them, not an own
// talon: object. The 2001 StdLith defines them in linklist.cpp (there the
// talon: count is g_LinkListRefCount, an int set to 0). Only the own code
// talon: uses them, so the linker takes this object only when a list does.

#include "stdlithdefs.h"
#include "struct_bank.h"
#include "linklist.h"


StructBank	g_LinkListBank;
DWORD		g_LinkListBankRefCount;
