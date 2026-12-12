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

// talon: StdLith's DynArray.h as LithMayaExport.mll (1999-02) has it. It is
// older than the 2001 StdLith's (src/LT2/lithshared/stdlith): the array
// has no GenList base and no vtable, and no allocator arguments. The
// cache is two WORDs (the cached count at +8, the wanted count at +0xa),
// so CMoArray<T> is 0xc bytes. TProcessor.exe (1998) has the same layout
// (its CopyArray 0x401290 and Remove 0x401350 read the two WORDs). The
// 2001 copy's text is kept where the image shows the same code.
//
// The image's evidence:
// - The default constructor is Clear() and Init(): Init's Term()
//   (SetSize(0), 0x10001860 for a CMoArray<T*>), _InitArray(5) and its
//   SetSize(0) (the scene's constructors, 0x100010d0, 0x10001460,
//   0x100016f0). So CACHE_DEFAULT_SIZE is 5.
// - _InitArray (0x10005270): m_pArray, m_nElements, the wanted cache, the
//   cache, in that order.
// - SetSize (0x10001860 for T*, 0x100018d0 for DVector): no test of the
//   old size; _DeleteAndDestroyArray if there is an array; new T[] of
//   newSize + the wanted cache.
// - _DeleteAndDestroyArray (0x10009980): delete [], NULL, the cache 0.
//   It does not test m_pArray: its callers do.
// - _AllocateTArray (0x100099a0 for DVector, 0x10002730 for a NoCache
//   array of 0x2c-byte elements): new T[n].
// - Insert (0x100098a0, and 0x100026a0 for NoCache): no index test; the
//   new element is set after the two branches join.
// - NoCache (the model's animation array at 0xf4: 8 bytes, Insert
//   0x100026a0 allocates m_nElements + 1).
//
// The other functions are the 2001 copy's, with the WORD cache and
// without the allocator: nothing in the image shows them.

