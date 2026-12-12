// EditSoftRender.cpp - 2001's software renderer, written from the image.
//
// The image has a 16-bit software renderer that Build 69 doesn't:
// 0x429b55..0x42b099, between EditRegion's code and ExportObjFile's, so its
// file sorts between theirs (the file name is ours; the class name is
// DrawBase.h's: "D3DRender and CEditRender derive from this"). It is a
// DrawBase of 0x3c0 bytes that draws into a 16-bit DIB (CUsefulDib) and
// shows it with StretchDIBits. In a perspective view it fills the polies
// with a span buffer, a float 1/z buffer and perspective-correct texture
// coordinates (every 16 pixels); a parallel view draws the lines only.
// dm_CreateNormalDrawMgr (0x42b02b) makes one for a view whose renderer
// isn't Direct3D (CViewRender::RestartRender), and when Direct3D can't be
// started.
//
// The names of the globals, the structures, the members and the functions
// that DrawBase doesn't declare are ours.

#include "bdefs.h"
#include "dedit.h"
#include "d3d.h"		// talon: RGB_MAKE, for DrawBase.h
#include "drawbase.h"
#include "regiondoc.h"
#include "regionview.h"
#include "editpoly.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
#include "usefuldib.h"
#include "texture.h"
#include "dtxmgr.h"
#include "optionsdisplay.h"


// The edge and span pools and the shade tables.
#define MAX_SOFT_EDGES		100
#define MAX_SOFT_SPANS		10000
#define NUM_SHADE_LEVELS	8

// The local arrays.
#define MAX_SOFT_VERTS		512		// 0x4000 bytes of TLVertex
#define MAX_SOFT_PROJECTED	64


// A poly edge, in the scanline buckets and the active edge list (0x28 bytes).
struct SoftEdge
{
	float		m_X;			// 0x00
	float		m_dXdY;			// 0x04
	float		m_OOZ;			// 0x08
	float		m_dOOZdY;		// 0x0c
	DWORD		m_yEnd;			// 0x10
	SoftEdge	*m_pBucketNext;	// 0x14: the next edge that starts on its scanline
	SoftEdge	*m_pNext;		// 0x18: the active edge list
	SoftEdge	*m_pPrev;		// 0x1c
	SoftEdge	*m_pNext2;		// 0x20: only a list head's (ScanPoly)
	SoftEdge	*m_pPrev2;		// 0x24
};

// A scanline span of a poly (0x14 bytes).
struct SoftSpan
{
	DWORD		m_x1;			// 0x00
	DWORD		m_x2;			// 0x04
	float		m_OOZ1;			// 0x08
	float		m_OOZ2;			// 0x0c
	DWORD		m_y;			// 0x10
};

// A poly's gradients in screen space (0x44 bytes).
struct SoftGradients
{
	CVector		m_Normal;		// 0x00: camera space
	float		m_Dist;			// 0x0c
	float		m_OneOverDist;	// 0x10
	float		m_OOZ0;			// 0x14: 1/z at the screen's origin
	float		m_dOOZdX;		// 0x18
	float		m_dOOZdY;		// 0x1c
	float		m_U0;			// 0x20: u/z
	float		m_dUdX;			// 0x24
	float		m_dUdY;			// 0x28
	float		m_V0;			// 0x2c: v/z
	float		m_dVdX;			// 0x30
	float		m_dVdY;			// 0x34
	float		m_dUdX16;		// 0x38: over 16 pixels
	float		m_dVdX16;		// 0x3c
	float		m_dOOZdX16;		// 0x40
};


static SoftEdge	g_SoftEdges[MAX_SOFT_EDGES];					// 0x50a6f8
static float	g_SoftTextureScale;								// 0x50b698: 0.5 for each mipmap offset
static SoftSpan	g_SoftSpans[MAX_SOFT_SPANS];					// 0x50b6a0
static WORD		g_ShadeTables[NUM_SHADE_LEVELS][65536];			// 0x53c3e0: 555 colours at 8 light levels
static BOOL		g_bShadeTablesInit;								// 0x63c3e0


class CEditRender : public DrawBase
{
public:

					CEditRender(CRegionView *pView);
	virtual			~CEditRender();

	void			Init(CRegionView *pView);

