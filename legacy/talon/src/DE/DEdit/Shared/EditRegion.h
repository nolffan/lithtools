//------------------------------------------------------------------
//
//	FILE	  : EditRegion.h
//
//	PURPOSE	  : Defines the CEditRegion class: the edit world (the
//				.ed file): its node tree, brushes and objects.
//
//------------------------------------------------------------------

// talon: the 1998 EditRegion.h, as TProcessor.exe (1998-05-31) uses it.
// talon: Written from the image, with the 2001 EditRegion.h
// talon: (src/LT2/tools/sharedNOLF/world) as the guide to names. The debug
// talon: Processor.exe of os_ltdev asserts EditRegion.cpp at dbg
// talon: 0x004168d7..0x00417ef3; its constructor puts "CWorld" in
// talon: m_pInfoString (dbg 0x00415980).
// talon:
// talon: EditRegion.cpp starts in TProcessor.exe before 0x004121d0 (the
// talon: constructor; .data1 block: EH tables 0x0045ec00..0x0045ed50,
// talon: literals "CWorld" 0x0045ed80 and the .map export's strings), not at
// talon: 0x004131b0. It holds the .map export (0x004131b0, 0x00413839) that
// talon: the 2001 one does not have.
// talon:
// talon: 1998 has no navigator, no default string holder and no LTA code.

#ifndef __EDITREGION_H__
	#define __EDITREGION_H__

	#include "dynarray.h"
	#include "linklist.h"
	#include "abstractio.h"
	#include "stringholder.h"
	#include "DVector.h"
	#include "WorldNode.h"
	#include "EditObjects.h"


	class CEditPoly;
	class CEditBrush;


	// talon: the values Processing.cpp tests (0x0042fd28: 2 is "Invalid ED
	// talon: file version", 0 is "The ED file is corrupt (error code %d)"
	// talon: with m_LoadErrorCode).
	typedef enum
	{
		REGIONLOAD_INVALIDFILE,
		REGIONLOAD_OUTOFMEMORY,
		REGIONLOAD_INVALIDFILEVERSION,
		REGIONLOAD_OK
	} RegionLoadStatus;


	class CEditRegion
	{
		public:

									CEditRegion();			// 0x004121d0 (Processing: new 0xe4, 0x004319ef)
									~CEditRegion();			// 0x004123e0: Term, then the members' destructors

			void					Term();					// 0x004125c0: ClearSelections, m_RootNode.Term(), m_Brushes.RemoveAll(), m_Objects.SetSize(0)

		public:

			// talon: the loader sets m_LoadErrorCode (+0xe0) to -1 first
			// talon: (0x00412673), then 0..6 where it fails.
			RegionLoadStatus		LoadFile( CAbstractIO &InFile, DWORD *pVersion );	// 0x00412600 (Processing 0x0042fcee)
			void					SaveFile( CAbstractIO &OutFile, BOOL bCompress );	// 0x004129a0 (Processing 0x0042feeb, bCompress=1)
			BOOL					RecurseAndLoadNode( CAbstractIO &InFile, CWorldNode *pNode );	// 0x00412c90
			void					RecurseAndSaveNode( CAbstractIO &OutFile, CWorldNode *pNode );	// 0x00413020

		public:

			DWORD					GetTotalNumPolies();	// 0x00413f40 (Processing 0x0042fd06)
			DWORD					GetTotalNumPoints();	// 0x00413f70 (Processing 0x0042fd1d)
			DWORD					NumBrushSelections();	// 0x00413fa0

		public:

			// talon: these call node_ops (0x0041f510, 0x0041f640).
			void					AddNodeToRoot( CWorldNode *pNode );		// 0x00414c00: no_AttachNode(this, pNode, &m_RootNode)
			void					AttachNode( CWorldNode *pChild, CWorldNode *pParent=NULL );	// 0x00414c20
			void					DetachNode( CWorldNode *pNode, BOOL bAttachToRoot=TRUE );	// 0x00414c50 (Processing 0x0042fbf1)
			void					ClearSelections();		// 0x00414c80 (Processing 0x0042fd9c)
			void					SelectNode( CWorldNode *pNode );		// 0x00414a90 (node_ops 0x0041f779, Processing)
			void					UnselectNode( CWorldNode *pNode );		// 0x00414ae0 (node_ops 0x0041f800)

		public:

			CWorldNode*				GetRootNode()				{ return &m_RootNode; }

		public:

			CMoArray<CWorldNode*>	m_PathNodes;		// +0x00 (0x0041220a; cache 50: 0x00412302)
			CWorldNode				m_RootNode;			// +0x0c (0x0041221c)
			CMoArray<CWorldNode*>	m_Selections;		// +0xa0 (0x00412243; cache 50: 0x00412306)
			CVector					m_vMarker;			// +0xac (0x004122dc..0x004122f2: zeroed)
			CMoArray<CBaseEditObj*>	m_Objects;			// +0xb8 (0x0041226a; count read by Processing 0x0042fd3c)
			CLinkedList<CEditBrush*>	m_Brushes;		// +0xc4: m_nElements, +0xc8: m_pHead (0x0041229c, 0x00413f43)
			CMoArray<CEditBrush*>	m_QuickBrushIndexer;	// +0xcc (0x004122c6; .ed: 0x00412dd4)
			CStringHolder			*m_pStringHolder;	// +0xd8 (0x004122f8: NULL; given to the brush loader 0x004127b0)
			char					*m_pInfoString;		// +0xdc ("CWorld" 0x004122e8; "" after loading 0x004127f9)
			int						m_LoadErrorCode;	// +0xe0 (0x00412673, 0x00412fb9)
	};
	typedef char TALON_SIZE_CEditRegion[sizeof(CEditRegion) == 0xe4 ? 1 : -1];	// new 0xe4 (0x004319ef)


#endif  // __EDITREGION_H__
