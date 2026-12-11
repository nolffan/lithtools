// AbcTranslator.h -- the "abc" file translator (LithMayaExport.mll, 1999).
//
// talon: written from the image (progress/LithMayaExport_map.md). The
// class and file names are ours; the class is 0x18 bytes (the creator's
// operator new at 0x10007590). Its vtable (0x100162dc) is MPxFileTranslator's
// eight virtuals: reader is MPxFileTranslator's own.

#ifndef __ABCTRANSLATOR_H__
#define __ABCTRANSLATOR_H__

#include <maya/MPxFileTranslator.h>
#include <maya/MObject.h>
#include <maya/MItDag.h>
#include "GeometryBuilder.h"
#include "AnimationBuilder.h"

class Model;

class CAbcTranslator : public MPxFileTranslator
{
public:
							CAbcTranslator();
	virtual					~CAbcTranslator();

	static void*			creator();

	virtual MStatus			writer(const MFileObject &file, const MString &optionsString,
								FileAccessMode mode);
	virtual bool			haveReadMethod() const;
	virtual bool			haveWriteMethod() const;
	virtual MString			defaultExtension() const;
	virtual bool			canBeOpened() const;
	virtual MFileKind		identifyFile(const MFileObject &file, const char *buffer,
								short size) const;

	void					CopyAnimName(char *pDest, const char *pSrc, int maxLen);
	BOOL					SaveModel(const char *pFilename, Model *pModel);

	CGeometryBuilder		m_GeometryBuilder;		// 0x08
	CAnimationBuilder		m_AnimationBuilder;		// 0x0c
};

// The helpers the builders share (the names ours).
BOOL	IsMeshDeformation(MObject node);
BOOL	FindSelectedNode(MItDag *pDagIt);
void	DebugPrintNode(MObject node);
void	DebugIndent();
void	DebugUnindent();

#endif  // __ABCTRANSLATOR_H__
