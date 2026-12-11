//------------------------------------------------------------------
//
//	FILE	  : PropList.h
//
//	PURPOSE	  : Defines CPropList and related classes.
//
//	CREATED	  : December 1 1996
//
//------------------------------------------------------------------

// talon: the 1998 PropList.h, as TProcessor.exe (1998-05-31) uses it.
// talon: Written from the image, with the 2001 PropList.h
// talon: (src/LT2/tools/sharedNOLF/world) as the guide to names. PropList.cpp
// talon: is 0x00432950..0x004334c0 in TProcessor.exe (the functions from
// talon: 0x004334c0 on are another module: see the report of stage 1), and
// talon: 0x00437810..0x004386f0 in the debug Processor.exe of os_ltdev
// talon: ("F:\Proj\DE\DEdit\Shared\PropList.cpp").
// talon:
// talon: The 1998 classes are older than the 2001 ones:
// talon: - CBaseProp has four virtual functions only (LoadData, SaveData,
// talon:   Copy, CreateSameKind), no virtual destructor and no m_pPropDef.
// talon:   CBaseProp::Copy is empty (0x00433490).
// talon: - CRotationProp keeps a DRotation (four floats), not Euler angles.
// talon: - There is no CPropList::GetPropByFlagsAndType or CopyMatchingValues.

