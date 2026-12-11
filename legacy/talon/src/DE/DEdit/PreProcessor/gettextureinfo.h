// This module sets up a list of texture info structures for each texture in a level,
// then you can search the list for info on each texture.
// talon: the 1998 header, as TProcessor.exe (1998-05-31) uses it. The file
// talon: name, the class names and the field names are the 2001
// talon: processor's (src/LT2/tools/PreProcessor/gettextureinfo.h), where
// talon: the 1998 item is clearly the same. gettextureflags.cpp and
// talon: gettextureinfo.cpp include it.

#ifndef __GETTEXTUREINFO_H__
#define __GETTEXTUREINFO_H__

	#include <windows.h>
	#include "PreprocessorBase.h"
	#include "GoodLinkList.h"
	#include "StdLithDefs.h"
	#include "Helpers.h"


	class CPreWorld;


	// talon: a texture light. 0x50 bytes (`new`, 0x004168c6). The
	// talon: constructor is inline (0x004168e0); the debug Processor.exe
	// talon: has it out of line (dbg 0x0043d8c0). The 1998 class has no
	// talon: m_ZOffset: the parser (0x00416860) reads the radius from the
	// talon: fourth argument.
	class TLightDef
	{
		public:

					TLightDef()
					{
						m_bCentered			= FALSE;
						m_bDirectional		= FALSE;
						m_VOffset			= 0.0f;
						m_UOffset			= 0.0f;
						m_Radius			= 100.0f;

						m_InnerColor.Init(255, 255, 255);
						m_OuterColor.Init(0, 0, 0);
					}

			//only created at the center of the polygon
			BOOL	m_bCentered;		// +0x00

			//a directional light, not an omni
			BOOL	m_bDirectional;		// +0x04

			//UV coordinates of lights.
			PReal	m_UOffset;			// +0x08
			PReal	m_VOffset;			// +0x10

			PReal	m_Radius;			// +0x18

			PVector	m_InnerColor;		// +0x20
			PVector	m_OuterColor;		// +0x38
	};

	typedef char TALON_SIZE_TLightDef[sizeof(TLightDef) == 0x50 ? 1 : -1];


	// talon: 0x24 bytes (`new`, 0x00416bf4). The constructor is 0x00416ea0
	// talon: (a COMDAT), the destructor 0x00416760 and the scalar deleting
	// talon: destructor 0x00416730.
	class TInfo : public CGLLNode
	{
		public:

					TInfo()
					{
						m_pTextureName = "";
					}

					~TInfo()
					{
						DeleteAndClearArray(m_LightDefs);
					}

			DWORD					m_Width, m_Height;	// +0x08, +0x0c
			WORD					m_Flags;			// +0x10
			char					*m_pTextureName;	// +0x14
			CMoArray<TLightDef*>	m_LightDefs;		// +0x18
	};

	typedef char TALON_SIZE_TInfo[sizeof(TInfo) == 0x24 ? 1 : -1];


	// Builds the list of TInfos for the textures.
	// talon: 1998 has one function for the world (0x00416ad0).
	DWORD GetTextureInfo(CPreWorld *pWorld, CGLinkedList<TInfo*> &theList);

	// Find a TInfo in the list.
	// talon: 0x00416800, after the gettextureflags object's COMDATs: thus
	// talon: in gettextureflags.cpp in 1998, after GetTextureFlags (which
	// talon: calls it, not inline).
	TInfo* FindTInfo(CGLinkedList<TInfo*> &theList, const char *pTextureName);


#endif  // __GETTEXTUREINFO_H__
