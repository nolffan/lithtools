//------------------------------------------------------------------
//
//	FILE	  : EditRegion.cpp
//
//	PURPOSE	  : Implements the CEditRegion class.
//
//	CREATED	  : October 5 1996
//
//------------------------------------------------------------------

// talon: TProcessor.exe 0x00411ed0..0x00415210 (progress/TProcessor_map.md),
// talon: written from the image. The 2001 EditRegion.cpp
// talon: (src/LT2/tools/sharedNOLF/world) and the Build 69 DEdit one
// talon: (src/LT2/tools/DEdit/World) give the names and most of the
// talon: statements; the 1998 file has more of DEdit's functions than the
// talon: 2001 processor's (the .map export, the geometry clean-up, the
// talon: selection), and the debug Processor.exe of os_ltdev has the same
// talon: code (its EditRegion.cpp is Intel C/C++ code too: dbg 0x00415650
// talon: is 0x00411ed0, dbg 0x00415980 is the constructor).
// talon:
// talon: The 1998 .ed file (LoadFile 0x00412600, SaveFile 0x004129a0):
// talon:
// talon:   DWORD  version (1245)
// talon:   BYTE   compressed (the rest goes through a CCompressedIO)
// talon:   DWORD  brushes, then each brush (CEditBrush::LoadTBW / SaveTBW)
// talon:   the node tree from the root (RecurseAndLoadNode / RecurseAndSaveNode)
// talon:
// talon: The image's order: RecurseAndFindNodeByID (0x00411ed0), then the
// talon: COMDATs g_GenerateNormal<CEditPoly> (0x00411f50) and
// talon: CGLinkedList<CWorldNode*>::InsertBefore and InsertAfter (0x004120f0,
// talon: 0x00412170), the members in this file's order, then the other
// talon: COMDATs (0x00414cf0..0x00415210: the CMoArray<CWorldNode*> members,
// talon: CMoArray<CBaseEditObj*>::Init and _InitArray, the CLinkedList
// talon: members, CMemoryIO's destructor).

#include "EditPoly.h"		// talon: first: DVector.h brings <windows.h>
#include "EditRegion.h"
#include "node_ops.h"
#include "compressedio.h"
#include "memoryio.h"
#include "helpers.h"
#include "..\..\common\GeomRoutines.h"
#include <stdio.h>
#include <stdarg.h>


// talon: the version LoadFile wants (.data 0x00455188) and the one SaveFile
// talon: writes (0x0045518c), both 1245. The names are ours. The two DWORDs
// talon: before them (0x00455180, 0x00455184, both 45) have no reference in
// talon: the code; which object has them is not known, so they are not here.
DWORD g_EDLoadVersion = 1245;
DWORD g_EDSaveVersion = 1245;


// ------------------------------------------------------------------ //
// CEditRegion.
// ------------------------------------------------------------------ //

// 0x004121d0.
CEditRegion::CEditRegion()
{
	m_pStringHolder = NULL;
	m_pInfoString = "CWorld";

	m_Selections.SetCacheSize( 50 );

	m_vMarker.Init( 0.0f, 0.0f, 0.0f );
	m_PathNodes.SetCacheSize( 50 );
}


// 0x004123e0.
CEditRegion::~CEditRegion()
{
	Term();
}


// 0x004125c0.
void CEditRegion::Term()
{
	ClearSelections();
	m_RootNode.Term();

	// Must SetSize() on these because just deleting them won't remove them from the list.
	m_Brushes.RemoveAll();
	m_Objects.SetSize(0);
}


