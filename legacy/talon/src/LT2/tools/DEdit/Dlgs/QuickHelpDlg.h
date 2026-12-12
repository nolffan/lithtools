#if !defined(AFX_QUICKHELPDLG_H__INCLUDED_)
#define AFX_QUICKHELPDLG_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// QuickHelpDlg.h : header file
//
// 2001's Quick Help dialog (IDD_QUICKHELP, 198), opened by
// CDEditApp::OnQuickHelp (0x416a82). The file name is ours: the module
// sits between PropPageOptionsRun and Refs in the image
// (0x44eeca..0x44efd8), so its file name sorts there.

/////////////////////////////////////////////////////////////////////////////
// CQuickHelpDlg dialog

class CQuickHelpDlg : public CDialog
{
// Construction
public:
	CQuickHelpDlg(CWnd* pParent = NULL);   // standard constructor (0x44eeca)

// Dialog Data
	//{{AFX_DATA(CQuickHelpDlg)
	enum { IDD = IDD_QUICKHELP };
	//}}AFX_DATA

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CQuickHelpDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CQuickHelpDlg)
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}

#endif // !defined(AFX_QUICKHELPDLG_H__INCLUDED_)