	virtual void	Draw();
	virtual void	Resize(int width, int height);
	virtual void	Term();

	virtual void	DrawFlatPoly2(TLVertex *pPoints, DWORD nPoints, CVector *pNormal, COLORREF color);
	virtual void	DrawTexturedPoly(CEditPoly *pPoly);
	virtual void	DrawLine(TLVertex *pVerts);
	virtual void	DrawVert(CVector &pos, DWORD borderColor, DWORD fillColor, int nSize);

	// Slot 10: the poly's surface colour box (COptionsDisplay's
	// m_bShowSurfaceColor).
	virtual void	Unknown_28(void *p);

private:

	void			SetupZGradients(CVector *pNormal, CVector *pPt, SoftGradients *pGrad);
	void			SetupPolyZGradients(CEditPoly *pPoly, SoftGradients *pGrad);
	BOOL			ScanPoly(TLVertex *pPoints, WORD nPoints, DWORD *pnSpans);
	BOOL			ScanEditPoly(CEditPoly *pPoly, DWORD *pnSpans);
	void			SetupTextureGradients(CEditPoly *pPoly, SoftGradients *pGrad, CTexture *pTexture);
	void			ClearDib();
	void			InitShadeTables();
	void			SetupBuffers(DWORD width, DWORD height);

public:

	CMoArray<uint8>		m_Log2;			// 0x30: log2 of each power of 2 up to the largest texture size
	CUsefulDib			m_Dib;			// 0x44
	CMoArray<float>		m_ZBuffer;		// 0x374: 1/z
	CMoArray<SoftEdge*>	m_EdgeTable;	// 0x388: the edges that start on each scanline
	CDibMgr				*m_pDibMgr;		// 0x39c
	DWORD				m_Width;		// 0x3a0
	DWORD				m_Height;		// 0x3a4
	float				m_fWidth;		// 0x3a8
	float				m_fHeight;		// 0x3ac
	float				m_HalfWidth;	// 0x3b0
	float				m_HalfHeight;	// 0x3b4
	float				m_InvHalfWidth;	// 0x3b8
	float				m_InvHalfHeight;// 0x3bc
};


// 0x429b55
void CEditRender::DrawLine(TLVertex *pVerts)
{
	m_Dib.StartPen(0, 0, RGB(GetBValue(pVerts->color), GetGValue(pVerts->color), GetRValue(pVerts->color)));
	m_Dib.DrawLine(pVerts[0].m_Vec, pVerts[1].m_Vec);
	m_Dib.End(1);
}


// 0x429b95: 1/z over the screen, from the poly's plane in camera space.
void CEditRender::SetupZGradients(CVector *pNormal, CVector *pPt, SoftGradients *pGrad)
{
	float dist, oneOverDist, dOOZdY;
	CVector pt;

	pGrad->m_Normal = *pNormal;
	pt = *pPt;

	dist = pt.z * pGrad->m_Normal.z + pt.x * pGrad->m_Normal.x + pt.y * pGrad->m_Normal.y;
	pGrad->m_Dist = dist;

	oneOverDist = 1.0f / dist;
	pGrad->m_OneOverDist = oneOverDist;

	pGrad->m_dOOZdX = m_InvHalfWidth * pGrad->m_Normal.x * oneOverDist;
	dOOZdY = -(m_InvHalfHeight * pGrad->m_Normal.y * oneOverDist);
	pGrad->m_dOOZdY = dOOZdY;
	pGrad->m_OOZ0 = oneOverDist * pGrad->m_Normal.z - m_HalfWidth * pGrad->m_dOOZdX - dOOZdY * m_HalfHeight;
	pGrad->m_dOOZdX16 = pGrad->m_dOOZdX * 16.0f;
}


// 0x429c33
void CEditRender::SetupPolyZGradients(CEditPoly *pPoly, SoftGradients *pGrad)
{
	CVector normal, pt;

	m_pView->m_Rotation.Apply3x3(pPoly->Normal(), normal);
	m_pView->m_Transform.Apply(pPoly->Pt(0), pt);
	SetupZGradients(&normal, &pt, pGrad);
}