// 0x00412600. The status is REGIONLOAD_INVALIDFILEVERSION for a wrong
// version (which goes to *pVersion), REGIONLOAD_INVALIDFILE for a bad file
// (m_LoadErrorCode says where: 1 a brush, 2 an exception, 3..6 the nodes),
// REGIONLOAD_OK otherwise.
RegionLoadStatus CEditRegion::LoadFile( CAbstractIO &InFile, DWORD *pVersion )
{
	CCompressedIO	compressedIO;
	CAbstractIO		*pFile;
	DWORD			version, nBrushes, i;
	BYTE			bCompressed;
	CEditBrush		*pBrush;

	Term();

	InFile.EnableExceptions(TRUE);
	compressedIO.EnableExceptions(TRUE);
	m_LoadErrorCode = -1;

	LithTry
	{
		pFile = &InFile;

		InFile >> version;
		if( version != g_EDLoadVersion )
		{
			if( pVersion )
				*pVersion = version;

			m_LoadErrorCode = 0;
			return REGIONLOAD_INVALIDFILEVERSION;
		}

		InFile >> bCompressed;
		if( bCompressed )
		{
			compressedIO.InitRead(&InFile);
			pFile = &compressedIO;
		}

		// The brushes.
		*pFile >> nBrushes;
		m_QuickBrushIndexer.SetSize(nBrushes);

		for( i=0; i < nBrushes; i++ )
		{
			pBrush = new CEditBrush;
			m_QuickBrushIndexer[i] = pBrush;
			m_Brushes.AddTail(pBrush);

			if( !pBrush->LoadTBW(*pFile, m_pStringHolder, version) )
			{
				m_LoadErrorCode = 1;
				return REGIONLOAD_INVALIDFILE;
			}
		}

		m_pInfoString = "";

		// The nodes.
		if( !RecurseAndLoadNode(*pFile, &m_RootNode) )
		{
			Term();
			return REGIONLOAD_INVALIDFILE;
		}

		UpdatePolyTriangles();
	}
	LithCatch( CLithException &x )
	{
		// talon: the catch reads and writes the exception's byte
		// talon: (0x00412937): x is assigned to itself (a use of x, as
		// talon: against "unreferenced local variable").
		x = x;

		Term();
		m_LoadErrorCode = 2;
		return REGIONLOAD_INVALIDFILE;
	}

	m_QuickBrushIndexer.Term();
	return REGIONLOAD_OK;
}


// 0x004129a0. Compressed, the body is written to memory first and
// compressed after the header.
void CEditRegion::SaveFile( CAbstractIO &OutFile, BOOL bCompress )
{
	DWORD			version = g_EDSaveVersion;
	CMemoryIO		memFile;
	CCompressedIO	compressedIO;
	CAbstractIO		*pFile;
	LPOS			pos;
	DWORD			i;

	memFile.EnableExceptions(TRUE);

	if( bCompress )
	{
		pFile = &memFile;
		memFile.SetCacheSize(65000);
	}
	else
	{
		pFile = &OutFile;
		OutFile << version;
		OutFile << (BYTE)bCompress;
	}

	// Give the brushes indices.
	i=0;
	for( pos=m_Brushes; pos; )
		m_Brushes.GetNext(pos)->m_Unknown_c4 = i++;

	*pFile << m_Brushes.GetSize();
	for( pos=m_Brushes; pos; )
		m_Brushes.GetNext(pos)->SaveTBW(*pFile, FALSE);

	RecurseAndSaveNode(*pFile, &m_RootNode);

	if( bCompress )
	{
		OutFile << version;
		OutFile << (BYTE)bCompress;

		memFile.SeekTo(0);
		compressedIO.WriteStream(&memFile, &OutFile, 50000, memFile.GetLen());
	}
}


// 0x00412c90: the children first, then the node's own data.
BOOL CEditRegion::RecurseAndLoadNode( CAbstractIO &InFile, CWorldNode *pNode )
{
	WORD		nChildren, i;
	DWORD		type, index, dummy;
	CWorldNode	*pChild;

	InFile >> nChildren;
	for( i=0; i < nChildren; i++ )
	{
		InFile >> type;

		if( type == Node_Brush )
		{
			InFile >> index;
			if( index >= m_Brushes.GetSize() )
			{
				m_LoadErrorCode = 3;
				return FALSE;
			}

			pChild = m_QuickBrushIndexer[index];
		}
		else if( type == Node_Object )
		{
			pChild = new CBaseEditObj;
			m_Objects.Append((CBaseEditObj*)pChild);
		}
		else if( type == Node_Null )
		{
			pChild = new CWorldNode;
		}
		else
		{
			m_LoadErrorCode = 4;
			return FALSE;
		}

		pNode->m_Children.AddTail( pChild );
		pChild->SetParent( pNode );

		if( !RecurseAndLoadNode(InFile, pChild) )
			return FALSE;
	}

	if( !LoadNodeProperties(InFile, pNode) )
	{
		m_LoadErrorCode = 5;
		return FALSE;
	}

	// The unique ID (not kept).
	InFile >> dummy;
	InFile >> pNode->m_Flags;

	if( !InFile.ReadString(pNode->m_Label, CWorldNode::MAX_LABEL) )
	{
		m_LoadErrorCode = 6;
		return FALSE;
	}

	if( pNode->m_Flags & NODEFLAG_SELECTED )
		SelectNode( pNode );

	if( pNode->m_Flags & NODEFLAG_PATH )
		m_PathNodes.Append( pNode );

	return TRUE;
}


