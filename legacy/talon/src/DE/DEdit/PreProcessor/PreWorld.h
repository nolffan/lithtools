//------------------------------------------------------------------
//
//	FILE	  : PreWorld.h
//
//	PURPOSE	  : Defines the CPreWorld class: the world (and each
//              world model) as the processor makes it.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) and the debug
// talon: Processor.exe of os_ltdev (1998-05-01) have it. The debug image
// talon: asserts in "PreWorld.h" and "preworld.h" (dbg 0x00409472..0x0040b6a5,
// talon: 0x00422ffe). The names are the 2001 processor's (PreWorld.h),
// talon: whose CPreWorld has the same fields in nearly the same order.
// talon:
// talon: In 1998 one class is the main world and each world model: the
// talon: main world keeps the world models in m_WorldModels (SaveFile
// talon: saves the main world, then each world model, 0x00427b60). 2001
// talon: puts the main world's part in CPreMainWorld.
// talon:
// talon: The size, 0x148, is in the `new` calls (0x00425a60, the load of the
// talon: world models; dbg 0x00403eb7, 0x004066a7: push 0x148) and in
// talon: DoProcessing's frame (0x00431960: the world at ebp-0x270). The
// talon: constructor (0x00424bf0; dbg 0x00428100) sets the fields in the
// talon: same order in both images. The vtable is 0x004551d0 (dbg
// talon: 0x004f6830), two slots.