// 0x429c87: clips and projects the camera-space poly, then scan converts
// it into g_SoftSpans. FALSE if nothing is left.
BOOL CEditRender::ScanPoly(TLVertex *pPoints, WORD nPoints, DWORD *pnSpans)
{
	CVector projected[MAX_SOFT_PROJECTED];
	SoftEdge edgeHead, spanHead;
	SoftEdge *pNewEdge, *pEdge, *pNext, *pPrev, *pInsert;
	CVector *pTop, *pBottom, *pPt;
	WORD iPlane, i, iPrev, pointStart, pointEnd, minY, maxY, yTop, yBottom;
	short y1, y2;
	float halfWidth, halfHeight, dy, dXdY, ooz, lastOOZ;
	DWORD y, x, lastX;
	SoftSpan *pSpan;
	BOOL bInside;

	halfWidth = m_HalfWidth;
	minY = 5000;
	halfHeight = m_HalfHeight;
	maxY = 0;
	*pnSpans = 0;

	if(!m_EdgeTable.GetSize())
		return FALSE;

	if(!m_pView->m_nClipPlanesToUse)
		return FALSE;

	// Clip.
	pointStart = 0;
	pointEnd = nPoints;
	for(iPlane=0; iPlane < m_pView->m_nClipPlanesToUse; iPlane++)
	{
		if(!ClipPolyToPlane(&m_pView->m_ClipPlanes[iPlane], pPoints, pointStart, pointEnd))
			return FALSE;
	}

	// Project.
	for(i=pointStart; i < pointEnd; i++)
	{
		pPt = &projected[i - pointStart];
		pPt->x = halfWidth * pPoints[i].m_Vec.x / pPoints[i].m_Vec.z + halfWidth;
		pPt->y = halfHeight - halfHeight * pPoints[i].m_Vec.y / pPoints[i].m_Vec.z;
		pPt->z = pPoints[i].m_Vec.z;
	}

	// The edges, into the buckets of the scanlines they start on.
	nPoints = pointEnd - pointStart;
	pNewEdge = g_SoftEdges;
	iPrev = nPoints - 1;
	for(i=0; i < nPoints; i++)
	{
		y1 = (short)projected[i].y;
		y2 = (short)projected[iPrev].y;
		if(y2 != y1)
		{
			if(y2 > y1)
			{
				pTop = &projected[i];
				pBottom = &projected[iPrev];
			}
			else
			{
				pTop = &projected[iPrev];
				pBottom = &projected[i];
			}

			yTop = (WORD)pTop->y;
			yBottom = (WORD)pBottom->y;
			if(yTop < minY)
				minY = yTop;
			if(yBottom > maxY)
				maxY = yBottom;

			dy = pBottom->y - pTop->y;
			dXdY = (pBottom->x - pTop->x) / dy;

			pEdge = pNewEdge;
			++pNewEdge;
			pEdge->m_pBucketNext = m_EdgeTable[yTop];
			m_EdgeTable[yTop] = pEdge;

			pEdge->m_dXdY = dXdY;
			pEdge->m_X = ((float)ceil(pTop->y) - pTop->y) * pEdge->m_dXdY + pTop->x;
			pEdge->m_yEnd = (DWORD)pBottom->y;

			ooz = 1.0f / pTop->z;
			pEdge->m_OOZ = ooz;
			pEdge->m_dOOZdY = (1.0f / pBottom->z - ooz) / dy;
		}

		iPrev = i;
	}

	// Walk the scanlines with the active edge list.
	edgeHead.m_pNext = edgeHead.m_pPrev = &edgeHead;

	{
		for(y=minY; y < maxY; y++)
		{
			// Step the active edges, keeping them sorted on x.
			edgeHead.m_X = -5000.0f;
			for(pEdge=edgeHead.m_pNext; pEdge != &edgeHead; pEdge=pNext)
			{
				pNext = pEdge->m_pNext;

				if(y >= pEdge->m_yEnd)
				{
					pEdge->m_pPrev->m_pNext = pNext;
					pEdge->m_pNext->m_pPrev = pEdge->m_pPrev;
				}
				else
				{
					pEdge->m_X += pEdge->m_dXdY;
					pEdge->m_OOZ += pEdge->m_dOOZdY;

					while(pEdge->m_X < pEdge->m_pPrev->m_X)
					{
						pPrev = pEdge->m_pPrev;
						pPrev->m_pNext = pEdge->m_pNext;
						pEdge->m_pNext->m_pPrev = pPrev;
						pPrev->m_pPrev->m_pNext = pEdge;
						pEdge->m_pPrev = pPrev->m_pPrev;
						pEdge->m_pNext = pPrev;
						pPrev->m_pPrev = pEdge;
					}
				}
			}

			// Add the edges that start here.
			edgeHead.m_X = 50000.0f;
			for(pEdge=m_EdgeTable[y]; pEdge; pEdge=pEdge->m_pBucketNext)
			{
				for(pInsert=edgeHead.m_pNext; ; pInsert=pInsert->m_pNext)
				{
					if(pEdge->m_X < pInsert->m_X)
						break;
				}

				pInsert->m_pPrev->m_pNext = pEdge;
				pEdge->m_pPrev = pInsert->m_pPrev;
				pEdge->m_pNext = pInsert;
				pInsert->m_pPrev = pEdge;
			}

			// A span between each pair.
			bInside = FALSE;
			spanHead.m_pNext2 = spanHead.m_pPrev2 = &spanHead;
			for(pEdge=edgeHead.m_pNext; pEdge != &edgeHead; pEdge=pEdge->m_pNext)
			{
				x = (DWORD)pEdge->m_X;
				ooz = pEdge->m_OOZ;
				bInside = !bInside;
				if(!bInside && lastX < x)
				{
					pSpan = &g_SoftSpans[(*pnSpans)++];
					pSpan->m_OOZ1 = lastOOZ;
					pSpan->m_x1 = lastX;
					pSpan->m_x2 = x;
					pSpan->m_OOZ2 = ooz;
					pSpan->m_y = y;
				}

				lastOOZ = ooz;
				lastX = x;
			}

			m_EdgeTable[y] = NULL;
		}
	}

	return TRUE;
}