// 0x00413020.
void CEditRegion::RecurseAndSaveNode( CAbstractIO &OutFile, CWorldNode *pNode )
{
	GPOS		pos;
	CWorldNode	*pChild;

	OutFile << (WORD)pNode->m_Children.GetSize();
	for( pos=pNode->m_Children; pos; )
	{
		pChild = pNode->m_Children.GetNext(pos);

		// talon: the type through a local (0x0041312a loads it before the
		// talon: stream's address is stored for the inline operator<<), as
		// talon: in the 2001 file.
		DWORD type = pChild->m_Type;
		OutFile << type;
		if( pChild->m_Type == Node_Brush )
			OutFile << pChild->AsBrush()->m_Unknown_c4;

		RecurseAndSaveNode(OutFile, pChild);
	}

	SaveNodeProperties(OutFile, pNode);

	DWORD id = pNode->m_UniqueID;
	OutFile << id;
	OutFile << pNode->m_Flags;
	OutFile.WriteString(pNode->m_Label);
}


// 0x004131b0: a line of a Quake .map file.
void CEditRegion::MapPrintf( CAbstractIO &file, const char *pFormat, ... )
{
	char str[1000];
	va_list marker;

	va_start(marker, pFormat);
	vsprintf(str, pFormat, marker);
	va_end(marker);

	file.Write(str, strlen(str));
}


// 0x00413210: the world as a Quake .map file: each brush's polies as
// planes through their first three points (y and z swapped) with the
// texture's name, then a player start for each StartPoint and a light for
// each object with an m_Radius.
// talon: near (2592 bytes, the image's 2560): Intel C/C++ puts the
// talon: "\"light\"" line (0x00413807..0x00413869) after the loop and keeps
// talon: its format string in a stack slot; the image has it in line. The
// talon: other statements are the same. Not found yet: the source form of
// talon: that if.
void CEditRegion::ExportMapFile( CAbstractIO &file )
{
	LPOS			pos;
	DWORD			i;
	CEditBrush		*pBrush;
	CEditPoly		*pPoly;
	CBaseEditObj	*pObj;
	CRealProp		*pRadius;
	char			szTexName[256], szExt[256];

	MapPrintf(file, "{\n");
	MapPrintf(file, "\"classname\" \"worldspawn\"\n");
	MapPrintf(file, "\"wad\" \"medieval.wad\"\n");

	for( pos=m_Brushes; pos; )
	{
		pBrush = m_Brushes.GetNext(pos);

		MapPrintf(file, "{\n");

		for( i=0; i < pBrush->m_Polies; i++ )
		{
			pPoly = pBrush->m_Polies[i];

			CHelpers::ExtractFileNameAndExtension(pPoly->m_pTextureName, szTexName, szExt);
			strupr(szTexName);

			MapPrintf(file, "( %d %d %d )  ( %d %d %d )  ( %d %d %d )  %s 0 0 0 1.0 1.0\n",
				(int)pPoly->Pt(0).x, (int)pPoly->Pt(0).z, (int)pPoly->Pt(0).y,
				(int)pPoly->Pt(1).x, (int)pPoly->Pt(1).z, (int)pPoly->Pt(1).y,
				(int)pPoly->Pt(2).x, (int)pPoly->Pt(2).z, (int)pPoly->Pt(2).y,
				szTexName);
		}

		MapPrintf(file, "}\n");
	}

	MapPrintf(file, "}\n");

	for( DWORD nObj=0; nObj < m_Objects; nObj++ )
	{
		pObj = m_Objects[nObj];

		if( strcmp(pObj->m_TypeName, "StartPoint") == 0 )
		{
			MapPrintf(file, "{\n");
			MapPrintf(file, "\"classname\" \"info_player_start\"\n");
			MapPrintf(file, "\"origin\" \"%d %d %d\"\n", (int)pObj->GetPos().x, (int)pObj->GetPos().z, (int)pObj->GetPos().y);
			MapPrintf(file, "}\n");
		}
		else if( pObj->m_PropList.GetProp("m_Radius") )
		{
			MapPrintf(file, "{\n");
			MapPrintf(file, "\"classname\" \"light\"\n");

			if( pRadius = (CRealProp*)pObj->m_PropList.GetProp("m_Radius") )
				MapPrintf(file, "\"light\" \"%d\"\n", (int)pRadius->m_Value);

			MapPrintf(file, "\"style\" \"0\"\n");
			MapPrintf(file, "\"origin\" \"%d %d %d\"\n", (int)pObj->GetPos().x, (int)pObj->GetPos().z, (int)pObj->GetPos().y);
			MapPrintf(file, "}\n");
		}
	}
}


