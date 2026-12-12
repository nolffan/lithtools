//------------------------------------------------------------------
//
//	FILE	  : PreWorld.h
//
//	PURPOSE	  : Defines the CPreWorld class, which is used
//              in the preprocessing phase.
//
//	CREATED	  : 2nd May 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

#ifndef __PREWORLD_H__
#define __PREWORLD_H__

// talon: Build 69's header, less what 2001 cannot have had and nothing
// uses: the light groups (CPreLightGroup, CPreLightGroup_PolyData),
// CheckNodes, CPreWorld::FindPolyByIndex and CPreMainWorld's
// RemoveAllUnusedGeometry, GetWorldIndex, CollectBlockerPolys and
// CollectParticleBlockerPolys. What this header declares moves code in
// the files that include it (tools/guides/09, "The declaration count is
// a symbol count, mod 64"): those went with CPrePolyRef's constructors,
// 57 units with their 7. CPreBlindData (23 units) is as unused but
// stays: removing it as well would need 41 more.


// Includes....
#include "bdefs.h"
#include "node.h"
#include "prepoly.h"
#include "preblockerpoly.h"
#include "editobjects.h"
#include "presurface.h"
#include "de_mainworld.h"

// talon: no <string> or <vector> (Build 69's header has both). No source
// of the processor uses them, and the image has no STL string code: with
// STLport's <string>, every icl object emits __stl_throw_length_error,
// basic_string's constructor, length_error and the node allocator out of
// line, and its .data1 exception tables keep them in the link (they were
// 32 functions of ours that no shipped function is placed for). Visual
// C++'s own would add their locale initializers (std::ctype's id: the
// image has none). PreWorld.cpp has the SGI STL (lithshared/stl_sgi).

#define MAINWORLD_MODEL_NAME		"MAIN_WORLD"
#define DEFAULT_CONVEX_THRESHOLD	0.0001f

// Defines....
class CPrePoly;
class CPreLeaf;
class CPreWorld;
class CPreMainWorld;
class CLTANode;
class CLTANodeBuilder;
class CPreLightMap;

// Functions in this module.
void SetNodeIndices(CNodeList &theList);

// talon: no constructor of its own, as Build 69's: the implicit one only
// constructs m_PolyMaps (0x42e8c0, called from AddAnimFrame 0x4258c1, and
// expanded in BaseNew 0x44ca8b), without AvP2's SetCacheSize(1024).
class CPreLightFrame
{
public:
							~CPreLightFrame();
	
	// One lightmap for each poly..
	CMoArray<CPreLightMap*>	m_PolyMaps;

	// talon: NOLF's is 0x14 bytes, m_PolyMaps alone (BaseNew 0x44ca8b
	// allocates 20*n, BaseDelete 0x44c997 strides 0x14, the destructor
	// 0x44302f): AvP2's m_Unknown_14 came later.
};


// talon: a POD in 2001, with no constructors: CMoArray<CPrePolyRef>'s
// Remove2 (0x43dad0), GenAppend, GenRemoveAt and InternalNiceSetSize
// construct nothing.
class CPrePolyRef
{
public:
	bool operator==(const CPrePolyRef &cOther) const { return (m_iWorld == cOther.m_iWorld) && (m_iPoly == cOther.m_iPoly); }
	bool operator!=(const CPrePolyRef &cOther) const { return !(*this == cOther); }
	uint32		m_iWorld;
	uint32		m_iPoly;
};


class CPreBlindData
{
public:
	CPreBlindData( uint8* data, uint32 size, uint32 id ) : data(data), size(size), id(id) {}
	~CPreBlindData() { delete [] data; }

	uint8* data;		// dynamically allocated chunk of memory
	uint32 size;		// size of that dynamically allocated chunk of memory
	uint32 id;			// blind data ID for debugging purposes (game code must present a matching ID, otherwise it asserts)
};


class CPreLightAnim
{
public:
								CPreLightAnim();
								~CPreLightAnim();

	uint32						CalcFrameDataSize();

public:
	
	char						m_Name[MAX_LIGHTANIMNAME_LEN];
	CMoArray<CPreLightFrame*>	m_Frames;
	CMoArray<CPrePolyRef>		m_Polies;		// Polies that this LightAnim affects.

	// talon: CreateLightAnim's bShadowMap.
	LTBOOL						m_bShadowMap;
};


// talon (W2): a poly's light animation: the animation's index in the main
// world's m_LightAnims and the poly's in its m_Polies (the names are ours).
struct PolyAnimRef
{
	uint16		m_iAnim;
	uint16		m_iRef;
};