// 0x42a009: an editor poly into spans, if it faces the camera.
BOOL CEditRender::ScanEditPoly(CEditPoly *pPoly, DWORD *pnSpans)
{
	TLVertex verts[MAX_SOFT_VERTS];
	CVector viewPos;
	DWORD i;

	viewPos = m_ViewPos;
	if(pPoly->Normal().Dot(viewPos) - pPoly->Dist() < 0.0f)
		return FALSE;

	for(i=0; i < pPoly->NumVerts(); i++)
		m_pView->m_Transform.Apply(pPoly->Pt(i), verts[i].m_Vec);

	return ScanPoly(verts, pPoly->NumVerts(), pnSpans);
}


// 0x42a0a2: u/z and v/z over the screen from the poly's texture vectors.
void CEditRender::SetupTextureGradients(CEditPoly *pPoly, SoftGradients *pGrad, CTexture *pTexture)
{
	CVector O, P, Q, N;
	float halfWidth, halfHeight, pDotO, qDotO, dist, area, scale, nzArea;
	float u0, v0, dUdX, dUdY, dVdX, dVdY;

	halfWidth = m_HalfWidth;
	halfHeight = m_HalfHeight;

	m_pView->m_Transform.Apply(pPoly->O, O);
	m_pView->m_Rotation.Apply3x3(pPoly->P, P);
	m_pView->m_Rotation.Apply3x3(pPoly->Q, Q);

	pDotO = O.Dot(P);
	qDotO = O.Dot(Q);

	N = pGrad->m_Normal;
	dist = pGrad->m_Dist;

	area = halfWidth * halfHeight;
	scale = (1.0f / (area * dist)) * (g_SoftTextureScale * pTexture->m_UIMipmapScale);
	nzArea = N.z * area;

	u0 = (P.z * area * dist - nzArea * pDotO) * scale;
	v0 = (Q.z * area * dist - nzArea * qDotO) * scale;

	dUdX = (P.x * dist - N.x * pDotO) * halfHeight * scale;
	pGrad->m_dUdX = dUdX;
	dUdY = -((P.y * dist - N.y * pDotO) * halfWidth * scale);
	pGrad->m_dUdY = dUdY;
	pGrad->m_U0 = u0 - dUdX * halfWidth - dUdY * halfHeight;

	dVdX = (Q.x * dist - N.x * qDotO) * halfHeight * scale;
	pGrad->m_dVdX = dVdX;
	dVdY = -((Q.y * dist - N.y * qDotO) * halfWidth * scale);
	pGrad->m_dVdY = dVdY;
	pGrad->m_V0 = v0 - dVdX * halfWidth - dVdY * halfHeight;

	pGrad->m_dUdX16 = dUdX * 16.0f;
	pGrad->m_dVdX16 = dVdX * 16.0f;
}


