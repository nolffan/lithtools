
// This module defines some routines for cleaning up model geometry
// and precalculating data.

#ifndef __MODEL_CLEANUP_H__
#define __MODEL_CLEANUP_H__



	// Functions to setup the vertex and poly normals.
	BOOL gn_BuildModelVertexNormals(Model *pModel);

	// Remove unused vertices in the model.
	void gn_RemoveUnusedVertices(Model *pModel);

	// Scale, merge the close vertices, remove the bad triangles and the
	// unused vertices.
	void gn_CleanupGeometry(Model *pModel);


#endif  // __MODEL_CLEANUP_H__



