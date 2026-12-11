//------------------------------------------------------------------
//
//	FILE	  : EditObjects.h
//
//	PURPOSE	  : The objects of the edit world, and the functions
//				that load and save the nodes' properties.
//
//	CREATED	  : November 28 1996
//
//------------------------------------------------------------------

// talon: the 1998 EditObjects.h, as TProcessor.exe (1998-05-31) uses it.
// talon: Written from the image, with the 2001 EditObjects.h
// talon: (src/LT2/tools/sharedNOLF/world) as the guide to names.
// talon: EditObjects.cpp starts at 0x0040f390 in TProcessor.exe (the EH
// talon: tables of its .data1 block start at 0x0045e948; its literals
// talon: "Name", "Pos", "Rotation" are at 0x0045ea50..0x0045ea70 and its
// talon: .data at 0x00455120) and ends at 0x00410250, where the EditPoly
// talon: code starts (vtable 0x00455170, "Default"). In the debug
// talon: Processor.exe of os_ltdev it asserts at dbg 0x00412520
// talon: ("F:\Proj\DE\DEdit\Shared\EditObjects.cpp").
// talon:
// talon: The 1998 module has no dummy globals (g_DummyPos, g_DummyString):
// talon: CWorldNode::GetPos is inline and uses the property directly.

#ifndef __EDITOBJECTS_H__
	#define __EDITOBJECTS_H__

	#include "dynarray.h"
	#include "abstractio.h"
	#include "EditVert.h"
	#include "PropList.h"
	#include "WorldNode.h"


	class CBaseEditObj;


	// talon: .data 0x00455120..0x00455128 (also declared in WorldNode.h,
	// talon: for the inline GetPos).
	extern char *g_NameName, *g_PosName, *g_AnglesName;


	// talon: the image's order: 0x0040f3a0, 0x0040f620, 0x0040f880,
	// talon: 0x0040f960, 0x0040fb80, 0x0040fbf0. All are cdecl.
	CBaseProp*	CreatePropFromCode( int code, char *pName );		// 0x0040f3a0 (only LoadNodeProperties calls it)
	BOOL		LoadNodeProperties(CAbstractIO &file, CWorldNode *pNode);	// 0x0040f620 (EditRegion 0x00412ef5)
	BOOL		LoadObjectList(CAbstractIO &file, CMoArray<CBaseEditObj*> &theList);	// 0x0040f880 (Pre* 0x00425b3c)
	void		SaveNodeProperties(CAbstractIO &file, CWorldNode *pNode);	// 0x0040f960 (EditRegion 0x00413072)
	void		SaveObjectList(CAbstractIO &file, CMoArray<CBaseEditObj*> &theList);	// 0x0040fb80 (Pre* 0x0042601d)
	void		CopyRegionObjects( CMoArray<CBaseEditObj*> &in, CMoArray<CBaseEditObj*> &out );	// 0x0040fbf0 (Processing 0x00431b59)


	class CBaseEditObj : public CWorldNode
	{
		public:

									CBaseEditObj();							// 0x0040fe20: m_Type = Node_Object
									CBaseEditObj( const CBaseEditObj& src );	// 0x0040fe90: operator=

			// talon: the vtable is 0x00455130: the scalar deleting destructor
			// talon: (0x00410220), CWorldNode::Term (0x00437310),
			// talon: AllocateSameKind, DoCopy.
			virtual					~CBaseEditObj();						// 0x0040ff10: Term()
			virtual CWorldNode*		AllocateSameKind()	{return new CBaseEditObj;}	// 0x004101f0
			virtual void			DoCopy(CWorldNode *pOther);				// 0x0040ff90 (dbg 0x00413330: pOther->AsObject())

			// talon: 0x0040ffe0: the vertex position, the properties
			// talon: (CPropList::CopyValues) and the class name (strcpy).
			CBaseEditObj&			operator=( const CBaseEditObj& src );

		public:

			// talon: DoCopy and operator= copy only its first 12 bytes, the
			// talon: position (+0x94, +0x98, +0x9c).
			CEditVert				m_Vert;									// +0x94, to +0xbc
	};
	typedef char TALON_SIZE_CBaseEditObj[sizeof(CBaseEditObj) == 0xbc ? 1 : -1];	// new 0xbc (0x004101f4)


	typedef CMoArray<CBaseEditObj*> BaseEditObjArray;


#endif  // __EDITOBJECTS_H__
