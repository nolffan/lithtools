//------------------------------------------------------------------
//
//	FILE	  : WorldNode.h
//
//	PURPOSE	  : Defines the CWorldNode class, the base of the
//				world tree's nodes (brushes, objects and null nodes).
//
//------------------------------------------------------------------

// talon: the 1998 WorldNode.h, as TProcessor.exe (1998-05-31) uses it.
// talon: Written from the image, with the 2001 WorldNode.h
// talon: (src/LT2/tools/sharedNOLF/world) as the guide to names. The debug
// talon: Processor.exe of os_ltdev asserts this file: line 80 is AsBrush
// talon: (dbg 0x0040da73) and line 86 is AsObject (dbg 0x0041337d).
// talon: WorldNode.cpp is 0x00436e30..0x004377e0 in TProcessor.exe (its
// talon: static unique-ID functions come first: GenerateUniqueID 0x00436e30,
// talon: ReleaseUniqueID 0x00436eb0) and ..0x0043d380 in the debug
// talon: exe ("F:\Proj\DE\DEdit\Shared\WorldNode.cpp").
// talon:
// talon: The node is linked into its parent's m_Children through its
// talon: CGLLNode base, at +4 (the vtable is at +0): a list position is the
// talon: node + 4 (0x004373c4, 0x00412e10).

#ifndef __WORLDNODE_H__
	#define __WORLDNODE_H__

	#include "dynarray.h"
	#include "goodlinklist.h"
	#include "DVector.h"
	#include "PropList.h"


	typedef enum
	{
		Node_Null,			// 0: new CWorldNode (0x00412d10)
		Node_Brush,			// 1 (0x00413fbb)
		Node_Object			// 2: CBaseEditObj's constructor (0x0040fe59)
	} WorldNodeType;


	#define TYPENAME_LEN			30	// talon: strncpy limit (0x00437366)


	// talon: the flags that the image tests (0x00412f65, 0x00412f7f).
	#define NODEFLAG_SELECTED		(1 << 0)
	#define NODEFLAG_PATH			(1 << 2)


	class CEditBrush;
	class CBaseEditObj;


	// The basic property names (defined in EditObjects.cpp: .data 0x00455120,
	// 0x00455124, 0x00455128 -> "Name", "Pos", "Rotation").
	extern char *g_NameName, *g_PosName, *g_AnglesName;


	class CWorldNode : public CGLLNode
	{
		public:

			enum					{ MAX_LABEL=64 };	// talon: ReadString limit (0x00412f4e)

									CWorldNode();		// 0x004371a0 (dbg 0x0043cc40)

			// talon: the vtable is 0x004553c0: the scalar deleting destructor
			// talon: (0x004377b0), Term, AllocateSameKind, DoCopy.
			virtual					~CWorldNode();		// 0x00437250 (dbg 0x0043ccf0)
			virtual void			Term();				// 0x00437310 (dbg 0x0043cdb0)
			virtual CWorldNode*		AllocateSameKind()	{return new CWorldNode;}	// 0x00437780
			virtual void			DoCopy(CWorldNode *pOther);	// 0x00437340 (dbg 0x0043cde0)

			void					RemoveFromTree();						// 0x00437390 (dbg 0x0043ce30)
			void					RemoveChild( CWorldNode *pChild );		// 0x00437530 (dbg 0x0043d040)
			BOOL					FindNodeInChildren( CWorldNode *pNode );	// 0x00437580 (dbg 0x0043d0f0)

			WorldNodeType			GetType( )	const	{ return m_Type; }

			// talon: inline in 1998, without the 2001 dummy: the image calls
			// talon: GetProp(g_PosName, TRUE) for each use (0x0041388d,
			// talon: 0x00418acb, 0x004215d3, 0x00430dc8, 0x004317f0).
			CVector&				GetPos()
			{
				return ((CVectorProp*)m_PropList.GetProp(g_PosName, TRUE))->m_Vector;
			}

			DWORD					GetFlags( )					const	{ return m_Flags; }
			void					SetFlags(DWORD dwFlags)				{ m_Flags=dwFlags; }

			void					SetParent( CWorldNode *pNode )		{ m_pParent = pNode; }
			CWorldNode *			GetParent( )				const	{ return m_pParent; }

			static void				FindParentNodes( CMoArray< CWorldNode * > &nodes );	// 0x00437610 (dbg 0x0043d180)

			void					ForceUniqueID(CWorldNode *pNode);	// 0x00437690 (dbg 0x0043d2a0)

			CPropList				*GetPropertyList()					{ return &m_PropList; }

			// talon: WorldNode.h line 80 (dbg 0x0040da73).
			CEditBrush*				AsBrush()
			{
				ASSERT(GetType() == Node_Brush);
				return (CEditBrush*)this;
			}

			// talon: WorldNode.h line 86 (dbg 0x0041337d).
			CBaseEditObj*			AsObject()
			{
				ASSERT(GetType() == Node_Object);
				return (CBaseEditObj*)this;
			}

		public:

			// talon: +0x00 the vtable, +0x04 CGLLNode (m_pGPrev, m_pGNext).
			CPropList				m_PropList;						// +0x0c (0x004371cd)
			char					m_TypeName[TYPENAME_LEN + 1];	// +0x18 (0x004371fd, 0x0043734b)
			CGLinkedList<CWorldNode*>	m_Children;					// +0x38: m_nElements, +0x3c: m_pHead (0x004371e6)
			WorldNodeType			m_Type;							// +0x40 (CommonConstructor 0x004376d5)
			DWORD					m_Flags;						// +0x44 (0x004376d2; .ed: 0x00412f27)
			char					m_Label[MAX_LABEL];				// +0x48 (0x00437200; .ed: 0x00412f45). talon: 2001 has char *m_lpszLabel
			DWORD					m_Unknown_88;					// talon: +0x88, not known yet: nothing in the image reads it
			DWORD					m_UniqueID;						// +0x8c (0x0043720f, 0x004376b9)
			CWorldNode				*m_pParent;						// +0x90 (0x004376d8, 0x00412eaa)

		private:

			void					CommonConstructor( );			// 0x004376d0: m_Flags, m_Type, m_pParent = 0
	};
	typedef char TALON_SIZE_CWorldNode[sizeof(CWorldNode) == 0x94 ? 1 : -1];	// new 0x94 (0x00437784)


#endif  // __WORLDNODE_H__
