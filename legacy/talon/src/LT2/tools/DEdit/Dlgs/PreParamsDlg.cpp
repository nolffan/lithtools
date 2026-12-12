// PreParamsDlg.cpp : implementation file
//
// 2001's "PreProcessor Parameters" dialog (dialog 148), written from the
// image (0x4442ce..0x4443dc). The class, file and member names are ours:
// the module sits between PreLightMap and PrePoly in the image, so its
// file name sorts there.
//
// Nothing in the image makes the dialog: its constructor, DoDataExchange,
// GetMessageMap and vtable are not linked. Only its message map (0x4da510,
// entries at 0x4da468, a data object that the linker always keeps) and
// the functions that the map reaches are in the image. Thus this file
// gives the class, its message map and these two functions only.

#include "bdefs.h"
#include "..\dedit.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// The dialog's check boxes (dialog 148 in the image's resources)
#define IDC_PP_BSP			1030	// "Generate Bsp"
#define IDC_PP_SEAL			1031	// "Seal World"
#define IDC_PP_OPTIMIZE		1034	// "Perform Full Optimization"
#define IDC_PP_LIGHT		1035	// "Process Lighting"
#define IDC_PP_FAST			1036	// "Fast Approximation"
#define IDC_PP_SKY			1038	// "Add Sky"

/////////////////////////////////////////////////////////////////////////////
// CPreParamsDlg dialog

class CPreParamsDlg : public CDialog
{
// Dialog Data
public:
	enum { IDD = 148 };
	CString	m_WorldName;	// +0x5c
	BOOL	m_bBsp;			// +0x60
	BOOL	m_bLight;		// +0x64
	BOOL	m_bOptimize;	// +0x68
	CString	m_CommandLine;	// +0x6c: edit 1033
	CString	m_ExtraParams;	// +0x70: edit 1037
	BOOL	m_bSky;			// +0x74
	BOOL	m_bSeal;		// +0x78
	BOOL	m_bFast;		// +0x7c

// Implementation
protected:
	void	UpdateCommandLine(BOOL bWorldName, BOOL bUpdateData);

	afx_msg void OnCheck();
	DECLARE_MESSAGE_MAP()
};


// 0x4da510
BEGIN_MESSAGE_MAP(CPreParamsDlg, CDialog)
	ON_BN_CLICKED(IDC_PP_BSP, OnCheck)
	ON_BN_CLICKED(IDC_PP_LIGHT, OnCheck)
	ON_BN_CLICKED(IDC_PP_OPTIMIZE, OnCheck)
	ON_BN_CLICKED(IDC_PP_SEAL, OnCheck)
	ON_BN_CLICKED(IDC_PP_SKY, OnCheck)
	ON_BN_CLICKED(IDC_PP_FAST, OnCheck)
END_MESSAGE_MAP()


/////////////////////////////////////////////////////////////////////////////
// CPreParamsDlg message handlers

// Makes the processor's command line from the check boxes (0x4442ce).
void CPreParamsDlg::UpdateCommandLine(BOOL bWorldName, BOOL bUpdateData)
{
	m_CommandLine = "";
	m_CommandLine += "Processor ";

	if(bWorldName)
		m_CommandLine += m_WorldName + " ";

	m_CommandLine += m_bBsp ? "-bsp " : "";
	m_CommandLine += m_bLight ? "-light " : "";
	m_CommandLine += m_bOptimize ? "-optimize " : "";
	m_CommandLine += m_bFast ? "-fast " : "";
	m_CommandLine += m_bSeal ? "-unseen " : "";
	m_CommandLine += m_bSky ? "-sky " : "";

	if(bUpdateData)
		UpdateData(FALSE);
}

// Each check box (0x4443c5).
void CPreParamsDlg::OnCheck()
{
	UpdateData(TRUE);
	UpdateCommandLine(TRUE, TRUE);
}
