// talon: PreWorld.cpp: TProcessor.exe 0x00423f20..0x0042f000 (261 rows,
// talon: 45,280 bytes; progress/TProcessor_map.md). The name is the 2001
// talon: processor's; the 1998 asserts name PreWorld.h. The 2001 file
// talon: (src/LT2/tools/PreProcessorNOLF/PreWorld.cpp) is the guide to the
// talon: names and the statements; each function is checked against the
// talon: shipped bytes. Names that no source gives are ours: the comments
// talon: say so.

// talon: the SGI STL 2.03 (src/incs/sgistl203/SOURCE.txt). The shipped code
// talon: has no thread support of the STL: the node allocator takes no
// talon: lock (0x00425392) and the static initializer (0x0042dc20) makes
// talon: no critical section. /MT defines _MT, and with _MT 2.03's
// talon: stl_config.h defines __STL_WIN32THREADS, which gives both. So the
// talon: STL is read here without _MT (alloc.h then defines _NOTHREADS).
// talon: How the 1998 build kept _MT from it is not known. Before
// talon: windows.h: 2.03's algobase.h defines min and max, which windows.h
// talon: has as macros.
#ifdef _MT
	#undef _MT
	#include <list.h>
	#include <stack.h>
	#define _MT 1
#else
	#include <list.h>
	#include <stack.h>
#endif
#include <windows.h>
#include "PreWorld.h"
#include "PrePoly.h"
#include "PreSurface.h"
#include "PrePlane.h"
#include "PreLeaf.h"
#include "Node.h"
#include "FindWorldModel.h"
#include "EditObjects.h"
#include "CompressedIO.h"
#include "LithException.h"
#include "MemoryIO.h"
#include "Helpers.h"


// ----------------------------------------------------------------------- //
// CPreSurface. The 2001 processor has these in ProcessorApp.cpp.
// ----------------------------------------------------------------------- //

// 0x00423f20
CPreSurface::CPreSurface()
{
	m_pUser				= NULL;
	m_TextureFlags		= 0;
	m_pTextureName		= NULL;
	m_pPlane			= NULL;
	m_Unknown_b4		= 0;
	m_Unknown_b8		= 0;
	m_Ambient[2]		= 0;
	m_Ambient[1]		= 0;
	m_Ambient[0]		= 0;
}


// 0x00423fc0
BOOL CPreSurface::ShouldSubdivide() const
{
	if(m_Flags & SURF_SKY)
		return FALSE;

	if(m_Flags & SURF_HULLMAKER)
		return FALSE;

	if((m_Flags & SURF_NOSUBDIV) && !(m_Flags & SURF_LIGHTMAP))
		return FALSE;

	return TRUE;
}


// 0x00423ff0
BOOL CPreSurface::IsDetail() const
{
	return m_bDetail > 0;
}


// ----------------------------------------------------------------------- //
// Helpers.
// ----------------------------------------------------------------------- //

void TermSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces);


// 0x00424010
void BuildSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces, CGLinkedList<CPrePoly*> &polies)
{
	GPOS pos;
	CPrePoly *pPoly;

	TermSurfacePolyLists(surfaces);

	for(pos=polies; pos; )
	{
		pPoly = polies.GetNext(pos);
		pPoly->GetSurface()->m_PolyList.AddTail(pPoly, &pPoly->m_PolyListNode);
	}
}


// 0x00424090
void TermSurfacePolyLists(CGLinkedList<CPreSurface*> &surfaces)
{
	GPOS pos;

	for(pos=surfaces; pos; )
		surfaces.GetNext(pos)->m_PolyList.RemoveAll();
}


// 0x004240e0
void SetNodeIndices(CNodeList &theList)
{
	DWORD curIndex;
	CNode *pNode;
	GPOS pos;

	curIndex = 0;
	for(pos=theList; pos; )
	{
		pNode = theList.GetNext(pos);
		pNode->m_Index = (WORD)curIndex;
		curIndex++;
	}
}


// talon: GetTreeDepth's (0x0042af80) recursion. The deepest level is in
// talon: 0x00459c10.
static CPreWorld *g_pRecursionWorld;	// 0x00459c14
static int g_MaxRecursionDepth;			// 0x00459c10

// talon: the node stack of CalcNodeBoundingBoxes_R (0x00459c18; its
// talon: static initializer is 0x0042dc20). The 2001 name.
static CMoArray<NODEREF> g_NodeStack;

// 0x00424120
static void RecurseAndGetTreeDepth(NODEREF iRoot, int depth)
{
	if(iRoot == NODE_IN || iRoot == NODE_OUT)
		return;

	if(depth > g_MaxRecursionDepth)
		g_MaxRecursionDepth = depth;

	RecurseAndGetTreeDepth(iRoot->m_Sides[0], depth+1);
	RecurseAndGetTreeDepth(iRoot->m_Sides[1], depth+1);
}


// ----------------------------------------------------------------------- //
// InitPolyVertexIndices' points. The classes and the names are the 2001
// talon: ones (PreWorld.cpp), with the 1998 WORD index.
// ----------------------------------------------------------------------- //

// Points closer than this are one.
// talon: a double, 0.0001 (0x0045ff68).
#define POINT_TOLERANCE	((PReal)0.0001)

// talon: 16 bytes (the heap functions, 0x00424470 and 0x00424550, move
// talon: four DWORDs). operator< puts the smallest magnitude at the top
// talon: (0x004244b4: fcoml, jb).
class PointElement
{
	public:

				PointElement() {}
				PointElement(PVector *pVec, WORD *pIndex)
				{
					m_pPoint = pVec;
					m_pIndex = pIndex;
					m_Mag = m_pPoint->Mag();
				}

		bool operator<(const PointElement &other) const
		{
			return m_Mag > other.m_Mag;
		}

		PReal	m_Mag;
		PVector	*m_pPoint;
		WORD	*m_pIndex;
};


// talon: 16 bytes (`new` 0x10, 0x00425783); the constructor (0x0042e700)
// talon: and the deleting destructor (0x0042edf0) are the compiler's.
class PointStackEl
{
	public:

		PReal		m_Mag;
		PVector		*m_pPoint;

		// All the WORD pointers that depend on this coordinate.
		list<WORD*>	m_Attachments;
};


// 0x00424170: adds the point to the world's points and gives each
// talon: attached index the new point's index. 2001 has it as a member of
// talon: PointStackEl; the 1998 one is a cdecl function of two arguments,
// talon: the world first. The name is the 2001 one.
static void AddToWorld(CPreWorld *pWorld, PointStackEl *pEl)
{
	list<WORD*>::iterator iAttachment;
	PVertex vert;

	vert.PVector::operator=(*pEl->m_pPoint);
	pWorld->m_Points.Append(vert);

	for(iAttachment=pEl->m_Attachments.begin();
		iAttachment != pEl->m_Attachments.end(); iAttachment++)
	{
		*(*iAttachment) = (WORD)(pWorld->m_Points.GetSize() - 1);
	}
}


// talon: an edge of the polies: its two points (the lower index first)
// talon: and the two polies on it. 16 bytes (MakeEdges, 0x0042998f: `new`
// talon: 0x10; the constructor clears +0x08 and +0x0c). Names ours.
struct PolyEdge
{
				PolyEdge()	{m_pPolies[0] = m_pPolies[1] = NULL;}

	DWORD		m_iPt1, m_iPt2;
	CPrePoly	*m_pPolies[2];
};


// talon: 0x00424670: the edge from iPt1 to iPt2 in edges, or NULL.
// talon: MakeEdges and FloodPolies call it. Name ours.
static PolyEdge* FindPolyEdge(CMoArray<PolyEdge*> &edges, DWORD iPt1, DWORD iPt2)
{
	DWORD i, temp;

	if(iPt2 < iPt1)
	{
		temp = iPt1;
		iPt1 = iPt2;
		iPt2 = temp;
	}

	for(i=0; i < edges; i++)
	{
		if(edges[i]->m_iPt1 == iPt1 && edges[i]->m_iPt2 == iPt2)
			return edges[i];
	}

	return NULL;
}


// 0x004246c0: the surface's P and Q, each without its part along the
// talon: normal of the surface's plane. Name ours.
static void ProjectTextureVectors(CPreSurface *pSurface, PVector *pP, PVector *pQ)
{
	*pP = pSurface->P - pSurface->m_pPlane->m_Normal * pSurface->P.Dot(pSurface->m_pPlane->m_Normal);
	*pQ = pSurface->Q - pSurface->m_pPlane->m_Normal * pSurface->Q.Dot(pSurface->m_pPlane->m_Normal);
}



