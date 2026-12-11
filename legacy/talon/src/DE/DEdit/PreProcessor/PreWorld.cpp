// talon: PreWorld.cpp: TProcessor.exe 0x00423f20..0x0042f000 (261 rows,
// talon: 45,280 bytes; progress/TProcessor_map.md). The name is the 2001
// talon: processor's; the 1998 asserts name PreWorld.h. The 2001 file
// talon: (src/LT2/tools/PreProcessorNOLF/PreWorld.cpp) is the guide to the
// talon: names and the statements; each function is checked against the
// talon: shipped bytes. Names that no source gives are ours: the comments
// talon: say so.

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
		pSurface->m_Unknown_90[0] = vec.x;
		pSurface->m_Unknown_90[1] = vec.y;
		pSurface->m_Unknown_90[2] = vec.z;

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


// 0x0042b900
void CPreWorld::RemoveAllNodes()
{
	GDeleteAndRemoveElements(m_Nodes);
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
