//------------------------------------------------------------------
//
//	FILE	  : EditPoly.h
//
//	PURPOSE	  : Defines the CEditPoly class.
//
//------------------------------------------------------------------
// talon: the 1998 class, as TProcessor.exe (1998-05-31) has it: 0x84 bytes
// talon: (CEditBrush::LoadTBW, 0x0040b9c0, does new(0x84) and calls
// talon: CEditPoly(CEditBrush*)), with a vtable (0x00455170, one slot:
// talon: CopyAttributes, 0x00411360). The destructor is not virtual (its
// talon: scalar deleting destructor, 0x0040f2e0, is called directly).
// talon: EditPoly.cpp is 0x00410b30..0x00411ed0 (the map has it inside
// talon: "EditObjects"): first DeleteAndClearArray for the triangles
// talon: (0x00410b30, a template instance), then the constructors with the
// talon: texture name "Default", and the static initializer of the texture
// talon: planes at the end (0x00411c00).
// talon:
// talon: The ctors clear the fields in this order: +0x48, +0x60, +0x78,
// talon: +0x64, +0x68, +0x6c, +0x70, +0x44, +0x40, +0x5c, +0x58, +0x50, +0x3c,
// talon: +0x54, +0x4c, the bytes +0x2d, +0x2e, +0x2c, then +0x74, +0x82,
// talon: +0x24, +0x28, +0x20, +0x7c (0x00410be9..0x00410c3b): Intel's
// talon: order, not the source's.
// talon:
// talon: The texture planes (EditPoly.cpp's globals, not declared here):
// talon: g_RightVectors at 0x00459b40 and g_TexturePlanes at 0x00459b88
// talon: (6 CVectors each; the initializer writes g_TexturePlanes first).

#ifndef __EDITPOLY_H__
#define __EDITPOLY_H__

	#include "BasePoly.h"


	class CStringHolder;


	class CEditPoly : public CBasePoly
	{
		public:

			CEditPoly();								// 0x00410b80
			CEditPoly( CEditPoly *pCopyFrom );			// 0x00410c90: CopyEditPoly(pCopyFrom, TRUE)
			CEditPoly( CEditBrush *pBrush );			// 0x00410db0
			~CEditPoly();								// 0x00410ec0: Term()

			void				Term();					// 0x00410f70


		public:

			// talon: 0x00410fb0 (ret 0xc): CBasePoly's load, the floats at
			// talon: +0x6c, +0x70, +0x60, +0x64, +0x68, the DWORD at +0x74, the
			// talon: texture name (ReadString, then the string holder's
			// talon: AddString into +0x78), the WORD at +0x82, the three bytes
			// talon: +0x2c..+0x2e, then SetupBaseTextureSpace. The third
			// talon: argument's use is not known yet (2001: "unused").
			BOOL				LoadEditPolyTBW( CAbstractIO &file, CStringHolder *pStringHolder, DWORD unused );
			void				SaveEditPolyTBW( CAbstractIO &file );		// 0x00411160
			void				SaveTextureInfoTBW( CAbstractIO &file );	// 0x00411240


		public:

			// talon: 0x00411360: the plane, O, P, Q, +0x78, +0x6c, +0x70,
			// talon: +0x60, +0x64, +0x68, the bytes +0x2c..+0x2e, +0x74.
			virtual void		CopyAttributes( CBasePoly *pOther );

			void				DecrementPoints( WORD index );				// 0x00411430
			void				UpdateTriangles();							// 0x00411490
			BOOL				IntersectRay( CEditRay &ray, CReal &t, BOOL bBackface );	// 0x00411520 (no caller)

			// talon: 0x00411590 (ret 8): m_Indices.CopyArray if bCopyIndices,
			// talon: then CopyAttributes (through the vtable), then m_pBrush.
			BOOL				CopyEditPoly( CEditPoly *pPoly, BOOL bCopyIndices=TRUE );

			// talon: 0x004115e0 (no caller): turns m_Indices round until the
			// talon: first index is index (CMoArray<WORD>::FindElement first,
			// talon: 0x0040b440). Name ours.
			void				RotateIndicesTo( WORD index );

			void				Flip();										// 0x00411650
			void				SetupBaseTextureSpace();					// 0x00411700


		public:

			// talon: +0x00..+0x23: CBasePoly.
			// talon: +0x24, +0x28: the BSP children (BackSide, FrontSide).
			// talon: EditBrush's SplitPolyList (0x0040dfc0) walks them as an
			// talon: array (0x0040e181..0x0040e1e3); the brush split indexes
			// talon: 0x20(%esi,%ebx,4) with ebx 1..2 (0x0040d509). The ctors and
			// talon: Term clear them. Name ours.
			CEditPoly			*m_Sides[2];
			BYTE				m_Ambient[3];		// +0x2c: talon: 2001 name (loaded after the WORD at +0x82)
			CMoArray<CBasePoly*>	m_Triangles;	// +0x30 (constructed with (0, 5); UpdateTriangles fills it)
			CVector				O, P, Q;			// +0x3c, +0x48, +0x54: the texture vectors (P = (1,0,0), Q = (0,0,1) in the ctors)
			// talon: the texture alignment that SetupBaseTextureSpace
			// talon: (0x00411700) makes O, P and Q from. The names are ours.
			CReal				m_xOffset;			// +0x60: O += P * m_xOffset
			CReal				m_yOffset;			// +0x64: O += Q * m_yOffset
			CReal				m_Rotation;			// +0x68: P and Q turn this many radians about P x Q
			CReal				m_xScale;			// +0x6c: P *= 1 / m_xScale (1.0 in the ctors)
			CReal				m_yScale;			// +0x70: Q *= 1 / m_yScale (1.0 in the ctors)
			DWORD				m_bOriginAtPt0;		// +0x74: if not 0, O starts at Pt(0), else at (0,0,0)
			char				*m_pTextureName;	// +0x78: "Default" in the ctors (0x0045ebe0)
			void				*m_pUser1;			// +0x7c: talon: 2001 name; PreBrush (0x00420fe9) copies it into its poly's +0x10
			WORD				m_Unknown_80;		// talon: +0x80, not set by the ctors; not known yet
			WORD				m_SurfaceFlags;		// +0x82: the SURF_ flags (2001 name), a WORD loaded after the texture name; 0 in the ctors. ReplaceTextures (0x004338af) compares it with CPreSurface::m_Flags and stores GetBrushType() | it there
	};

	typedef char TALON_SIZE_CEditPoly[sizeof(CEditPoly) == 0x84 ? 1 : -1];


	typedef CMoArray<CEditPoly*> CEditPolyArray;

#endif  // __EDITPOLY_H__