// talon: 0x004248d0: the first poly of the world on pSurface, or NULL.
// talon: Not static: Intel C/C++ 2.4 does not keep a static function that
// talon: nothing calls.
// talon: Nothing calls it. Name ours.
CPrePoly* FindSurfacePoly(CPreWorld *pWorld, CPreSurface *pSurface)
{
	GPOS pos;
	CPrePoly *pPoly;

	for(pos=pWorld->m_Polies; pos; )
	{
		pPoly = pWorld->m_Polies.GetNext(pos);
		if(pPoly->m_pSurface == pSurface)
			return pPoly;
	}

	return NULL;
}


// talon: 0x00424910: the distance of each vertex of pPoly from the plane
// talon: through pt with this normal, into pDists. Nothing calls it.
// talon: Name ours.
void GetVertDists(CPrePoly *pPoly, PVector &pt, PVector &normal, PReal *pDists)
{
	DWORD i;

	if(!pPoly)
		return;

	for(i=0; i < pPoly->NumVerts(); i++)
		pDists[i] = (pPoly->Pt(i) - pt).Dot(normal);
}




// ----------------------------------------------------------------------- //
// CPreWorld.
// ----------------------------------------------------------------------- //

// 0x00424bf0
CPreWorld::CPreWorld()
{
	m_WorldName[0] = 0;
	m_RootNode = NODE_OUT;
	m_StringHolder.SetAllocSize( 600 );
	m_Leaves.SetCacheSize(500);

	m_RootNode = NODE_OUT;
	m_WorldTranslation.Init();

	m_PosMin.x = m_PosMin.y = m_PosMin.z = 0.0;
	m_PosMax.x = m_PosMax.y = m_PosMax.z = 0.0;
}


// 0x00424f00
CPreWorld::~CPreWorld()
{
	Term();
}


// 0x004251c0
void CPreWorld::Term()
{
	m_WorldName[0] = 0;
	TermGeometry();

	DeleteAndClearArray(m_Objects);
	m_StringHolder.ClearStrings();
	m_RootNode = NODE_OUT;
}


// 0x00425200
void CPreWorld::TermGeometry()
{
	GPOS pos;

	m_RootNode = NODE_OUT;

	DeleteAndClearArray(m_WorldModels);
	DeleteAndClearArray(m_Leaves);

	GDeleteAndRemoveElements(m_Nodes);
	GDeleteAndRemoveElements(m_SurfaceUsers);

	pos = m_Polies.GetHeadPosition();
	while(pos)
		DeletePoly(m_Polies.GetNext(pos));

	m_Polies.RemoveAll();

	GDeleteAndRemoveElements( m_Planes );
	GDeleteAndRemoveElements( m_Surfaces );

	m_Points.Term();
	m_TextureNames.Term();
	m_WorldTranslation.x = 0.0f;
	m_WorldTranslation.y = 0.0f;
	m_WorldTranslation.z = 0.0f;
}


// talon: 0x00425320 (nothing calls it).
PVertex& CPreWorld::PolyPt(CPrePoly *pPoly, DWORD i)
{
	return m_Points[pPoly->m_pIndices[i]];
}


// 0x00425350. Makes m_Points: one point for each set of poly vertices
// talon: closer than POINT_TOLERANCE, and each poly's m_pIndices. The
// talon: vertices go into a queue by their distance from the origin; a
// talon: vertex joins a stack element of the same place, or starts one.
// talon: Retail bug: the loop uses iStack after it erased it (the `--`
// talon: reads the erased node's prev, 0x0042573b); the node allocator
// talon: writes only the node's next, so it works (RETAIL_BUGS.md).
void CPreWorld::InitPolyVertexIndices()
{
	priority_queue<PointElement> theQueue;
	list<PointStackEl*> theStack;
	list<PointStackEl*>::iterator iStack;
	GPOS pos;
	DWORD i;
	CPrePoly *pPoly;
	PointElement testElement;
	PointStackEl *pNewStackEl, *pStackEl;
	bool bAddToStack;
	PReal dist;


	ClearPolyIndices();

	m_Points.Term();
	m_Points.SetCacheSize(1000);


	// Sort all the poly points into the queue.
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		if(pPoly->m_pIndices)
		{
			delete pPoly->m_pIndices;
			pPoly->m_pIndices = NULL;
		}

		pPoly->m_pIndices = new WORD[pPoly->NumVerts()];
		memset(pPoly->m_pIndices, 0xFF, sizeof(WORD)*pPoly->NumVerts());

		for(i=0; i < pPoly->NumVerts(); i++)
		{
			theQueue.push(PointElement(&pPoly->Pt(i), &pPoly->Index(i)));
		}
	}

	// Go over the sorted list, adding necessary ones.
	while(!theQueue.empty())
	{
		testElement = theQueue.top();

		bAddToStack = true;
		for(iStack=theStack.begin(); iStack != theStack.end(); iStack++)
		{
			pStackEl = *iStack;

			if(testElement.m_Mag - pStackEl->m_Mag > POINT_TOLERANCE)
			{
				// We've passed out of range of this stack element.. add it to the world.
				AddToWorld(this, pStackEl);
				theStack.erase(iStack);
				delete pStackEl;
				--iStack;
			}
			else
			{
				// Ok, they're close enough on X, see if their real distance is close enough.
				dist = (*testElement.m_pPoint - *pStackEl->m_pPoint).Mag();
				if(dist < POINT_TOLERANCE)
				{
					// They are close enough, so add the testElement's index to the stackEl.
					pStackEl->m_Attachments.push_back(testElement.m_pIndex);
					bAddToStack = false;
					break;
				}
			}
		}

		if(bAddToStack)
		{
			pNewStackEl = new PointStackEl;
			pNewStackEl->m_Mag = testElement.m_Mag;
			pNewStackEl->m_pPoint = testElement.m_pPoint;
			pNewStackEl->m_Attachments.push_back(testElement.m_pIndex);
			theStack.push_back(pNewStackEl);
		}

		theQueue.pop();
	}


	// Add the dangling stack elements to the world.
	for(iStack=theStack.begin(); iStack != theStack.end(); iStack++)
	{
		AddToWorld(this, *iStack);
		delete (*iStack);
	}
}


// 0x004259f0: deletes each poly's m_pIndices. Name ours.
void CPreWorld::ClearPolyIndices()
{
	GPOS pos;
	CPrePoly *pPoly;

	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		if(pPoly->m_pIndices)
		{
			delete pPoly->m_pIndices;
			pPoly->m_pIndices = NULL;
		}
	}
}


// ----------------------------------------------------------------------- //
// The .dat file.
// ----------------------------------------------------------------------- //

// The .dat file's version (the name is ours).
// talon: the 2001 value (engine/bdefs.h). The image stores it as the
// talon: float 1e37 widened to a double (0x479e17b8 40000000, 0x0042ad4f), so
// talon: the casts go through CReal.
#define MAX_CREAL	1E+37

#define CURRENT_DAT_VERSION		50


// 0x00425a60: 0 if it loaded, 1 if the version is wrong, otherwise corrupt.
// talon: near. The size and the instructions are the same; the image puts
// talon: the catch object's slot after the locals (-0xb4), ours puts it
// talon: first, so 24 frame offsets differ by 4. Where the locals and the
// talon: catch variable are declared and what they are named change nothing.
DWORD CPreWorld::LoadFile(CAbstractIO &file)
{
	CCompressedIO	compressedIO;
	DWORD			version, objectDataPos, worldDataPos, nextPos;
	DWORD			nWorldModels, i, status;
	CVector			vec;


	Term();

	try
	{
		file >> version;
		if(version != CURRENT_DAT_VERSION)
			return 1;

		file >> objectDataPos;
		file >> worldDataPos;

		file.SeekTo(objectDataPos);
		LoadObjectList(file, m_Objects);
		file.SeekTo(worldDataPos);

		file >> nextPos;
		status = LoadWorld(file);
		if(status)
			return status;

		file.SeekTo(nextPos);

		// The world models.
		file >> nWorldModels;
		m_WorldModels.SetSize(nWorldModels);
		for(i=0; i < nWorldModels; i++)
			m_WorldModels[i] = new CPreWorld;

		for(i=0; i < nWorldModels; i++)
		{
			file >> nextPos;
			status = m_WorldModels[i]->LoadWorld(file);
			if(status)
				return status;

			file.SeekTo(nextPos);
		}

		file >> vec.x;
		file >> vec.y;
		file >> vec.z;
		m_PosMin.x = vec.x;
		m_PosMin.y = vec.y;
		m_PosMin.z = vec.z;

		file >> vec.x;
		file >> vec.y;
		file >> vec.z;
		m_PosMax.x = vec.x;
		m_PosMax.y = vec.y;
		m_PosMax.z = vec.z;

		SetupSurfaceTextureVectors();
	}
	catch(CLithException &exception)
	{
		Term();
		throw exception;
	}

	return 0;
}


