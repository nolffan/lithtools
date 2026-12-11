//------------------------------------------------------------------
//
//	FILE	  : StringHolder.cpp
//
//	PURPOSE	  : Implementation for the CStringHolder class.
//
//	CREATED	  : 5/1/96
//
//	COPYRIGHT : Monolith 1996 All Rights Reserved
//
//------------------------------------------------------------------

// Includes....
#include <string.h>
#include "stringholder.h"


#define DEFAULT_ALLOC_SIZE	150


CStringHolder::CStringHolder()
{
	m_AllocSize = DEFAULT_ALLOC_SIZE;
}


CStringHolder::CStringHolder( WORD allocSize )
{
	m_AllocSize = allocSize;
}


CStringHolder::~CStringHolder()
{
	ClearStrings();
}


void CStringHolder::SetAllocSize( WORD size )
{
	ASSERT( m_Strings.GetSize() == 0 );
	m_AllocSize = size;
}


char *CStringHolder::AddString( const char *pString, BOOL bFindFirst )
{
	WORD	len = strlen(pString);
	return AddString( pString, bFindFirst, len );
}


// talon: 0x4393d0. The debug Processor.exe (0x46748a) asserts
// talon: "len <= m_AllocSize" (line 60) and "m_Sizes[i] < m_AllocSize"
// talon: (line 110). A new string page is always m_AllocSize bytes. When
// talon: m_Sizes cannot grow, the page is taken out of m_Strings again and
// talon: freed.
char *CStringHolder::AddString( const char *pString, BOOL bFindFirst, DWORD len )
{
	WORD i;
	BOOL bFoundOne;
	char *pRetVal, *pNewString;


	ASSERT( len <= m_AllocSize );

	// See if we can find it in an array first.
	if( bFindFirst )
	{
		pRetVal = FindString( pString );
		if( pRetVal )
			return pRetVal;
	}

	// See if it'll fit in any of the arrays.
	bFoundOne = FALSE;
	for( i=0; i < m_Strings; i++ )
	{
		if( (len + m_Sizes[i] + 1) < m_AllocSize )
		{
			bFoundOne = TRUE;
			break;
		}
	}

	if( !bFoundOne )
	{
		pNewString = new char[m_AllocSize];
		if( !pNewString )
			return NULL;

		if( !m_Strings.Append(pNewString) )
		{
			delete pNewString;
			return NULL;
		}

		if( !m_Sizes.Append(0) )
		{
			m_Strings.Remove( m_Strings.GetSize() - 1 );
			delete pNewString;
			return NULL;
		}
		
		i = (WORD)(m_Strings.GetSize() - 1);
	}

	pRetVal = (char*)m_Strings[i];
	pRetVal += m_Sizes[i];

	memcpy( pRetVal, pString, len );
	pRetVal[len] = 0;

	m_Sizes[i] += (WORD)(len + 1);
	ASSERT( m_Sizes[i] < m_AllocSize );

	return pRetVal;
}


// talon: 0x4395d0 (the debug Processor.exe: 0x4676c5).
char *CStringHolder::FindString( const char *pString )
{
	WORD a, i, len;
	char *pBaseString;

	for( a=0; a < m_Strings; a++ )
	{
		pBaseString = (char*)m_Strings[a];
		
		i=0;
		while( i < m_Sizes[a] )
		{
			len = strlen( &pBaseString[i] );
			if( strcmp(pString, &pBaseString[i]) == 0 )
				return &pBaseString[i];
	
			i += len + 1;
		}	
	}

	return NULL;
}



// talon: 0x4396b0 (the debug Processor.exe: 0x4677b3).
void CStringHolder::ClearStrings()
{
	WORD i;

	for( i=0; i < m_Strings; i++ )
	{
		delete m_Strings[i];
	}

	m_Strings.SetSize(0);
	m_Sizes.SetSize(0);
}