// 0x42a254
void CEditRender::DrawFlatPoly2(TLVertex *pPoints, DWORD nPoints, CVector *pNormal, COLORREF color)
{
	TLVertex points[MAX_SOFT_VERTS];
	SoftGradients grad;
	CVector pt, normal;
	WORD *pScreen, *pDest, color16;
	float *pZ;
	int pitch;
	DWORD i, nSpans, count;
	SoftSpan *pSpan;
	float dot, ooz;

	pScreen = (WORD*)m_Dib.m_pDib->GetBytes();
	pitch = m_Dib.m_pDib->GetPitch();
	color = RGB(GetBValue(color), GetGValue(color), GetRValue(color));
	color16 = COLOR24_TO_16(color);

	// Backface test in camera space.
	m_pView->m_Rotation.Apply3x3(*pNormal, normal);
	m_pView->m_Transform.Apply(pPoints[0].m_Vec, pt);

	for(i=0; i < nPoints; i++)
		m_pView->m_Transform.Apply(pPoints[i].m_Vec, points[i].m_Vec);

	dot = normal.x * pt.x + normal.z * pt.z + normal.y * pt.y;
	if(dot >= 0.0f)
		return;

	if(!ScanPoly(points, (WORD)nPoints, &nSpans))
		return;

	SetupZGradients(&normal, &pt, &grad);

	pSpan = g_SoftSpans;
	for(i=0; i < nSpans; i++)
	{
		pDest = &pScreen[pSpan->m_y * pitch + pSpan->m_x1];
		pZ = &m_ZBuffer[m_Width * pSpan->m_y + pSpan->m_x1];
		ooz = (float)pSpan->m_y * grad.m_dOOZdY + (float)pSpan->m_x1 * grad.m_dOOZdX + grad.m_OOZ0;

		for(count=pSpan->m_x2 - pSpan->m_x1; count; count--)
		{
			if(ooz > *pZ)
			{
				*pZ = ooz;
				*pDest = color16;
			}

			ooz += grad.m_dOOZdX;
			pDest++;
			pZ++;
		}

		pSpan++;
	}
}