// 0x00425ef0
// talon: the header (version, the object and the world positions) is
// talon: written twice: first with zeros, then again at the end. The fourth
// talon: DWORD is the count of the world models; LoadFile does not read it.
// talon: memFile and compressedIO are not used (the debug image has them
// talon: too, dbg 0x00429428..0x0042943d).
BOOL CPreWorld::SaveFile(CAbstractIO &file)
{
	CMemoryIO		memFile;
	CCompressedIO	compressedIO;
	DWORD			objectDataPos, worldDataPos;


	CalcSurfaceColors();
	memFile.SetCacheSize(65000);

	file << (DWORD)CURRENT_DAT_VERSION;
	file << (DWORD)0 << (DWORD)0;
	file << m_WorldModels.GetSize();

	objectDataPos = file.GetCurPos();
	SaveObjectList(file, m_Objects);

	worldDataPos = file.GetCurPos();
	if(!SaveWorlds(file))
		return FALSE;

	file << (float)m_PosMin.x << (float)m_PosMin.y << (float)m_PosMin.z;
	file << (float)m_PosMax.x << (float)m_PosMax.y << (float)m_PosMax.z;

	file.SeekTo(0);
	file << (DWORD)CURRENT_DAT_VERSION;
	file << objectDataPos << worldDataPos;

	return TRUE;
}


// 0x004262a0
// talon: near (5808 bytes against 5807): the register and slot choices
// talon: differ in some of the loops. The reads that call the out-of-line
// talon: operator>> COMDATs (0x0042ebb0 and the others) and the ones that
// talon: inline the virtual Read are as in the image.
DWORD CPreWorld::LoadWorld(CAbstractIO &file)
{
	CMoArray<CNode*>		nodes;
	CMoArray<CPrePlane*>	planes;
	CMoArray<CPrePoly*>		polies;
	CMoArray<CPreSurface*>	surfaces;
	DWORD					dummy, i, j, endPos;
	DWORD					nPoints, nPlanes, nSurfaces, nUsers, nPolies, nLeaves, nNodes, nTextures, nNameBytes;
	DWORD					nVisListSize, nLeafListSize, nUnknown1, nUnknown2, nUnknown3;
	DWORD					nVerts, iPlane, iPoly, iSurface, iRoot, iUserSurface;
	SDWORD					iSides[2];
	WORD					nLeafLists, word, listSize, iTexture, iLeaf, nNodeRefs;
	BYTE					byteVal, r, g, b;
	CVector					vec, vMin, vMax;
	float					dist, radius;
	char					textureName[256], name[256];
	GPOS					pos;
	CNode					*pNode;
	CPrePoly				*pPoly;
	CPreLeaf				*pLeaf;
	CPreLeafList			*pList;
	CPrePlane				*pPlane;
	CPreSurface				*pSurface;
	PreSurfaceUser			*pUser;


	// Header.
	file >> dummy;
	file.ReadString(m_WorldName, MAX_WORLDNAME_LEN);
	file >> endPos;
	file >> nPoints >> nPlanes >> nSurfaces >> nUsers >> nPolies >> nLeaves >> nVisListSize;
	file >> nLeafListSize >> nUnknown1 >> nNodes >> nUnknown2;
	file >> vMin.x >> vMin.y >> vMin.z;
	file >> vMax.x >> vMax.y >> vMax.z;
	file >> vec.x >> vec.y >> vec.z;
	m_WorldTranslation.x = vec.x;
	m_WorldTranslation.y = vec.y;
	m_WorldTranslation.z = vec.z;
	file >> nNameBytes >> nTextures;

	// Texture names.
	m_TextureNames.SetSize(nTextures);
	for(i=0; i < nTextures; i++)
	{
		j = 0;
		do
		{
			file >> textureName[j];
		}
		while(textureName[j++]);

		m_TextureNames[i] = m_StringHolder.AddString(textureName, TRUE);
	}

	// Nodes (linked up below).
	nodes.SetSize(nNodes);
	for(i=0; i < nNodes; i++)
		nodes[i] = new CNode;

	// Polies.
	for(i=0; i < nPolies; i++)
	{
		file >> nVerts;
		m_Polies.AddTail(CreatePoly(CPrePoly, nVerts, TRUE));
	}

	// Leaves.
	m_Leaves.SetSize(nLeaves);
	for(i=0; i < m_Leaves.GetSize(); i++)
	{
		pLeaf = new CPreLeaf;
		m_Leaves[i] = pLeaf;

		file >> nLeafLists;
		if(nLeafLists == 0xFFFF)
		{
			file >> pLeaf->m_LeafLists.m_iSameAs;
		}
		else
		{
			for(j=0; j < nLeafLists; j++)
			{
				pList = new CPreLeafList;
				pLeaf->m_LeafLists.m_Lists.Append(pList);

				file >> word;
				pList->m_Unknown_0c = word;

				file >> listSize;
				pList->m_Data.SetSize(listSize);
				file.Read(pList->m_Data.GetArray(), listSize);
			}
		}

		file >> nNodeRefs;
		for(j=0; j < nNodeRefs; j++)
		{
			file >> iPoly;
			pLeaf->m_Polies.AddTail(nodes[iPoly]);
		}
	}

	// Planes.
	planes.SetSize(nPlanes);
	for(i=0; i < nPlanes; i++)
	{
		pPlane = new CPrePlane;

		file >> vec.x >> vec.y >> vec.z;
		file >> dist;

		pPlane->m_Normal.Init(vec.x, vec.y, vec.z);
		pPlane->m_Dist = dist;

		planes[i] = pPlane;
		m_Planes.AddTail(pPlane);
	}

	// Surfaces.
	surfaces.SetSize(nSurfaces);
	for(i=0; i < nSurfaces; i++)
	{
		pSurface = new CPreSurface;

		file >> vec.x >> vec.y >> vec.z;
		pSurface->m_TextureO.Init(vec.x, vec.y, vec.z);

		file >> vec.x >> vec.y >> vec.z;
		pSurface->P.Init(vec.x, vec.y, vec.z);

		file >> vec.x >> vec.y >> vec.z;
		pSurface->Q.Init(vec.x, vec.y, vec.z);

		file >> vec.x >> vec.y >> vec.z;
		pSurface->m_Unknown_90.x = vec.x;
		pSurface->m_Unknown_90.y = vec.y;
		pSurface->m_Unknown_90.z = vec.z;

		file >> iTexture;
		if(iTexture >= m_TextureNames.GetSize())
			return 2;

		pSurface->m_pTextureName = m_TextureNames[iTexture];

		file >> iPlane;
		if(iPlane >= m_Planes.GetSize())
			return 2;

		pSurface->m_pPlane = planes[iPlane];
		file >> pSurface->m_Flags;

		file >> byteVal;
		pSurface->m_bDetail = byteVal;
		file >> pSurface->m_Ambient[0] >> pSurface->m_Ambient[1] >> pSurface->m_Ambient[2];

		file >> byteVal;
		if(byteVal == 1)
		{
			file.ReadString(name, 255);
			pSurface->m_Unknown_b4 = m_StringHolder.AddString(name, TRUE);
			file.ReadString(name, 255);
			pSurface->m_Unknown_b8 = m_StringHolder.AddString(name, TRUE);
		}

		surfaces[i] = pSurface;
		file >> pSurface->m_TextureFlags;
		m_Surfaces.AddTail(pSurface);
	}

	// Poly data.
	polies.SetSize(m_Polies.GetSize());
	i = 0;
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);
		polies[i++] = pPoly;

		file >> pPoly->m_LMWidth >> pPoly->m_LMHeight;
		file >> (SDWORD&)pPoly->m_Unknown_54 >> (SDWORD&)pPoly->m_Unknown_58;

		file >> iSurface;
		if(iSurface >= m_Surfaces.GetSize())
			return 2;

		pPoly->m_pSurface = surfaces[iSurface];

		pPoly->m_pIndices = new WORD[pPoly->NumVerts()];
		for(j=0; j < pPoly->NumVerts(); j++)
		{
			file >> pPoly->m_pIndices[j];
			file >> r >> g >> b;
			pPoly->Vert(j).m_Color.x = r;
			pPoly->Vert(j).m_Color.y = g;
			pPoly->Vert(j).m_Color.z = b;
		}
	}

	// Nodes.
	for(i=0; i < nNodes; i++)
	{
		pNode = nodes[i];
		m_Nodes.AddTail(pNode);

		file >> iPlane;
		pNode->m_pPlane = planes[iPlane];

		file >> iPoly;
		pNode->m_pPoly = polies[iPoly];

		file >> iLeaf;
		pNode->m_pLeaf = (iLeaf == 0xFFFF) ? NULL : m_Leaves[iLeaf];

		file >> iSides[0] >> iSides[1];
		pNode->m_Sides[0] = IndexToNode(iSides[0], nodes);
		pNode->m_Sides[1] = IndexToNode(iSides[1], nodes);

		file >> vec.x >> vec.y >> vec.z;
		pNode->m_vCenter.Init(vec.x, vec.y, vec.z);

		file >> radius;
		pNode->m_fRadius = radius;
	}

	// Surface users.
	for(i=0; i < nUsers; i++)
	{
		pUser = (PreSurfaceUser*)new char[sizeof(PreSurfaceUser)];
		pUser->m_Index = i;

		file.ReadString(name, 256);
		pUser->m_pName = m_StringHolder.AddString(name, TRUE);

		file >> dummy;
		file >> iTexture;
		if(iTexture >= m_Surfaces.GetSize())
			return 2;

		pUser->m_pSurface = surfaces[iTexture];
		pUser->m_pSurface->m_pUser = pUser;

		file.Read(&vec.x, sizeof(vec.x));
		file.Read(&vec.y, sizeof(vec.y));
		file.Read(&vec.z, sizeof(vec.z));
		file.Read(&vec.x, sizeof(vec.x));
		file.Read(&vec.y, sizeof(vec.y));
		file.Read(&vec.z, sizeof(vec.z));

		m_SurfaceUsers.AddTail(pUser);
	}

	// Points.
	m_Points.SetSize(nPoints);
	for(i=0; i < m_Points.GetSize(); i++)
	{
		file.Read(&vec.x, sizeof(vec.x));
		file.Read(&vec.y, sizeof(vec.y));
		file.Read(&vec.z, sizeof(vec.z));
		m_Points[i].Init(vec.x, vec.y, vec.z);
	}

	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		for(j=0; j < pPoly->NumVerts(); j++)
			pPoly->Pt(j) = m_Points[pPoly->m_pIndices[j]];
	}

	file.Read(&iRoot, sizeof(iRoot));
	m_RootNode = IndexToNode(iRoot, nodes);

	file.SeekTo(endPos);
	LoadLightMapData(file);

	return 0;
}


