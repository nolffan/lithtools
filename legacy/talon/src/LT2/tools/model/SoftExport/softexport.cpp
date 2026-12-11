// softexport.cpp -- LithExport.dll's custom effect entry points: init
// exports the current Softimage|3D scene to an .abc file, cleanup does
// nothing (LithExport.cus: CUSTOM_INIT_FUNCTION init,
// CUSTOM_CLEANUP_FUNCTION cleanup).
//
// talon: the file name is not in the image (no assert names it); it is
// the project directory's, and the image's link order puts this object
// between simple_dalloc.cpp and softutils.cpp
// (progress/LithExport-nolf_map.md). Written from the two images: AvP2
// 0x100253f0..0x10025a80 (release, /Od), NOLF 0x10050880..0x10051180
// (debug). The local variables' names are
// ours; AvP2's frame (cl 8447 /Od orders a scope's locals by a hash of
// their names) and NOLF's (declaration order) select them.

#include "bdefs.h"
#include "model.h"
#include "streamsim.h"
#include "fileio.h"
#include "convmodel_soft.h"
#include "exportutils.h"
#include "softutils.h"


// talon: the return value of init when the export fails or is cancelled
// (both images: 0x7c). Its SAA name is not known.
#define SE_EXPORT_FAILED	124


// AvP2 0x1003a548, NOLF 0x100c9e20: the "DebugMode" setting.
BOOL g_bDebugMode;


// AvP2 0x100253f0, NOLF 0x10050880.
extern "C" _CUS_EXTERN SI_Error init(SAA_CustomContext context)
{
	SI_Error result;
	ExportString sFilename, strAnimName;
	SAA_Scene theScene;
	ILTStream *pStream;
	SoftNode *pRoot;
	ConvModel_Soft softConv;
	ConvModel model;
	BOOL animOnly;
	CMoFileIO fileIO;
	ExportString strDebugMode;
	char szDebugMode[64];
	char szForce[64];
	ModelLoadRequest request;
	char sceneName[512];
	BOOL bForceOverwrite;
	ExportString sForceValue;

	ExportReg_SetApp("LithExport", "1.0");

	pRoot = new SoftNode(&softConv);
	if(!pRoot)
	{
		SE_OutOfMemory();
		goto Failed;
	}

	softConv.SetRootNode(pRoot);

	result = SAA_sceneInit();
	if(result != 3 && result != SI_SUCCESS)
		goto Failed;

	result = SAA_sceneGetCurrent(&theScene);
	if(result != SI_SUCCESS)
	{
		SE_MessageBox(0, "SAA_sceneGetCurrent failed.");
		goto Failed;
	}

	// Read the settings.
	if(!ExportReg_GetString("Filename", sFilename))
		sFilename = "model.abc";

	g_bDebugMode = FALSE;
	if(ExportReg_GetString("DebugMode", strDebugMode))
		g_bDebugMode = atoi(strDebugMode);

	bForceOverwrite = FALSE;
	if(ExportReg_GetString("ForceOverwrite", sForceValue))
		bForceOverwrite = atoi(sForceValue);

	if(SAA_sceneGetName(&theScene, sizeof(sceneName), sceneName) == SI_SUCCESS)
		strAnimName = sceneName;
	else
		strAnimName = "anim";

	if(!SE_OptionsDialog(&sFilename, &strAnimName, &g_bDebugMode, &bForceOverwrite))
		goto Failed;

	// Save the settings.
	ExportReg_SetString("Filename", sFilename);
	sprintf(szDebugMode, "%d", g_bDebugMode);
	ExportReg_SetString("DebugMode", szDebugMode);
	sprintf(szForce, "%d", bForceOverwrite);
	ExportReg_SetString("ForceOverwrite", szForce);

	SE_OpenLog();

	// If the file is there, add the animation to it.
	animOnly = FALSE;
	if(!bForceOverwrite)
	{
		pStream = streamsim_Open(sFilename, "rb");
		if(pStream)
		{
			if(SE_MessageBox(1, "Filename exists - append current animation to this file?") != SE_MB_YES)
			{
				pStream->Release();
				goto Failed;
			}

			request.m_pFile = pStream;
			if(model.Load(&request) == LT_OK)
			{
				animOnly = TRUE;
			}
			else
			{
				// talon: retail bug: the ExportString itself, not its
				// text, goes to the "%s" (both images). It works because
				// m_pStr is the object's first member.
				if(SE_MessageBox(1, "%s is an invalid model file, overwrite?", sFilename) == SE_MB_NO)
				{
					pStream->Release();
					goto Failed;
				}
			}

			pStream->Release();
		}
	}

	if(!softConv.ConvertScene(&theScene, animOnly, strAnimName))
		goto Failed;

	if(!animOnly)
	{
		if(!softConv.BuildVertexWeights())
		{
			SE_MessageBox(0, "Error converting vertex weights.");
			goto Failed;
		}

		if(!model.CopyModel(&softConv))
		{
			SE_MessageBox(0, "Error copying model geometry.");
			goto Failed;
		}

		model.TermAnims();
	}

	switch(model.AddAnims(&softConv))
	{
		case 0:
			break;

		case 1:
			SE_MessageBox(0, "Geometry in %s is different.", sFilename);
			goto Failed;

		case 2:
			SE_MessageBox(0, "Invalid animation data.");
			goto Failed;

		default:
			SE_MessageBox(0, "Generic error in AddAnims().");
			goto Failed;
	}

	SE_StatusBar(1, "Writing file...");

	pStream = streamsim_Open(sFilename, "wb");
	if(pStream)
	{
		model.Save(*pStream);
		pStream->Release();
	}
	else
	{
		SE_MessageBox(0, "Unable to open %s for writing.", sFilename);
		goto Failed;
	}

	SE_CloseLog();
	return SI_SUCCESS;

Failed:;
	SE_CloseLog();
	return SE_EXPORT_FAILED;
}


// AvP2 0x10025a01, NOLF 0x10051150.
extern "C" _CUS_EXTERN SI_Error cleanup(SAA_CustomContext context)
{
	return SI_SUCCESS;
}
