// talon: stand-in. The Processing module (..\PreProcessor\Processing.cpp,
// talon: 0x42f000..0x432910 in the image) has no DoProcessing yet; this empty
// talon: definition lets TProcessor.exe link until it is. Remove this file
// talon: from TProcessor.dsp when Processing.cpp defines it.

#include "..\PreProcessor\Processing.h"


void DoProcessing(CProcessorGlobs *pGlobs)
{
}