// 0x00427940
// talon: near (544 bytes, one instruction): the image stores the width
// talon: twice (0x00427b0e, 0x00427b15), and the debug Processor.exe does
// talon: so too (0x0042affe, 0x0042b005). A second store in the source
// talon: gives other code.
void CPreWorld::LoadLightMapData(CAbstractIO &file)
{
	DWORD dummy;
	GPOS pos;
	CPrePoly *pPoly;
	CVector vec;
	BYTE width, height;

	file >> dummy;
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		file >> vec.x >> vec.y >> vec.z;
		pPoly->m_PolyO.Init(vec.x, vec.y, vec.z);
	}

	file >> dummy;
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		if(pPoly->GetSurface()->m_Flags & SURF_LIGHTMAP)
		{
			file >> width >> height;
			pPoly->m_IndexList[0].m_Unknown_04 = height;
			pPoly->m_IndexList[0].m_Unknown_00 = width;
			pPoly->m_IndexList[0].m_Indices.SetSize(pPoly->m_IndexList[0].m_Unknown_00 * pPoly->m_IndexList[0].m_Unknown_04);
			file.Read(pPoly->m_IndexList[0].m_Indices.GetArray(), pPoly->m_IndexList[0].m_Indices.GetSize() * sizeof(WORD));
		}
	}
}


// 0x00427b60
// talon: each world's data follows the position of its end, which is
// talon: written when the world is saved.
BOOL CPreWorld::SaveWorlds(CAbstractIO &file)
{
	DWORD i, markerPos, endPos;


	markerPos = file.GetCurPos();
	file << markerPos;
	SaveWorld(file);
	endPos = file.GetCurPos();
	file.SeekTo(markerPos);
	file << endPos;
	file.SeekTo(endPos);

	file << m_WorldModels.GetSize();
	for(i=0; i < m_WorldModels.GetSize(); i++)
	{
		markerPos = file.GetCurPos();
		file << markerPos;
		m_WorldModels[i]->SaveWorld(file);
		endPos = file.GetCurPos();
		file.SeekTo(markerPos);
		file << endPos;
		file.SeekTo(endPos);
	}

	return TRUE;
}


// 0x00427cf0
// talon: the 2001 CPreWorld::SaveFile is the guide; 1998 writes fewer
// talon: things (no world info flags, no light animations, no vertex
// talon: normals) and writes the plane, the center and the radius of
// talon: each node.
// talon: near (5296 bytes, the same instructions): the image gives the
// talon: inline write of NodeToIndex(m_Sides[0]) the first temporary slot
// talon: (-0x12c), ours the last (-0x264), so 115 frame offsets differ by 8.
// talon: A cast, an if in place of the ?: and a WORD constant change nothing
// talon: or give other code.
void CPreWorld::SaveWorld(CAbstractIO &file)
{
	CMoArray<const char*>	unused;
	CMoByteArray			pointsUsed;
	CMoWordArray			indexMap;
	PolyEdges				edges;
	DWORD					i, j, iPoly, nPointsUsed, nameLen, endPosPos, endPos;
	GPOS					pos;
	LPOS					lPos;
	CPrePoly				*pPoly;
	CPrePlane				*pPlane;
	CPreSurface				*pSurface;
	CPreLeaf				*pLeaf;
	CPreLeafList			*pList;
	CNode					*pNode;
	PreSurfaceUser			*pUser;
	PVector					vMin, vMax, vBoxMin, vBoxMax, vCenter, vDims;
	BYTE					r, g, b;


	file << (DWORD)GetTreeDepth();

	m_Unknown_a4 = MakePolyEdges(edges);

	m_TextureNames.Term();
	m_TextureNames.SetCacheSize(100);
	GetTextureNames(m_TextureNames);

	SetNodeIndices(m_Nodes);

	SetupIndexMap(pointsUsed, indexMap, nPointsUsed);
	m_nPointsSaved = nPointsUsed;

	file.WriteString(m_WorldName);
	endPosPos = file.GetCurPos();
	file << endPosPos;
	file << nPointsUsed;
	file << m_Planes.GetSize();
	file << TagUsedSurfaces();
	file << m_SurfaceUsers.GetSize();
	file << m_Polies.GetSize();
	file << m_Leaves.GetSize();
	file << NumPolyVerts();
	file << CalcVisListMemory();
	file << CalcVisListCount();
	file << m_Nodes.GetSize();
	file << NumLeafPolies();

	GetBoundingBox(&vMin, &vMax);
	file << (float)vMin.x << (float)vMin.y << (float)vMin.z;
	file << (float)vMax.x << (float)vMax.y << (float)vMax.z;
	file << (float)m_WorldTranslation.x << (float)m_WorldTranslation.y << (float)m_WorldTranslation.z;

	// The texture names.
	nameLen = 0;
	for(i=0; i < m_TextureNames; i++)
		nameLen += strlen(m_TextureNames[i]) + 1;

	file << nameLen;
	file << m_TextureNames.GetSize();
	for(i=0; i < m_TextureNames; i++)
		file.Write((void*)m_TextureNames[i], strlen(m_TextureNames[i]) + 1);

	// The indices.
	i = 0;
	for(pos=m_Polies; pos; )
	{
		m_Polies.GetNext(pos)->m_Index = (WORD)i;
		i++;
	}

	i = 0;
	for(pos=m_Planes; pos; )
	{
		m_Planes.GetNext(pos)->m_Index = i;
		i++;
	}

	SetLeafIndices();

	// The polies' vertex counts.
	for(pos=m_Polies; pos; )
		file << (DWORD)m_Polies.GetNext(pos)->NumVerts();

	// The leaves.
	for(i=0; i < m_Leaves; i++)
	{
		pLeaf = m_Leaves[i];

		if(pLeaf->m_LeafLists.m_iSameAs == 0xFFFF)
		{
			file << (WORD)pLeaf->m_LeafLists.m_Lists.GetSize();
			for(j=0; j < pLeaf->m_LeafLists.m_Lists; j++)
			{
				pList = pLeaf->m_LeafLists.m_Lists[j];

				file << (WORD)pList->m_Unknown_0c;
				file << (WORD)pList->m_Data.GetSize();
				file.Write(pList->m_Data.GetArray(), pList->m_Data.GetSize());
			}
		}
		else
		{
			file << (WORD)0xFFFF;
			file << (WORD)pLeaf->m_LeafLists.m_iSameAs;
		}

		file << (WORD)pLeaf->m_Polies.GetSize();
		for(lPos=pLeaf->m_Polies; lPos; )
			file << (DWORD)pLeaf->m_Polies.GetNext(lPos)->m_Index;
	}

	// The planes.
	for(pos=m_Planes; pos; )
	{
		pPlane = m_Planes.GetNext(pos);

		file << (float)pPlane->m_Normal.x;
		file << (float)pPlane->m_Normal.y;
		file << (float)pPlane->m_Normal.z;
		file << (float)pPlane->m_Dist;
	}

	// The surfaces.
	for(pos=m_Surfaces; pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);

		if(pSurface->m_bUsed)
		{
			file << (float)pSurface->m_TextureO.x;
			file << (float)pSurface->m_TextureO.y;
			file << (float)pSurface->m_TextureO.z;
			file << (float)pSurface->P.x;
			file << (float)pSurface->P.y;
			file << (float)pSurface->P.z;
			file << (float)pSurface->Q.x;
			file << (float)pSurface->Q.y;
			file << (float)pSurface->Q.z;
			file << pSurface->m_Unknown_90.x;
			file << pSurface->m_Unknown_90.y;
			file << pSurface->m_Unknown_90.z;

			file << FindTextureName(pSurface->m_pTextureName, m_TextureNames);
			file << pSurface->m_pPlane->m_Index;
			file << pSurface->m_Flags;
			file << pSurface->m_bDetail;
			file << pSurface->m_Ambient[0];
			file << pSurface->m_Ambient[1];
			file << pSurface->m_Ambient[2];

			if(pSurface->m_Unknown_b4 && pSurface->m_Unknown_b8)
			{
				file << (BYTE)1;
				file.WriteString((char*)pSurface->m_Unknown_b4);
				file.WriteString((char*)pSurface->m_Unknown_b8);
			}
			else
			{
				file << (BYTE)0;
			}

			file << pSurface->m_TextureFlags;
		}
	}

	// The polies.
	// talon: iPoly is not used (2001 uses it for the light animations),
	// talon: but without it the loop has other code (0x00428600).
	iPoly = 0;
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		file << pPoly->m_LMWidth << pPoly->m_LMHeight;
		file << (int)pPoly->m_Unknown_54 << (int)pPoly->m_Unknown_58;
		file << pPoly->m_pSurface->m_UseIndex;

		for(j=0; j < pPoly->NumVerts(); j++)
		{
			file << indexMap[pPoly->m_pIndices[j]];
			r = (BYTE)pPoly->Vert(j).m_Color.x;
			g = (BYTE)pPoly->Vert(j).m_Color.y;
			b = (BYTE)pPoly->Vert(j).m_Color.z;
			file << r << g << b;
		}

		iPoly++;
	}

	// The nodes.
	for(pos=m_Nodes; pos; )
	{
		pNode = m_Nodes.GetNext(pos);

		file << pNode->m_pPlane->m_Index;
		file << (DWORD)pNode->m_pPoly->m_Index;
		file << (WORD)(pNode->m_pLeaf ? pNode->m_pLeaf->m_Index : 0xFFFF);
		file << NodeToIndex(pNode->m_Sides[0]);
		file << NodeToIndex(pNode->m_Sides[1]);
		file << (float)pNode->m_vCenter.x;
		file << (float)pNode->m_vCenter.y;
		file << (float)pNode->m_vCenter.z;
		file << (float)pNode->m_fRadius;
	}

	// The surface users.
	for(pos=m_SurfaceUsers; pos; )
	{
		pUser = m_SurfaceUsers.GetNext(pos);

		file.WriteString((char*)pUser->m_pName);
		file << (DWORD)0;
		file << (WORD)pUser->m_pSurface->m_UseIndex;

		GetSurfaceBoundingBox(pUser, &vBoxMin, &vBoxMax);
		vCenter = vBoxMin + (vBoxMax - vBoxMin) * 0.5;
		vDims = vBoxMax - vCenter;

		file << (float)vCenter.x;
		file << (float)vCenter.y;
		file << (float)vCenter.z;
		file << (float)vDims.x;
		file << (float)vDims.y;
		file << (float)vDims.z;
	}

	// The points.
	for(i=0; i < m_Points; i++)
	{
		if(pointsUsed[i])
		{
			file << (float)m_Points[i].x;
			file << (float)m_Points[i].y;
			file << (float)m_Points[i].z;
		}
	}

	file << NodeToIndex(m_RootNode);

	endPos = file.GetCurPos();
	file.SeekTo(endPosPos);
	file << endPos;
	file.SeekTo(endPos);

	SaveLightMapData(file);
}