// 0x42a41d: a span at a time, 1/z tested, the texels looked up in the
// shade table of the poly's light level.
void CEditRender::DrawTexturedPoly(CEditPoly *pPoly)
{
	SoftGradients grad;
	COptionsDisplay *pDisp;
	CTexture *pTexture;
	CDib *pTextureDib;
	SoftSpan *pSpan;
	WORD *pScreen, *pDest, *pShadeTable, *pTexels;
	float *pZ;
	int pitch, level, uFixed, vFixed, dU, dV;
	DWORD shift, uMask, vMask, iSpan, i, count;
	float u, v, ooz, z, fXDot, fZDot;
	uint8 shade;

	pScreen = (WORD*)m_Dib.m_pDib->GetBytes();
	pitch = m_Dib.m_pDib->GetPitch();
	if(!pScreen)
		return;

	if(pPoly->m_pTextureFile)
	{

		pDisp = GetApp()->GetOptions().GetDisplayOptions();
		if(!pDisp)
			return;

		level = NUM_SHADE_LEVELS - 1;
		if(pDisp->IsShadePolygons())
		{
			fXDot = (float)sqrt(CVector(1.0f, 0.0f, 0.0f).Dot(pPoly->Normal()));
			fZDot = (float)sqrt(CVector(0.0f, 0.0f, 1.0f).Dot(pPoly->Normal()));
			shade = (uint8)(fXDot * 96.0f) - (uint8)(fZDot * -32.0f) + 128;
			level = (int)((float)((int)shade - 128) * (8.0f / 255.0f));
			if(level < NUM_SHADE_LEVELS - 1)
				level++;
		}

		pShadeTable = g_ShadeTables[level];

		pTexture = dib_GetDibTexture(pPoly->m_pTextureFile);
		if(pTexture)
		{

			pTextureDib = pTexture->m_pDib;
			pTexels = (WORD*)pTextureDib->GetBytes();
			shift = m_Log2[pTextureDib->GetWidth()];
			if(!shift)
				return;

			uMask = pTextureDib->GetWidth() - 1;
			vMask = pTextureDib->GetHeight() - 1;

			if(!ScanEditPoly(pPoly, &iSpan))
				return;

			SetupPolyZGradients(pPoly, &grad);
			SetupTextureGradients(pPoly, &grad, pTexture);

			pSpan = g_SoftSpans;
			for(; iSpan > 0; iSpan--)
			{
				pDest = &pScreen[pSpan->m_y * pitch + pSpan->m_x1];
				pZ = &m_ZBuffer[m_Width * pSpan->m_y + pSpan->m_x1];
				u = (float)pSpan->m_x1 * grad.m_dUdX + (float)pSpan->m_y * grad.m_dUdY + grad.m_U0;
				v = (float)pSpan->m_x1 * grad.m_dVdX + (float)pSpan->m_y * grad.m_dVdY + grad.m_V0;
				ooz = (float)pSpan->m_x1 * grad.m_dOOZdX + (float)pSpan->m_y * grad.m_dOOZdY + grad.m_OOZ0;

				z = 262144.0f / ooz;
				uFixed = (int)(z * u);
				vFixed = (int)(z * v);

				u += grad.m_dUdX16;
				v += grad.m_dVdX16;
				z = 262144.0f / (grad.m_dOOZdX16 + ooz);
				dU = ((int)(z * u) - uFixed) >> 4;
				dV = ((int)(z * v) - vFixed) >> 4;

				count = pSpan->m_x2 - pSpan->m_x1;
				for(i=0; i < count; )
				{
					if(ooz > *pZ)
					{
						*pZ = ooz;
						*pDest = pShadeTable[pTexels[(((vFixed >> 18) & vMask) << shift) | ((uFixed >> 18) & uMask)]];
					}

					ooz += grad.m_dOOZdX;
					pDest++;
					pZ++;
					uFixed += dU;
					vFixed += dV;

					i++;
					if(!(i & 15))
					{
						u += grad.m_dUdX16;
						v += grad.m_dVdX16;
						z = 262144.0f / (grad.m_dOOZdX16 + ooz);
						dU = ((int)(z * u) - uFixed) >> 4;
						dV = ((int)(z * v) - vFixed) >> 4;
					}
				}

				pSpan++;
			}


			return;
		}
	}

	// talon: retail bug: the colour is the low word of the poly's address.
	DrawFlatPoly(pPoly, (WORD)pPoly);
}


// 0x42a7aa: the background colour over the whole DIB.
void CEditRender::ClearDib()
{
	CDib *pDib;
	COLORREF color;

	pDib = m_Dib.m_pDib;
	color = GetApp()->GetOptions().GetDisplayOptions()->GetColor(0);
	if(pDib)
	{
		m_Dib.StartPenBrush(0, 0, color, color);
		m_Dib.DrawRectangle(0, 0, pDib->GetWidth(), pDib->GetHeight());
		m_Dib.End(1);
	}
}


// 0x42a7f8
void CEditRender::DrawVert(CVector &pos, DWORD borderColor, DWORD fillColor, int nSize)
{
	int left, top, right, bottom;

	m_Dib.StartPenBrush(0, 0,
		RGB(GetBValue(borderColor), GetGValue(borderColor), GetRValue(borderColor)),
		RGB(GetBValue(fillColor), GetGValue(fillColor), GetRValue(fillColor)));

	left = right = (int)pos.x;
	top = bottom = (int)pos.y;
	left -= nSize;
	top -= nSize;
	right += nSize;
	bottom += nSize;
	m_Dib.DrawRectangle(left, top, right, bottom);
	m_Dib.End(1);
}


