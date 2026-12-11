#ifndef __GOODLINKLIST_H__
#define __GOODLINKLIST_H__

	// talon: the 1998 CGLinkedList, as TProcessor.exe (1998-05-31) and the
	// talon: debug Processor.exe of 1998-05-01 use it. It has no GenList base
	// talon: and no vtable: it is 8 bytes, the count at +0 and the head at +4
	// talon: (CWorldNode::m_Children, 0x004371e6). The list is intrusive: an
	// talon: element derives from CGLLNode, so a T converts to a GPOS with a
	// talon: base class conversion (+4 in CWorldNode, which has a vtable).
	// talon: The 2001 copy adds the GenList implementation and
	// talon: GLinkedList_FindElementMemcmp. The ASSERT in RemoveAt is on
	// talon: line 218, as the debug exe shows (0x0043d0b8).

	#include "stdlithdefs.h"


	#ifndef ASSERT
		#define ASSERT
	#endif

	#ifndef DWORD
		#define DWORD	unsigned long
	#endif

	class CGLLNode
	{
		public:
			CGLLNode	*m_pGPrev, *m_pGNext;
	};

	typedef CGLLNode*	GPOS;


	template<class T>
	class CGLinkedList
	{
	public:

					CGLinkedList()
					{
						m_nElements = 0;
						m_pHead = NULL;
					}

					~CGLinkedList()
					{
						RemoveAll();
					}

		inline void	Term() {RemoveAll();}

			operator DWORD() {return m_nElements;}
			operator GPOS() { return m_pHead; }

		DWORD		GetCount()	const		{ return m_nElements; }
		DWORD		GetSize()	const		{ return m_nElements; }
		int			IsEmpty()	const		{ return !m_pHead; }

		inline T		GetHead()	const;
		inline T		GetTail()	const;

		inline T		RemoveHead();
		inline T		RemoveTail();

		inline void		Append(T newTail)
		{
			AddTail(newTail);
		}

		inline GPOS		AddHead( T newHead );
		inline GPOS		AddTail( T newTail );

		inline void		RemoveAll();

		GPOS		GetHeadPosition()	const	{ return m_pHead; }
		GPOS		GetTailPosition()	const	{ return (m_pHead ? m_pHead->m_pGPrev : NULL); }

		inline T		GetNext( GPOS &pos )	const;
		inline T		GetPrev( GPOS &pos )	const;

		inline T		GetAt( GPOS pos ) const;

		inline void		RemoveAt( GPOS pos );

		GPOS		InsertBefore( GPOS pos, T el );
		GPOS		InsertAfter( GPOS pos, T el );

		// Find and compare with T::operator==.
		GPOS		Find( T searchFor, DWORD *pIndex=NULL )			const;
		DWORD		FindElement( T searchFor, GPOS *pPos=NULL )		const;

		GPOS		FindIndex( DWORD index )						const;

		// Copy the source list.  This also calls _Term_ on theList.
		void		StealList(CGLinkedList<T> &theList);

	protected:

		DWORD			m_nElements;
		CGLLNode		*m_pHead;
	};


	template<class T>
	inline T CGLinkedList<T>::GetHead() const
	{
		return (T)m_pHead;
	}


	template<class T>
	inline T CGLinkedList<T>::GetTail() const
	{
		return (T)m_pHead->m_pGPrev;
	}


	template<class T>
	inline T CGLinkedList<T>::GetNext( GPOS &pos ) const
	{
		T			ret = (T)pos;

		if( pos->m_pGNext == m_pHead )
			pos = NULL;
		else
			pos = pos->m_pGNext;

		return ret;
	}


	template<class T>
	inline T CGLinkedList<T>::GetPrev( GPOS &pos ) const
	{
		T			ret = (T)pos;

		if( pos->m_pGPrev == m_pHead )
			pos = NULL;
		else
			pos = pos->m_pGPrev;

		return ret;
	}


	template<class T>
	inline T CGLinkedList<T>::RemoveHead()
	{
		T	ret;

		ret = (T)m_pHead;
		RemoveAt( m_pHead );

		return ret;
	}


	template<class T>
	inline T CGLinkedList<T>::RemoveTail()
	{
		T	ret;

		ret = (T)m_pHead->m_pGPrev;
		RemoveAt( m_pHead->m_pGPrev );

		return ret;
	}


	template<class T>
	inline GPOS CGLinkedList<T>::AddHead( T newHead )
	{
		if( m_pHead )
		{
			return InsertBefore( m_pHead, newHead );
		}
		else
		{
			GPOS pNewHead = newHead;

			pNewHead->m_pGNext = newHead;
			pNewHead->m_pGPrev = newHead;

			m_pHead = newHead;
			++m_nElements;

			return m_pHead;
		}
	}


	template<class T>
	inline GPOS CGLinkedList<T>::AddTail( T newTail )
	{
		if( m_pHead )
			return InsertAfter( m_pHead->m_pGPrev, newTail );
		else
			return AddHead( newTail );
	}


	template<class T>
	inline void CGLinkedList<T>::RemoveAll()
	{
		m_pHead = NULL;
		m_nElements = 0;
	}


	template<class T>
	inline T CGLinkedList<T>::GetAt( GPOS pos ) const
	{
		return (T)pos;
	}


	template<class T>
	inline void CGLinkedList<T>::RemoveAt( GPOS pos )
	{
		ASSERT( m_nElements > 0 );

		pos->m_pGPrev->m_pGNext = pos->m_pGNext;
		pos->m_pGNext->m_pGPrev = pos->m_pGPrev;

		if( pos == m_pHead )
			m_pHead = m_pHead->m_pGNext;

		--m_nElements;
		if( m_nElements == 0 )
			m_pHead = NULL;
	}


	// talon: 0x004120f0 (CGLinkedList<CWorldNode*>). Each use of el as a
	// talon: GPOS is a base class conversion, so it tests el for NULL.
	template<class T>
	GPOS CGLinkedList<T>::InsertBefore( GPOS pos, T el )
	{
		pos->m_pGPrev->m_pGNext = el;
		el->m_pGPrev = pos->m_pGPrev;
		el->m_pGNext = pos;
		pos->m_pGPrev = el;

		++m_nElements;
		if( el->m_pGNext == m_pHead )
			m_pHead = el;

		return el;
	}


	// talon: 0x00412170 (CGLinkedList<CWorldNode*>). Intel C/C++ 2.4 (/O2)
	// talon: makes this function and InsertBefore byte for byte.
	template<class T>
	GPOS CGLinkedList<T>::InsertAfter( GPOS pos, T el )
	{
		pos->m_pGNext->m_pGPrev = el;
		el->m_pGNext = pos->m_pGNext;
		el->m_pGPrev = pos;
		pos->m_pGNext = el;

		++m_nElements;
		return el;
	}


	// talon: the debug exe's copy is 0x00420d30.
	template<class T>
	GPOS CGLinkedList<T>::Find( T searchFor, DWORD *pIndex )	const
	{
		T			pCur;
		DWORD		index = 0;

		if( m_pHead )
		{
			pCur = (T)m_pHead;
			do
			{

				if( pCur == searchFor )
				{
					if( pIndex )
						*pIndex = index;

					return pCur;
				}

				pCur = (T)pCur->m_pGNext;
				++index;

			} while( pCur != (T)m_pHead );
		}

		if( pIndex )
			*pIndex = BAD_INDEX;

		return NULL;
	}


	// talon: the debug exe's copy is 0x00420dc0.
	template<class T>
	DWORD CGLinkedList<T>::FindElement( T searchFor, GPOS *pPos ) const
	{
		GPOS	pos;
		DWORD	index;

		pos = Find( searchFor, &index );

		if( pPos )
			*pPos = pos;

		return index;
	}


	template<class T>
	GPOS CGLinkedList<T>::FindIndex( DWORD index )	const
	{
		T			pCur;

		if( index >= m_nElements )
			return NULL;

		pCur = (T)m_pHead;
		do
		{

			if( index == 0 )
				return pCur;

			pCur = (T)pCur->m_pGNext;
			--index;

		} while( pCur != (T)m_pHead );

		return NULL;
	}


	template<class T>
	void CGLinkedList<T>::StealList(CGLinkedList<T> &theList)
	{
		m_pHead = theList.m_pHead;
		m_nElements = theList.m_nElements;
		theList.Term();
	}



	// Useful template function if your linked list is made up of pointers.
	template<class T>
	void GDeleteAndRemoveElements( CGLinkedList<T> &theList)
	{
		GPOS		pos;

		for(pos=theList.GetHeadPosition(); pos != NULL;)
			delete (T)(theList.GetNext(pos));

		theList.RemoveAll();
	}


#endif // __GOODLINKLIST_H__