// 0x00413c10.
DWORD CEditRegion::RenameTexture( const char *pSrcTextureName, const char *pDestTextureName )
{
	LPOS		pos;
	CEditBrush	*pBrush;
	CEditPoly	*pPoly;
	DWORD		i, nRenamed;

	nRenamed = 0;
	for( pos=m_Brushes; pos; )
	{
		pBrush = m_Brushes.GetNext(pos);

		for( i=0; i < pBrush->m_Polies; i++ )
		{
			pPoly = pBrush->m_Polies[i];

			if( pPoly->m_pTextureName && CHelpers::UpperStrcmp(pPoly->m_pTextureName, pSrcTextureName) )
			{
				++nRenamed;
				pPoly->m_pTextureName = m_pStringHolder->AddString(pDestTextureName, TRUE);
			}
		}
	}

	return nRenamed;
}


// 0x00413ce0.
CWorldNode* CEditRegion::CheckNodes( CWorldNode *pRoot )
{
	GPOS		pos;
	int			nChildrenIterated;
	CWorldNode	*pNode;
	CBaseProp	*pProp;
	DWORD		i;

	if( !pRoot )
	{
		// This is just a little test to make sure the brushes point to valid data.
		DMatrix		transform;
		LPOS		lPos;
		CEditBrush	*pBrush;
		DWORD		k;

		Mat_Identity( &transform );
		for( lPos=m_Brushes; lPos; )
		{
			pBrush = m_Brushes.GetNext(lPos);

			for( k=0; k < pBrush->m_Points; k++ )
			{
				CEditVert	&vert = pBrush->m_Points[k];

				MatVMul_H( &CTODVEC(vert.m_Transformed), &transform, &CTODVEC(vert) );
			}
		}

		pRoot = GetRootNode();
	}

	// Check the props.
	for( i=0; i < pRoot->m_PropList.m_Props; i++ )
	{
		pProp = pRoot->m_PropList.m_Props[i];

		if( pProp->m_Type < 0 || pProp->m_Type >= NUM_PROPERTYTYPES )
			return pRoot;
	}

	nChildrenIterated = 0;
	for( pos=pRoot->m_Children; pos; )
	{
		pNode = CheckNodes( pRoot->m_Children.GetNext(pos) );
		if( pNode )
			return pNode;

		++nChildrenIterated;
	}

	if( nChildrenIterated == (int)pRoot->m_Children.GetSize() )
		return NULL;
	else
		return pRoot;
}


// 0x00413f40.
DWORD CEditRegion::GetTotalNumPolies()
{
	DWORD ret=0;
	LPOS pos;

	for( pos=m_Brushes; pos; )
		ret += m_Brushes.GetNext(pos)->m_Polies.GetSize();

	return ret;
}


// 0x00413f70.
DWORD CEditRegion::GetTotalNumPoints()
{
	DWORD ret=0;
	LPOS pos;

	for( pos=m_Brushes; pos; )
		ret += m_Brushes.GetNext(pos)->m_Points.GetSize();

	return ret;
}


// 0x00413fa0.
DWORD CEditRegion::NumBrushSelections()
{
	DWORD	i;
	DWORD	num=0;

	for( i=0; i < m_Selections; i++ )
		if( m_Selections[i]->GetType() == Node_Brush )
			++num;

	return num;
}


// 0x00413fd0.
void CEditRegion::CleanupGeometry( CLinkedList<CEditBrush*> *pBrushes )
{
	RemoveCollinearVertices(pBrushes);
	RemoveDuplicatePoints(pBrushes);
	UpdatePlanes(pBrushes);
}


// 0x00414010.
void CEditRegion::RemoveCollinearVertices( CLinkedList<CEditBrush*> *pBrushes )
{
	DWORD		k;
	CEditBrush	*pBrush;
	CEditPoly	*pPoly;
	LPOS		pos;

	if( !pBrushes )
		pBrushes = &m_Brushes;

	for( pos=pBrushes->GetHeadPosition(); pos; )
	{
		pBrush = pBrushes->GetNext(pos);

		for( k=0; k < pBrush->m_Polies; k++ )
		{
			pPoly = pBrush->m_Polies[k];

			// Remove the vertices.
			pPoly->RemoveCollinearVertices();

			// Remove it if it went bad.
			if( pPoly->NumVerts() < 3 )
			{
				delete pPoly;
				pBrush->m_Polies.Remove( k );
				break;
			}
		}
	}
}


