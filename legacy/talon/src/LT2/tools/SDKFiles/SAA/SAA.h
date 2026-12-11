/*
** SAA.h -- the part of the SOFTIMAGE|3D SAAPHIRE API (SAA.dll) that the
** LithTech Softimage|3D exporters of 2000 use: LithExport.dll and
** LandExport.dll of AvP2 v1.0 and NOLF Tools 001.
**
** RECONSTRUCTED. This is not Softimage's header. The exporters were built
** with SAAPHIRE SDK 1.7 ("SDKv1.70.3", released with SOFTIMAGE|3D 3.7
** RC2: the string the four images pass to SAA_sceneInitInternal). No copy
** of that SDK is known. What is here comes from:
**
**  - the four images: the 60 SAA.dll functions they import (LithExport 47,
**    LandExport 27, 14 of them in both), how the debug LithExport calls
**    each one (cdecl through the import table, so dllimport; the arguments
**    its asserts print, for example "SAA_modelGetTriangles(m_pScene,
**    &pNode->m_Elem, SAA_GEOM_DEFORMED, 0, nPolies, polies.GetArray())"),
**    the sizes it allocates (an SAA_Scene local of 0x90 bytes, arrays of
**    SAA_Elem with a 0x14-byte stride and of SAA_SubElem with 0x24) and the
**    enumerator values it compares (SAA_MNILL..SAA_MNSRF: 0, 1, 2, 4..10;
**    SAA_GEOM_ORIGINAL 0, SAA_GEOM_DEFORMED 2);
**  - SOFTIMAGE|3D 3.7's SAA.dll (1997-04-01): it exports every one of the
**    60 functions, with the hints the images' import tables record;
**  - the SAAPHIRE SDK 4.00.1 headers (2002), the oldest SDK found: the
**    prototypes below are its prototypes, and each one agrees with the
**    calls in the images.
**
** Only what the four images use is declared. Field and parameter names are
** the 4.0 SDK's. Nothing else of the API is here.
*/

#ifndef _SAA_H
#define _SAA_H

