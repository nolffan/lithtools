//------------------------------------------------------------------
//
//	FILE	  : PropList.cpp
//
//	PURPOSE	  : Implements CPropList and related classes.
//
//	CREATED	  : December 1 1996
//
//------------------------------------------------------------------

// talon: PropList.cpp: TProcessor.exe 0x00432950..0x004334c0 (45 rows,
// talon: 2,928 bytes; progress/TProcessor_map.md). The 1998 asserts name
// talon: F:\Proj\DE\DEdit\Shared\PropList.cpp. Written from the image, with
// talon: the 2001 PropList.cpp (src/LT2/tools/sharedNOLF/world) as the guide
// talon: to the statements. After the module's own functions come the
// talon: COMDAT copies that it emits first: CMoArray<CBaseProp*>'s Init
// talon: (0x00433210), SetSize (0x00433240) and _InitArray (0x004332b0), then
// talon: the property classes' CreateSameKind (0x004332d0..0x00433450) and
// talon: CBaseProp's empty Copy, SaveData and LoadData (0x00433490..). The
// talon: DeleteAndClearArray copy that Term calls (0x00432910) is
// talon: Processing's, which comes first in the link.

#include <windows.h>
#include <string.h>
#include "stdlithdefs.h"
#include "PropList.h"


// ----------------------------------------------------------------------- //
// CBaseProp.
// ----------------------------------------------------------------------- //

CBaseProp::CBaseProp( const char *pName )
{
	m_PropFlags = 0;

	if( pName )
		strncpy( m_Name, pName, MAX_PROPNAME_LEN );
	else
		m_Name[0] = 0;
}


// ----------------------------------------------------------------------- //
// CStringProp.
// ----------------------------------------------------------------------- //

CStringProp::CStringProp( const char *pName ) : CBaseProp(pName)
{
	m_String[0] = 0;
	m_Type = PT_STRING;
}

void CStringProp::LoadData( CAbstractIO &file )
{
	file.ReadString( m_String, MAX_STRINGPROP_LEN );
}

void CStringProp::SaveData( CAbstractIO &file )
{
	file.WriteString( m_String );
}

void CStringProp::Copy( CBaseProp *pOther )
{
	memcpy( m_String, ((CStringProp*)pOther)->m_String, MAX_STRINGPROP_LEN );
}


// ----------------------------------------------------------------------- //
// CVectorProp.
// ----------------------------------------------------------------------- //

CVectorProp::CVectorProp( const char *pName ) : CBaseProp(pName)
{
	m_Vector.Init( 0.0f, 0.0f, 0.0f );
	m_Type = PT_VECTOR;
}

void CVectorProp::LoadData( CAbstractIO &file )
{
	file >> m_Vector.x >> m_Vector.y >> m_Vector.z;
}

void CVectorProp::SaveData( CAbstractIO &file )
{
	file << m_Vector.x << m_Vector.y << m_Vector.z;
}

void CVectorProp::Copy( CBaseProp *pOther )
{
	m_Vector.Init( ((CVectorProp*)pOther)->m_Vector.x, ((CVectorProp*)pOther)->m_Vector.y, ((CVectorProp*)pOther)->m_Vector.z );
}


// ----------------------------------------------------------------------- //
// CRotationProp.
// ----------------------------------------------------------------------- //

CRotationProp::CRotationProp( const char *pName ) : CBaseProp(pName)
{
	m_Type = PT_ROTATION;
}

void CRotationProp::LoadData( CAbstractIO &file )
{
	file >> m_Rotation.m_Vec.x >> m_Rotation.m_Vec.y >> m_Rotation.m_Vec.z >> m_Rotation.m_Spin;
}

void CRotationProp::SaveData( CAbstractIO &file )
{
	file << m_Rotation.m_Vec.x << m_Rotation.m_Vec.y << m_Rotation.m_Vec.z;
	file << m_Rotation.m_Spin;
}

