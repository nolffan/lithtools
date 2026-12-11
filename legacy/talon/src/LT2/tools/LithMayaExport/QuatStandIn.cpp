// QuatStandIn.cpp -- STAND-IN: quat_ConvertFromMatrix (0x10003590), so that
// the plug-in links while the model library (objects 4 to 6) is not
// written.
//
// talon: the animation builder calls it (0x10008875). Its real place is
// the image's object 4 (progress/LithMayaExport_map.md). The text is LT2's
// ltquatbase.cpp. Remove this file when object 4 defines the function.

#include "bdefs.h"


void quat_ConvertFromMatrix(float *pQuat, const float mat[4][4])
{
	float diag, s;
	int i, j, k;

	diag = mat[0][0] + mat[1][1] + mat[2][2] + 1.0f;

	if(diag < 0.00001f)
	{
		i = QX;
		if( mat[QY][QY] > mat[QX][QX] )
			i = QY;
		if( mat[QZ][QZ] > mat[i][i] )
			i = QZ;

		j = g_QNext[i];
		k = g_QNext[j];

		s = ( float )sqrt( mat[i][i] - ( mat[j][j] + mat[k][k] ) + 1.0f );

		pQuat[i] = s * 0.5f;
		s = 0.5f / s;
		pQuat[QW] = ( mat[k][j] - mat[j][k] ) * s;
		pQuat[j] = ( mat[j][i] + mat[i][j] ) * s;
		pQuat[k] = ( mat[k][i] + mat[i][k] ) * s;
		return;
	}
	else
	{
		s = (float)sqrt(diag);
	}

	pQuat[3] = s * 0.5f;
	s = 0.5f / s;

	pQuat[0] = (mat[2][1] - mat[1][2]) * s;
	pQuat[1] = (mat[0][2] - mat[2][0]) * s;
	pQuat[2] = (mat[1][0] - mat[0][1]) * s;
}