#ifdef __cplusplus
extern "C" {
#endif

/* The SDK release the exporters were built with: SAA_sceneInit() passes it
   to SAA.dll, which checks it. */
#define SAA_RELEASE_TITLE	"SDKv1.70.3"

#define _SAA_EXTERN		extern __declspec(dllimport)

/* A custom effect (a .cus file's DSO) exports its functions with this. */
#define _CUS_EXTERN		extern __declspec(dllexport)

/* --- Types ------------------------------------------------------------- */

typedef int	SI_Error;		/* SI_SUCCESS (0), or an error number */
#define SI_SUCCESS		0

typedef short	SAA_Boolean;
typedef int	SAA_ElmDct;
typedef int	SAA_GList;
typedef void	*SAA_CustomValueList;
typedef void	*SAA_CustomContext;

/* The chapter ids of a scene's database. */
typedef struct
{
	int	ChapAni;
	int	ChapCam;
	int	ChapCls;
	int	ChapDsc;
	int	ChapImg;
	int	ChapLat;
	int	ChapLig;
	int	ChapMat;
	int	ChapMod;
	int	ChapNsl;
	int	ChapPal;
	int	ChapRim;
	int	ChapShdMat;
	int	ChapShdT2d;
	int	ChapShdT3d;
	int	ChapShdVol;
	int	ChapShdSha;
	int	ChapShdLig;
	int	ChapShdCam;
	int	ChapShdOut;
	int	ChapShdEnv;
	int	ChapShp;
	int	ChapSts;
	int	ChapStc;
	int	ChapSfk;
	int	ChapSky;
	int	ChapT2d;
	int	ChapT3d;
	int	ChapWav;
	int	ChapExp;
	int	ChapChnDrv;
	int	ChapOut;
	int	ChapSpd;
} SAA_ChapIds;

typedef struct			/* 0x90 bytes */
{
	SAA_ElmDct	ed;
	SAA_GList	gl,
			fgl;
	SAA_ChapIds	cid;
} SAA_Scene;

typedef struct			/* 0x14 bytes */
{
	SAA_ElmDct	ed;
	int		chapid;
	int		elemid;
	int		groupid;
	void		*user_data;
} SAA_Elem;

typedef enum
{
	SAA_GEOM_ORIGINAL,
	SAA_GEOM_SHAPE,
	SAA_GEOM_DEFORMED
} SAA_GeomType;

typedef enum
{
	SAA_SINV,
	SAA_MPOL,
	SAA_PVTX,
	SAA_TRI,
	SAA_TVTX,
	SAA_FKEY,
	SAA_MEDG,
	SAA_PCRV,
	SAA_TCRV,
	SAA_ICRV,
	SAA_NCVTX,
	SAA_NSVTX,
	SAA_SPVTX,
	SAA_PAVTX,
	SAA_HOLE,
	SAA_PCRVCOMP,
	SAA_TCRVCOMP,
	SAA_PCRVRAW,
	SAA_TCRVRAW,
	SAA_ANIMITEM,
	SAA_AUDIOMARKER,
	SAA_ACTIONMARKER
} SAA_SubElemType;

typedef struct			/* 0x24 bytes */
{
	SAA_ElmDct	ed;
	short		chapid;
	short		ecode;
	int		elemid;
	SAA_GeomType	gtype;
	int		shpid;
	SAA_SubElemType	type;
	int		id[2];
	float		fid;
} SAA_SubElem;

typedef struct
{
	float	x, y, z, w;
} SAA_Vector;

typedef struct
{
	double	x, y, z, w;
} SAA_DVector;

typedef float SAA_Matrix[4][4];

typedef enum
{
	SAA_MNILL = 0,
	SAA_MPTCH = 1,
	SAA_MFACE = 2,
	SAA_MSMSH = 4,
	SAA_MJNT = 5,
	SAA_MSPLN = 6,
	SAA_MMETA = 7,
	SAA_MBALL = 8,
	SAA_MNCRV = 9,
	SAA_MNSRF = 10
} SAA_ModelType;

typedef enum
{
	SAA_COORDSYS_LOCAL,
	SAA_COORDSYS_GLOBAL
} SAA_CoordSys;

typedef enum
{
	SAA_WIR_HIDDEN = 0,
	SAA_WIR_GHOSTED = 1,
	SAA_WIR_FULL = 2
} SAA_WireType;

typedef enum
{
	SAA_ENVTYPE_NONE,
	SAA_ENVTYPE_FLXLCL,
	SAA_ENVTYPE_FLXGLB,
	SAA_ENVTYPE_RGDGLB
} SAA_EnvType;

/* --- The scene ----------------------------------------------------------- */

_SAA_EXTERN SI_Error SAA_sceneInitInternal(const char *version);
#define SAA_sceneInit() SAA_sceneInitInternal(SAA_RELEASE_TITLE)

_SAA_EXTERN SI_Error SAA_sceneGetCurrent(SAA_Scene *scn);
_SAA_EXTERN SI_Error SAA_sceneGetName(const SAA_Scene *scn, int length, char *name);
_SAA_EXTERN SI_Error SAA_sceneGetNbModels(const SAA_Scene *scn, int *nb);
_SAA_EXTERN SI_Error SAA_sceneGetModels(const SAA_Scene *scn, int nb, SAA_Elem *els);
_SAA_EXTERN SI_Error SAA_sceneGetPlayCtrlStartFrame(const SAA_Scene *scene, int *startf);
_SAA_EXTERN SI_Error SAA_sceneGetPlayCtrlEndFrame(const SAA_Scene *scene, int *endfrm);
_SAA_EXTERN SI_Error SAA_sceneSetPlayCtrlCurrentFrame(const SAA_Scene *scene, int curfrm);
_SAA_EXTERN SI_Error SAA_frame2Seconds(const SAA_Scene *scn, int frame, float *time);
_SAA_EXTERN SI_Error SAA_seconds2Frame(const SAA_Scene *scn, float time, int *frame);
_SAA_EXTERN SI_Error SAA_statusBarSet(char *message, int code);

/* --- Custom effect values (the .cus file's _SYMBOLS) ----------------------- */

_SAA_EXTERN SI_Error SAA_cusvalGetStringLength(SAA_CustomValueList dialog_data, const char *name, int *size);
_SAA_EXTERN SI_Error SAA_cusvalGetStringValue(SAA_CustomValueList dialog_data, const char *name, int size, char *buffer);

/* --- Elements ------------------------------------------------------------ */

_SAA_EXTERN SI_Error SAA_elementIsValid(const SAA_Scene *scene, const SAA_Elem *element, SAA_Boolean *valid);
_SAA_EXTERN SI_Error SAA_elementGetName(const SAA_Scene *scene, const SAA_Elem *element, int nameSize, char *name);
_SAA_EXTERN SI_Error SAA_elementGetHierarchyLevel(const SAA_Scene *scene, const SAA_Elem *element, int *hierlv);
_SAA_EXTERN SI_Error SAA_elementGetWireType(const SAA_Scene *scene, const SAA_Elem *element, SAA_WireType *wrtyp);

/* --- Models ------------------------------------------------------------- */

_SAA_EXTERN SI_Error SAA_modelGetType(const SAA_Scene *scene, const SAA_Elem *element, SAA_ModelType *mdltyp);
_SAA_EXTERN SI_Error SAA_modelGetNbChildren(const SAA_Scene *scn, const SAA_Elem *el, int *nb);
_SAA_EXTERN SI_Error SAA_modelGetChildren(const SAA_Scene *scn, const SAA_Elem *el, int nb, SAA_Elem *child);
_SAA_EXTERN SI_Error SAA_modelGetTranslation(const SAA_Scene *scene, const SAA_Elem *element, SAA_CoordSys coordsys, float *etrnx, float *etrny, float *etrnz);
_SAA_EXTERN SI_Error SAA_modelGetRotation(const SAA_Scene *scene, const SAA_Elem *element, SAA_CoordSys coordsys, float *rotx, float *roty, float *rotz);
_SAA_EXTERN SI_Error SAA_modelGetScaling(const SAA_Scene *scene, const SAA_Elem *element, SAA_CoordSys coordsys, float *scalx, float *scaly, float *scalz);
_SAA_EXTERN SI_Error SAA_modelGetBoundingBox(const SAA_Scene *scene, const SAA_Elem *element, float *bbmnx, float *bbmny, float *bbmnz, float *bbmxx, float *bbmxy, float *bbmxz);
_SAA_EXTERN SI_Error SAA_modelGetNbVertices(const SAA_Scene *scene, const SAA_Elem *element, int *nbcvs);
_SAA_EXTERN SI_Error SAA_modelGetVertices(const SAA_Scene *scene, const SAA_Elem *model, SAA_GeomType geomtype, int shapeid, int nbVertices, SAA_DVector *vertices);
_SAA_EXTERN SI_Error SAA_modelGetCtrlVertices(const SAA_Scene *scene, const SAA_Elem *model, SAA_GeomType geomtype, int shapeid, int nbCtrlVertices, SAA_SubElem *ctrlVertices);
_SAA_EXTERN SI_Error SAA_modelGetNbTriangles(const SAA_Scene *scn, const SAA_Elem *el, SAA_GeomType gtype, int shape_id, int *nb_triangles);
_SAA_EXTERN SI_Error SAA_modelGetTriangles(const SAA_Scene *scn, const SAA_Elem *el, SAA_GeomType gtype, int shape_id, int nb_triangles, SAA_SubElem *triangles);
_SAA_EXTERN SI_Error SAA_modelGetNbTriVertices(const SAA_Scene *scn, const SAA_Elem *el, int *nb_tri_vertices);
_SAA_EXTERN SI_Error SAA_modelGetTriVertices(const SAA_Scene *scn, const SAA_Elem *el, int nb_tri_vertices, SAA_DVector *vertices);
_SAA_EXTERN SI_Error SAA_modelRelationGetT2DGlbElements(const SAA_Scene *scn, const SAA_Elem *el, int nb_textures, SAA_Elem *textures);
_SAA_EXTERN SI_Error SAA_modelFcurveGetTranslation(const SAA_Scene *scene, const SAA_Elem *element, SAA_Elem *etrnx, SAA_Elem *etrny, SAA_Elem *etrnz);
_SAA_EXTERN SI_Error SAA_modelFcurveGetRotation(const SAA_Scene *scene, const SAA_Elem *element, SAA_Elem *rotx, SAA_Elem *roty, SAA_Elem *rotz);
_SAA_EXTERN SI_Error SAA_modelFcurveGetShapeInterpolation(const SAA_Scene *scene, const SAA_Elem *model, SAA_Elem *shape);

/* --- Meshes, polygons, triangles, control vertices ------------------------- */

_SAA_EXTERN SI_Error SAA_meshGetNbPolygons(const SAA_Scene *scene, const SAA_Elem *element, int *pnbpol);
_SAA_EXTERN SI_Error SAA_meshGetPolygons(const SAA_Scene *scn, const SAA_Elem *el, SAA_GeomType gtype, int shpid, int nb_poly, SAA_SubElem *sub_el);
_SAA_EXTERN SI_Error SAA_polygonGetNbCtrlVertices(const SAA_Scene *scn, const SAA_Elem *el, int nb_poly, SAA_SubElem *sub_el, int *nb_vtx);
_SAA_EXTERN SI_Error SAA_polygonGetCtrlVertices(const SAA_Scene *scn, const SAA_Elem *el, int nb_poly, SAA_SubElem *sub_el1, const int *nb_vtx, SAA_SubElem *sub_el2);
_SAA_EXTERN SI_Error SAA_triangleGetCtrlVertices(const SAA_Scene *scn, const SAA_Elem *el, SAA_GeomType gtype, int shape_id, int nb_triangles, SAA_SubElem *triangles, SAA_SubElem *ctrl_vertices);
_SAA_EXTERN SI_Error SAA_triangleGetMaterials(const SAA_Scene *scn, const SAA_Elem *el1, int nb_triangles, SAA_SubElem *triangles, SAA_Elem *el2);
_SAA_EXTERN SI_Error SAA_ctrlVertexGetIndices(const SAA_Scene *scn, const SAA_Elem *el, int nb_vtx, SAA_SubElem *sub_el, int *vtx_idx);
_SAA_EXTERN SI_Error SAA_ctrlVertexGetEnvelopeWeights(const SAA_Scene *scn, const SAA_Elem *el_skl, const SAA_Elem *el_env, int nbCtrlVertices, SAA_SubElem *ctrlVertices, float *weights);
_SAA_EXTERN SI_Error SAA_triCtrlVertexGetGlobalUVTxtCoords(const SAA_Scene *scn, const SAA_Elem *el, int nb_vtx, SAA_SubElem *sub_el, int nb_global_txt, SAA_Elem *textures, float *uTxt, float *vTxt);

/* --- Envelopes ----------------------------------------------------------- */

_SAA_EXTERN SI_Error SAA_envelopeGetType(const SAA_Scene *scn, const SAA_Elem *elem, SAA_EnvType *envtype);
_SAA_EXTERN SI_Error SAA_envelopeGetNbCtrlVertices(const SAA_Scene *scn, const SAA_Elem *el_skl, int nbEnv, const SAA_Elem *el_env, int *nbCtrlVertices);
_SAA_EXTERN SI_Error SAA_envelopeGetCtrlVertices(const SAA_Scene *scn, const SAA_Elem *el_skl, int nbEnv, const SAA_Elem *el_env, const int *nbCtrlVertices, SAA_SubElem *ctrlVertices);

/* --- Function curves ------------------------------------------------------- */

_SAA_EXTERN SI_Error SAA_fcurveGetNbKeys(const SAA_Scene *scene, const SAA_Elem *element, int *fnkeys);
_SAA_EXTERN SI_Error SAA_fcurveGetKeys(const SAA_Scene *scn, const SAA_Elem *fcurve, int nbKeys, SAA_SubElem *keys);
_SAA_EXTERN SI_Error SAA_fcurveKeyGetTime(const SAA_Scene *scn, const SAA_Elem *fcurve, int nbKeys, SAA_SubElem *keys, float *time);

/* --- Materials and 2D textures ------------------------------------------- */

_SAA_EXTERN SI_Error SAA_materialRelationGetT2DLocElements(const SAA_Scene *scn, const SAA_Elem *el, int nb_textures, SAA_Elem *textures);
_SAA_EXTERN SI_Error SAA_texture2DGetPicName(const SAA_Scene *scene, const SAA_Elem *element, int t2pnameSize, char *t2pname);
_SAA_EXTERN SI_Error SAA_texture2DGetCropMin(const SAA_Scene *scene, const SAA_Elem *element, int *tcrumn, int *tcrvmn);
_SAA_EXTERN SI_Error SAA_texture2DGetCropMax(const SAA_Scene *scene, const SAA_Elem *element, int *tcrumx, int *tcrvmx);
_SAA_EXTERN SI_Error SAA_texture2DSetCropMax(const SAA_Scene *scene, const SAA_Elem *element, int tcrumx, int tcrvmx);
_SAA_EXTERN SI_Error SAA_texture2DGetUOffset(const SAA_Scene *scene, const SAA_Elem *element, float *t2uoff);
_SAA_EXTERN SI_Error SAA_texture2DGetVOffset(const SAA_Scene *scene, const SAA_Elem *element, float *t2voff);
_SAA_EXTERN SI_Error SAA_texture2DGetUScale(const SAA_Scene *scene, const SAA_Elem *element, float *t2uscl);
_SAA_EXTERN SI_Error SAA_texture2DGetVScale(const SAA_Scene *scene, const SAA_Elem *element, float *t2vscl);

/* --- Matrices ------------------------------------------------------------ */

_SAA_EXTERN SI_Error SAA_matrixCreateXYZRotation(const SAA_Vector *rot, SAA_Matrix mat);

#ifdef __cplusplus
}
#endif

#endif /* _SAA_H */