// talon (W2): the physics blocks, a grid of boxes over the world (made
// by the physics module, 0x425d20; the names are ours).
struct PBlock
{
	void		*m_pData;		// W3: a little BSP, m_nNodes SaveNodes.
	uint16		m_nNodes;
	uint16		m_iRoot;
};

struct PBlockTable
{
	PVector		m_vBlockSize;	// talon: the block size (MakePhysicsBlocks, 0x425d20)
	PVector		m_vMin;			// talon: the grid's origin
	uint32		m_nBlocks[3];
	uint32		m_nBlocksXY;
	uint32		m_nBlocksTotal;
	PBlock		*m_pBlocks;

				PBlockTable()	{Clear();}

	// talon, W1: zeroes it (0x433b80; the name is ours).
	void		Clear();

	// talon: takes src's blocks and clears it (0x458160, Terrain.cpp's;
	// the name is ours).
	void		Take(PBlockTable &src);
};



// talon (W2): what CPreWorld::m_PolyArray holds in 2001: 0x6c bytes with
// polies and nodes of its own (constructor 0x433af0; LoadSubBsp reads it).
// The names are ours. (W3: laid out from LoadSubBsp and SaveSubBsp; a BSP
// saved after the world's own, with its own physics blocks.)
class CPreSubBsp
{
public:

							CPreSubBsp();

	uint8					m_Unknown_00[4];
	uint32					m_Unknown_04;
	CMoArray<CPrePoly*>		m_Polies;
	NODEREF					m_RootNode;
	CNodeList				m_Nodes;
	uint32					m_Unknown_2c;
	PVector					m_Unknown_30;
	PBlockTable				m_PBlocks;
};


// talon, W3: what CPreWorld::MakePolyEdges fills (the names are ours).
struct PolyEdges
{
					PolyEdges()	{m_pEdges = NULL;}
					// Inline in SaveFile; out of line at 0x437f80 (SaveFile's unwind).
					~PolyEdges()
					{
						uint32 i;

						if(m_pEdges)
						{
							for(i=0; i < m_nPolies; i++)
								delete m_pEdges[i];

							delete m_pEdges;
						}
					}

	uint32			m_nPolies;
	uint16			**m_pEdges;		// Per poly, an edge index per vertex.
};

class CPreWorld
{
public:

						CPreWorld();
						CPreWorld(CPreMainWorld *pMainWorld);
						~CPreWorld();

private:
	
	void				Construct(CPreMainWorld *pMainWorld);


public:

	// Member functions
	void				Term();
	void				TermGeometry();

	// Gets a world vertex given a poly index.
	PVertex&			PolyPt(CPrePoly *pPoly, uint32 i);

	// Sets up all the vertex indices for CPrePolies.
	void				InitPolyVertexIndices();
	
	void				RemoveUnusedGeometry();
	void				RemoveUnusedPlanes();
	void				RemoveUnusedSurfaces();
	BOOL				RemoveUnusedPoints();

	uint32				TagUsedSurfaces();

	// talon (W2): helpers of SaveFile (0x4361f0, 0x436400; the names are ours).
	BOOL				GetPolyLightAnims(CMoArray< CMoArray<PolyAnimRef> > &polyAnims, uint32 &nRefs);
	void				GetUniqueSurfaces(CMoArray<CPreSurface*> &surfaces, CMoArray<uint32> &surfaceMap);
	void				SetupIndexMap( CMoByteArray &pointsUsed, CMoWordArray &indexMap, uint32 &nPointsUsed );

	CPrePlane*			FindOrAddPlane(PVector normal, PReal dist);
	CPrePlane*			AddPlane(PVector &normal, PReal dist);

	void				SetPolyIndices();
	void				SetPlaneIndices();

	// talon, W1 (called by CPreMainWorld's): a world model's part of the DAT
	// file (0x434630, 0x436ad0; the names are ours). LoadFile returns 0 if
	// it loaded.
	uint32				LoadFile(CAbstractIO &file);

	// talon (W2): reads one of m_PolyArray's (0x437fc0, thiscall; the name
	// is ours). polies is LoadFile's poly-by-index array.
	BOOL				LoadSubBsp(CAbstractIO &file, CMoArray<CPrePoly*> &polies, CPreSubBsp *pBsp);
	BOOL				SaveFile(CAbstractIO &file);

	// talon, W3: m_Leaves[i]->m_Index = i (0x4394d0; the name is ours).
	void				SetLeafIndices();

	// talon, W3: each poly's edges as indices into the world's edges, each
	// edge once; returns the number of edges (0x439050; the name is ours).
	uint32				MakePolyEdges(PolyEdges &edges);
	uint16				FindEdge(CMoArray<struct EdgeHashEntry*> &edgeHash, uint32 iPt1, uint32 iPt2);	// 0x4392a0
	
