#include "pch.h"
#include "HTSApp.h"
#include "MainFrm.h"

CHTSApp theApp;

BEGIN_MESSAGE_MAP(CHTSApp, CWinAppEx)
END_MESSAGE_MAP()

BOOL CHTSApp::InitInstance()
{
    INITCOMMONCONTROLSEX InitCtrls{};
    InitCtrls.dwSize = sizeof(InitCtrls);
    InitCtrls.dwICC = ICC_WIN95_CLASSES | ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&InitCtrls);

    CWinAppEx::InitInstance();

    EnableTaskbarInteraction(FALSE);
    SetRegistryKey(L"AntigravitySecuritiesHTS");

    InitContextMenuManager();
    InitKeyboardManager();
    InitTooltipManager();

    CMainFrame* pFrame = new CMainFrame();
    if (!pFrame)
        return FALSE;

    m_pMainWnd = pFrame;

    if (!pFrame->LoadFrame(IDR_MAINFRAME,
        WS_OVERLAPPEDWINDOW | FWS_ADDTOTITLE, nullptr, nullptr))
    {
        return FALSE;
    }

    pFrame->ShowWindow(SW_SHOWMAXIMIZED);
    pFrame->UpdateWindow();
    return TRUE;
}

int CHTSApp::ExitInstance()
{
    return CWinAppEx::ExitInstance();
}