// 0x004140e0.
void CEditRegion::RemoveDuplicatePoints( CLinkedList<CEditBrush*> *pBrushes )
{
	int			k, i;
	CEditBrush	*pBrush;
	CEditPoly	*pPoly;
	LPOS		pos;
	bool		bRemovedPoints;
	float		dist;
	CVector		vDiff;

	if( !pBrushes )
		pBrushes = &m_Brushes;

	for( pos=pBrushes->GetHeadPosition(); pos; )
	{
		pBrush = pBrushes->GetNext(pos);
		bRemovedPoints = false;

		for( k=0; k < (int)pBrush->m_Polies.GetSize(); k++ )
		{
			pPoly = pBrush->m_Polies[k];

			for( i=0; i < pPoly->NumVerts(); i++ )
			{
				vDiff = pPoly->Pt(i) - pPoly->NextPt(i);
				dist = vDiff.Mag();

				if( pPoly->Normal().Mag() < 0.4f )
				{
					g_GenerateNormal( pPoly );

					CVector edge1 = pPoly->Pt(1) - pPoly->Pt(0);
					CVector edge2 = pPoly->Pt(2) - pPoly->Pt(0);

					pPoly->Normal() = (pPoly->Pt(1) - pPoly->Pt(0)).Cross(pPoly->Pt(2) - pPoly->Pt(0));
				}

				if( dist < 0.001f )
				{
					bRemovedPoints = true;
					pPoly->m_Indices.Remove( i );
					--i;
				}
			}

			if( pPoly->NumVerts() < 3 )
			{
				delete pPoly;
				pBrush->m_Polies.Remove( k );
				--k;
			}
			else
			{
				pPoly->UpdateTriangles();
			}
		}

		if( bRemovedPoints )
			pBrush->RemoveUnusedVerts();
	}
}


// 0x00414570.
void CEditRegion::UpdatePlanes( CLinkedList<CEditBrush*> *pBrushes )
{
	LPOS		pos;
	CEditBrush	*pBrush;
	DWORD		i;

	if( !pBrushes )
		pBrushes = &m_Brushes;

	for( pos=pBrushes->GetHeadPosition(); pos; )
	{
		pBrush = pBrushes->GetNext(pos);

		for( i=0; i < pBrush->m_Polies; i++ )
			pBrush->m_Polies[i]->UpdatePlane();
	}
}


// 0x004145e0.
void CEditRegion::CopyRegion( CEditRegion *pOther )
{
	LPOS		pos;
	CEditBrush	*pBrush, *pNewBrush;

	m_pStringHolder = pOther->m_pStringHolder;
	m_pInfoString = pOther->m_pInfoString;

	for( pos=pOther->m_Brushes; pos; )
	{
		pBrush = pOther->m_Brushes.GetNext(pos);

		pNewBrush = new CEditBrush;
		m_Brushes.AddTail(pNewBrush);
		pNewBrush->CopyEditBrush(pBrush);
	}
}


// 0x004146a0.
void CEditRegion::RemoveUnusedBrushes()
{
	LPOS pos;
	CEditBrush *pBrush;

	for( pos=m_Brushes; pos; )
	{
		pBrush = m_Brushes.GetNext(pos);

		if( pBrush->m_Polies == 0 )
			no_DestroyNode(this, pBrush, FALSE);
	}
}


// 0x00414700: remakes every poly's triangles (LoadFile's last step).
void CEditRegion::UpdatePolyTriangles()
{
	LPOS pos;
	CEditBrush *pBrush;
	DWORD i;

	for( pos=m_Brushes; pos; )
	{
		pBrush = m_Brushes.GetNext(pos);

		for( i=0; i < pBrush->m_Polies; i++ )
			pBrush->m_Polies[i]->UpdateTriangles();
	}
}


// 0x00414770.
void CEditRegion::UpdateBoundingInfo()
{
	LPOS pos;

	for( pos=m_Brushes; pos; )
		m_Brushes.GetNext(pos)->UpdateBoundingInfo();
}