// 0x004291b0
void CPreWorld::SaveLightMapData(CAbstractIO &file)
{
	DWORD size;
	GPOS pos;
	CPrePoly *pPoly;


	file << m_Unknown_a4;
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		file << (float)pPoly->m_PolyO.x;
		file << (float)pPoly->m_PolyO.y;
		file << (float)pPoly->m_PolyO.z;
	}

	size = 0;
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		// talon: two statements: one gives other code (0x00429327).
		if(pPoly->GetSurface()->m_Flags & SURF_LIGHTMAP)
		{
			size += 2;	// The width and the height.
			size += pPoly->m_IndexList[0].m_Indices.GetSize() * sizeof(WORD);
		}
	}

	file << size;
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		if(pPoly->GetSurface()->m_Flags & SURF_LIGHTMAP)
		{
			file << (BYTE)pPoly->m_IndexList[0].m_Unknown_00 << (BYTE)pPoly->m_IndexList[0].m_Unknown_04;
			file.Write(pPoly->m_IndexList[0].m_Indices.GetArray(), pPoly->m_IndexList[0].m_Indices.GetSize() * sizeof(WORD));
		}
	}
}


// talon: 0x00429440 (nothing calls it). The 2001 RemoveUnusedSurfaces,
// talon: without its TermSurfacePolyLists.
void CPreWorld::RemoveUnusedSurfaces()
{
	GPOS pos;
	CPreSurface *pSurface;

	BuildSurfacePolyLists(m_Surfaces, m_Polies);

	for(pos=m_Surfaces; pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);

		if(pSurface->m_PolyList.GetSize() == 0)
		{
			m_Surfaces.RemoveAt(pSurface);
			delete pSurface;
		}
	}
}


// talon: 0x004294f0 (only itself calls it).
void CPreWorld::FloodPolies(CMoArray<PolyEdge*> &edges, CPrePoly *pPoly, CMoArray<CPrePoly*> &polies)
{
	DWORD i;
	PolyEdge *pEdge;
	CPrePoly *pOther;

	pPoly->m_bPostRemove = TRUE;
	polies.Append(pPoly);

	for(i=0; i < pPoly->NumVerts(); i++)
	{
		pEdge = FindPolyEdge(edges, pPoly->m_pIndices[i], pPoly->m_pIndices[(i+1) % pPoly->NumVerts()]);
		if(!pEdge)
			continue;

		if(pEdge->m_pPolies[0] == pPoly)
			pOther = pEdge->m_pPolies[1];
		else if(pEdge->m_pPolies[1] == pPoly)
			pOther = pEdge->m_pPolies[0];
		else
			pOther = NULL;

		if(!pOther || pOther->m_bPostRemove)
			continue;

		if(pOther->m_pSurface == pPoly->m_pSurface)
		{
			FloodPolies(edges, pOther, polies);
		}
		else if(pOther->m_pSurface->m_TextureO == pPoly->m_pSurface->m_TextureO &&
			pOther->m_pSurface->P == pPoly->m_pSurface->P &&
			pOther->m_pSurface->Q == pPoly->m_pSurface->Q &&
			CHelpers::UpperStrcmp(pOther->m_pSurface->m_pTextureName, pPoly->m_pSurface->m_pTextureName))
		{
			FloodPolies(edges, pOther, polies);
		}
	}
}


// talon: 0x00429700 (nothing calls it). It has an array that it does
// talon: not use (Init 0x0042d800, SetSize 0x0042d920); its type is ours.
void CPreWorld::GetSurfacePolies(CMoArray<CMoArray<CPrePoly*>*> &surfacePolies)
{
	CMoArray<PolyEdge*> unused;
	GPOS pos;
	CPreSurface *pSurface;
	CMoArray<CPrePoly*> *pPolies;
	MPOS polyPos;

	surfacePolies.SetCacheSize(200);
	BuildSurfacePolyLists(m_Surfaces, m_Polies);

	for(pos=m_Surfaces; pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);

		if(pSurface->m_PolyList.GetSize() > 0)
		{
			pPolies = new CMoArray<CPrePoly*>;
			pPolies->SetCacheSize(30);
			surfacePolies.Append(pPolies);

			for(polyPos=pSurface->m_PolyList.GetHeadPosition(); polyPos; )
			{
				pPolies->Append(pSurface->m_PolyList.GetNext(polyPos));
			}
		}
	}
}


// talon: 0x004298c0 (nothing calls it).
void CPreWorld::MakeEdges(CMoArray<PolyEdge*> &edges)
{
	GPOS pos;
	CPrePoly *pPoly;
	PolyEdge *pEdge;
	DWORD i;

	InitPolyVertexIndices();
	edges.SetCacheSize(500);

	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		for(i=0; i < pPoly->NumVerts(); i++)
		{
			pEdge = FindPolyEdge(edges, pPoly->m_pIndices[i], pPoly->m_pIndices[(i+1) % pPoly->NumVerts()]);
			if(pEdge)
			{
				pEdge->m_pPolies[1] = pPoly;
			}
			else
			{
				pEdge = new PolyEdge;
				pEdge->m_iPt1 = pPoly->m_pIndices[i] < pPoly->m_pIndices[(i+1) % pPoly->NumVerts()] ?
					pPoly->m_pIndices[i] : pPoly->m_pIndices[(i+1) % pPoly->NumVerts()];
				pEdge->m_iPt2 = pPoly->m_pIndices[i] > pPoly->m_pIndices[(i+1) % pPoly->NumVerts()] ?
					pPoly->m_pIndices[i] : pPoly->m_pIndices[(i+1) % pPoly->NumVerts()];
				pEdge->m_pPolies[0] = pPoly;
				edges.Append(pEdge);
			}
		}
	}
}