	void				GetTextureNames( CMoArray<const char*> &texNames );
	uint16				FindTextureName( const char *pName, CMoArray<const char*> &texNames );
	
	void				SetupSurfaceTextureVectors();
	void				SetupSurfaceLMVectors();
	void				MinimizeSurfaceTCoords();

	void				GetBoundingBox(PVector *pMin, PVector *pMax);
	void				UpdateBoundingBox();
	// talon: 0x43a290, the bounding boxes of the BSP nodes from the root
	// down (name provisional).
	// talon, W3: the box under pNode; sets the nodes' spheres (0x439e60).
	BOOL				CalcNodeBoundingBoxes_R(NODEREF pNode, PVector &vMin, PVector &vMax);
	void				CalcNodeBoundingBoxes();
	// talon: 0x43ab10 and 0x43a2b0 (names provisional).
	uint32				NumNodes();
	void				TermLeaves();
	
	int					GetTreeDepth();

	// talon, P: counts for the processor's stats (0x43aad0, 0x43ab60,
	// 0x43abc0; the names are ours).
	uint32				NumDetailNodes();
	uint32				CalcVisListMemory();
	uint32				NumVisibleLeaves();

	void				RemoveAllNodes();

	// talon: NOLF's, the points' normals for the DAT file (0x4484f7; the
	// name is ours).
	BOOL				CalcVertexNormals(CMoWordArray &indexMap, CMoArray<PVector> &normals);

// Polygon joining stuff.
public:

	void				JoinPolyList(CGLinkedList<CPrePoly*> &polies, PReal convexThreshold=DEFAULT_CONVEX_THRESHOLD);
	void				JoinPolies(PReal convexThreshold);
	
	CPrePoly*			JoinPolygons(	CPrePoly *pPoly1, CPrePoly *pPoly2, 
										uint16 poly1v1, uint16 poly2v1, 
										uint16 poly1v2, uint16 poly2v2);


// Accessors
public:

	CNode*				GetNode(NODEREF node) {ASSERT(IsValidNode(node)); return node;}
	

public:

	uint32				NumPolyVerts();

	// talon, W3: counts for the DAT file (0x43aba0, 0x43abf0; the names
	// are ours).
	uint32				CalcVisListCount();
	uint32				NumLeafPolies();

	// talon, W3: the box of the polies on pUser's surface (0x43ac10), and
	// each leaf's sphere around its portals (0x43ad20). The names are ours.
	void				GetSurfaceBoundingBox(struct PreSurfaceUser *pUser, PVector *pMin, PVector *pMax);
	void				CalcLeafSpheres();

	// talon, W3: the rest of the DAT file's (0x4384a0, 0x4386d0, 0x438830;
	// the names are ours).
	void				SaveSubBsp(CAbstractIO &file, CPreSubBsp *pBsp);
	BOOL				LoadPBlockTable(CAbstractIO &file, PBlockTable *pTable);
	void				SavePBlockTable(CAbstractIO &file, PBlockTable *pTable);

	void				FindTextureOrigins();

	void				SetPolyWorldIndices();

public:

	// Parent world...
	CPreMainWorld				*m_pMainWorld;

	// The 2001 class (its constructor, 0x433bb0) has a list, two arrays
	// and a 48-byte structure that Build 69's does not; their types and
	// use are not known yet.
	CGLinkedList<void*>			m_Unknown_04;

	// Description of the world.
	CGLinkedList<CPrePoly*>		m_Polies;

	// The leaves hull making found (CPreLeaf::m_Index indexes it).
	CMoArray<CPreLeaf*>			m_Leaves;

	// This list is setup in BrushToWorld then emptied after BSP generation.
	CGLinkedList<CPrePoly*>		m_OriginalBrushPolies;

	// talon: the physics blocks (W2).
	PBlockTable					m_PBlocks;

	CGLinkedList<CPrePlane*>	m_Planes;
	CGLinkedList<CPreSurface*>	m_Surfaces;
	CNodeList					m_Nodes;

	// Bounding box enclosing all geometry.
	PVector						m_PosMin, m_PosMax;

	// Objects..
	PVertexArray				m_Points;

	// The root for the world's BSP tree.
	NODEREF						m_RootNode;

	CMoArray<const char*>		m_TextureNames;

	uint32						m_Unknown_e8;
	
	// This holds all the names for stuff in the world -- mainly texture names.
	CStringHolder				m_StringHolder;
	
	// The model's name.
	char						m_WorldName[MAX_WORLDNAME_LEN];

	// When you call SaveWorld(), this is set.
	uint32						m_nPointsSaved;

	// This world's translation.  This is used for centering world models.
	PVector						m_WorldTranslation;

