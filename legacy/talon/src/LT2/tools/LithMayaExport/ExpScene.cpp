// ExpScene.cpp -- the exporter's scene: its nodes, its animations and
// their nodes (LithMayaExport.mll, 1999).
//
// talon: written from the image: the second object, 0x100010d0..
// 0x10001930 (its g_QNext copy is 0x1001905c; progress/
// LithMayaExport_map.md). Its own functions, then the COMDATs that it
// brings in first: ExportString's destructor (0x10001430) and the
// deleting destructors after the function that needs them first, the
// CMoArray template code (SetSize, 0x10001860 and 0x100018d0) at the end.
// The names are ours.

#include "ExpScene.h"


// ------------------------------------------------------------------------
// CExpAnimNode
// ------------------------------------------------------------------------

// 0x100010d0
CExpAnimNode::CExpAnimNode()
{
	m_pNode = NULL;
	m_pParent = NULL;
	m_iNextChild = 0;
}


// 0x100011c0
CExpAnimNode::~CExpAnimNode()
{
	Term();
}


// 0x10001260
void CExpAnimNode::Term()
{
	DWORD i;

	for(i=0; i < m_Transforms.GetSize(); i++)
	{
		if(m_Transforms[i])
			delete m_Transforms[i];
	}
	m_Transforms.SetSize(0);

	for(i=0; i < m_VertFrames.GetSize(); i++)
	{
		if(m_VertFrames[i])
			delete m_VertFrames[i];
	}
	m_VertFrames.SetSize(0);

	for(i=0; i < m_Children.GetSize(); i++)
	{
		if(m_Children[i])
			delete m_Children[i];
	}
	m_Children.SetSize(0);

	m_pNode = NULL;
	m_pParent = NULL;
	m_iNextChild = 0;
}


// 0x10001340
void CExpAnimNode::ResetNextChild()
{
	DWORD i;

	m_iNextChild = 0;

	for(i=0; i < m_Children.GetSize(); i++)
		m_Children[i]->ResetNextChild();
}


// ------------------------------------------------------------------------
// CExpAnim
// ------------------------------------------------------------------------

// 0x10001370
CExpAnim::~CExpAnim()
{
	DWORD i;

	for(i=0; i < m_Keys.GetSize(); i++)
	{
		if(m_Keys[i])
			delete m_Keys[i];
	}
	m_Keys.SetSize(0);
}


// ------------------------------------------------------------------------
// CExpNode
// ------------------------------------------------------------------------

// 0x10001460
CExpNode::CExpNode()
{
	Term();
}


// 0x10001590
CExpNode::~CExpNode()
{
	Term();
}


// 0x10001640
void CExpNode::Term()
{
	DWORD i;

	m_Name.Clear();

	for(i=0; i < m_Children.GetSize(); i++)
	{
		if(m_Children[i])
			delete m_Children[i];
	}
	m_Children.SetSize(0);

	for(i=0; i < m_Tris.GetSize(); i++)
	{
		if(m_Tris[i])
			delete m_Tris[i];
	}
	m_Tris.SetSize(0);

	m_Verts.SetSize(0);
}


// ------------------------------------------------------------------------
// CExpScene
// ------------------------------------------------------------------------

// 0x100016f0
CExpScene::CExpScene()
{
	m_pRoot = &m_RootNode;
}


// 0x10001780
CExpScene::~CExpScene()
{
	Term();
}


// 0x100017f0
void CExpScene::Term()
{
	DWORD i;

	for(i=0; i < m_Anims.GetSize(); i++)
	{
		if(m_Anims[i])
			delete m_Anims[i];
	}
	m_Anims.SetSize(0);

	m_RootNode.Term();

	if(m_pRoot && m_pRoot != &m_RootNode)
	{
		delete m_pRoot;
		m_pRoot = NULL;
	}
}
