// PluginMain.cpp -- the plug-in's entry points (LithMayaExport.mll, 1999).
//
// talon: written from the image (progress/LithMayaExport_map.md); the file
// name is ours. MFnPlugin.h gives DllMain (0x1000a4d0) and, through
// MApiVersion.h, the exported MApiVersion ("101", the Maya 1.0.1 API). The
// plug-in registers one file translator, "abc", with the options script
// abcTranslatorOpts.

#include <maya/MFnPlugin.h>
#include <maya/MStatus.h>
#include <maya/MString.h>
#include "AbcTranslator.h"


// 0x1000a4f0
extern "C" __declspec(dllexport) MStatus initializePlugin(MObject obj)
{
	MStatus stat;
	MFnPlugin plugin(obj, "Monolith Productions - LithTech exporter", "1.0", "Any");

	stat = plugin.registerFileTranslator("abc", "", CAbcTranslator::creator,
		"abcTranslatorOpts", "", true);
	if (!stat)
	{
		stat.perror("registerFileTranslator");
		return stat;
	}

	return stat;
}


// 0x1000a5c0
extern "C" __declspec(dllexport) MStatus uninitializePlugin(MObject obj)
{
	MStatus stat;
	MFnPlugin plugin(obj);

	stat = plugin.deregisterFileTranslator("abc");
	if (!stat)
	{
		stat.perror("deregisterFileTranslator");
		return stat;
	}

	return stat;
}