// 0x42a874: a box in the poly's ambient colour at its center.
void CEditRender::Unknown_28(void *p)
{
	CEditPoly *pPoly = (CEditPoly*)p;
	COptionsDisplay *pDisp;
	CVector center;
	CPoint point;
	CRect clientRect, rect;
	DWORD i;

	pDisp = GetApp()->GetOptions().GetDisplayOptions();
	if(pDisp && !pDisp->IsShowSurfaceColor())
		return;

	center.Init();
	for(i=0; i < pPoly->NumVerts(); i++)
		center += pPoly->Pt(i);

	center /= (float)pPoly->NumVerts();

	if(!m_pView->TransformAndProjectInFrustum(center, point))
		return;

	m_Dib.StartPenBrush(0, 0, 0xFFFFFF, RGB(pPoly->m_Ambient[0], pPoly->m_Ambient[1], pPoly->m_Ambient[2]));

	rect.right = point.x + 4;
	rect.left = point.x - 4;
	rect.top = point.y - 4;
	rect.right = point.x + 4;
	rect.bottom = point.y + 4;
	::GetClientRect(m_pView->m_hWnd, &clientRect);
	if(!(rect.left > 0))
		rect.left = 0;
	if(!(rect.top > 0))
		rect.top = 0;
	if(!(rect.right < clientRect.right))
		rect.right = clientRect.right;
	if(!(rect.bottom < clientRect.bottom))
		rect.bottom = clientRect.bottom;

	m_Dib.DrawRectangle(rect.left, rect.top, rect.right, rect.bottom);
	m_Dib.End(1);
}


// 0x42a9d0
CEditRender::CEditRender(CRegionView *pView) : DrawBase(pView)
{
	DWORD i;

	m_nCookie = 0xFFFF;

	m_Log2.SetSize2(g_ValidTextureSizes[0] + 1, &g_DefAlloc);
	for(i=0; i < m_Log2.GetSize(); i++)
		m_Log2[i] = 0;

	for(i=0; i < 1000; i++)
	{
		if((DWORD)(1 << i) < m_Log2.GetSize())
			m_Log2[1 << i] = (uint8)i;
	}

	if(!g_bShadeTablesInit)
		InitShadeTables();
}


// 0x42aaae
CEditRender::~CEditRender()
{
	Term();
}


// 0x42ab35: each 555 colour at light levels 0.5 to almost 1.
void CEditRender::InitShadeTables()
{
	int level, i;
	float scale;
	WORD r, g;

	for(level=0; level < NUM_SHADE_LEVELS; level++)
	{
		scale = ((float)level * 15.875f + 128.0f) / 255.0f;
		for(i=0; i < 65536; i++)
		{
			r = (uint8)((float)(uint8)((i >> 7) & 0xF8) * scale);
			g = (uint8)((float)(uint8)((i >> 2) & 0xF8) * scale);
			g_ShadeTables[level][i] = ((r >> 3) << 10) | ((g >> 3) << 5) | ((uint8)((float)(uint8)(i << 3) * scale) >> 3);
		}
	}

	g_bShadeTablesInit = TRUE;
}


// 0x42ac19
void CEditRender::Init(CRegionView *pView)
{
	CRect rect;

	m_pView = pView;
	m_pDibMgr = GetProject()->GetDibMgr();

	::GetClientRect(pView->m_hWnd, &rect);
	Resize(rect.right - rect.left, rect.bottom - rect.top);
}


// 0x42ac5c: the screen constants and the buffers for the DIB's size; a
// parallel view has no buffers.
void CEditRender::SetupBuffers(DWORD width, DWORD height)
{
	float fWidth, fHeight;

	m_Width = width;
	m_Height = height;

	fWidth = (float)width;
	m_fWidth = fWidth;
	fHeight = (float)height;
	m_fHeight = fHeight;

	fWidth = (fWidth - 0.1f) * 0.5f;
	m_HalfWidth = fWidth;
	fHeight = (fHeight - 0.1f) * 0.5f;
	m_HalfHeight = fHeight;

	m_InvHalfWidth = 1.0f / fWidth;
	m_InvHalfHeight = 1.0f / fHeight;

	if(m_pView && m_pView->m_pViewDef->ViewType() == PERSPECTIVE_VIEWTYPE)
	{
		m_ZBuffer.SetSize2(width * height, &g_DefAlloc);
		m_EdgeTable.SetSize2(height, &g_DefAlloc);
	}
	else
	{
		m_ZBuffer.SetSize2(0, &g_DefAlloc);
		m_EdgeTable.SetSize2(0, &g_DefAlloc);
	}
}


