// talon: LeakFile.cpp: TProcessor.exe 0x00418730..0x004191e0 (14 rows, 2,736
// talon: bytes; progress/TProcessor_map.md). The name is the 2001
// talon: processor's (src/LT2/tools/PreProcessor/LeakFile.cpp, also ours
// talon: there). FindLeakPath (0x00418730) and MakeLeakFile (0x004189d0),
// talon: then the COMDATs of CMoArray<LeakVertex>: Init (0x00418d80), CopyArray
// talon: (0x00418db0), Insert (0x00418ed0), SetSize (0x00419100),
// talon: _InitArray, _DeleteAndDestroyArray, _AllocateTArray
// talon: (0x00419170..0x004191c0). The debug Processor.exe has the same code
// talon: with its asserts (dbg 0x0041c9b0, 0x0041ccc0).

#include <stdio.h>
#include "PreWorld.h"
#include "PreLeaf.h"
#include "LeafPortals.h"
#include "Processing.h"
#include "EditObjects.h"
#include "basetypes_de.h"
#include "LeakFile.h"


// talon: in the pregeometry code (0x004215b0, 0x004216f0). The names and
// talon: the arguments are the 2001 PreGeometry.h's.
CPreLeaf* FindObjectLeaf(CPreWorld *pWorld, const char *pClassName, CBaseEditObj **ppObj=NULL);
CPreLeaf* FindInsideLeaf(CPreWorld *pWorld, CBaseEditObj **ppObj);


// talon: The point type of the leak path (name ours). The shipped
// talon: CMoArray<T>::Insert of this object (0x00418ed0, and its debug twin
// talon: dbg 0x0041d3d0) copies the six dwords of each element straight,
// talon: as the compiler's operator= of a class derived from PVector does.
// talon: PreWorld's copy for PVertex (0x0042c5d0), whose operator= is
// talon: PreprocessorBase.h's, copies each element through a temporary.
class LeakVertex : public PVector
{
};


// talon: CPreLeaf::m_Flags (+0x30): the leak search marks each leaf that
// talon: it visits (0x0041877c). The name is the 2001 one.
#define LEAFF_VISITED	(1<<1)


// Looks for a way through the portals from pLeaf to pTarget. path holds
// the portal centers on the way to pLeaf, and gets the ones on to pTarget.
static BOOL FindLeakPath(CPreLeaf *pLeaf, CPreLeaf *pTarget, CMoArray<LeakVertex> &path)
{
	CMoArray<LeakVertex> testPath;
	CPrePortal *pPortal;
	DWORD i;

	if(pLeaf->m_Flags & LEAFF_VISITED)
		return FALSE;

	pLeaf->m_Flags |= LEAFF_VISITED;
	if(pLeaf == pTarget)
		return TRUE;

	for(i=0; i < pLeaf->m_Portals; i++)
	{
		pPortal = pLeaf->m_Portals[i];

		if(pPortal->m_pPartner && pPortal->m_pPartner->m_pLeaf)
		{
			LeakVertex vCenter;
			(PVector&)vCenter = pPortal->m_BasePoly.GetCenter();
			testPath.CopyArray(path);
			testPath.Append(vCenter);

			if(FindLeakPath(pPortal->m_pPartner->m_pLeaf, pTarget, testPath))
			{
				path.CopyArray(testPath);
				return TRUE;
			}
		}
	}

	return FALSE;
}


// Writes the path from the inside of the world to its OutsideDef, as line
// segments, to pFilename.
BOOL MakeLeakFile(CPreWorld *pWorld, const char *pFilename)
{
	CMoArray<LeakVertex> path;
	CBaseEditObj *pInsideObj, *pOutsideObj;
	CPreLeaf *pInside, *pOutside;
	LeakVertex vPos;
	FILE *fp;
	DWORD i;


	DrawStatusText("Creating leak file %s", pFilename);

	pInside = FindInsideLeaf(pWorld, &pInsideObj);
	if(!pInside)
	{
		DrawStatusText("** Couldn't find an inside leaf for leak file.");
		return FALSE;
	}

	pOutside = FindObjectLeaf(pWorld, "OutsideDef", &pOutsideObj);
	if(!pOutside)
	{
		DrawStatusText("** Couldn't find an outside leaf.");
		DrawStatusText("** (Or the world is sealed correctly).");
		return FALSE;
	}

	for(i=0; i < pWorld->m_Leaves; i++)
		pWorld->m_Leaves[i]->m_Flags &= ~LEAFF_VISITED;

	if(!FindLeakPath(pInside, pOutside, path))
		DrawStatusText("** Couldn't find a path from inside to outside.");

	fp = fopen(pFilename, "wt");
	if(fp)
	{
		VEC_COPY(vPos, pInsideObj->GetPos());
		path.Insert(0, vPos);

		VEC_COPY(vPos, pOutsideObj->GetPos());
		path.Append(vPos);

		for(i=0; i < path.GetSize()-1; i++)
		{
			fprintf(fp, "%f %f %f %f %f %f\n", VEC_EXPAND(path[i]), VEC_EXPAND(path[i+1]));
		}

		fclose(fp);
		return TRUE;
	}
	else
	{
		DrawStatusText("** Unable to open leak file %s.", pFilename);
		return FALSE;
	}
}