#ifndef __MODYNARRAY_H__
	#define __MODYNARRAY_H__


	// Defines....
	#define CHECK_ARRAY_BOUNDS
	#define CACHE_DEFAULT_SIZE	5


	// Predefined types of arrays.
	#define CMoPtrArray		CMoArray<void*>
	#define CMoDWordArray	CMoArray<DWORD>
	#define CMoWordArray	CMoArray<WORD>
	#define CMoByteArray	CMoArray<unsigned char>
	#define DYNA_TEMPLATE template<class T, class C>


	// This can be used if you don't want the extra 4 bytes of caching info in the array.
	class NoCache
	{
	public:
		WORD	GetCacheSize() const		{return 0;}
		void	SetCacheSize(WORD size)		{}
		WORD	GetWantedCache() const		{return 0;}
		void	SetWantedCache(WORD size)	{}
	};


	class DefaultCache
	{
	public:
		WORD	GetCacheSize() const	{return m_CacheSize;}
		void	SetCacheSize(WORD val)	{m_CacheSize = val;}
		WORD	GetWantedCache() const	{return m_WantedCache;}
		void	SetWantedCache(WORD val){m_WantedCache = val;}

	private:
		WORD	m_CacheSize;
		WORD	m_WantedCache;
	};


	template<class T, class C=DefaultCache>
	class CMoArray
	{
		public:

			// Constructors
							CMoArray()
							{
								Clear();
								Init();
							}

							CMoArray( DWORD cacheSize )
							{
								Clear();
								Init(0, cacheSize);
							}

			// Destructor
							~CMoArray() { Term(); }


			// Member functions
			BOOL			Init(DWORD size = 0, DWORD cacheSize = CACHE_DEFAULT_SIZE);
			void			Term() { SetSize(0); }

			// Assignment

			// You should use CopyArray whenever possible.
			CMoArray<T, C>&		operator=(const CMoArray<T, C> &other);

			BOOL			CopyArray( const CMoArray<T, C> &other );
			BOOL			AppendArray( const CMoArray<T, C> &other );

			// Find and compare with T::operator==.
			DWORD			FindElement( const T x ) const;

			BOOL 			Append( const T &toAdd ) { return Insert(m_nElements, toAdd); }
			BOOL 			Insert( DWORD index, const T &toInsert );
			void 			Remove( DWORD index );

			// You can use it like a stack with these...
			BOOL			Push( const T &toAdd )  { return Append(toAdd); }
			void			Pop()					{ ASSERT(m_nElements>0); Remove( m_nElements-1 ); }


			// Accessors

			// Helpers for if you want to wrap around...
			T&				Last()		const	{ ASSERT(m_nElements>0); return m_pArray[ m_nElements-1 ]; }
			DWORD			LastI()		const	{ ASSERT(m_nElements>0); return m_nElements-1; }

			// Number of elements
							operator unsigned long() const { return (unsigned long)m_nElements; }

			// Array-like access.
			T&				operator[]( const DWORD index ) const { return Get(index); }

			// Returns FALSE if there isn't enough memory.
			BOOL 			SetSize( DWORD newSize );

			DWORD			GetSize() const { return m_nElements; }

			// Sets the cache size
			void			SetCacheSize( DWORD size )
			{
				m_Cache.SetWantedCache((WORD)size);
			}

			// Get and set
			T&				Get( DWORD index ) const
			{
				return m_pArray[index];
			}

			void 			Set( DWORD index, T &data )
			{
				m_pArray[index] = data;
			}

			// Returns a pointer to the internal array..
			T*				GetArray()	{ return m_pArray; }


	// Accessors for MFC compatibility.
	public:

			T&				GetAt( DWORD index ) const		{ return Get(index); }
			void			SetAt( DWORD index, T data )	{ Set(index, data); }

			void			RemoveAll()						{ SetSize(0); }
			BOOL 			Add( const T &toAdd )			{ return Insert(m_nElements, toAdd); }


	private:

			void 	_InitArray( DWORD wantedCache );
			void	_DeleteAndDestroyArray();
			T*		_AllocateTArray( DWORD nElements );

			inline DWORD	GetNumAllocatedElements()	{return m_nElements + m_Cache.GetCacheSize();}


	private:

			void	Clear()
			{
				m_pArray = 0;
				m_nElements = 0;
				m_Cache.SetCacheSize(0);
				m_Cache.SetWantedCache(0);
			}

			// Member variables

			T		*m_pArray;
			DWORD	m_nElements;

			C		m_Cache;

	};


	DYNA_TEMPLATE
	BOOL CMoArray<T, C>::Init( DWORD size, DWORD cacheSize )
	{
		Term();
		_InitArray(cacheSize);

		return SetSize(size);
	}


	template<class T, class C>
	CMoArray<T, C>& CMoArray<T, C>::operator=( const CMoArray<T, C> &other )
	{
		CopyArray(other);
		return *this;
	}


	DYNA_TEMPLATE
	BOOL CMoArray<T, C>::CopyArray(const CMoArray<T,C> &other)
	{
		DWORD i;

		if( m_pArray )
		{
			_DeleteAndDestroyArray();
		}

		m_nElements = other.m_nElements;
		m_Cache.SetCacheSize(other.m_Cache.GetCacheSize());
		m_Cache.SetWantedCache(other.m_Cache.GetWantedCache());

		if( m_nElements + m_Cache.GetCacheSize() > 0  )
		{
			m_pArray = _AllocateTArray( m_nElements + m_Cache.GetCacheSize() );
		}
		else
		{
			m_nElements = 0;
			m_Cache.SetCacheSize(0);
			m_pArray = NULL;
			return TRUE;
		}

		// Could it allocate the array?
		if( !m_pArray )
		{
			m_nElements = 0;
			m_Cache.SetCacheSize(0);
			return FALSE;
		}

		for( i=0; i < m_nElements; i++ )
			m_pArray[i] = other.m_pArray[i];

		return TRUE;
	}


	DYNA_TEMPLATE
	BOOL CMoArray<T, C>::AppendArray( const CMoArray<T, C> &other )
	{
		DWORD			i;

		for( i=0; i < other; i++ )
			if( !Append(other[i]) )
				return FALSE;

		return TRUE;
	}


	DYNA_TEMPLATE
	DWORD CMoArray<T, C>::FindElement( const T x ) const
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


	// talon: 0x100098a0 (CMoArray<T*>), 0x100026a0 (CMoArray<T*, NoCache>).
	DYNA_TEMPLATE
	BOOL CMoArray<T, C>::Insert( DWORD index, const T &toInsert )
	{
		T		*pNewArray;
		DWORD	newSize, i;

		// Create a new array (possibly).
		newSize = m_nElements + 1;

		if( m_Cache.GetCacheSize() == 0 )
		{
			pNewArray = _AllocateTArray( newSize + m_Cache.GetWantedCache() );
			if( !pNewArray )
				return FALSE;

			// Copy the old array into the new one, start inserting at index.
			for( i=0; i < index; i++ )
				pNewArray[i] = m_pArray[i];

			for( i=index; i < m_nElements; i++ )
				pNewArray[i+1] = m_pArray[i];

			// Free the old array and set our pointer to the new one
			if( m_pArray )
			{
				_DeleteAndDestroyArray();
			}

			m_Cache.SetCacheSize(m_Cache.GetWantedCache());
			m_pArray = pNewArray;
		}
		else
		{
			for( i=m_nElements; i > index; i-- )
				m_pArray[i] = m_pArray[i-1];

			m_Cache.SetCacheSize(m_Cache.GetCacheSize() - 1);
		}

		++m_nElements;

		// Insert the new item into the array
		m_pArray[index] = toInsert;

		return TRUE;
	}



	// talon: 0x10005130 (ModelTri). The 1999 copy has no newAllocSize (the
	// 2001 copy adds it with its `|| newAllocSize == 0` test): with it,
	// this function and the inline copy in gn_RemoveDuplicateVertices
	// compile differently.
	DYNA_TEMPLATE
	void CMoArray<T, C>::Remove( DWORD index )
	{
		DWORD i, newSize;
		T *pNewArray;
		BOOL bSlideDown;


		ASSERT( index < m_nElements && m_pArray );

		bSlideDown = TRUE;
		if( m_Cache.GetCacheSize() >= (m_Cache.GetWantedCache()*2) )
		{
			newSize = m_nElements - 1;
			pNewArray = _AllocateTArray(newSize + m_Cache.GetWantedCache());

			// Make sure it allocated the array .. if it didn't, just have
			// it slide all the elements down (this guarantees that Remove()
			// won't fail.)
			if( pNewArray )		// talon: 1999 tests only this (0x10005130, 0x1000477c)
			{
				for( i=0; i < index; i++ )
					pNewArray[i] = m_pArray[i];

				for( i=index; i < m_nElements-1; i++ )
					pNewArray[i] = m_pArray[i+1];

				_DeleteAndDestroyArray();
				m_pArray = pNewArray;

				m_Cache.SetCacheSize(m_Cache.GetWantedCache());
				bSlideDown = FALSE;
			}
		}


		if( bSlideDown )
		{
			// Slide them all down one.
			m_Cache.SetCacheSize(m_Cache.GetCacheSize() + 1);

			for( i=index; i < m_nElements-1; i++ )
				m_pArray[i] = m_pArray[i+1];
		}

		--m_nElements;
	}



	// talon: 0x10001860 (CMoArray<T*>), 0x100018d0 (CMoArray<DVector>).
	DYNA_TEMPLATE
	BOOL CMoArray<T, C>::SetSize( DWORD newSize )
	{
		if( m_pArray )
		{
			_DeleteAndDestroyArray();
		}

		m_nElements = newSize;
		if( newSize > 0 )
		{
			m_pArray = _AllocateTArray( newSize + m_Cache.GetWantedCache() );
			if( !m_pArray )
			{
				m_nElements = 0;
				m_Cache.SetCacheSize(0);
				return FALSE;
			}

			m_Cache.SetCacheSize(m_Cache.GetWantedCache());
		}

		return TRUE;
	}


	// talon: 0x10005270.
	DYNA_TEMPLATE
	void CMoArray<T, C>::_InitArray( DWORD wantedCache )
	{
		m_pArray = NULL;
		m_nElements = 0;

		m_Cache.SetWantedCache((WORD)wantedCache);
		m_Cache.SetCacheSize(0);
	}



	// talon: 0x100099a0 (DVector), 0x10002730 (AnimKeyFrame, NoCache).
	DYNA_TEMPLATE
	T *CMoArray<T, C>::_AllocateTArray( DWORD nElements )
	{
		return new T[nElements];
	}



	// talon: 0x10009980.
	DYNA_TEMPLATE
	void CMoArray<T, C>::_DeleteAndDestroyArray()
	{
		delete [] m_pArray;
		m_pArray = NULL;

		m_Cache.SetCacheSize(0);
	}


#endif
