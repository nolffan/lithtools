//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditObjects.cpp
//
//	PURPOSE	  : 
//
//	CREATED	  : November 28 1996
//
//
//------------------------------------------------------------------

// talon: the 2001 one, 0x40eae0..0x40f620, written from the image: the
// dummy globals, CreatePropFromCode, the binary property and object list
// load/save, CopyRegionObjects and CBaseEditObj (its vtable 0x47486c).
// Build 69's other functions (the class definitions, the LTA files) are not
// in the image. The .data order agrees: g_NameName/g_PosName/g_AnglesName
// (0x47e488..), "Rotation", "Pos", "Name", "DUMMY", the EH type descriptors
// of CMemoryException*, CLithException and CLithMemException (LithCatch in
// LoadNodeProperties), then EditPoly's "Default" (0x47e518).

// Includes....
#include "bdefs.h"
#include "processing.h"
#include "editobjects.h"
#include "editplane.h"
#include "stringholder.h"
#include "editregion.h"


// The basic properties (0x47e488, 0x47e48c, 0x47e490), and the dummies, whose
// dynamic initializers open the module: g_DummyPos (0x40eae0 -> 0x40eaf0,
// 0x484a38: CWorldNode::GetPos returns it, 0x44e8fa), g_DummyRotation
// (0x40eb10 -> 0x40eb20, 0x4848f0, which nothing in Processor reads) and
// g_DummyString (0x40eb40 -> 0x40eb50, 0x484900). CStringProp has no
// destructor: no atexit.
char		*g_NameName="Name", *g_PosName="Pos", *g_AnglesName="Rotation";
CVector		g_DummyPos(0.0f, 0.0f, 0.0f);
LTVector	g_DummyRotation(0.0f, 0.0f, 0.0f);
CStringProp	g_DummyString("DUMMY");


// CreatePropFromCode (0x40eb60): Build 69's. The new's EH states follow the
// source order (real 0, vector 1, colour 2, string 3, rotation 4, bool 5).
CBaseProp* CreatePropFromCode( int code, char *pName )
{
	CBaseProp		*pRet = NULL;

	if(code == PT_REAL || code == PT_FLAGS || code == PT_LONGINT)
		pRet = new CRealProp(pName);
	else if(code == PT_VECTOR)
		pRet = new CVectorProp(pName);
	else if(code == PT_COLOR)
		pRet = new CColorProp(pName);
	else if(code == PT_STRING)
		pRet = new CStringProp(pName);
	else if(code == PT_ROTATION)
		pRet = new CRotationProp(pName);
	else if(code == PT_BOOL)
		pRet = new CBoolProp(pName);
	else
		ASSERT(FALSE);

	if(pRet)
		pRet->m_Type = code;

	return pRet;
}


// talon: the 2000 file has the class setup functions here (both LandExport
// images: AvP2 0x100034a0..0x10003a50, NOLF 0x100034f0..0x10003aa0; called
// by LandExport.cpp), Build 69's without the DirectEditor parts; the 2001
// processor has none of them but SetupWorldNode (below). SetupNewProp
// copies the default vectors with VEC_COPY (field by field, 0x1000354f).
// talon: NOLF's processor has them too (SetupNewProp 0x416fc0,
// FindPropInList 0x4170b0, GetClassDefProps 0x417110,
// SetupWorldNodeFromClass 0x417450). Nothing calls them there: the link
// keeps them through the exception tables of the two with an EH frame.

void SetupNewProp(CBaseProp *pProp, PropDef *pVar)
{
	pProp->m_PropFlags |= pVar->m_PropFlags;
	pProp->m_pPropDef = pVar;

	// Fill in the default values.
	if(pProp->m_Type == PT_BOOL)
	{
		((CBoolProp*)pProp)->m_Value = (char)pVar->m_DefaultValueFloat;
	}
	else if(pProp->m_Type == PT_REAL || pProp->m_Type == PT_LONGINT ||
		pProp->m_Type == PT_FLAGS)
	{
		((CRealProp*)pProp)->m_Value = pVar->m_DefaultValueFloat;
	}
	else if(pProp->m_Type == PT_STRING && pVar->m_DefaultValueString)
	{
		strncpy(((CStringProp*)pProp)->m_String, pVar->m_DefaultValueString, MAX_STRINGPROP_LEN);
	}
	else if(pProp->m_Type == PT_COLOR)
	{
		VEC_COPY(((CColorProp*)pProp)->m_Vector, pVar->m_DefaultValueVector);
	}
	else if(pProp->m_Type == PT_VECTOR)
	{
		VEC_COPY(((CVectorProp*)pProp)->m_Vector, pVar->m_DefaultValueVector);
	}
	else if(pProp->m_Type == PT_ROTATION)
	{
		((CRotationProp*)pProp)->InitEulerAngles();
	}
	else
	{
		ASSERT(FALSE);
	}
}


