//------------------------------------------------------------------
//
//	FILE	  : EditObjects.cpp
//
//	PURPOSE	  :
//
//	CREATED	  : November 28 1996
//
//------------------------------------------------------------------
// talon: TProcessor.exe 0x0040f3a0..0x00410250. Written from the image,
// talon: with the 2001 EditObjects.cpp (src/LT2/tools/sharedNOLF/world) as
// talon: the guide; the debug Processor.exe asserts EditObjects.cpp at dbg
// talon: 0x00412520. The 1998 file has no dummy globals and no class
// talon: information: SetupNewProp (0x0040f510) and SetupWorldNode
// talon: (0x0040f610) are there, but nothing calls them (the function
// talon: table has both inside the 0x0040f3a0 row). The template copies
// talon: follow the functions that use them first.

// Includes....
#include <windows.h>
#include "stdlithdefs.h"
#include "EditObjects.h"
#include "stringholder.h"


// The basic properties (.data 0x00455120..0x00455128).
char		*g_NameName="Name", *g_PosName="Pos", *g_AnglesName="Rotation";


// 0x0040f3a0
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


// 0x0040f510 (no caller)
void SetupNewProp(CBaseProp *pProp, PropDef *pVar)
{
	pProp->m_PropFlags |= pVar->m_PropFlags;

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
		ROT_INIT(((CRotationProp*)pProp)->m_Rotation);
	}
	else
	{
		ASSERT(FALSE);
	}
}


// 0x0040f610 (no caller): talon: the 2001 name and arguments.
BOOL SetupWorldNode(const char *pClassName, CWorldNode *pNode)
{
	return TRUE;
}


// 0x0040f620
BOOL LoadNodeProperties(CAbstractIO &file, CWorldNode *pNode)
{
	DWORD			k, nProperties, objDataStart;
	char			typeName[256], propName[256];
	CBaseProp		*pProp;
	BYTE			propCode;
	WORD			propLen, objDataLen;
	DWORD			propFlags;


	LithTry
	{
		file >> objDataLen;
		objDataStart = file.GetCurPos();

		if( !file.ReadString(typeName, 256) )
			return FALSE;

		strncpy(pNode->m_TypeName, typeName, TYPENAME_LEN);

		file >> nProperties;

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


// 0x0040f880. talon: near: the same instructions, but nObjects and pObj
// talon: have each other's stack slot (0x0040f88a, 0x0040f8f9). The order
// talon: of the declarations and a pObj inside the loop change nothing.
BOOL LoadObjectList( CAbstractIO &file, CMoArray<CBaseEditObj*> &theList)
{
	DWORD			i, nObjects;
	CBaseEditObj	*pObj;


	// Load in all the objects.
	file >> nObjects;
	theList.SetCacheSize( 30 );

	for( i=0; i < nObjects; i++ )
	{
		pObj = new CBaseEditObj;

		if(!LoadNodeProperties(file, pObj))
		{
			delete pObj;
			return FALSE;
		}

		theList.Append(pObj);
	}

	return TRUE;
}


// 0x0040f960. talon: propLen is not reset for each property, as in 2001.
void SaveNodeProperties(CAbstractIO &file, CWorldNode *pObj)
{
	DWORD			k, curPos1, curPos2;
	DWORD			curPos, objDataStart;
	WORD			objDataLen=0, propLen=0;
	CBaseProp		*pProp;


	file << objDataLen;
	objDataStart = file.GetCurPos();

	// Write the object data.
	file.WriteString( pObj->m_TypeName );

	file << pObj->m_PropList.m_Props.GetSize();
	for( k=0; k < pObj->m_PropList.m_Props; k++ )
	{
		pProp = pObj->m_PropList.m_Props[k];

		file.WriteString( pProp->m_Name );

		file << (BYTE)pProp->m_Type;
		file << (DWORD)pProp->m_PropFlags;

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


// 0x0040fb80
void SaveObjectList(CAbstractIO &file, CMoArray<CBaseEditObj*> &theList)
{
	DWORD			i;

	file << (DWORD)theList.GetSize();
	for( i=0; i < theList; i++ )
	{
		SaveNodeProperties(file, theList[i]);
	}
}


// 0x0040fbf0
void CopyRegionObjects( CMoArray<CBaseEditObj*> &in, CMoArray<CBaseEditObj*> &out )
{
	DWORD			i;

	DeleteAndClearArray( out );
	out.SetSize( in.GetSize() );

	for( i=0; i < in.GetSize(); i++ )
	{
		out[i] = new CBaseEditObj;
		out[i]->m_PropList.CopyValues(&in[i]->m_PropList);
		strcpy(out[i]->m_TypeName, in[i]->m_TypeName);
	}
}


// 0x0040fe20
CBaseEditObj::CBaseEditObj()
{
	m_Type = Node_Object;
}


// 0x0040fe90
CBaseEditObj::CBaseEditObj( const CBaseEditObj& src )
{
	*this = src;
}


// 0x0040ff10
CBaseEditObj::~CBaseEditObj()
{
	Term();
}


// 0x0040ff90
void CBaseEditObj::DoCopy(CWorldNode *pOther)
{
	m_Vert = pOther->AsObject()->m_Vert;
	CWorldNode::DoCopy(pOther);
}


// 0x0040ffe0
CBaseEditObj& CBaseEditObj::operator=( const CBaseEditObj& src )
{
	m_Vert = src.m_Vert;
	m_PropList.CopyValues((CPropList*)&src.m_PropList);
	strcpy(m_TypeName, src.m_TypeName);
	return *this;
}
