// QuickHelpDlg.cpp : implementation file
//
// 2001's Quick Help dialog, written from the image (0x44eeca..0x44efd8).

#include "bdefs.h"
#include "..\dedit.h"
#include "quickhelpdlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// The help text's three strings (the image's string table, 245..247; the
// names are ours: Build 69's resource.h gives these numbers to other
// strings)
#define IDS_QUICKHELP_VIEWS		245
#define IDS_QUICKHELP_BRUSHES	246
#define IDS_QUICKHELP_MOVING	247

/////////////////////////////////////////////////////////////////////////////
// CQuickHelpDlg dialog


CQuickHelpDlg::CQuickHelpDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CQuickHelpDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CQuickHelpDlg)
	//}}AFX_DATA_INIT
}


// 0x44ef03
void CQuickHelpDlg::DoDataExchange(CDataExchange* pDX)
{
	//{{AFX_DATA_MAP(CQuickHelpDlg)
	//}}AFX_DATA_MAP
}


// 0x4db5a8
BEGIN_MESSAGE_MAP(CQuickHelpDlg, CDialog)
	//{{AFX_MSG_MAP(CQuickHelpDlg)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CQuickHelpDlg message handlers

// 0x44ef06
BOOL CQuickHelpDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();

	CString sText, sBrushes, sMoving;

	CWnd *pText = GetDlgItem(IDC_QHELPTEXT);
	if(pText)
	{
		sText.LoadString(IDS_QUICKHELP_VIEWS);
		sBrushes.LoadString(IDS_QUICKHELP_BRUSHES);
		sMoving.LoadString(IDS_QUICKHELP_MOVING);

		sText += sBrushes + sMoving;

		pText->SetWindowText(sText);
	}

	return TRUE;
}