// ----------------------------------------------------------------------- //
// The save's helpers (the 2001 names).
// ----------------------------------------------------------------------- //

// 0x00429af0
DWORD CPreWorld::TagUsedSurfaces()
{
	GPOS		pos;
	DWORD		nUsed;
	CPreSurface	*pSurface;

	for(pos=m_Surfaces.GetHeadPosition(); pos; )
		m_Surfaces.GetNext(pos)->m_bUsed = FALSE;

	for(pos=m_Polies; pos; )
		m_Polies.GetNext(pos)->GetSurface()->m_bUsed = TRUE;

	for(pos=m_SurfaceUsers; pos; )
		m_SurfaceUsers.GetNext(pos)->m_pSurface->m_bUsed = TRUE;

	nUsed = 0;
	for(pos=m_Surfaces.GetHeadPosition(); pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);

		pSurface->m_UseIndex = (WORD)nUsed;
		nUsed += pSurface->m_bUsed;
	}

	return nUsed;
}


// 0x00429c30
void CPreWorld::SetupIndexMap( CMoByteArray &pointsUsed, CMoWordArray &indexMap, DWORD &nPointsUsed )
{
	DWORD i, k, subtract;
	CPrePoly *pPoly;
	GPOS pos;


	// Init the structures.
	pointsUsed.SetSize( m_Points.GetSize() );
	indexMap.SetSize( m_Points.GetSize() );

	memset( pointsUsed.GetArray(), 0, m_Points.GetSize() );

	for( i=0; i < indexMap; i++ )
		indexMap[i] = (WORD)i;


	// Mark which points are used.
	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		for( k=0; k < pPoly->NumVerts(); k++ )
			pointsUsed[pPoly->m_pIndices[k]] = TRUE;
	}


	// Decrement index map stuff.
	subtract = 0;
	nPointsUsed = 0;

	for( i=0; i < pointsUsed; i++ )
	{
		if( pointsUsed[i] )
			++nPointsUsed;
		else
			subtract++;

		indexMap[i] -= subtract;
	}
}


// talon: an edge of MakePolyEdges' hash (0x10 bytes, `new` 0x10 at
// talon: 0x00429efa). The 2001 struct; the names are ours there too.
struct EdgeHashEntry
{
	DWORD			m_iPt1, m_iPt2;		// m_iPt1 < m_iPt2.
	WORD			m_Index;
	EdgeHashEntry	*m_pNext;
};


// 0x00429d80
DWORD CPreWorld::MakePolyEdges(PolyEdges &edges)
{
	CMoArray<EdgeHashEntry*> edgeHash;
	EdgeHashEntry *pEntry, *pNext;
	GPOS pos;
	CPrePoly *pPoly;
	WORD *pPolyEdges;
	DWORD i, iPoly, iPt1, iPt2, nEdges;

	nEdges = m_Polies.GetSize();
	edges.m_nPolies = nEdges;
	edges.m_pEdges = new WORD*[nEdges];

	// talon: iPoly is set before the hash (0x00429df8).
	nEdges = 0;
	iPoly = 0;
	edgeHash.SetSize(m_Points.GetSize());
	memset(edgeHash.GetArray(), 0, sizeof(EdgeHashEntry*)*edgeHash.GetSize());

	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		pPolyEdges = edges.m_pEdges[iPoly] = new WORD[pPoly->NumVerts()];
		for(i=0; i < pPoly->NumVerts(); i++)
		{
			iPt1 = pPoly->m_pIndices[i];
			iPt2 = pPoly->m_pIndices[(i+1) % pPoly->NumVerts()];

			pPolyEdges[i] = FindEdge(edgeHash, iPt1, iPt2);
			if(pPolyEdges[i] == 0xFFFF)
			{
				pEntry = new EdgeHashEntry;
				pEntry->m_iPt1 = iPt1 < iPt2 ? iPt1 : iPt2;
				pEntry->m_iPt2 = iPt1 > iPt2 ? iPt1 : iPt2;
				pEntry->m_Index = (WORD)nEdges;
				pEntry->m_pNext = edgeHash[pEntry->m_iPt1];
				edgeHash[pEntry->m_iPt1] = pEntry;

				pPolyEdges[i] = (WORD)nEdges;
				nEdges++;
			}
		}

		iPoly++;
	}

	for(i=0; i < edgeHash; i++)
	{
		pEntry = edgeHash[i];
		while(pEntry)
		{
			pNext = pEntry;
			pEntry = pEntry->m_pNext;
			delete pNext;
		}
	}

	return nEdges;
}


// 0x0042a020
WORD CPreWorld::FindEdge(CMoArray<EdgeHashEntry*> &edgeHash, DWORD iPt1, DWORD iPt2)
{
	EdgeHashEntry *pEntry;
	DWORD iMin, iMax;

	iMin = iPt1 < iPt2 ? iPt1 : iPt2;
	iMax = iPt1 > iPt2 ? iPt1 : iPt2;

	for(pEntry=edgeHash[iMin]; pEntry; pEntry=pEntry->m_pNext)
	{
		if(pEntry->m_iPt2 == iMax)
			return pEntry->m_Index;
	}

	return 0xFFFF;
}


// talon: 0x0042a070 (nothing calls it).
PreSurfaceUser* CPreWorld::FindSurfaceUser(const char *pName)
{
	GPOS pos;
	PreSurfaceUser *pUser;

	for(pos=m_SurfaceUsers; pos; )
	{
		pUser = m_SurfaceUsers.GetNext(pos);
		if(strcmp(pUser->m_pName, pName) == 0)
			return pUser;
	}

	return NULL;
}


// 0x0042a430
// talon: the 1998 code: the texture origin goes onto the plane along
// talon: P x Q, P and Q go onto the plane, Q becomes perpendicular to P,
// talon: and the inverse vectors are P and Q over their squared lengths.
// talon: 2001 (SetupSurface, SetupSurfaceLMVectors) is other code.
void CPreWorld::SetupSurfaceTextureVectors()
{
	GPOS pos;
	CPreSurface *pSurface;
	CPrePlane *pPlane;
	PVector vNormal, newP, newQ;
	PReal t;


	for(pos=m_Surfaces; pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);

		// Move the texture origin onto the plane.
		vNormal = pSurface->P.Cross(pSurface->Q);
		pPlane = pSurface->m_pPlane;
		t = (pPlane->m_Dist - pPlane->m_Normal.Dot(pSurface->m_TextureO)) / pPlane->m_Normal.Dot(vNormal);
		pSurface->m_TextureO = pSurface->m_TextureO + (vNormal * t);

		// P and Q onto the plane, Q perpendicular to P.
		ProjectTextureVectors(pSurface, &newP, &newQ);
		pSurface->P = newP;
		pSurface->Q = newQ;
		pSurface->Q = pSurface->Q + (pSurface->P * (-pSurface->P.Dot(pSurface->Q) / pSurface->P.Dot(pSurface->P)));

		// The inverses.
		pSurface->InverseP = pSurface->P;
		pSurface->InverseQ = pSurface->Q;
		pSurface->InverseP.Norm();
		pSurface->InverseQ.Norm();
		pSurface->InverseP *= ((PReal)1.0 / pSurface->P.Mag());
		pSurface->InverseQ *= ((PReal)1.0 / pSurface->Q.Mag());
	}
}


// 0x0042a2d0
void CPreWorld::SetPolyIndices()
{
	DWORD i;
	GPOS pos;

	i = 0;
	for(pos=m_Polies; pos; )
	{
		m_Polies.GetNext(pos)->m_Index = (WORD)i;
		++i;
	}
}


// 0x0042a310
void CPreWorld::SetLeafIndices()
{
	DWORD i;

	for(i=0; i < m_Leaves.GetSize(); i++)
		m_Leaves[i]->m_Index = (WORD)i;
}


// 0x0042a340
void CPreWorld::GetTextureNames( CMoArray<const char*> &texNames )
{
	DWORD			i;
	BOOL			bFound;
	GPOS			pos;
	CPreSurface		*pSurf;


	// Make the list of texture names.
	texNames.SetSize(0);
	for( pos=m_Surfaces.GetHeadPosition(); pos; )
	{
		pSurf = m_Surfaces.GetNext( pos );

		bFound = FALSE;
		for( i=0; i < texNames; i++ )
		{
			if( texNames[i] == pSurf->m_pTextureName )
			{
				bFound = TRUE;
				break;
			}
		}

		if( !bFound )
			texNames.Append( pSurf->m_pTextureName );
	}
}