#ifndef __PROPLIST_H__
	#define __PROPLIST_H__

	// talon: winuser.h makes GetProp GetPropA. Each user of CPropList must
	// talon: see the same name, so this header takes <windows.h> first:
	// talon: then CPropList::GetProp is GetPropA everywhere.
	#include <windows.h>
	#include "dynarray.h"
	#include "abstractio.h"
	#include "DVector.h"
	#include "serverobj_de.h"	// talon: PT_STRING .. PT_ROTATION, DRotation


	#define MAX_PROPNAME_LEN		30	// talon: strncpy limit (0x00432972)
	#define MAX_STRINGPROP_LEN		256	// talon: CStringProp::LoadData (0x004329e2)


	// One class for each property type...
	// talon: vtables 0x00455310 (CBaseProp) .. 0x00455370 (CBoolProp), four
	// talon: slots each: LoadData, SaveData, Copy, CreateSameKind.
	class CBaseProp
	{
		public:

								CBaseProp( const char *pName );			// 0x00432950

			virtual void		LoadData( CAbstractIO &file )	{}		// 0x004334b0 (ret 4)
			virtual void		SaveData( CAbstractIO &file )	{}		// 0x004334a0
			virtual void		Copy( CBaseProp *pOther )		{}		// 0x00433490
			virtual CBaseProp*	CreateSameKind()				{ return new CBaseProp(NULL); }	// 0x00433450

			// Access to member variables
			int					GetType()	{ return m_Type; }
			long				GetFlags()	{ return m_PropFlags; }
			char				*GetName()	{ return m_Name; }

		public:

			// talon: +0x00 is the vtable.

			// This is the property type from serverobj_de.h.
			int				m_Type;							// +0x04 (each derived constructor)
			unsigned long	m_PropFlags;					// +0x08 (0x0043295c; copied 0x004331e4)
			char			m_Name[MAX_PROPNAME_LEN];		// +0x0c (0x0043296b), to +0x2a
	};
	typedef char TALON_SIZE_CBaseProp[sizeof(CBaseProp) == 0x2c ? 1 : -1];	// new 0x2c (0x00433454)


	class CStringProp : public CBaseProp
	{
		public:

						CStringProp( const char *pName );		// 0x004329a0, vtable 0x00455320, type PT_STRING (0)

			void		LoadData( CAbstractIO &file );			// 0x004329d0: ReadString(m_String, MAX_STRINGPROP_LEN)
			void		SaveData( CAbstractIO &file );			// 0x00432a00: WriteString(m_String)
			void		Copy( CBaseProp *pOther );				// 0x00432a20: memcpy of MAX_STRINGPROP_LEN bytes
			CBaseProp*	CreateSameKind()						{ return new CStringProp(NULL); }	// 0x00433410

			char		m_String[MAX_STRINGPROP_LEN+1];			// +0x2c, to +0x12d
	};
	typedef char TALON_SIZE_CStringProp[sizeof(CStringProp) == 0x130 ? 1 : -1];	// new 0x130 (0x00433414)


	class CVectorProp : public CBaseProp
	{
		public:

						CVectorProp( const char *pName );		// 0x00432a40, vtable 0x00455330, type PT_VECTOR (1)

			void		LoadData( CAbstractIO &file );			// 0x00432a80: x, y, z (4 bytes each)
			void		SaveData( CAbstractIO &file );			// 0x00432af0
			void		Copy( CBaseProp *pOther );				// 0x00432b90
			CBaseProp*	CreateSameKind()						{ return new CVectorProp(NULL); }	// 0x004333d0

			CVector		m_Vector;								// +0x2c (0x00432a5d: zeroed z, y, x)
	};
	typedef char TALON_SIZE_CVectorProp[sizeof(CVectorProp) == 0x38 ? 1 : -1];	// new 0x38 (0x004333d4)


	class CRotationProp : public CBaseProp
	{
		public:

						CRotationProp( const char *pName );		// 0x00432bb0, vtable 0x00455340, type PT_ROTATION (7)

			void		LoadData( CAbstractIO &file );			// 0x00432be0: four floats
			void		SaveData( CAbstractIO &file );			// 0x00432c60
			void		Copy( CBaseProp *pOther );				// 0x00432d20
			CBaseProp*	CreateSameKind()						{ return new CRotationProp(NULL); }	// 0x00433390

			DRotation	m_Rotation;								// +0x2c: m_Vec, m_Spin (talon: name ours); the constructor leaves it
	};
	typedef char TALON_SIZE_CRotationProp[sizeof(CRotationProp) == 0x3c ? 1 : -1];	// new 0x3c (0x00433394)


	class CColorProp : public CVectorProp
	{
		public:

						CColorProp( const char *pName );		// 0x00432d40, vtable 0x00455350, type PT_COLOR (2)
			CBaseProp*	CreateSameKind()						{ return new CColorProp(NULL); }	// 0x00433350
	};
	typedef char TALON_SIZE_CColorProp[sizeof(CColorProp) == 0x38 ? 1 : -1];	// new 0x38 (0x00433354)


	class CRealProp : public CBaseProp
	{
		public:

						CRealProp( const char *pName );			// 0x00432d70, vtable 0x00455360, type PT_REAL (3)

			void		LoadData( CAbstractIO &file );			// 0x00432db0
			void		SaveData( CAbstractIO &file );			// 0x00432de0
			void		Copy( CBaseProp *pOther );				// 0x00432e20
			CBaseProp*	CreateSameKind()						{ return new CRealProp(NULL); }	// 0x00433310

			float		m_Value;								// +0x2c (0x00432d8e)
	};
	typedef char TALON_SIZE_CRealProp[sizeof(CRealProp) == 0x30 ? 1 : -1];	// new 0x30 (0x00433314)


	class CBoolProp : public CBaseProp
	{
		public:

						CBoolProp( const char *pName );			// 0x00432e30, vtable 0x00455370, type PT_BOOL (5)

			void		LoadData( CAbstractIO &file );			// 0x00432e60: 1 byte
			void		SaveData( CAbstractIO &file );			// 0x00432e90
			void		Copy( CBaseProp *pOther );				// 0x00432ed0
			CBaseProp*	CreateSameKind()						{ return new CBoolProp(NULL); }	// 0x004332d0

			char		m_Value;								// +0x2c (0x00432e4e)
	};
	typedef char TALON_SIZE_CBoolProp[sizeof(CBoolProp) == 0x30 ? 1 : -1];	// new 0x30 (0x004332d4)


	// The property list.  Every object has one of these.
	class CPropList
	{
		public:

									CPropList();				// 0x00432ee0: m_Props' constructor only
									~CPropList();				// 0x00432f60: Term, then m_Props' destructor

			void					Term();						// 0x00432ff0: DeleteAndClearArray(m_Props) (0x00432910)

			// talon: bAssert is not read in the release build.
			CBaseProp*				GetProp(const char *pName, BOOL bAssert=FALSE, DWORD *pIndex=NULL);			// 0x00433000
			CBaseProp*				GetPropPartial(const char *pName, BOOL bAssert=FALSE, DWORD *pIndex=NULL);	// 0x00433090
			CBaseProp*				GetMatchingProp(const char *pName, int type);	// 0x00433140

			// Copies property list values from one list to another.
			// talon: 0x00433180. The 1998 one does not call Term first: it
			// talon: sets m_Props' size to the other list's (see RETAIL_BUGS).
			void					CopyValues(CPropList *pSource);

		public:

			CMoArray<CBaseProp*>	m_Props;					// +0x00
	};
	typedef char TALON_SIZE_CPropList[sizeof(CPropList) == 0xc ? 1 : -1];	// CWorldNode +0x0c..+0x18


#endif  // __PROPLIST_H__
