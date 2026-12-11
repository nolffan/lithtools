//------------------------------------------------------------------
//
//	FILE	  : LightMapMaker.h
//
//	PURPOSE	  : Defines the CLightMapMaker class, which lights the
//              world.
//
//------------------------------------------------------------------
// talon: what Processing (LightWorld, 0x00430350) uses of LightMapMaker.cpp,
// talon: as TProcessor.exe (1998-05-31) has it. The file name is from the
// talon: debug Processor.exe's assert ("LightMapMaker.cpp", dbg 0x0041d926);
// talon: the class and function names are the 2001 processor's
// talon: (LightMapMaker.h), where the 1998 function is clearly the same.
// talon: The class's functions start before the map's LightMapMaker row
// talon: (0x00419f10): the constructor is 0x00419830, and Process
// talon: (0x004199b0) calls 0x0041abb0 on the same object.
// talon:
// talon: The class has no destructor of its own: Processing's COMDAT
// talon: 0x004325e0 destroys m_Unknown_70 (the vector destructor, with
// talon: 0x0041ef30) and m_Unknown_64 (0x0041ea60), as the compiler does.

#ifndef __LIGHTMAPMAKER_H__
#define __LIGHTMAPMAKER_H__

	#include "PreprocessorBase.h"
	#include "PreLightMap.h"


	// talon: the 2001 value (the double 0x3ff921fb60000000: a float pi/2
	// talon: made a double, 0x0041a125).
	#ifndef MATH_HALFPI
	#define MATH_HALFPI		1.5707963267949f
	#endif


	class CPreWorld;
	class CPrePoly;
	class CPrePolyIndexList;
	class CPolyVert;
	class CEditRegion;
	class TLightDef;


	// A light (talon: the 1998 one: 0x88 bytes, `new` 0x0041a00e..,
	// talon: 0x00419f19; its constructor is inline, 0x0041a125). The
	// talon: names and the order are the 2001 CLightDef's: with PReal
	// talon: double, the fields are at the same places.
	class CLightDef
	{
		public:

							CLightDef()
							{
								m_InnerColor.Init(0.0f, 0.0f, 0.0f);
								m_OuterColor.Init(0.0f, 0.0f, 0.0f);
								m_Pos.Init(0.0f, 0.0f, 0.0f);
								m_MaxDist = m_MaxDistSqr = 0.0f;
								m_bClip = TRUE;
								m_FOV = MATH_HALFPI;
								m_BrightScale = 1.0f;
							}

			PVector			m_Direction;	// +0x00
			PVector			m_Pos;			// +0x18
			PVector			m_InnerColor;	// +0x30
			PVector			m_OuterColor;	// +0x48
			PReal			m_FOV;			// +0x60. Of a directional light, in radians.
			PReal			m_BrightScale;	// +0x68
			PReal			m_MaxDist;		// +0x70
			PReal			m_MaxDistSqr;	// +0x78
			BOOL			m_bClip;		// +0x80. Should this light clip against walls?
			BOOL			m_bDirectional;	// +0x84
	};

	typedef char TALON_SIZE_CLightDef[sizeof(CLightDef) == 0x88 ? 1 : -1];


	class CLightMapMaker
	{
		public:

								CLightMapMaker();		// 0x00419830

			// talon: 0x004198f0. LightWorld gives (pRegion, pPreWorld,
			// talon: !g_pGlobs->m_bUnderSample, &g_pGlobs->m_AmbientLight,
			// talon: g_pGlobs->m_bClipLight, 0x0042fae0). Always returns
			// talon: TRUE. The names of the third argument and of +0x50,
			// talon: +0x58 are ours: with it, both doubles are -8.0, else 0.0.
			BOOL				Init(CEditRegion *pRegion, CPreWorld *pWorld,
									BOOL bFullSample, CVector *pAmbientLight,
									BOOL bClipLight, void (*ProgressFn)(float fPercent));

			void				Term();					// 0x00419970
			BOOL				Process();				// 0x004199b0; talon: the return value is not tested


			// talon: 0x00419f10. Adds a light for a texture light on pPoly
			// talon: at pos (the 2001 name and arguments).
			void				AddLightDef(TLightDef *pLightDef, PVector pos, CPrePoly *pPoly);

			// talon: 0x0041a190. A light for each texture light of each
			// talon: poly ("Created %d texture lights.").
			void				GetTextureLights();

			// talon: 0x0041abb0. The texture lights, then the Light,
			// talon: DirLight and GlobalDirLight objects of the region.
			void				GetLightDefs();


			// talon: 0x0041b5f0. Lights one poly into m_pLightMap and
			// talon: returns it (Process, 0x00419aec). The name is ours.
			CFullLightMap*		LightPoly(CPrePoly *pPoly);

			// talon: 0x0041bd70. Sets the vertex's colour from the ambient
			// talon: light and the lights (Process, 0x00419d9a). The 2001
			// talon: name; 1998 has no bClip argument.
			void				LightVertex(CPolyVert *pVert);

			// talon: 0x0041c670. The light map's size in samples for a
			// talon: poly's light map size: one sample each 20 units, plus
			// talon: one (two with m_bFullSample). The name is ours.
			void				GetLightMapSize(DWORD lmWidth, DWORD lmHeight,
									DWORD &width, DWORD &height);

			// talon: 0x0041c6c0. The 2001 name.
			BOOL				LightTouchesPoly(CLightDef *pLight, CPrePoly *pPoly);

			// talon: declared by part B, which calls them (0x0041b821,
			// talon: 0x0041bcff, 0x0041bd38, 0x0041bd4c). The names are the
			// talon: 2001 ones; part C defines them.
			void				ApplyLightToPoly(CLightDef *pLight, CPrePoly *pPoly,
									DWORD width, DWORD height);		// 0x0041c990
			void				ClampMapValues(CFullLightMap *pMap,
									DWORD nSamplesU, DWORD nSamplesV);	// 0x0041e540
			void				ConvertMap(CFullLightMap *pIn,
									CPrePolyIndexList *pOut);		// 0x0041e5c0
			void				DownSample(CFullLightMap *pIn, CFullLightMap *pOut);	// 0x0041e5f0
			// talon: 0x0041e820. The 16-bit (5-6-5) light map of the
			// talon: samples. The name is ours.
			void				MakeLightMapData(CFullLightMap *pIn,
									CPrePolyIndexList *pOut);

		public:

			CPreWorld			*m_pWorld;				// +0x00 (Process reads m_pWorld->m_RootNode, 0x00419a04)
			CEditRegion			*m_pRegion;				// +0x04; talon: name ours
			void				(*m_ProgressFn)(float fPercent);	// +0x08 (Term clears it)
			CVector				m_AmbientLight;			// +0x0c (three DWORDs copied, 0x00419933)
			BOOL				m_bClipLight;			// +0x18
			// talon: +0x1c..+0x4f: the "GlobalDirLight" object
			// talon: (0x0041ac89): its InnerColor (+0x1c), OuterColor
			// talon: (+0x28) and Pos (+0x34) properties, and the direction
			// talon: from Pos to the world's centre (+0x40). LightPoly
			// talon: (0x0041b9ad) uses the colours and the direction for
			// talon: the surfaces with flag 0x800. The names are ours.
			CVector				m_GlobalInnerColor;		// +0x1c
			CVector				m_GlobalOuterColor;		// +0x28
			CVector				m_GlobalPos;			// +0x34
			CVector				m_GlobalDir;			// +0x40
			DWORD				m_Unknown_4c;			// talon: +0x4c, not known yet (or padding before the doubles)
			double				m_Unknown_50;			// talon: +0x50, -8.0 or 0.0 (Init)
			double				m_Unknown_58;			// talon: +0x58, -8.0 or 0.0 (Init)
			BOOL				m_bFullSample;			// +0x60 (Init's third argument); talon: name ours
			// talon: +0x64, cache 5 (0x0041e940). The lights: AddLightDef
			// talon: appends each one (0x00419f57).
			CMoArray<CLightDef*>	m_LightDefs;

			// talon: +0x70 (the vector constructor 0x0043ba30, 2 x 0x14).
			// talon: Process gives each 0x1000 samples (0x00419a2c). Names
			// talon: ours.
			CFullLightMap		m_LightMaps[2];

			// talon: +0x98: &m_LightMaps[1] when m_bFullSample is FALSE,
			// talon: else &m_LightMaps[0] (0x0041b64f). Name ours.
			CFullLightMap		*m_pLightMap;

			// talon: +0x9c. 0x0041b5f0 clears it and adds to it; Process
			// talon: adds it for each poly of a surface (0x00419b05). Name
			// talon: ours.
			CVector				m_PolyColor;

			DWORD				m_Unknown_a8;			// talon: +0xa8, 0 at 0x0041b607; not known yet

			DWORD				m_Unknown_ac;			// talon: +0xac, not known yet
	};
	// talon: LightWorld (0x00430350): the object at ebp-0xc0, the EH state at
	// talon: ebp-0x10.
	typedef char TALON_SIZE_CLightMapMaker[sizeof(CLightMapMaker) == 0xb0 ? 1 : -1];

	// talon: 0x0041f230 (Processing calls it, 0x0043200e: "Changed %d
	// talon: polies to gouraud"). The name is ours.
	DWORD	LightmapToGouraud(CPreWorld *pWorld);

#endif  // __LIGHTMAPMAKER_H__