PropDef* FindPropInList(CMoArray<PropDef*> &propList, char *pPropName, uint32 *pIndex)
{
	uint32 i;

	for(i=0; i < propList.GetSize(); i++)
	{
		if(strcmp(propList[i]->m_PropName, pPropName) == 0)
		{
			if(pIndex)
				*pIndex = i;

			return propList[i];
		}
	}

	return NULL;
}


void GetClassDefProps(ClassDef *pClass, CMoArray<PropDef*> &propList)
{
	int i, chainLen;
	uint32 j, propIndex, curPropIndex;
	ClassDef *pCurClass;
	CMoArray<ClassDef*> classChain;
	PropDef *pProp, *pAlreadyThere;
	CMoArray<PropDef*> unhiddenProps, hiddenProps;

	propList.Term();

	// Unwind the chain.
	chainLen = 0;
	pCurClass = pClass;
	while(pCurClass)
	{
		pCurClass = pCurClass->m_ParentClass;
		++chainLen;
	}

	classChain.SetSize(chainLen);
	--chainLen;
	pCurClass = pClass;
	while(pCurClass)
	{
		classChain[chainLen] = pCurClass;
		pCurClass = pCurClass->m_ParentClass;
		--chainLen;
	}

	// Now go up the chain and add properties.
	for(i=0; i < (int)classChain; i++)
	{
		pCurClass = classChain[i];

		for(j=0; j < (uint32)pCurClass->m_nProps; j++)
		{
			pProp = &pCurClass->m_Props[j];

			pAlreadyThere = FindPropInList(propList, pProp->m_PropName, &propIndex);
			if(pAlreadyThere)
			{
				propList.Remove(propIndex);
			}
			
			propList.Append(pProp);
		}
	}

	// Move hidden properties to the end of the list.
	for(i=0; i < (int)propList; i++)
	{
		if((propList[i]->m_PropFlags & PF_HIDDEN) || 
			((propList[i]->m_PropFlags & PF_GROUPMASK) && !(propList[i]->m_PropFlags & PF_GROUPOWNER)))
		{
			hiddenProps.Append(propList[i]);
		}
		else
		{
			unhiddenProps.Append(propList[i]);
		}
	}

	curPropIndex = 0;
	for(i=0; i < (int)unhiddenProps; i++)
		propList[curPropIndex++] = unhiddenProps[i];

	for(i=0; i < (int)hiddenProps; i++)
		propList[curPropIndex++] = hiddenProps[i];
}


BOOL SetupWorldNodeFromClass(
	ClassDef *pClass, 
	TemplateClass *pTemplate,
	CWorldNode *pNode, 
	CEditRegion *pRegion,
	char *pNameOverride)
{
	int i, iName;
	PropDef *pVar;
	CBaseProp *pProp;
	CMoArray<PropDef*> propList;
	char testName[256];
	CStringProp *pNameProp;


	// talon: the class name straight into the node (a strncpy of 30
	// characters, NOLF 0x1000392f), as LoadNodeProperties does.
	strncpy(pNode->m_TypeName, pClass->m_ClassName, TYPENAME_LEN);
	pNode->SetNodeLabel(pClass->m_ClassName);
	
	GetClassDefProps(pClass, propList);
	
	for(i=0; i < (int)propList; i++)
	{
		pVar = propList[i];
		
		pProp = CreatePropFromCode(pVar->m_PropType, pVar->m_PropName);
		if(!pProp)
			continue;

		SetupNewProp(pProp, pVar);

		pNode->m_PropList.m_Props.Append(pProp);
	}

	// Give it a unique name.
	if(pNameProp = (CStringProp*)pNode->m_PropList.GetMatchingProp(g_NameName, PT_STRING))
	{
		if(pNameOverride)
		{
			SAFE_STRCPY(pNameProp->m_String, pNameOverride);
		}
		else
		{
			for(iName=0; iName < 1000; iName++)
			{
				sprintf(testName, "%s%d", pClass->m_ClassName, iName);
				if(pRegion->FindNodeByName(testName))
				{
				}
				else
				{
					strncpy(pNameProp->m_String, testName, MAX_STRINGPROP_LEN);
					break;
				}
			}
		}
	}

	return TRUE;
}