// 0x004147c0.
void CEditRegion::GetBoxIntersectBrushes( CEditBrush *pTestBrush, CMoArray<CEditBrush*> &intersects )
{
	LPOS pos;
	CEditBrush *pBrush;

	intersects.Term();
	intersects.SetCacheSize( 100 );

	for( pos=m_Brushes; pos; )
	{
		pBrush = m_Brushes.GetNext(pos);

		if( pBrush != pTestBrush )
		{
			if( pBrush->m_BoundingBox.Intersects(pTestBrush->m_BoundingBox) )
				intersects.Append(pBrush);
		}
	}
}


// 0x00414910.
CBaseEditObj* CEditRegion::GetFirstSelectedObject()
{
	DWORD i;

	for( i=0; i < m_Selections; i++ )
	{
		if( m_Selections[i]->GetType() == Node_Object )
			return (CBaseEditObj*)m_Selections[i];
	}

	return NULL;
}


// 0x00414940.
void CEditRegion::DoSelectionOperation( CWorldNode *pNode, BOOL bMultiSelect, BOOL bDoSubtree )
{
	if( pNode->m_Flags & NODEFLAG_SELECTED )
	{
		if( bDoSubtree )
			RecurseAndUnselect( pNode );
		else
			UnselectNode( pNode );
	}
	else
	{
		// Select everything.
		if( !bMultiSelect )
			ClearSelections();

		if( bDoSubtree )
			RecurseAndSelect( pNode );
		else
			SelectNode( pNode );
	}
}


// 0x004149d0.
void CEditRegion::RecurseAndSelect( CWorldNode *pNode )
{
	GPOS pos;

	SelectNode( pNode );

	for( pos=pNode->m_Children; pos; )
		RecurseAndSelect( pNode->m_Children.GetNext(pos) );
}


// 0x00414a30.
void CEditRegion::RecurseAndUnselect( CWorldNode *pNode )
{
	GPOS pos;

	UnselectNode( pNode );

	for( pos=pNode->m_Children; pos; )
		RecurseAndUnselect( pNode->m_Children.GetNext(pos) );
}


// 0x00414a90.
void CEditRegion::SelectNode( CWorldNode *pNode )
{
	if( m_Selections.FindElement(pNode) == BAD_INDEX )
	{
		pNode->m_Flags |= NODEFLAG_SELECTED;
		m_Selections.Append( pNode );
	}
}


// 0x00414ae0.
void CEditRegion::UnselectNode( CWorldNode *pNode )
{
	DWORD	index;

	index = m_Selections.FindElement( pNode );
	if( index != BAD_INDEX )
	{
		pNode->m_Flags &= ~NODEFLAG_SELECTED;
		m_Selections.Remove( index );
	}
}


// 0x00414b30.
CWorldNode* CEditRegion::AddNullNode()
{
	CWorldNode *pNode;

	pNode = new CWorldNode;
	pNode->SetParent( &m_RootNode );
	m_RootNode.m_Children.AddTail( pNode );

	return pNode;
}


// 0x00414c00.
void CEditRegion::AddNodeToRoot( CWorldNode *pNode )
{
	no_AttachNode(this, pNode, &m_RootNode);
}


// 0x00414c20.
void CEditRegion::AttachNode( CWorldNode *pChild, CWorldNode *pParent )
{
	no_AttachNode(this, pChild, pParent);
}


// 0x00414c50.
void CEditRegion::DetachNode( CWorldNode *pNode, BOOL bAttachToRoot )
{
	no_DetachNode(this, pNode, bAttachToRoot);
}


// 0x00414c80.
void CEditRegion::ClearSelections()
{
	for( DWORD i=0; i < m_Selections; i++ )
		m_Selections[i]->m_Flags &= ~NODEFLAG_SELECTED;

	m_Selections.SetSize(0);
}


// talon: the ID that RecurseAndFindNodeByID looks for (.data 0x00459bd0).
// talon: The name is ours.
static DWORD g_FindNodeID;


// 0x00411ed0.
static CWorldNode* RecurseAndFindNodeByID( CWorldNode *pRoot )
{
	CWorldNode *pRet;
	GPOS pos;

	if( pRoot->m_UniqueID == g_FindNodeID )
		return pRoot;

	for( pos=pRoot->m_Children; pos; )
	{
		if( pRet = RecurseAndFindNodeByID(pRoot->m_Children.GetNext(pos)) )
			return pRet;
	}

	return NULL;
}


// 0x00414cd0.
CWorldNode* CEditRegion::FindNodeByID( DWORD id )
{
	g_FindNodeID = id;
	return RecurseAndFindNodeByID( GetRootNode() );
}
