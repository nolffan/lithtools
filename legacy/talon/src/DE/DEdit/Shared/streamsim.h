//------------------------------------------------------------------
//
//	FILE	  : streamsim.h
//
//	PURPOSE	  : Streams on files and on memory, for the tools.
//
//------------------------------------------------------------------
// talon: the 1998 stream module, as TProcessor.exe (1998-05-31) has it
// talon: (0x00433d90..0x004342e0, after RaySelecter; the debug
// talon: Processor.exe of os_ltdev has it at dbg 0x00439160..0x004396a0,
// talon: before the threads). The file name is the 2001 one
// talon: (src/LT2/tools/sharedNOLF/engine/streamsim.h), whose
// talon: streamsim_Open does the same thing with a class. In 1998 a stream is
// talon: a C structure of function pointers. Its name, DStream, is the one
// talon: that the LithTech SDK of 1998-12 (ltsdk242, dstream.h) gives to the
// talon: C++ class that follows it; the slot names are from that class.
// talon: The other names are ours where the comments say so.
// talon:
// talon: streamsim_Open allocates 0x24 bytes (0x004341ee) and sets the
// talon: slots 0x00..0x18; the memory stream allocates 0x34 (0x0043425a),
// talon: clears it and sets the same slots. Neither sets slot 0x1c.

#ifndef __STREAMSIM_H__
#define __STREAMSIM_H__


	typedef struct DStream_t DStream;

	struct DStream_t
	{
		void			(*Read)(DStream *pStream, void *pData, unsigned long size);			// +0x00
		void			(*ReadString)(DStream *pStream, char *pStr, unsigned long maxLen);	// +0x04: a WORD length, then the characters
		void			(*Write)(DStream *pStream, void *pData, unsigned long size);		// +0x08
		void			(*WriteString)(DStream *pStream, char *pStr);						// +0x0c
		int				(*ErrorStatus)(DStream *pStream);									// +0x10: 0 = no error
		void			(*SeekTo)(DStream *pStream, unsigned long offset);					// +0x14
		unsigned long	(*GetPos)(DStream *pStream);										// +0x18
		unsigned long	(*GetLen)(DStream *pStream);										// +0x1c: talon: not set by this module; name from 1998-12
	};


	// File streams. gettextureinfo opens one (0x00416bbb) and closes it
	// (0x00416d2c). talon: the close function's name is ours.
	DStream*	streamsim_Open(const char *pFilename, const char *pAccess);	// 0x004341c0
	void		streamsim_Close(DStream *pStream);								// 0x00434230

	// Memory streams. talon: nothing in TProcessor.exe calls them; the
	// talon: names are ours.
	DStream*	streamsim_OpenMemStream();										// 0x00434250
	void		streamsim_CloseMemStream(DStream *pStream);						// 0x004342b0


#endif  // __STREAMSIM_H__
