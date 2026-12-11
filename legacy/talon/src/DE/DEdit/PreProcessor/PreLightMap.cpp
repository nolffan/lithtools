// talon: PreLightMap.cpp: TProcessor.exe 0x00421bd0..0x00422290
// talon: (progress/TProcessor_map.md). The name is the 2001 processor's;
// talon: the debug Processor.exe of os_ltdev has the same two functions
// talon: (dbg 0x00423590, 0x00423600) after PreLeaf.

#include "PreLightMap.h"


void CFullLightMap::ColorFill( CVector color )
{
	CVector *pCur, *pEnd;
	DWORD y;

	pCur = m_Map.GetArray();
	for(y=0; y < m_Height; y++)
	{
		pEnd = pCur + m_Width;
		while(pCur < pEnd)
		{
			*pCur = color;
			pCur++;
		}
	}
}


// talon: near (1,536 bytes against 1,616): the statements and the frame's
// talon: temporaries are the same, but the shipped code reloads the array
// talon: pointer, m_Width and m_Height after each sample's copy (as if the
// talon: copy could change them), and thus computes the fractions after the
// talon: four copies; ours computes them first. Nothing calls the function.
CVector CFullLightMap::GetInterpolatedColor( PReal u, PReal v )
{
	DWORD x, y;
	PReal xFrac, yFrac;
	CVector v00, v10, v01, v11, left, right;

	x = (DWORD)(m_Width * u);
	y = (DWORD)(m_Height * v);

	if(x >= m_Width-1 || y >= m_Height-1)
		return m_Map[x + y*m_Width];

	v00 = m_Map[y*m_Width + x];
	v10 = m_Map[y*m_Width + x + 1];
	v01 = m_Map[(y+1)*m_Width + x];
	v11 = m_Map[(y+1)*m_Width + x + 1];

	xFrac = (u - x*(1.0f / m_Width)) / (1.0f / m_Width);
	yFrac = (v - y*(1.0f / m_Height)) / (1.0f / m_Height);

	left = v00 + (v01 - v00) * yFrac;
	right = v10 + (v11 - v10) * yFrac;
	return left + (right - left) * xFrac;
}