#ifndef __PREWORLD_H__
#define __PREWORLD_H__

	#include "PreprocessorBase.h"
	#include "GoodLinkList.h"
	#include "StringHolder.h"
	#include "AbstractIO.h"
	#include "Node.h"


	class CPrePoly;
	class CPreLeaf;
	class CPrePlane;
	class CPreSurface;
	class CBaseEditObj;
	class CMLLNode;
	template<class T> class CMultiLinkList;


	// talon: the length of m_WorldName (CPreWorld+0xc4..+0x127; the load
	// talon: reads 0x64 bytes, 0x004263d6). The name is the 2001 one.
	#define MAX_WORLDNAME_LEN	100


	// talon: a named portal of a surface (0x14 bytes: `new` 0x14 in the
	// talon: .dat load, 0x004271f7, with no constructor). The 2001
	// talon: processor has the same struct (VisLeaves.h: PreSurfaceUser,
	// talon: with the same first three members).
	struct PreSurfaceUser : public CGLLNode
	{
		CPreSurface		*m_pSurface;	// +0x08
		const char		*m_pName;		// +0x0c (a string of CPreWorld::m_StringHolder)
		DWORD			m_Index;		// +0x10 (its index in the .dat file)
	};

	typedef char TALON_SIZE_PreSurfaceUser[sizeof(PreSurfaceUser) == 0x14 ? 1 : -1];


	// talon: what CPreWorld::MakePolyEdges (0x00429d80) fills: for each
	// talon: poly, the index of each of its edges. 8 bytes: the count,
	// talon: then the array (the .dat save, 0x00427da2: the constructor
	// talon: clears only +4). The destructor is inline in the save
	// talon: (0x0042907c) and out of line in its unwind (0x0042ea90).
	// talon: The 2001 struct (PreWorld.h), names ours there too.
	struct PolyEdges
	{
						PolyEdges()	{m_pEdges = NULL;}
						~PolyEdges()
						{
							DWORD i;

							if(m_pEdges)
							{
								for(i=0; i < m_nPolies; i++)
									delete m_pEdges[i];

								delete m_pEdges;
							}
						}

		DWORD			m_nPolies;
		WORD			**m_pEdges;		// Per poly, an edge index per vertex.
	};

	struct EdgeHashEntry;
	struct PolyEdge;


	class CPreWorld
	{
		public:

								CPreWorld();				// 0x00424bf0 (dbg 0x00428100)
								~CPreWorld();				// 0x00424f00

		public:

			// talon: vtable 0x004551d0 (dbg 0x004f6830).
			// talon: Slot 0. Loads a .dat file (0x0042ff70, "DAT file %s is
			// talon: corrupt."). It makes a CPreWorld (`new` 0x148) for each
			// talon: world model. dbg 0x00428f70.
			virtual DWORD		LoadFile(CAbstractIO &file);		// 0x00425a60
			// talon: Slot 1. Writes the .dat file (version 50, 0x00425f49),
			// talon: called through the vtable by 0x004300e0. dbg 0x00429400.
			virtual BOOL		SaveFile(CAbstractIO &file);		// 0x00425ef0

			// talon: the .dat data of one world (the main world or a
			// talon: world model): 0 if it loaded, 2 if an index is bad.
			// talon: LoadFile calls it for each. Name ours.
			DWORD				LoadWorld(CAbstractIO &file);		// 0x004262a0
			// talon: the polies' texture origins, then the light map
			// talon: of each light mapped poly. Name ours.
			void				LoadLightMapData(CAbstractIO &file);	// 0x00427940

			// talon: the save of the main world, then of each world
			// talon: model, each after its end position (SaveFile's call,
			// talon: 0x00426037). Name ours.
			BOOL				SaveWorlds(CAbstractIO &file);		// 0x00427b60
			// talon: the .dat data of one world, as LoadWorld reads it.
			// talon: Name ours.
			void				SaveWorld(CAbstractIO &file);		// 0x00427cf0
			// talon: what LoadLightMapData reads. Name ours.
			void				SaveLightMapData(CAbstractIO &file);	// 0x004291b0

			// talon: functions that nothing in TProcessor.exe calls (the
			// talon: link keeps them). The names are ours.
			// talon: m_Points[pPoly->m_pIndices[i]].
			PVertex&			PolyPt(CPrePoly *pPoly, DWORD i);		// 0x00425320
			// talon: the 2001 name: deletes each surface that no poly uses.
			void				RemoveUnusedSurfaces();				// 0x00429440
			// talon: puts pPoly and each poly that shares an edge with it,
			// talon: and has the same texture, on polies; marks them with
			// talon: m_bPostRemove.
			void				FloodPolies(CMoArray<PolyEdge*> &edges, CPrePoly *pPoly, CMoArray<CPrePoly*> &polies);	// 0x004294f0
			// talon: an array of polies for each surface that has polies
			// talon: (as LightMapMaker's GetSurfacePolies, 0x00419220).
			void				GetSurfacePolies(CMoArray<CMoArray<CPrePoly*>*> &surfacePolies);	// 0x00429700
			// talon: one PolyEdge for each edge of the polies.
			void				MakeEdges(CMoArray<PolyEdge*> &edges);	// 0x004298c0
			// talon: the surface user with this name.
			PreSurfaceUser*		FindSurfaceUser(const char *pName);	// 0x0042a070

			// talon: each surface's m_Unknown_90 is the mean of the colours
			// talon: of its polies' vertices (SaveFile's first call,
			// talon: 0x00425f3c). Name ours.
			void				CalcSurfaceColors();	// 0x0042b6d0

			// talon: the save's helpers; the 2001 names.
			DWORD				TagUsedSurfaces();		// 0x00429af0
			void				SetupIndexMap(CMoArray<BYTE> &pointsUsed, CMoArray<WORD> &indexMap, DWORD &nPointsUsed);	// 0x00429c30
			DWORD				MakePolyEdges(PolyEdges &edges);	// 0x00429d80
			WORD				FindEdge(CMoArray<EdgeHashEntry*> &edgeHash, DWORD iPt1, DWORD iPt2);	// 0x0042a020
			void				GetSurfaceBoundingBox(PreSurfaceUser *pUser, PVector *pMin, PVector *pMax);	// 0x0042c1f0

			// talon: each surface's inverse texture vectors (LoadFile's
			// talon: last call; Processing 0x004307a0). The 2001 name.
			void				SetupSurfaceTextureVectors();	// 0x0042a430

			void				Term();					// 0x004251c0 (clears the name, TermGeometry, the objects, the strings; m_RootNode = NODE_OUT)
			void				TermGeometry();			// 0x00425200

			void				GetBoundingBox(PVector *pMin, PVector *pMax);	// 0x0042ad40 (MakeHulls 0x00409b4d: max - min)
			CPrePlane*			FindOrAddPlane(PVector normal, PReal dist);	// 0x0042a0f0 (the 2001 name)
			void				SetLeafIndices();		// 0x0042a310
			void				SetPolyIndices();		// 0x0042a2d0 (MakePVS 0x00436808: each poly's +0x60 = its index in m_Polies; talon: the 2001 name)
			void				GetTextureNames(CMoArray<const char*> &texNames);	// 0x0042a340
			WORD				FindTextureName(const char *pName, CMoArray<const char*> &texNames);	// 0x0042a3e0

			// talon: the world stats (GetWorldStats, 0x00431220, and
			// talon: 0x004301e0's "Num detail nodes: %d").
			int					GetTreeDepth();			// 0x0042af80
			void				TermLeaves();			// 0x0042b840 (the 2001 name)
			void				ClearPolyLightMaps();	// 0x0042b890; talon: name ours
			PVector				GetCenter();			// 0x0042ac20; talon: name ours (the box's center)
			void				RemoveAllNodes();		// 0x0042b900 (the 2001 name)
			DWORD				CalcVisListMemory();	// 0x0042c120
			DWORD				NumVisibleLeaves();		// 0x0042c190
			DWORD				NumDetailNodes();		// 0x0042c010
			DWORD				NumNodes();				// 0x0042c070 (the 2001 name)
			DWORD				NumPolyVerts();			// 0x0042c080 (the 2001 name)
			DWORD				CalcVisListCount();		// 0x0042c160 (the 2001 name)
			DWORD				NumLeafPolies();		// 0x0042c1c0 (the 2001 name)
			DWORD				NumLightMapNodes();		// 0x0042c0d0; talon: name ours ("Number of light map nodes: %d")

			// talon: BrushToWorld (0x0040508c, 0x004050bb) calls these two
			// talon: where the 2001 BrushToWorld calls InitPolyVertexIndices
			// talon: and JoinPolies, thus the 2001 names. 1998 JoinPolies has
			// talon: no argument.
			void				InitPolyVertexIndices();	// 0x00425350
			void				ClearPolyIndices();			// 0x004259f0 (InitPolyVertexIndices' first call; talon: name ours)
			void				JoinPolies();				// 0x0042b910

			// talon: JoinPolies' helpers (thiscall, ret 0x18). 1998 finds
			// talon: the other poly by its vertices (PVector::Equals), not by
			// talon: the vertex indices as the 2001 FindPolyWithEdge2 does,
			// talon: and only in the polies after pos in the surface's list.
			// talon: The names are ours (FindPolyWithEdge) and the 2001 one
			// talon: (JoinPolygons).
			CPrePoly*			FindPolyWithEdge(CMultiLinkList<CPrePoly*> &polies, CMLLNode *pos,
									PVector *pPt1, PVector *pPt2, WORD &pt1Index, WORD &pt2Index);	// 0x0042bce0
			CPrePoly*			JoinPolygons(CPrePoly *pPoly1, CPrePoly *pPoly2,
									WORD poly1v1, WORD poly2v1, WORD poly1v2, WORD poly2v2);		// 0x0042bdf0

			// talon: BspGen calls this one (the 2001 name). It goes down
			// talon: the tree from m_RootNode (0x0042afc0).
			void				CalcNodeBoundingBoxes();	// 0x0042b690
			// talon: its recursion (each node's center and radius); the
			// talon: 2001 name.
			BOOL				CalcNodeBoundingBoxes_R(NODEREF pNode, PVector &vMin, PVector &vMax);	// 0x0042afc0

			// talon: other functions of this module that another module
			// talon: calls, not named yet (shipped address <- callers):
			// talon:   0x00424010 <- LightMapMaker, 0x0042b690, 0x0042b900, 0x0042b910
			// talon:   0x00424090 <- LightMapMaker, 0x00423fc0
			// talon:   0x00425350 <- BrushToWorld, BspGen
			// talon:   0x0042b690 <- BspGen
			// talon:   0x0042b910 <- BrushToWorld, Processing
			// talon:   0x0042c3b0, 0x0042c3e0, 0x0042ca70, 0x0042ca90 <- Processing
			// talon: The .dat load of one world is 0x004262a0 and its save
			// talon: 0x00427cf0 (each called for the main world and for each
			// talon: world model by LoadFile and by 0x00427b60).

		public:

			// talon: +0x04 is padding: Intel C/C++ 2.4 puts the first
			// talon: member of a class with doubles at +0x08 (the
			// talon: destructor's funclets clear m_Unknown_08 at +0x08). With
			// talon: a DWORD here, m_Polies comes at +0x14 (BrushToWorld reads
			// talon: its count at +0x10, 0x004050a6).

			// talon: +0x08, the surface users (the .dat load makes them,
			// talon: 0x004271f0..0x00427384). 2001: m_Unknown_04,
			// talon: CGLinkedList<void*>. Name ours.
			CGLinkedList<PreSurfaceUser*>	m_SurfaceUsers;

			// talon: +0x10. GetWorldStats (0x0043122f) gives its count
			// talon: as the number of output polies. The polies' list
			// talon: link is at CPrePoly+8 (AddTail 0x0042e9e0).
			CGLinkedList<CPrePoly*>		m_Polies;

			// talon: +0x18. The cache is 500 (0x00424d6c: 0x1f4 at +0x22).
			// talon: GetWorldStats gives its count (+0x1c) as the number
			// talon: of leaves.
			CMoArray<CPreLeaf*>			m_Leaves;

			// talon: +0x24. The load puts the 0x30-byte planes here
			// talon: (0x004269b6). 2001 has m_OriginalBrushPolies and
			// talon: m_PBlocks before it; 1998 has neither.
			CGLinkedList<CPrePlane*>	m_Planes;
			CGLinkedList<CPreSurface*>	m_Surfaces;		// +0x2c (AddTail 0x0042e870)
			CNodeList					m_Nodes;		// +0x34 (AddTail 0x0042e7e0)

			// talon: +0x3c, 4 bytes to align the doubles (not used).

			// talon: +0x40, +0x58. Saved as floats (SaveFile 0x0042609e..).
			PVector						m_PosMin, m_PosMax;

			// talon: +0x70. SaveFile gives it to the objects' save
			// talon: (0x0040fb80); Term frees it (0x0040fca0). 2001 keeps
			// talon: it in CPreMainWorld.
			CMoArray<CBaseEditObj*>		m_Objects;

			PVertexArray				m_Points;		// +0x7c (0x18-byte elements, 0x0042c5d0)
			NODEREF						m_RootNode;		// +0x88 (NODE_OUT in the constructor and in Term)

			// talon: +0x8c. The world models (0x00427b60 saves each one).
			// talon: 2001 keeps them in CPreMainWorld.
			CMoArray<CPreWorld*>		m_WorldModels;

			// talon: +0x98. The load reads the count, then each name into
			// talon: m_StringHolder (0x004265b0..0x00426650).
			CMoArray<const char*>		m_TextureNames;

			DWORD						m_Unknown_a4;	// talon: +0xa4, not known yet (2001: m_Unknown_e8, after m_TextureNames)

			// talon: +0xa8 (the 1998 CStringHolder: 0x1c bytes). The
			// talon: constructor sets its allocation size to 600 (0x00439390).
			CStringHolder				m_StringHolder;

			char						m_WorldName[MAX_WORLDNAME_LEN];	// +0xc4
			DWORD						m_nPointsSaved;	// +0x128 (GetWorldStats: the number of output vertices)

			// talon: +0x12c, 4 bytes to align the double vector.

			// talon: +0x130. The load reads three floats (0x0042656c..).
			PVector						m_WorldTranslation;
	};

	typedef char TALON_SIZE_CPreWorld[sizeof(CPreWorld) == 0x148 ? 1 : -1];

#endif  // __PREWORLD_H__
