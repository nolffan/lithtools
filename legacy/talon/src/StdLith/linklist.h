#ifndef __LINKLIST_STDLITH_H__
#define __LINKLIST_STDLITH_H__


	// talon: the 1998 CLinkedList, as TProcessor.exe (1998-05-31) and the
	// talon: debug Processor.exe of 1998-05-01 use it. It has no GenList base
	// talon: and no vtable: it is 8 bytes, the count at +0 and the head at +4
	// talon: (CEditRegion::m_Brushes, 0x0041229c). All lists of all types
	// talon: take their links from one struct bank (TProcessor 0x00459ec0,
	// talon: the debug exe 0x005045c0) with a count of the lists that use it
	// talon: (0x00459edc). The constructor makes the bank when the count is
	// talon: zero (0x00412276, 0x004217da), the destructor frees it when the
	// talon: count goes back to zero (0x0041238f, 0x0042187d). The names of
	// talon: the bank and its count are ours. The 2001 copy keeps an
	// talon: ObjectBank in each list and adds the GenList implementation.
	// talon: The ASSERT in RemoveAt is on line 255, as the debug exe shows
	// talon: (0x00418b5e).
	// talon:
	// talon: Intel C/C++ 2.4 (/O2) makes these COMDATs byte for byte:
	// talon: AddHead 0x00415040, AddTail 0x004150a0, RemoveAll 0x004150e0,
	// talon: InsertAfter 0x00415110 and RemoveAt 0x0041fac0. The constructor
	// talon: and the destructor are inline (0x00412276, 0x0041238f).
	// talon:
	// talon: The links come from sb_Allocate and go back with sb_Free
	// talon: (struct_bank.h). In the debug exe, sb_Free fills the link with
	// talon: 0xea first (0x00418b21); sb_Allocate has the ASSERT on line 66
	// talon: of struct_bank.h (0x00418a45).

	#include "stdlithdefs.h"
	#include "struct_bank.h"


	#ifndef ASSERT
		#define ASSERT
	#endif

	#ifndef DWORD
		#define DWORD	unsigned long
	#endif


	typedef void*	LPOS;



	template<class T>
	class CLLNode
	{
		public:

			CLLNode<T>		*m_pPrev;
			CLLNode<T>		*m_pNext;
			T				m_pData;
	};


	// The links of all the lists.
	extern StructBank	g_LinkListBank;
	extern DWORD		g_LinkListBankRefCount;

	#define LINKLIST_LINKSIZE		12
	#define LINKLIST_CACHESIZE		50


	template<class T>
	class CLinkedList
	{
	public:

					CLinkedList()
					{
						if(!g_LinkListBankRefCount)
							sb_Init(&g_LinkListBank, LINKLIST_LINKSIZE, LINKLIST_CACHESIZE);

						++g_LinkListBankRefCount;
						m_nElements = 0;
						m_pHead = NULL;
					}

					~CLinkedList()
					{
						RemoveAll();

						--g_LinkListBankRefCount;
						if(!g_LinkListBankRefCount)
							sb_Term(&g_LinkListBank);
					}

		DWORD		GetSize() const		{ return m_nElements; }
		DWORD		GetCount() const		{ return m_nElements; }
		int			IsEmpty()  const		{ return !m_pHead; }

					operator LPOS() {return GetHeadPosition();}
					operator unsigned long() {return m_nElements;}

		T&			GetHead()				{ return m_pHead->m_pData; }
		T			GetHead()	const		{ return m_pHead->m_pData; }

		T&			GetTail()				{ return m_pHead->m_pPrev->m_pData; }
		T			GetTail()	const		{ return m_pHead->m_pPrev->m_pData; }

		T			RemoveHead();
		T			RemoveTail();

		LPOS		Append(T toAppend) {return AddTail(toAppend);}
		LPOS		AddHead( T newHead );
		LPOS		AddTail( T newTail );

		void		RemoveAll();

		LPOS			GetHeadPosition()	const	{ return m_pHead; }
		LPOS			GetTailPosition()	const	{ return (m_pHead ? m_pHead->m_pPrev : NULL); }

		// talon: the address of the data first, the data last, and pos
		// talon: read again in the else (EditRegion 0x00413f50, 0x0041404e;
		// talon: RaySelecter's ReplaceTextures 0x00433a0c..0x00433a27).
		inline T&		GetNext( LPOS &pos ) const
		{
			T &ret = ((CLLNode<T>*)pos)->m_pData;

			if( ((CLLNode<T>*)pos)->m_pNext == m_pHead )
				pos = NULL;
			else
				pos = ((CLLNode<T>*)pos)->m_pNext;

			return ret;
		}

		inline T		GetPrev( LPOS &pos ) const
		{
			CLLNode<T> *pLink = ((CLLNode<T>*)pos);
			T ret = pLink->m_pData;

			if( pLink == m_pHead )
				pos = NULL;
			else
				pos = pLink->m_pPrev;

			return ret;
		}

		T&			GetAt( LPOS &lPos )	const		{ return ((CLLNode<T>*)lPos)->m_pData; }
		void		SetAt( LPOS &lPos, T el )		{ ((CLLNode<T>*)lPos)->m_pData = el; }

		void		RemoveAt( LPOS lPos );
		BOOL		RemoveElement(T el);

		LPOS			InsertBefore( LPOS lPos, T el );
		LPOS			InsertAfter( LPOS lPos, T el );

		// Find and compare with T::operator==.
		LPOS			Find( T searchFor )			const;
		LPOS			FindIndex( DWORD index )	const;


	protected:

		DWORD		m_nElements;
		CLLNode<T>	*m_pHead;
	};



	template<class T>
	T CLinkedList<T>::RemoveHead()
	{
		T	ret;

		ret = m_pHead->m_pData;
		RemoveAt( m_pHead );

		return ret;
	}


	template<class T>
	T CLinkedList<T>::RemoveTail()
	{
		T	ret;

		ret = m_pHead->m_pPrev->m_pData;
		RemoveAt( m_pHead->m_pPrev );

		return ret;
	}


	// talon: 0x00415040 and 0x0040a270 (two types), the debug exe's copy is
	// talon: 0x004189e0. RETAIL BUG: when the list is not empty, the tail's
	// talon: m_pNext stays on the old head, so the ring is broken. TProcessor
	// talon: calls AddHead only on an empty list (AddTail, 0x004150a0).
	template<class T>
	LPOS CLinkedList<T>::AddHead( T newHead )
	{
		CLLNode<T> *pNew;

		pNew = (CLLNode<T>*)sb_Allocate(&g_LinkListBank);
		pNew->m_pData = newHead;

		if( m_pHead )
		{
			pNew->m_pNext = m_pHead;
			pNew->m_pPrev = m_pHead->m_pPrev;
			m_pHead->m_pPrev = pNew;
		}
		else
		{
			pNew->m_pNext = pNew;
			pNew->m_pPrev = pNew;
		}

		++m_nElements;
		m_pHead = pNew;
		return m_pHead;
	}


	// talon: 0x004150a0 and 0x0040a2d0.
	template<class T>
	LPOS CLinkedList<T>::AddTail( T newTail )
	{
		if( m_pHead )
			return InsertAfter( (LPOS)m_pHead->m_pPrev, newTail );
		else
			return AddHead( newTail );
	}


	// talon: 0x004150e0 and 0x00421a80, the debug exe's copy is 0x00418aa0.
	template<class T>
	void CLinkedList<T>::RemoveAll()
	{
		CLLNode<T>	*pCur, *pNext;

		if( m_pHead )
		{
			pCur = m_pHead;
			do
			{
				pNext = pCur->m_pNext;
				sb_Free(&g_LinkListBank, pCur);
				pCur = pNext;
			} while( pCur != m_pHead );

			m_nElements = 0;
			m_pHead = NULL;
		}
	}


	// talon: 0x0041fac0, the debug exe's copy is 0x00418af0.
	template<class T>
	void CLinkedList<T>::RemoveAt( LPOS lPos )
	{
		CLLNode<T>		*pNode = (CLLNode<T>*)lPos;

		ASSERT( m_nElements > 0 );

		pNode->m_pPrev->m_pNext = pNode->m_pNext;
		pNode->m_pNext->m_pPrev = pNode->m_pPrev;

		if( pNode == m_pHead )
			m_pHead = m_pHead->m_pNext;

		sb_Free(&g_LinkListBank, pNode);

		--m_nElements;
		if( m_nElements == 0 )
			m_pHead = NULL;
	}


	template<class T>
	BOOL CLinkedList<T>::RemoveElement(T el)
	{
		LPOS pos;

		pos = Find(el);
		if(pos)
		{
			RemoveAt(pos);
			return TRUE;
		}
		else
		{
			return FALSE;
		}
	}


	template<class T>
	LPOS CLinkedList<T>::InsertBefore( LPOS lPos, T el )
	{
		CLLNode<T> *pNode, *pNew;

		pNew = (CLLNode<T>*)sb_Allocate(&g_LinkListBank);
		pNode = (CLLNode<T>*)lPos;

		pNew->m_pData = el;
		pNew->m_pNext = pNode;
		pNew->m_pPrev = pNode->m_pPrev;
		pNew->m_pPrev->m_pNext = pNew->m_pNext->m_pPrev = pNew;

		++m_nElements;
		if( pNew->m_pNext == m_pHead )
			m_pHead = pNew;

		return pNew;
	}


	// talon: 0x00415110 and 0x0040a310, the debug exe's copy is 0x00418b80.
	template<class T>
	LPOS CLinkedList<T>::InsertAfter( LPOS lPos, T el )
	{
		CLLNode<T> *pNode, *pNew;

		pNew = (CLLNode<T>*)sb_Allocate(&g_LinkListBank);
		pNode = (CLLNode<T>*)lPos;

		pNew->m_pData = el;
		pNew->m_pNext = pNode->m_pNext;
		pNew->m_pPrev = pNode;
		pNew->m_pPrev->m_pNext = pNew->m_pNext->m_pPrev = pNew;

		++m_nElements;
		return pNew;
	}


	template<class T>
	LPOS CLinkedList<T>::Find( T searchFor ) const
	{
		CLLNode<T>	*pCur;

		if( m_pHead )
		{
			pCur = m_pHead;
			do
			{
				if( pCur->m_pData == searchFor )
					return pCur;

				pCur = pCur->m_pNext;
			} while( pCur != m_pHead );
		}

		return NULL;
	}


	template<class T>
	LPOS CLinkedList<T>::FindIndex( DWORD index )	const
	{
		CLLNode<T>	*pCur;

		if( index >= m_nElements )
			return NULL;

		pCur = m_pHead;
		do
		{
			if( --index == 0 )
				return pCur;

			pCur = pCur->m_pNext;
		} while( pCur != m_pHead );

		return NULL;
	}


	// Useful template function if your linked list is made up of pointers.
	template<class T>
	void DeleteAndRemoveElements(CLinkedList<T> &theList)
	{
		LPOS lPos;

		for( lPos=theList.GetHeadPosition(); lPos != NULL; )
			delete theList.GetNext(lPos);

		theList.RemoveAll();
	}


#endif // __LINKLIST_STDLITH_H__
