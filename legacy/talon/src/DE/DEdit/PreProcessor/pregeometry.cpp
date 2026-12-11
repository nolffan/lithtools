// talon: pregeometry.cpp: TProcessor.exe 0x00421210..0x00421770 (5 rows,
// talon: 1,376 bytes; progress/TProcessor_map.md). The file name and the
// talon: function names are the 2001 processor's (pregeometry.cpp). Its
// talon: .data1 block starts at 0x0045fa78 (0.99f, 5.0, 2.0, -0.99f, 1.0f,
// talon: 1.0f, 0.0). The debug Processor.exe of os_ltdev has the same five
// talon: functions at dbg 0x00422870..0x00422f5b, after the PreBrush code;
// talon: it is Intel C/C++ code too, with the inline functions out of line.
// talon:
// talon: The 1998 file has no SnapNumberToGrid and no InsideConvex.

#include <string.h>
#include "basedefs_de.h"
#include "PreWorld.h"
#include "Node.h"
#include "PrePlane.h"
#include "EditObjects.h"


// talon: 0x00421210 (dbg 0x00422870).
void GetPerpendicularVector(PVector *pVec, PVector *pRef, PVector *pPerp)
{
	PReal	dot;
	PVector tempRef, temp;

	if(!pRef)
	{
		VEC_SET(tempRef, 0, 1, 0);
		pRef = &tempRef;
	}

	VEC_COPY(*pPerp, *pRef);

	// Are pRef and pVec the same?  If not, we can exit.
	dot = VEC_DOT(*pVec, *pPerp);
	if(dot > 0.99f || dot < -0.99f)
	{
		pPerp->x += 5.0f;
		pPerp->y += 5.0f;
		pPerp->z += 5.0f;
		VEC_NORM(*pPerp);

		dot = VEC_DOT(*pVec, *pPerp);
		if(dot > 0.99f || dot < -0.99f)
		{
			pPerp->x += 5.0f;
			pPerp->y -= 2.0f;
			pPerp->z -= 5.0f;
			VEC_NORM(*pPerp);
		}
	}

	// Make pVec and pPerp linear independent.
	// talon: with the macros: `*pPerp += *pVec * -dot` with the class's
	// talon: operators copies the product once more (32 bytes more).
	dot = -VEC_DOT(*pVec, *pPerp);
	VEC_MULSCALAR(temp, *pVec, dot);
	VEC_ADD(*pPerp, *pPerp, temp);
	VEC_NORM(*pPerp);
}


// talon: 0x00421400 (dbg 0x00422b60).
void BuildFrameOfReference(PVector *pVec, PVector *pUpRef, PVector *pRight, PVector *pUp, PVector *pForward)
{
	PVector tempRef;

	VEC_COPY(*pForward, *pVec);
	VEC_NORM(*pForward);

	// Treat the vector as the forward vector and come up with 2 other vectors.
	if(pUpRef)
	{
		VEC_COPY(tempRef, *pUpRef);
		VEC_NORM(tempRef);
		GetPerpendicularVector(pForward, &tempRef, pUp);
	}
	else
	{
		GetPerpendicularVector(pForward, NULL, pUp);
	}

	// Create the right vector.
	VEC_CROSS(*pRight, *pForward, *pUp);
}


// talon: 0x00421530 (dbg 0x00422d00). The 1998 function gives the node,
// talon: not the leaf: the last node on the way down if the point is in
// talon: front of its plane, otherwise NODE_OUT. The tree is not checked
// talon: for NULL: the 1998 IsValidNode (dbg 0x00422f60) tests NODE_IN and
// talon: NODE_OUT only, and the debug image's CPreWorld::GetNode
// talon: (dbg 0x00422fe0, an assert in preworld.h) gives the node back.
// talon: Here these are written out. The name is the 2001 one.
NODEREF LocatePointInTree(CPreWorld *pWorld, PVector &point, NODEREF iRoot)
{
	PReal		dot;
	CNode		*pRoot;
	DWORD		side;

	while(1)
	{
		pRoot = iRoot;

		dot = pRoot->m_pPlane->m_Normal.Dot(point) - pRoot->m_pPlane->m_Dist;
		side = (dot > 0.0f) ? FrontSide : BackSide;

		if(pRoot->m_Sides[side] == NODE_IN || pRoot->m_Sides[side] == NODE_OUT)
			break;

		iRoot = pRoot->m_Sides[side];
	}

	return (side == FrontSide) ? iRoot : NODE_OUT;
}


// talon: 0x004215b0 (dbg 0x00422de0). The debug image reads the class name
// talon: at +0x18 with no call, thus the source uses the member itself.
CPreLeaf* FindObjectLeaf(CPreWorld *pWorld, const char *pClassName, CBaseEditObj **ppObj)
{
	DWORD i;
	CBaseEditObj *pObj;
	PVector vPos;
	NODEREF iNode;

	for(i=0; i < pWorld->m_Objects; i++)
	{
		pObj = pWorld->m_Objects[i];
		VEC_COPY(vPos, pObj->GetPos());

		if(strcmp(pObj->m_TypeName, pClassName) == 0)
		{
			iNode = LocatePointInTree(pWorld, vPos, pWorld->m_RootNode);
			if(iNode != NODE_IN && iNode != NODE_OUT)
			{
				if(ppObj)
					*ppObj = pObj;

				return iNode->m_pLeaf;
			}
		}
	}

	return NULL;
}


// talon: 0x004216f0 (dbg 0x00422ee0).
CPreLeaf* FindInsideLeaf(CPreWorld *pWorld, CBaseEditObj **ppObj)
{
	CPreLeaf *pLeaf;

	pLeaf = FindObjectLeaf(pWorld, "GameStartPoint", ppObj);
	if(!pLeaf)
	{
		pLeaf = FindObjectLeaf(pWorld, "StartPoint", ppObj);
		if(!pLeaf)
		{
			pLeaf = FindObjectLeaf(pWorld, "Light", ppObj);
			if(!pLeaf)
			{
				pLeaf = FindObjectLeaf(pWorld, "DirLight", ppObj);
				if(!pLeaf)
					return NULL;
			}
		}
	}

	return pLeaf;
}