// 0x42ad4c
void CEditRender::Draw()
{
	CRect tagRect, clientRect, destRect, srcRect;
	CDib *pDib;
	CDC *pDC;
	COLORREF bgColor;
	DWORD i;
	int iWidthDiff, iHeightDiff;

	if(!InitFrame())
		return;

	if(m_pView && m_pView->m_pViewDef->ViewType() == PERSPECTIVE_VIEWTYPE)
	{
		memset(m_ZBuffer.GetArray(), 0, m_ZBuffer.GetSize() * sizeof(float));
		memset(m_EdgeTable.GetArray(), 0, m_Height * sizeof(SoftEdge*));
	}

	ClearDib();

	i = GetApp()->GetOptions().GetDisplayOptions()->GetMipMapOffset();
	g_SoftTextureScale = 1.0f;
	for(; i > 0; i--)
		g_SoftTextureScale *= 0.5f;

	DrawBase::Draw();

	// The tag rectangle, inverted.
	bgColor = GetApp()->GetOptions().GetDisplayOptions()->GetColor(0);
	m_Dib.StartPenBrushROP(0, 0, 0xFFFFFF, bgColor, R2_NOT);

	tagRect = m_pView->m_TagDrawRect;
	tagRect.NormalizeRect();
	tagRect.left /= m_pView->m_nPixelScale;
	tagRect.top /= m_pView->m_nPixelScale;
	tagRect.right /= m_pView->m_nPixelScale;
	tagRect.bottom /= m_pView->m_nPixelScale;

	::GetClientRect(m_pView->m_hWnd, &clientRect);
	if(!(tagRect.left > 0))
		tagRect.left = 0;
	if(!(tagRect.top > 0))
		tagRect.top = 0;
	if(!(tagRect.right < clientRect.right))
		tagRect.right = clientRect.right;
	if(!(tagRect.bottom < clientRect.bottom))
		tagRect.bottom = clientRect.bottom;

	m_Dib.DrawRectangle(tagRect.left, tagRect.top, tagRect.right, tagRect.bottom);
	m_Dib.End(1);

	// Show the DIB.
	pDib = m_Dib.m_pDib;
	if(!pDib)
		return;

	pDC = CDC::FromHandle(::GetDC(m_pView->m_hWnd));

	m_pView->GetRenderRect(&destRect, TRUE);
	srcRect.SetRect(0, 0, pDib->GetWidth() * m_pView->m_nPixelScale, pDib->GetHeight() * m_pView->m_nPixelScale);

	// Center the source rectangle around the destination rectangle
	iWidthDiff = srcRect.Width() - destRect.Width();
	iHeightDiff = srcRect.Height() - destRect.Height();
	srcRect.DeflateRect(iWidthDiff / 2, iHeightDiff / 2, iWidthDiff - iWidthDiff / 2, iHeightDiff - iHeightDiff / 2);

	StretchDIBits(pDC->m_hDC,
		destRect.left, destRect.top, destRect.Width(), destRect.Height(),
		srcRect.left, srcRect.top, srcRect.Width(), srcRect.Height(),
		pDib->GetBytes(), (BITMAPINFO*)pDib, pDib->GetDepth() == 8, SRCCOPY);

	::ReleaseDC(m_pView->m_hWnd, pDC->m_hDC);
}


// 0x42afab: a new DIB the view's size over its pixel scale, its width a
// multiple of 4.
void CEditRender::Resize(int width, int height)
{
	if(m_Dib.m_pDib)
	{
		m_pDibMgr->RemoveDib(m_Dib.m_pDib);
		m_Dib.m_pDib = NULL;
	}

	width /= m_pView->m_nPixelScale;
	height /= m_pView->m_nPixelScale;

	width += 4 - (width % 4);
	if(!(width > 4))
		width = 4;
	if(!(height > 4))
		height = 4;

	m_Dib.m_pDib = m_pDibMgr->AddDib(width, -height, 16, 0);
	SetupBuffers(width, height);
}


// 0x42fe6f (folded with another empty function)
void CEditRender::Term()
{
}


// 0x42b02b. talon: retail bug: Init is called on what new returned, NULL
// or not.
DrawMgr* dm_CreateNormalDrawMgr(CRegionView *pView)
{
	CEditRender *pRet;

	pRet = new CEditRender(pView);
	pRet->Init(pView);
	return pRet;
}
