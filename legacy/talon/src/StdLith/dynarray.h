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
			#ifdef __ICL
			;
			#else
			{
				_InitArray(cacheSize);
				return SetSize(size);
			}
			#endif

			#ifdef __ICL
			// talon: CMoArray<WORD>'s copy is 0x00401290.
			BOOL			CopyArray( const CMoArray<T> &other );
			#endif

			void			Term()		{ SetSize(0); }

			BOOL 			Append( const T &toAdd )	{ return Insert(m_nElements, toAdd); }

			BOOL 			Insert( DWORD index, const T &toInsert )
			#ifdef __ICL
			;
			#else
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
			#endif

			void 			Remove( DWORD index )
			#ifdef __ICL
			;
			#else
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
			#endif


			// talon: these four are only in the own objects' copy (__ICL): a
			// talon: declaration more in the class changes what Visual C++ 5.0
			// talon: makes of StdLith (see CopyArray, below).
			#ifdef __ICL
			// talon: the debug Processor.exe asserts (m_nElements > 0) in
			// talon: Pop at line 79, Last at line 87 and LastI at line 88
			// talon: (GenerateUniqueID, dbg 0x0043c7b0). TProcessor.exe
			// talon: has them inline (0x00436e30).
			void			Pop()		{ ASSERT(m_nElements > 0); Remove(m_nElements-1); }
			T&				Last() const	{ ASSERT(m_nElements > 0); return m_pArray[m_nElements-1]; }
			DWORD			LastI() const	{ ASSERT(m_nElements > 0); return m_nElements-1; }

			// talon: the debug Processor.exe asserts (m_nElements > 0) at
			// talon: line 95 for the next index and at line 107 for the
			// talon: previous one (CEditBrush::FindPoliesWithEdge, dbg
			// talon: 0x0040eb40, 0x0040eae0; JoinPolygons, dbg 0x0040f9c3).
			// talon: Next and Prev read the element without Get.
			// talon: TProcessor.exe has them inline (0x0040c4f2, 0x0040cd60).
			DWORD			NextI( DWORD i ) const	{ ASSERT(m_nElements > 0); return (i < m_nElements-1) ? (i+1) : 0; }
			DWORD			PrevI( DWORD i ) const	{ ASSERT(m_nElements > 0); return (i == 0) ? (m_nElements-1) : (i-1); }
			T&				Next( DWORD i ) const	{ return m_pArray[NextI(i)]; }
			T&				Prev( DWORD i ) const	{ return m_pArray[PrevI(i)]; }

			// talon: out of line in TProcessor.exe (CMoArray<DWORD>,
			// talon: 0x00436fa0; dbg 0x0043c9c0): the index of the first
			// talon: element equal to x, or BAD_INDEX.
			DWORD			FindElement( const T &x ) const;

			// talon: out of line in TProcessor.exe (CMoArray<CEditPoly*>,
			// talon: 0x0040e830): Append each element of other; FALSE when
			// talon: an Append fails.
			BOOL			AppendArray( const CMoArray<T> &other );
			#endif

			// Number of elements
							operator unsigned long() const { return m_nElements; }

			// Array-like access.
			T&				operator[]( const DWORD index ) const { return Get(index); }

			// Returns FALSE if there isn't enough memory.
			BOOL 			SetSize( DWORD newSize )
			#ifdef __ICL
			;
			#else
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
			#endif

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
			#ifdef __ICL
			;
			#else
			{
				m_pArray = NULL;
				m_nElements = 0;
				m_WantedCache = wantedCache;
				m_CacheSize = 0;
			}
			#endif

			void			_DeleteAndDestroyArray()
			#ifdef __ICL
			;
			#else
			{
				delete [] m_pArray;
				m_pArray = NULL;
				m_CacheSize = 0;
			}
			#endif

			T*				_AllocateTArray( DWORD nElements )
			#ifdef __ICL
			;
			#else
			{
				return new T[nElements];
			}
			#endif


		private:

			// Member variables

			T		*m_pArray;
			DWORD	m_nElements;

			// Free elements at the end of m_pArray, and how many to allocate
			// beyond m_nElements when the array grows.
			WORD	m_CacheSize;
			WORD	m_WantedCache;

	};


	// talon: These members are out of the class, after it, as in 1998:
	// talon: the debug Processor.exe has Get's assert at line 133 and
	// talon: Insert's at lines 297 and 328. TProcessor.exe's own objects
	// talon: (Intel C/C++ 2.4) call them all, _InitArray too (CMoArray<WORD>:
	// talon: Init 0x00401260, CopyArray 0x00401290, Remove 0x00401350, SetSize
	// talon: 0x00401430, _InitArray 0x004014a0, _DeleteAndDestroyArray
	// talon: 0x004014c0, _AllocateTArray 0x004014e0), but the Visual C++ 5.0
	// talon: StdLith has them inline (see the top of this file): its objects
	// talon: are byte-identical only with the bodies in the class, as above
	// talon: (out of the class and marked inline, Visual C++ 5.0 orders the
	// talon: COMDATs and compiles CStringHolder::FindString differently; a
	// talon: CopyArray declaration in the class changes FindString too). So
	// talon: the library was built from a copy with the bodies in the class
	// talon: and no CopyArray, and the own objects from one with them out of
	// talon: the class and not inline. icl 2.4 inlines a member that is in the class or marked
	// talon: inline, so __ICL selects the second form. With it, the CMoArray
	// talon: copies of 0x00401260..0x00401500 and EditBrush's (0x0040f130,
	// talon: 0x0040b3f0) are byte-identical but for the call targets.
	#ifdef __ICL
		#define MOARRAY_INLINE
	#else
		#define MOARRAY_INLINE inline
	#endif



	#ifdef __ICL

	template<class T>
	MOARRAY_INLINE BOOL CMoArray<T>::CopyArray( const CMoArray<T> &other )
	{
		DWORD i;

		if( m_pArray )
			_DeleteAndDestroyArray();

		m_nElements = other.m_nElements;
		m_CacheSize = other.m_CacheSize;
		m_WantedCache = other.m_WantedCache;

		if( m_nElements + m_CacheSize > 0 )
		{
			m_pArray = _AllocateTArray( m_nElements + m_CacheSize );
		}
		else
		{
			m_nElements = 0;
			m_CacheSize = 0;
			m_pArray = NULL;
			return TRUE;
		}

		// Could it allocate the array?
		if( !m_pArray )
		{
			m_nElements = 0;
			m_CacheSize = 0;
			return FALSE;
		}

		for( i=0; i < m_nElements; i++ )
			m_pArray[i] = other.m_pArray[i];

		return TRUE;
	}

	template<class T>
	MOARRAY_INLINE BOOL CMoArray<T>::Init( DWORD size, WORD cacheSize )
	{
		_InitArray(cacheSize);
		return SetSize(size);
	}


	template<class T>
	MOARRAY_INLINE BOOL CMoArray<T>::Insert( DWORD index, const T &toInsert )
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


	template<class T>
	MOARRAY_INLINE void CMoArray<T>::Remove( DWORD index )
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


	template<class T>
	MOARRAY_INLINE BOOL CMoArray<T>::AppendArray( const CMoArray<T> &other )
	{
		DWORD i;

		for( i=0; i < other; i++ )
			if( !Append(other[i]) )
				return FALSE;

		return TRUE;
	}


	template<class T>
	MOARRAY_INLINE DWORD CMoArray<T>::FindElement( const T &x ) const
	{
		DWORD i, ret = BAD_INDEX;

		for( i=0; i < m_nElements; i++ )
		{
			if( m_pArray[i] == x )
			{
				ret = i;
				break;
			}
		}

		return ret;
	}


	template<class T>
	MOARRAY_INLINE BOOL CMoArray<T>::SetSize( DWORD newSize )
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


	template<class T>
	MOARRAY_INLINE void CMoArray<T>::_InitArray( WORD wantedCache )
	{
		m_pArray = NULL;
		m_nElements = 0;
		m_WantedCache = wantedCache;
		m_CacheSize = 0;
	}


	template<class T>
	MOARRAY_INLINE void CMoArray<T>::_DeleteAndDestroyArray()
	{
		delete [] m_pArray;
		m_pArray = NULL;
		m_CacheSize = 0;
	}


	template<class T>
	MOARRAY_INLINE T* CMoArray<T>::_AllocateTArray( DWORD nElements )
	{
		return new T[nElements];
	}

	#endif


	// talon: 1998 TProcessor.exe has three copies (0x0040b3a0, 0x0040b3f0
	// talon: in EditBrush, 0x00410b30 in EditPoly): delete each element (a
	// talon: virtual destructor; delete tests the pointer for NULL),
	// talon: then SetSize(0) (out of line there, 0x0040ea90, 0x0040f130).
	// talon: The 2001 version also takes an LAlloc; the 1998 one does not.
	template<class T>
	void DeleteAndClearArray( T &theArray )
	{
		DWORD i;

		for( i=0; i < theArray.GetSize(); i++ )
			delete theArray[i];

		theArray.SetSize(0);
	}


#endif