void CRotationProp::Copy( CBaseProp *pOther )
{
	m_Rotation = ((CRotationProp*)pOther)->m_Rotation;
}


// ----------------------------------------------------------------------- //
// CColorProp.
// ----------------------------------------------------------------------- //

CColorProp::CColorProp( const char *pName ) : CVectorProp(pName)
{
	m_Type = PT_COLOR;
}


// ----------------------------------------------------------------------- //
// CRealProp.
// ----------------------------------------------------------------------- //

CRealProp::CRealProp( const char *pName ) : CBaseProp(pName)
{
	m_Value = 0.0f;
	m_Type = PT_REAL;
}

void CRealProp::LoadData( CAbstractIO &file )
{
	file >> m_Value;
}

void CRealProp::SaveData( CAbstractIO &file )
{
	file << m_Value;
}

void CRealProp::Copy( CBaseProp *pOther )
{
	m_Value = ((CRealProp*)pOther)->m_Value;
}


// ----------------------------------------------------------------------- //
// CBoolProp.
// ----------------------------------------------------------------------- //

CBoolProp::CBoolProp( const char *pName ) : CBaseProp(pName)
{
	m_Value = 0;
	m_Type = PT_BOOL;
}

void CBoolProp::LoadData( CAbstractIO &file )
{
	file >> (BYTE&)m_Value;
}

void CBoolProp::SaveData( CAbstractIO &file )
{
	file << (BYTE)m_Value;
}

void CBoolProp::Copy( CBaseProp *pOther )
{
	m_Value = ((CBoolProp*)pOther)->m_Value;
}


// ----------------------------------------------------------------------- //
//      ROUTINE:        CPropList functions.
// ----------------------------------------------------------------------- //

CPropList::CPropList()
{
}


CPropList::~CPropList()
{
	Term();
}


void CPropList::Term()
{
	DeleteAndClearArray( m_Props );
}


CBaseProp* CPropList::GetProp(const char *pName, BOOL bAssert, DWORD *pIndex)
{
	for(DWORD i=0; i < m_Props; i++)
	{
		if( strcmp(m_Props[i]->m_Name, pName) == 0 )
		{
			if(pIndex)
				*pIndex = i;

			return m_Props[i];
		}
	}

	return NULL;
}


// Find prop with only part of it's name
CBaseProp* CPropList::GetPropPartial(const char *pName, BOOL bAssert, DWORD *pIndex)
{
	char szPartial[MAX_PROPNAME_LEN+1];
	char szProp[MAX_PROPNAME_LEN+1];

	strncpy( szPartial, pName, MAX_PROPNAME_LEN );
	_strupr( szPartial );

	for(DWORD i=0; i < m_Props; i++)
	{
		strncpy( szProp, m_Props[i]->m_Name, MAX_PROPNAME_LEN );
		_strupr( szProp );

		if( strstr( szProp, szPartial ))
		{
			if(pIndex)
				*pIndex = i;

			return m_Props[i];
		}
	}

	return NULL;
}


CBaseProp* CPropList::GetMatchingProp(const char *pName, int type)
{
	CBaseProp	*pRet;

	if(!(pRet = GetProp(pName)))
		return NULL;

	if(pRet->m_Type == type)
		return pRet;

	return NULL;
}


void CPropList::CopyValues( CPropList *pOtherList )
{
	CBaseProp	*pProp, *pOther;

	m_Props.SetSize( pOtherList->m_Props );
	for( DWORD i=0; i < pOtherList->m_Props; i++ )
	{
		pOther = pOtherList->m_Props[i];
		pProp = pOther->CreateSameKind();
		m_Props[i] = pProp;

		pProp->m_Type = pOther->m_Type;
		strncpy( pProp->m_Name, pOther->m_Name, MAX_PROPNAME_LEN );
		pProp->m_PropFlags = pOther->m_PropFlags;
		pProp->Copy( pOther );
	}
}