// 0x0042a3e0
WORD CPreWorld::FindTextureName( const char *pName, CMoArray<const char*> &texNames )
{
	if( !pName )
		return (WORD)-1;

	for( DWORD i=0; i < texNames; i++ )
		if( texNames[i] == pName )
			return (WORD)i;

	return (WORD)-1;
}


// 0x0042af80
int CPreWorld::GetTreeDepth()
{
	g_pRecursionWorld = this;
	g_MaxRecursionDepth = 0;
	RecurseAndGetTreeDepth(m_RootNode, 1);
	return g_MaxRecursionDepth;
}


// 0x0042c010
DWORD CPreWorld::NumDetailNodes()
{
	DWORD num=0;
	GPOS pos;

	for(pos=m_Nodes; pos; )
	{
		if(m_Nodes.GetNext(pos)->m_pPoly->GetSurface()->IsDetail())
			++num;
	}

	return num;
}


// 0x0042c070
DWORD CPreWorld::NumNodes()
{
	return m_Nodes.GetSize();
}


// 0x0042c080
DWORD CPreWorld::NumPolyVerts()
{
	DWORD num=0;
	GPOS pos;

	for(pos=m_Polies; pos; )
		num += m_Polies.GetNext(pos)->NumVerts();

	return num;
}


// 0x0042c0d0
// talon: the image tests pos at the top of each pass (0x0042c105 jumps
// talon: back to 0x0042c0d7). A for or while loop on pos gives a test at the
// talon: bottom (as NumPolyVerts has); only the loop with a break gives the
// talon: image's code.
DWORD CPreWorld::NumLightMapNodes()
{
	DWORD num=0;
	GPOS pos;
	CPrePoly *pPoly;

	pos = m_Polies.GetHeadPosition();
	for(;;)
	{
		if(!pos)
			break;
		pPoly = m_Polies.GetNext(pos);
		num += pPoly->m_IndexList[0].m_Indices.GetSize();
	}

	return num;
}


// 0x0042c120
DWORD CPreWorld::CalcVisListMemory()
{
	DWORD i, j, size;

	size = 0;
	for(i=0; i < m_Leaves; i++)
	{
		for(j=0; j < m_Leaves[i]->m_LeafLists.m_Lists; j++)
			size += m_Leaves[i]->m_LeafLists.m_Lists[j]->m_Data.GetSize();
	}

	return size;
}


// 0x0042c160
DWORD CPreWorld::CalcVisListCount()
{
	DWORD i, count;

	count = 0;
	for(i=0; i < m_Leaves; i++)
		count += m_Leaves[i]->m_LeafLists.m_Lists.GetSize();

	return count;
}


// 0x0042c190
DWORD CPreWorld::NumVisibleLeaves()
{
	DWORD i, count;

	count = 0;
	for(i=0; i < m_Leaves; i++)
	{
		if(m_Leaves[i]->m_Flags & 1)
			++count;
	}

	return count;
}


// 0x0042c1c0
DWORD CPreWorld::NumLeafPolies()
{
	DWORD i, count;

	count = 0;
	for(i=0; i < m_Leaves; i++)
		count += m_Leaves[i]->m_Polies.GetSize();

	return count;
}


// 0x0042b840
void CPreWorld::TermLeaves()
{
	GPOS pos;

	DeleteAndClearArray(m_Leaves);

	for(pos=m_Nodes; pos; )
		m_Nodes.GetNext(pos)->m_pLeaf = NULL;
}


// 0x0042b890: the light map of each poly is cleared. Name ours (tp-c's,
// talon: LightMapMaker calls it).
void CPreWorld::ClearPolyLightMaps()
{
	GPOS pos;
	CPrePoly *pPoly;

	// talon: a loop with a break, as in NumLightMapNodes (the test of pos
	// talon: is at the top, 0x0042b8a0).
	pos = m_Polies.GetHeadPosition();
	for(;;)
	{
		if(!pos)
			break;
		pPoly = m_Polies.GetNext(pos);

		pPoly->m_IndexList[0].m_Unknown_04 = 0;
		pPoly->m_IndexList[0].m_Unknown_00 = 0;
		pPoly->m_IndexList[0].m_Indices.SetSize(0);
	}
}


// 0x0042afc0
// talon: the 2001 code; 1998 widens 1e37 as a double and adds the
// talon: radius' 1.0 as a double. It keeps the node (the image keeps it at
// talon: 0x130(%esp), 0x0042b660) and walks the subtree with another
// talon: pointer (pCur, name ours).
// talon: near (1760 bytes against 1736): the image returns FALSE in
// talon: place after the test of pNode (0x0042b01d); ours puts that return
// talon: at the end. `!(a && b)`, a block with a store and a BOOL local
// talon: change nothing or give other code.
BOOL CPreWorld::CalcNodeBoundingBoxes_R(NODEREF pNode, PVector &vMin, PVector &vMax)
{
	PVector vChildMin, vChildMax, vPt;
	CPrePoly *pPoly;
	DWORD i;
	int nStack;
	PReal fDist;
	NODEREF pCur;

	vMin.Init((PReal)MAX_CREAL, (PReal)MAX_CREAL, (PReal)MAX_CREAL);
	vMax.Init((PReal)-MAX_CREAL, (PReal)-MAX_CREAL, (PReal)-MAX_CREAL);
	nStack = 0;

	if(pNode == NODE_IN || pNode == NODE_OUT)
		return FALSE;

	pCur = pNode;
	pPoly = pNode->m_pPoly;

	CalcNodeBoundingBoxes_R(pNode->m_Sides[0], vMin, vMax);
	if(CalcNodeBoundingBoxes_R(pNode->m_Sides[1], vChildMin, vChildMax))
	{
		if(vChildMin.x < vMin.x) vMin.x = vChildMin.x;
		if(vChildMin.y < vMin.y) vMin.y = vChildMin.y;
		if(vChildMin.z < vMin.z) vMin.z = vChildMin.z;

		if(vChildMax.x > vMax.x) vMax.x = vChildMax.x;
		if(vChildMax.y > vMax.y) vMax.y = vChildMax.y;
		if(vChildMax.z > vMax.z) vMax.z = vChildMax.z;
	}

	for(i=0; i < pPoly->NumVerts(); i++)
	{
		vPt = pPoly->Pt(i);

		if(vPt.x < vMin.x) vMin.x = vPt.x;
		if(vPt.y < vMin.y) vMin.y = vPt.y;
		if(vPt.z < vMin.z) vMin.z = vPt.z;

		if(vPt.x > vMax.x) vMax.x = vPt.x;
		if(vPt.y > vMax.y) vMax.y = vPt.y;
		if(vPt.z > vMax.z) vMax.z = vPt.z;
	}

	pNode->m_vCenter = vMin + (vMax - vMin) * 0.5;
	pNode->m_fRadius = -1.0;

	// The radius: the farthest vertex of the subtree's polies.
	for(;;)
	{
		while(pCur == NODE_IN || pCur == NODE_OUT)
		{
			if(nStack == 0)
				goto Done;

			pCur = g_NodeStack[--nStack];
		}

		pPoly = pCur->m_pPoly;
		for(i=0; i < pPoly->NumVerts(); i++)
		{
			fDist = (pPoly->Pt(i) - pNode->m_vCenter).Mag();
			if(fDist > pNode->m_fRadius)
				pNode->m_fRadius = fDist;
		}

		if(nStack >= (int)g_NodeStack.GetSize())
			g_NodeStack.Append(pCur->m_Sides[0]);
		else
			g_NodeStack[nStack] = pCur->m_Sides[0];

		nStack++;
		pCur = pCur->m_Sides[1];
	}

Done:
	pNode->m_fRadius += 1.0;
	return TRUE;
}


// 0x0042b690
void CPreWorld::CalcNodeBoundingBoxes()
{
	PVector vMin, vMax;

	CalcNodeBoundingBoxes_R(m_RootNode, vMin, vMax);
}


// 0x0042b6d0
// talon: m_Unknown_90 of each surface is the mean colour of the vertices
// talon: of its polies.
void CPreWorld::CalcSurfaceColors()
{
	GPOS pos;
	MPOS polyPos;
	CPreSurface *pSurface;
	CPrePoly *pPoly;
	CVector total;
	int count;
	DWORD i;


	BuildSurfacePolyLists(m_Surfaces, m_Polies);

	for(pos=m_Surfaces; pos; )
	{
		pSurface = m_Surfaces.GetNext(pos);

		total.Init();
		count = 0;
		for(polyPos=pSurface->m_PolyList; polyPos; )
		{
			pPoly = pSurface->m_PolyList.GetNext(polyPos);

			for(i=0; i < pPoly->NumVerts(); i++)
			{
				total += pPoly->Vert(i).m_Color;
				count++;
			}
		}

		pSurface->m_Unknown_90 = total * (1.0f / count);
	}

	TermSurfacePolyLists(m_Surfaces);
}