	uint32						m_WorldInfoFlags;

	// Extra poly array for indexed look-ups
	// talon (W2): sub-BSPs in 2001 (LoadFile news them).
	CMoArray<CPreSubBsp*>		m_PolyArray;
};


// This is the container for all the world models in a world.
class CPreMainWorld
{
public:

						CPreMainWorld();
						~CPreMainWorld();
	
	void				Term();
	void				TermGeometry();

 
	// Get a poly given a PrePolyRef.
	CPrePoly*				GetLMPoly(const CPrePolyRef *pRef);
	const CPrePoly*			GetLMPoly(const CPrePolyRef *pRef) const;

	CPreWorld*				FindWorldModel(const char *pName);

	// These just call thru to all their worlds.
	void					MinimizeSurfaceTCoords();
	
	uint32					CalcLMDataSize();
	void					RemoveAllLightMaps();

	void					RemoveLightAnim(CPreLightAnim *pAnim);

	// talon: the light animation named pName, or NULL (0x433620).
	CPreLightAnim*			FindLightAnim(const char *pName);

	// talon, W1: whether the light animations fit the world (0x432e90).
	BOOL					CheckLightAnims();

	// talon, W1: the lightmaps' size over their compressed size (0x433520).
	PReal					CalcLMCompressionRatio();

	// Get the physics and visibility BSPs. Just searches for a CPreWorld with
	// WIF_PHYSICSBSP or WIF_VISBSP.
	CPreWorld*				GetPhysicsBSP();
	const CPreWorld*		GetPhysicsBSP() const;
	CPreWorld*				GetVisBSP();							// talon, W1: 0x433810

	//updates the bounding box for the main world model. This assumes that all the 
	//preworlds have up to date bounding boxes.
	void					UpdateBoundingBox();

	// Get a world by index
	CPreWorld*				GetWorld(uint32 nIndex) { ASSERT(nIndex < m_WorldModels.GetSize()); return m_WorldModels[nIndex]; }
	const CPreWorld*		GetWorld(uint32 nIndex) const { ASSERT(nIndex < m_WorldModels.GetSize()); return m_WorldModels[nIndex]; }

	// talon: the lightmap grid size (the lighting reads it through this).
	PReal					GetLMGridSize() const	{return m_LMGridSize;}

	// talon: the DAT file (0x44336f, 0x44361f; the names are ours).
	// LoadFile returns 0 if it loaded, 1 for a wrong version, 2 if it is
	// corrupt (or a world model's error).
	// NOLF's vtable (0x4834c0) has LoadFile and SaveFile only, and its
	// LoadFile takes the file alone (0x44336f, ret 4) and always loads the
	// objects (AvP2's has bLoadObjects and SaveObjectsOnly).
	virtual uint32			LoadFile(CAbstractIO &file);
	virtual BOOL			SaveFile(CAbstractIO &file);

	// talon, W1: the light animations' part of it (0x432380, 0x432a40), and
	// the vis BSP's leaves' polies after loading (0x433880).
	BOOL					LoadLightAnims(CAbstractIO &file);
	BOOL					SaveLightAnims(CAbstractIO &file);
	BOOL					SetupLeafPolies();

public:

	// talon: the 2001 layout, from its constructor (0x431060, inlined in
	// DoProcessing). m_Unknown_* are members whose use is not known yet.
	// All the light animations (including the base one).
	CMoArray<CPreLightAnim*>		m_LightAnims;

	// No objects are stored in here, but this is created and maintained 
	// so at runtime it knows how to create the WorldTree.
	WorldTree						m_WorldTree;

	CMoArray<CBaseEditObj*>			m_Objects;
	
	// Terrain and WorldModel BSPs.
	CMoArray<CPreWorld*>			m_WorldModels;

	char							*m_pInfoString;

	// Box enclosing all geometry.
	PVector							m_PosMin, m_PosMax;

	CStringHolder					m_StringHolder;

	uint32							m_Unknown_f0;

	// The lightmap grid size: texture pixels to a lightmap pixel.
	PReal							m_LMGridSize;
};

// Builds poly lists for poly groups that 'look' like surfaces.
void BuildSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces, CGLinkedList<CPrePoly*> &polies);
void TermSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces);

//utility functions for conversion between nodes and indices
// talon, W3: inline in 2001.
inline uint32 NodeToIndex(NODEREF node)
{
	if(node == NODE_IN)
		return (uint32)-1;
	else if(node == NODE_OUT)
		return (uint32)-2;
	else
		return node->m_Index;
}


// ------------------------------------------------------------------------ //
// Inlines.
// ------------------------------------------------------------------------ //





#endif


