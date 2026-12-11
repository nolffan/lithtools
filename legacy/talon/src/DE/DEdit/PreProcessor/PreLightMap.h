//------------------------------------------------------------------
//
//	FILE	  : PreLightMap.h
//
//	PURPOSE	  : Defines the light map classes of the preprocessor.
//
//	CREATED	  : September 30 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------
// talon: the 1998 light map, as TProcessor.exe (1998-05-31) has it. The
// talon: file name, the header and the names are the 2001 processor's
// talon: (src/LT2/tools/PreProcessor/PreLightMap.h), where the 1998 item is
// talon: clearly the same. The 1998 CFullLightMap is smaller: no ambient
// talon: flag, no bounds, and the samples are CVectors (12 bytes: the
// talon: array's _AllocateTArray, 0x00405310, allocates 12 bytes for
// talon: each element). CLightMapMaker has two of them at +0x70.

#ifndef __PRELIGHTMAP_H__
	#define __PRELIGHTMAP_H__


	#include "PreprocessorBase.h"


	// Used temporarily for each polygon.
	// talon: 0x14 bytes (the vector constructor 0x0043ba30 in the
	// talon: CLightMapMaker constructor, 0x00419830). Its constructor is
	// talon: 0x0041efc0 (the array with a cache of 5, then the size) and
	// talon: its destructor 0x0041ef30.
	class CFullLightMap
	{
		public:

								CFullLightMap() : m_Map(5)
								{
									m_Width = m_Height = 0;
								}

			// talon: inline in the lightmap maker (0x0041b682).
			void				SetSize( DWORD width, DWORD height )
			{
				if((width*height) > m_Map.GetSize())
				{
					m_Map.SetSize(width*height);
				}

				m_Width		= width;
				m_Height	= height;
			}

			// Fills the map with one color (0x00421bd0).
			void				ColorFill( CVector color );

			// talon: 0x00421c40 (dbg 0x00423600). The color at (u, v) (0..1
			// talon: across the map), interpolated between the four nearest
			// talon: samples. At the last row or column it gives the nearest
			// talon: sample. Nothing in the image calls it. The name is ours.
			CVector				GetInterpolatedColor( PReal u, PReal v );


		public:

			DWORD				m_Width, m_Height;	// +0x00, +0x04

			// The size of this is m_Width*m_Height.
			CMoArray<CVector>	m_Map;				// +0x08
	};

	typedef char TALON_SIZE_CFullLightMap[sizeof(CFullLightMap) == 0x14 ? 1 : -1];


#endif  // __PRELIGHTMAP_H__
