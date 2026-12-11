//------------------------------------------------------------------
//
//	FILE	  : DynArray.h
//
//	PURPOSE	  : Caching dynamic arrays used everywhere.
//
//	CREATED	  : 5/1/96
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

// talon: the 1998 DynArray.h, as TProcessor.exe (1998-05-31) and the
// talon: Processor.exe of os_ltdev.zip (1998-05-01, a debug build with
// talon: assertions: "F:\Proj\StdLith\DynArray.h") have it. It is older
// talon: than the 2001 copy (src/LT2/lithshared/stdlith): the array has no
// talon: GenList base, no vtable, no allocator arguments and no cache
// talon: class. It is 12 bytes: the array, the element count, then two
// talon: WORDs, the free elements at the end of the array (+8) and the
// talon: wanted cache (+0xa).
// talon:
// talon: The debug Processor.exe gives each function's statements, in order
// talon: (its addresses are given below):
// talon: - the constructor is Init(0, 5) (0x467830); Init is _InitArray,
// talon:   then SetSize (0x467a30). The destructor is Term (0x467850),
// talon:   which is SetSize(0) (0x467970).
// talon: - Get asserts "index < m_nElements" at line 133 (0x467990).
// talon: - Insert (0x467a60): "index <= m_nElements" (line 297) and
// talon:   "m_CacheSize != 0" (line 328). Its locals are i, newSize,
// talon:   pNewArray in that order (-0xc, -8, -4): declared the other way,
// talon:   the CMemoryIO::Write it is inline in (0x43a530) gets one store's
// talon:   base and index registers the other way round.
// talon: - Remove (0x467c00): "index < m_nElements && m_pArray" (line 349),
// talon:   and bSlideDown is FALSE at the start.
// talon: - SetSize (0x467d90), _InitArray (0x467e10),
// talon:   _DeleteAndDestroyArray (0x467e50), _AllocateTArray (0x467e90).
// talon: Release TProcessor.exe has these functions inline (the stringholder's
// talon: Remove at 0x4394a7, the compressed IO's SetSize at 0x439f53), out of
// talon: line only the destructors (0x439720, 0x439750, 0x43a470, 0x43a4a0)
// talon: and Insert for char* (0x439780).

#ifndef __MODYNARRAY_H__
	#define __MODYNARRAY_H__


	#include "memory.h"


	// Defines....
	#define CHECK_ARRAY_BOUNDS
	#define CACHE_DEFAULT_SIZE	5


	// Predefined types of arrays.
	#define CMoPtrArray		CMoArray<void*>
	#define CMoDWordArray	CMoArray<DWORD>
	#define CMoWordArray	CMoArray<WORD>
	#define CMoByteArray	CMoArray<unsigned char>


	template<class T>
	class CMoArray
	{
		public:

			// Constructors
							CMoArray()					{ Init(); }
							CMoArray( WORD cacheSize )	{ Init(0, cacheSize); }

			// Destructor
							~CMoArray()					{ Term(); }


			// Member functions
			BOOL			Init( DWORD size=0, WORD cacheSize=CACHE_DEFAULT_SIZE )
			{
				_InitArray(cacheSize);
				return SetSize(size);
			}

			void			Term()		{ SetSize(0); }

			BOOL 			Append( const T &toAdd )	{ return Insert(m_nElements, toAdd); }

			BOOL 			Insert( DWORD index, const T &toInsert )
			{
				DWORD	i, newSize;
				T		*pNewArray;

				ASSERT( index <= m_nElements );

				newSize = m_nElements + 1;

				if( m_CacheSize == 0 )
				{
					pNewArray = _AllocateTArray( newSize + m_WantedCache );
					if( !pNewArray )
						return FALSE;

					for( i=0; i < index; i++ )
						pNewArray[i] = m_pArray[i];

					for( i=index; i < m_nElements; i++ )
						pNewArray[i+1] = m_pArray[i];

					if( m_pArray )
						_DeleteAndDestroyArray();

					m_CacheSize = m_WantedCache;
					m_pArray = pNewArray;
				}
				else
				{
					for( i=m_nElements; i > index; i-- )
						m_pArray[i] = m_pArray[i-1];

					ASSERT( m_CacheSize != 0 );
					--m_CacheSize;
				}

				++m_nElements;
				m_pArray[index] = toInsert;

				return TRUE;
			}

			void 			Remove( DWORD index )
			{
				DWORD	i, newSize;
				T		*pNewArray;
				BOOL	bSlideDown;

				bSlideDown = FALSE;
				ASSERT( index < m_nElements && m_pArray );

				if( m_CacheSize >= (m_WantedCache*2) )
				{
					newSize = m_nElements - 1;
					pNewArray = _AllocateTArray( newSize + m_WantedCache );

					if( pNewArray )
					{
						for( i=0; i < index; i++ )
							pNewArray[i] = m_pArray[i];

						for( i=index; i < m_nElements-1; i++ )
							pNewArray[i] = m_pArray[i+1];

						_DeleteAndDestroyArray();
						m_pArray = pNewArray;
						m_CacheSize = m_WantedCache;
					}
					else
					{
						bSlideDown = TRUE;
					}
				}
				else
				{
					bSlideDown = TRUE;
				}

				if( bSlideDown )
				{
					++m_CacheSize;

					for( i=index; i < m_nElements-1; i++ )
						m_pArray[i] = m_pArray[i+1];
				}

				--m_nElements;
			}


			// Number of elements
							operator unsigned long() const { return m_nElements; }

			// Array-like access.
			T&				operator[]( const DWORD index ) const { return Get(index); }

			// Returns FALSE if there isn't enough memory.
			BOOL 			SetSize( DWORD newSize )
			{
				if( m_pArray )
					_DeleteAndDestroyArray();

				m_nElements = newSize;
				if( newSize > 0 )
				{
					m_pArray = _AllocateTArray( newSize + m_WantedCache );
					if( !m_pArray )
					{
						m_nElements = 0;
						m_CacheSize = 0;
						return FALSE;
					}

					m_CacheSize = m_WantedCache;
				}

				return TRUE;
			}

			DWORD			GetSize() const { return m_nElements; }

			// Sets the cache size
			void			SetCacheSize( DWORD size )	{ m_WantedCache = (WORD)size; }

			// Get and set
			T&				Get( DWORD index ) const
			{
				#ifdef CHECK_ARRAY_BOUNDS
					ASSERT( index < m_nElements );
				#endif
				return m_pArray[index];
			}

			// Returns a pointer to the internal array..
			T*				GetArray()	{ return m_pArray; }


		private:

			void 			_InitArray( WORD wantedCache )
			{
				m_pArray = NULL;
				m_nElements = 0;
				m_WantedCache = wantedCache;
				m_CacheSize = 0;
			}

			void			_DeleteAndDestroyArray()
			{
				delete [] m_pArray;
				m_pArray = NULL;
				m_CacheSize = 0;
			}

			T*				_AllocateTArray( DWORD nElements )
			{
				return new T[nElements];
			}


		private:

			// Member variables

			T		*m_pArray;
			DWORD	m_nElements;

			// Free elements at the end of m_pArray, and how many to allocate
			// beyond m_nElements when the array grows.
			WORD	m_CacheSize;
			WORD	m_WantedCache;

	};


#endif