#ifdef TOOLS_2000
BOOL SetupWorldNode(const char *pClassName, CWorldNode *pNode, CEditRegion *pRegion)
{
	return TRUE;
}
#endif // TOOLS_2000


// LoadNodeProperties (0x40ecd0): Build 69's, but the class name goes
// straight into the node (strncpy, 30 characters, 0x40ed3f: the 2001
// SetClassName, if there is one, is inline and calls no UpdateClassName).
// LithTry/LithCatch with STDLITH_MFC: the catch of the CMemoryException*
// (0x40eefe) and of the CLithException (0x40ef24) are this function's
// funclets, not functions.
BOOL LoadNodeProperties(CAbstractIO &file, CWorldNode *pNode, CEditProjectMgr* pProject)
{
	uint32			k, nProperties, objDataStart;
	char			typeName[256], propName[256];
	CBaseProp		*pProp;
	BYTE			propCode;
	WORD			propLen, objDataLen;
	uint32 propFlags;


	LithTry
	{
		file >> objDataLen;
		objDataStart = file.GetCurPos();

		if( !file.ReadString(typeName, 256) )
			return FALSE;

		strncpy(pNode->m_TypeName, typeName, TYPENAME_LEN);

		file >> nProperties;
		pNode->m_PropList.m_Props.SetCacheSize(nProperties);

		for( k=0; k < nProperties; k++ )
		{
			if( !file.ReadString(propName,256) )
				return FALSE;

			file >> propCode;
			file >> propFlags;
			file >> propLen;

			if( (pProp = CreatePropFromCode(propCode, propName)) )
			{
				pProp->m_PropFlags = propFlags;
				pProp->LoadData( file );

				pNode->m_PropList.m_Props.Append( pProp );
			}
			else
			{
				file.SeekTo( file.GetCurPos() + propLen );
			}
		}
	}
	LithCatch(CLithException &exception)
	{
		exception=exception;
		return FALSE;
	}

	return TRUE;
}


// LoadObjectList (0x40ef40): Build 69's.
BOOL LoadObjectList( CAbstractIO &file, CMoArray<CBaseEditObj*> &theList)
{
	uint32			i, nObjects;
	CBaseEditObj	*pObj;


	// Load in all the objects.
	file >> nObjects;
	theList.SetCacheSize( 30 );

	for( i=0; i < nObjects; i++ )
	{
		pObj = new CBaseEditObj;

		if(!LoadNodeProperties(file, pObj, NULL))
		{
			delete pObj;
			return FALSE;
		}

		theList.Append(pObj);
	}

	return TRUE;
}


// SaveNodeProperties (0x40f100): Build 69's. propLen is not reset for each
// property: the placeholder written before a property's data is the last
// property's length (0x40f1f0), overwritten once the data is out.
void SaveNodeProperties(CAbstractIO &file, CWorldNode *pObj)
{
	uint32			k, curPos1, curPos2;
	uint32			curPos, objDataStart;
	WORD			objDataLen=0, propLen=0;
	CBaseProp		*pProp;


	file << objDataLen;
	objDataStart = file.GetCurPos();

	// Write the object data.
	if( strlen( pObj->GetClassName() ) < 256 )
		file.WriteString( (char*)pObj->GetClassName() );
	else
		file.WriteString( "" );

	file << pObj->m_PropList.m_Props.GetSize();
	for( k=0; k	< pObj->m_PropList.m_Props; k++ )
	{
		pProp = pObj->m_PropList.m_Props[k];

		if( strlen( pProp->m_Name ) < 256 )
			file.WriteString( pProp->m_Name );
		else
			file.WriteString( "" );

		file << (BYTE)pProp->m_Type;
		file << (uint32)pProp->m_PropFlags;

		curPos1 = file.GetCurPos();
		file << propLen;

		pProp->SaveData( file );

		// Go back and write the length of the property's data.
		curPos2 = file.GetCurPos();
		file.SeekTo( curPos1 );
		propLen = (WORD)(curPos2 - curPos1) - sizeof(WORD);
		file << propLen;
		file.SeekTo( curPos2 );
	}


	// Write how big the data was.
	curPos = file.GetCurPos();
	objDataLen = (WORD)(curPos - objDataStart);
	file.SeekTo( objDataStart - sizeof(objDataLen) );
	file << objDataLen;
	file.SeekTo( curPos );
}