// 0x0042c1f0
// talon: the box of the polies of the user's surface.
void CPreWorld::GetSurfaceBoundingBox(PreSurfaceUser *pUser, PVector *pMin, PVector *pMax)
{
	GPOS pos;
	CPrePoly *pPoly;
	DWORD i;

	pMin->Init((CReal)MAX_CREAL, (CReal)MAX_CREAL, (CReal)MAX_CREAL);
	pMax->x = -pMin->x;
	pMax->y = -pMin->y;
	pMax->z = -pMin->z;

	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		if(pPoly->m_pSurface == pUser->m_pSurface)
		{
			for(i=0; i < pPoly->NumVerts(); i++)
			{
				if(pPoly->Pt(i).x < pMin->x) pMin->x = pPoly->Pt(i).x;
				if(pPoly->Pt(i).y < pMin->y) pMin->y = pPoly->Pt(i).y;
				if(pPoly->Pt(i).z < pMin->z) pMin->z = pPoly->Pt(i).z;

				if(pPoly->Pt(i).x > pMax->x) pMax->x = pPoly->Pt(i).x;
				if(pPoly->Pt(i).y > pMax->y) pMax->y = pPoly->Pt(i).y;
				if(pPoly->Pt(i).z > pMax->z) pMax->z = pPoly->Pt(i).z;
			}
		}
	}
}


// 0x0042b900
void CPreWorld::RemoveAllNodes()
{
	GDeleteAndRemoveElements(m_Nodes);
}


// 0x0042b910. Joins the polies of each surface: for each edge of a poly,
// talon: a later poly of the same surface with the same edge (its two
// talon: points in the other order) is joined to it. If the joined poly is
// talon: convex (PostJoinFixup), it takes the place of the two and the
// talon: search starts again at the surface's first poly. 1998 has no
// talon: vertex count limit and no convex threshold (2001 has both), and it
// talon: does not test JoinPolygons' return for NULL (it never is).
void CPreWorld::JoinPolies()
{
	GPOS surfacePos;
	MPOS polyPos;
	CPreSurface *pSurface;
	CPrePoly *pPoly, *pOther, *pJoined;
	DWORD i;
	WORD otherIndex1, otherIndex2;

	BuildSurfacePolyLists(m_Surfaces, m_Polies);

	for(surfacePos=m_Surfaces; surfacePos; )
	{
		pSurface = m_Surfaces.GetNext(surfacePos);

StartOver:
		for(polyPos=pSurface->m_PolyList; polyPos; )
		{
			pPoly = pSurface->m_PolyList.GetNext(polyPos);

			for(i=0; i < pPoly->NumVerts(); i++)
			{
				pOther = FindPolyWithEdge(pSurface->m_PolyList, polyPos,
					&pPoly->Pt(i), &pPoly->Pt((i+1) % pPoly->NumVerts()), otherIndex1, otherIndex2);

				if(pOther)
				{
					pJoined = JoinPolygons(pPoly, pOther, (WORD)i, otherIndex1,
						(WORD)((i+1) % pPoly->NumVerts()), otherIndex2);

					if(pJoined->PostJoinFixup())
					{
						pSurface->m_PolyList.RemoveAt(&pPoly->m_PolyListNode);
						pSurface->m_PolyList.RemoveAt(&pOther->m_PolyListNode);
						m_Polies.RemoveAt(pPoly);
						m_Polies.RemoveAt(pOther);
						DeletePoly(pPoly);
						DeletePoly(pOther);

						pSurface->m_PolyList.AddTail(pJoined, &pJoined->m_PolyListNode);
						m_Polies.AddTail(pJoined);
						goto StartOver;
					}
					else
					{
						DeletePoly(pJoined);
					}
				}
			}
		}
	}

	TermSurfacePolyLists(m_Surfaces);
}


// 0x0042bce0: the first poly from pos on with the edge pPt1-pPt2 (as
// talon: pPt2-pPt1, the other winding); pt1Index and pt2Index get the
// talon: indices of its two vertices.
CPrePoly* CPreWorld::FindPolyWithEdge(CMultiLinkList<CPrePoly*> &polies, MPOS pos,
	PVector *pPt1, PVector *pPt2, WORD &pt1Index, WORD &pt2Index)
{
	DWORD i, nextI;
	CPrePoly *pPoly;

	while(pos)
	{
		pPoly = polies.GetNext(pos);

		for(i=0; i < pPoly->NumVerts(); i++)
		{
			nextI = (i+1) % pPoly->NumVerts();

			if(pPoly->Pt(i).Equals(*pPt2, 0.0001f) && pPoly->Pt(nextI).Equals(*pPt1, 0.0001f))
			{
				pt1Index = (WORD)nextI;
				pt2Index = (WORD)i;
				return pPoly;
			}
		}
	}

	return NULL;
}


// 0x0042bdf0: a new poly of pPoly1's vertices after poly1v2 up to poly1v1,
// talon: then all of pPoly2's from poly2v1. The two are left as they are.
// talon: Only the points are copied (not the colours), with their indices.
CPrePoly* CPreWorld::JoinPolygons(CPrePoly *pPoly1, CPrePoly *pPoly2,
	WORD poly1v1, WORD poly2v1, WORD poly1v2, WORD poly2v2)
{
	CPrePoly *pNew;
	DWORD i, nNewPolyVerts, end;

	nNewPolyVerts = (pPoly1->NumVerts() + pPoly2->NumVerts()) - 2;
	pNew = CreatePoly(CPrePoly, nNewPolyVerts, FALSE);
	pNew->m_pIndices = new WORD[nNewPolyVerts];

	pNew->m_pSurface = pPoly1->m_pSurface;

	i = (poly1v2+1) % pPoly1->NumVerts();
	do
	{
		pNew->Index(pNew->NumVerts()) = pPoly1->Index(i);
		pNew->AddVert(pPoly1->Pt(i));
		i = (i+1) % pPoly1->NumVerts();
	} while(i != poly1v1);

	i = end = poly2v1;
	do
	{
		pNew->Index(pNew->NumVerts()) = pPoly2->Index(i);
		pNew->AddVert(pPoly2->Pt(i));
		i = (i+1) % pPoly2->NumVerts();
	} while(i != end);

	return pNew;
}


// 0x0042ad40
// talon: the box of the polies' points, moved by m_WorldTranslation.
void CPreWorld::GetBoundingBox(PVector *pMin, PVector *pMax)
{
	GPOS pos;
	CPrePoly *pPoly;
	PVector vec;
	DWORD i;

	pMin->Init((CReal)MAX_CREAL, (CReal)MAX_CREAL, (CReal)MAX_CREAL);
	pMax->Init((CReal)-MAX_CREAL, (CReal)-MAX_CREAL, (CReal)-MAX_CREAL);

	for(pos=m_Polies; pos; )
	{
		pPoly = m_Polies.GetNext(pos);

		for(i=0; i < pPoly->NumVerts(); i++)
		{
			vec = pPoly->Pt(i) + m_WorldTranslation;

			if(vec.x < pMin->x) pMin->x = vec.x;
			if(vec.y < pMin->y) pMin->y = vec.y;
			if(vec.z < pMin->z) pMin->z = vec.z;

			if(vec.x > pMax->x) pMax->x = vec.x;
			if(vec.y > pMax->y) pMax->y = vec.y;
			if(vec.z > pMax->z) pMax->z = vec.z;
		}
	}
}


// 0x0042ac20: the center of the bounding box. Name ours.
PVector CPreWorld::GetCenter()
{
	PVector vMin, vMax;

	GetBoundingBox(&vMin, &vMax);
	return vMin + (vMax - vMin) * 0.5;
}


// 0x0042a0f0: the plane with this normal and distance (each within
// talon: 0.01), else a new one. The 2001 name; 2001 tests for equality and
// talon: calls AddPlane, which the image has inline here.
CPrePlane* CPreWorld::FindOrAddPlane(PVector normal, PReal dist)
{
	CPrePlane *pTestPlane;
	GPOS pos;


	for( pos=m_Planes.GetHeadPosition(); pos; )
	{
		pTestPlane = m_Planes.GetNext( pos );

		if( pTestPlane->m_Normal.Equals(normal, 0.01f) &&
			DIFF(pTestPlane->m_Dist, dist) < 0.01f )
		{
			return pTestPlane;
		}
	}

	// Couldn't find it .. create a new one.
	pTestPlane = new CPrePlane;
	pTestPlane->m_Normal = normal;
	pTestPlane->m_Dist = dist;
	m_Planes.AddTail( pTestPlane );

	return pTestPlane;
}