// SaveObjectList (0x40f290): Build 69's.
void SaveObjectList(CAbstractIO &file, CMoArray<CBaseEditObj*> &theList)
{
	uint32			i;
	CBaseEditObj	*pObj;

	file << (uint32)theList.GetSize();
	for( i=0; i < theList; i++ )
	{
		pObj = theList[i];
		SaveNodeProperties(file, pObj->AsNode());
	}
}


// CopyRegionObjects (0x40f2e0; Processing.cpp's name for it, called at
// 0x440baa): the 2001 CopyObjectList, which leaves out the hidden objects
// (NODEFLAG_HIDDEN, 0x40f328) with bIgnoreHidden, and copies only the
// properties and the class name (no m_Vert, no DoCopy). Unlike Build 69's
// it does not test what new returned.
// talon: NOLF's (0x417ce0, called at 0x450140): two arguments, every
// object copied (no bIgnoreHidden).
void CopyRegionObjects(CMoArray<CBaseEditObj*> &in, CMoArray<CBaseEditObj*> &out)
{
	uint32			i;

	DeleteAndClearArray( out );
	out.SetSize( in.GetSize() );

	for( i=0; i < in.GetSize(); i++ )
	{
		out[i] = new CBaseEditObj;
		out[i]->m_PropList.CopyValues(&in[i]->m_PropList);
		strcpy(out[i]->m_TypeName, in[i]->m_TypeName);
	}
}


// CBaseEditObj::CBaseEditObj (0x40f420).
CBaseEditObj::CBaseEditObj()
{
	m_Type				= Node_Object;
}


#ifndef TOOLS_2000
// talon: NOLF's (0x417ee0; nothing calls it): Build 69's.
CBaseEditObj::CBaseEditObj( const CBaseEditObj& src )
{
	// Call assignment operator...
	this->operator=( src );
}
#endif


// CBaseEditObj::~CBaseEditObj (0x40f4f0; its scalar deleting destructor
// 0x40f4d0).
CBaseEditObj::~CBaseEditObj()
{
	Term();
}


// CBaseEditObj::DoCopy (0x40f540). The vertex goes through a copy of the
// whole CEditVert (0x40f558) and only its position is assigned
// (CEditVert's operator=(const LTVector&)).
void CBaseEditObj::DoCopy(CWorldNode *pOther)
{
#ifdef TOOLS_2000
	CEditVert vert = ((CBaseEditObj*)pOther)->m_Vert;
	m_Vert.operator=((const LTVector&)vert);
#else
	// talon: NOLF's (0x417ff0) copies the position through an LTVector.
	LTVector vPos = ((CBaseEditObj*)pOther)->m_Vert;
	m_Vert = vPos;
#endif

	CWorldNode::DoCopy(pOther);
}


#ifndef TOOLS_2000
// talon: NOLF's (0x418030; only the copy constructor calls it): Build
// 69's, but the vertex's position alone is copied, through an LTVector
// (0x41803d), and the class name with strcpy
// (0x418066), as CopyRegionObjects does.
CBaseEditObj& CBaseEditObj::operator=( const CBaseEditObj& src )
{
	LTVector vPos = src.m_Vert;
	m_Vert = vPos;

	m_PropList.CopyValues(( CPropList * ) &src.m_PropList );
	strcpy(m_TypeName, src.m_TypeName);

	return *this;
}
#endif


// talon: 0x4180c0, the processor's: `return TRUE` (node_ops'
// SetupBrushProperties calls it, 0x431c20). Build 69's sets the node up from
// its class; the 2001 processor has no class information to do it with.
#ifndef TOOLS_2000
BOOL SetupWorldNode(const char *pClassName, CWorldNode *pNode, CEditRegion *pRegion)
{
	return TRUE;
}
#endif
