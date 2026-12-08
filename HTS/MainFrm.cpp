#include "pch.h"
#include "MainFrm.h"
#include "Resource.h"

static UINT indicators[] =
{
    ID_SEPARATOR,
    ID_INDICATOR_MARKET_STATUS,
    ID_INDICATOR_KOSPI,
    ID_INDICATOR_KOSDAQ,
    ID_INDICATOR_CASH,
    ID_INDICATOR_TIME,
};

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWndEx)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_WM_SETFOCUS()
    ON_MESSAGE(WM_HTS_STOCK_SELECTED, &CMainFrame::OnStockSelected)
    ON_MESSAGE(WM_HTS_PRICE_PICKED, &CMainFrame::OnPricePicked)
    ON_MESSAGE(WM_HTS_ORDER_SUBMITTED, &CMainFrame::OnOrderSubmitted)
    ON_MESSAGE(WM_HTS_CANCEL_ORDER, &CMainFrame::OnCancelOrder)
    ON_COMMAND(ID_VIEW_WATCHLIST, &CMainFrame::OnViewWatchlist)
    ON_UPDATE_COMMAND_UI(ID_VIEW_WATCHLIST, &CMainFrame::OnUpdateViewWatchlist)
    ON_COMMAND(ID_VIEW_ORDERENTRY, &CMainFrame::OnViewOrderEntry)
    ON_UPDATE_COMMAND_UI(ID_VIEW_ORDERENTRY, &CMainFrame::OnUpdateViewOrderEntry)
    ON_COMMAND(ID_VIEW_ACCOUNT, &CMainFrame::OnViewAccount)
    ON_UPDATE_COMMAND_UI(ID_VIEW_ACCOUNT, &CMainFrame::OnUpdateViewAccount)
    ON_COMMAND(ID_SIM_TOGGLE, &CMainFrame::OnSimToggle)
    ON_UPDATE_COMMAND_UI(ID_SIM_TOGGLE, &CMainFrame::OnUpdateSimToggle)
    ON_COMMAND(ID_SIM_SPEED_NORMAL, &CMainFrame::OnSimSpeedNormal)
    ON_UPDATE_COMMAND_UI(ID_SIM_SPEED_NORMAL, &CMainFrame::OnUpdateSimSpeedNormal)
    ON_COMMAND(ID_SIM_SPEED_FAST, &CMainFrame::OnSimSpeedFast)
    ON_UPDATE_COMMAND_UI(ID_SIM_SPEED_FAST, &CMainFrame::OnUpdateSimSpeedFast)
    ON_COMMAND(ID_SIM_RESET_ACCOUNT, &CMainFrame::OnSimResetAccount)
    ON_COMMAND(ID_ORDER_QUICK_BUY, &CMainFrame::OnOrderQuickBuy)
    ON_COMMAND(ID_ORDER_QUICK_SELL, &CMainFrame::OnOrderQuickSell)
    ON_COMMAND(ID_HELP_ABOUT_HTS, &CMainFrame::OnHelpAboutHts)
END_MESSAGE_MAP()

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
    if (!CFrameWndEx::PreCreateWindow(cs))
        return FALSE;

    cs.dwExStyle &= ~WS_EX_CLIENTEDGE;
    cs.lpszClass = AfxRegisterWndClass(0, ::LoadCursor(nullptr, IDC_ARROW),
        nullptr, AfxGetApp()->LoadStandardIcon(IDI_APPLICATION));
    cs.cx = 1480;
    cs.cy = 920;
    return TRUE;
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CFrameWndEx::OnCreate(lpCreateStruct) == -1)
        return -1;

    // Visual Studio 2007 ObsidianBlack 다크 테마 적용
    CMFCVisualManagerOffice2007::SetStyle(CMFCVisualManagerOffice2007::Office2007_ObsidianBlack);
    CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerOffice2007));

    if (!m_wndMenuBar.Create(this))
        return -1;
    m_wndMenuBar.SetPaneStyle(m_wndMenuBar.GetPaneStyle() | CBRS_SIZE_DYNAMIC | CBRS_TOOLTIPS | CBRS_FLYBY);

    if (!m_wndStatusBar.Create(this))
        return -1;
    m_wndStatusBar.SetIndicators(indicators, sizeof(indicators) / sizeof(UINT));
    m_wndStatusBar.SetPaneInfo(1, ID_INDICATOR_MARKET_STATUS, SBPS_NORMAL, 110);
    m_wndStatusBar.SetPaneInfo(2, ID_INDICATOR_KOSPI, SBPS_NORMAL, 185);
    m_wndStatusBar.SetPaneInfo(3, ID_INDICATOR_KOSDAQ, SBPS_NORMAL, 185);
    m_wndStatusBar.SetPaneInfo(4, ID_INDICATOR_CASH, SBPS_NORMAL, 195);
    m_wndStatusBar.SetPaneInfo(5, ID_INDICATOR_TIME, SBPS_NORMAL, 75);

    EnableDocking(CBRS_ALIGN_ANY);

    m_engine.Initialize();

    // Central View (Stock Banner + OrderBook + Candlestick Chart)
    if (!m_centerView.Create(this, AFX_IDW_PANE_FIRST))
        return -1;

    // Left Pane: Watchlist
    if (!m_wndWatchlist.Create(L"관심종목 / 실시간 시세", this, CRect(0, 0, 320, 600),
        TRUE, ID_PANE_WATCHLIST,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_LEFT | CBRS_FLOAT_MULTI))
        return -1;
    m_wndWatchlist.EnableDocking(CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT);
    DockPane(&m_wndWatchlist);

    // Right Pane: Order Entry
    if (!m_wndOrderEntry.Create(L"주식 주문 (매수/매도)", this, CRect(0, 0, 275, 600),
        TRUE, ID_PANE_ORDERENTRY,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_RIGHT | CBRS_FLOAT_MULTI))
        return -1;
    m_wndOrderEntry.SetEngine(&m_engine);
    m_wndOrderEntry.EnableDocking(CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT);
    DockPane(&m_wndOrderEntry);

    // Bottom Pane: Account / Holdings / Orders / Executions
    if (!m_wndAccount.Create(L"계좌 / 잔고 / 체결", this, CRect(0, 0, 800, 230),
        TRUE, ID_PANE_ACCOUNT,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_BOTTOM | CBRS_FLOAT_MULTI))
        return -1;
    m_wndAccount.SetEngine(&m_engine);
    m_wndAccount.EnableDocking(CBRS_ALIGN_TOP | CBRS_ALIGN_BOTTOM);
    DockPane(&m_wndAccount);

    RefreshAllViews(true);

    // 실시간 시세 시뮬레이션 타이머 시작 (기본 500ms)
    SetTimer(1, m_simIntervalMs, nullptr);
    return 0;
}

void CMainFrame::OnSize(UINT nType, int cx, int cy)
{
    CFrameWndEx::OnSize(nType, cx, cy);
}

void CMainFrame::OnSetFocus(CWnd* /*pOldWnd*/)
{
    if (m_centerView.GetSafeHwnd())
        m_centerView.SetFocus();
}

void CMainFrame::OnDestroy()
{
    KillTimer(1);
    CFrameWndEx::OnDestroy();
}

void CMainFrame::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == 1 && m_simRunning)
    {
        m_engine.StepSimulation();
        RefreshAllViews(false);
    }
    CFrameWndEx::OnTimer(nIDEvent);
}

void CMainFrame::RefreshAllViews(bool resetOrderPrice)
{
    // 엔진의 최신 시세/계좌 상태를 중앙 뷰, 도킹 패널 3곳, 상태 표시줄에 일괄 반영
    const StockInfo* active = m_engine.GetActiveStock();
    m_centerView.UpdateStock(active);
    m_wndWatchlist.RefreshStocks(m_engine.GetStocks(), m_engine.GetActiveStockCode());
    m_wndOrderEntry.RefreshContext(resetOrderPrice);
    m_wndAccount.RefreshAll();
    UpdateStatusBar();
}

void CMainFrame::UpdateStatusBar()
{
    if (!m_wndStatusBar.GetSafeHwnd()) return;

    m_wndStatusBar.SetPaneText(1, m_simRunning ? L"장중 (실시간)" : L"시세 일시정지");

    const auto& kp = m_engine.GetKospi();
    CString kpStr;
    kpStr.Format(L"KOSPI %.2f (%+.2f%%)", kp.value, kp.ChangeRate());
    m_wndStatusBar.SetPaneText(2, kpStr);

    const auto& kq = m_engine.GetKosdaq();
    CString kqStr;
    kqStr.Format(L"KOSDAQ %.2f (%+.2f%%)", kq.value, kq.ChangeRate());
    m_wndStatusBar.SetPaneText(3, kqStr);

    CString cashStr;
    cashStr.Format(L"주문가능: %s원", FormatComma(m_engine.GetCashBalance()).GetString());
    m_wndStatusBar.SetPaneText(4, cashStr);

    SYSTEMTIME st;
    GetLocalTime(&st);
    CString timeStr;
    timeStr.Format(L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    m_wndStatusBar.SetPaneText(5, timeStr);
}

LRESULT CMainFrame::OnStockSelected(WPARAM wParam, LPARAM /*lParam*/)
{
    int idx = static_cast<int>(wParam);
    const auto& stocks = m_engine.GetStocks();
    if (idx >= 0 && idx < static_cast<int>(stocks.size()))
    {
        m_engine.SetActiveStockCode(stocks[idx].code);
        RefreshAllViews(true);
    }
    return 0;
}

LRESULT CMainFrame::OnPricePicked(WPARAM wParam, LPARAM /*lParam*/)
{
    long long price = static_cast<long long>(wParam);
    m_wndOrderEntry.SetPickedPrice(price);
    return 0;
}

LRESULT CMainFrame::OnOrderSubmitted(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RefreshAllViews(false);
    return 0;
}

LRESULT CMainFrame::OnCancelOrder(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RefreshAllViews(false);
    return 0;
}

void CMainFrame::OnViewWatchlist()
{
    m_wndWatchlist.ShowPane(!m_wndWatchlist.IsVisible(), FALSE, TRUE);
}

void CMainFrame::OnUpdateViewWatchlist(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(m_wndWatchlist.IsVisible());
}

void CMainFrame::OnViewOrderEntry()
{
    m_wndOrderEntry.ShowPane(!m_wndOrderEntry.IsVisible(), FALSE, TRUE);
}

void CMainFrame::OnUpdateViewOrderEntry(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(m_wndOrderEntry.IsVisible());
}

void CMainFrame::OnViewAccount()
{
    m_wndAccount.ShowPane(!m_wndAccount.IsVisible(), FALSE, TRUE);
}

void CMainFrame::OnUpdateViewAccount(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(m_wndAccount.IsVisible());
}

void CMainFrame::OnSimToggle()
{
    m_simRunning = !m_simRunning;
    UpdateStatusBar();
}

void CMainFrame::OnUpdateSimToggle(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(!m_simRunning);
}

void CMainFrame::OnSimSpeedNormal()
{
    m_simIntervalMs = 500;
    KillTimer(1);
    // 실시간 시세 시뮬레이션 타이머 시작 (기본 500ms)
    SetTimer(1, m_simIntervalMs, nullptr);
}

void CMainFrame::OnUpdateSimSpeedNormal(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(m_simIntervalMs == 500);
}

void CMainFrame::OnSimSpeedFast()
{
    m_simIntervalMs = 200;
    KillTimer(1);
    // 실시간 시세 시뮬레이션 타이머 시작 (기본 500ms)
    SetTimer(1, m_simIntervalMs, nullptr);
}

void CMainFrame::OnUpdateSimSpeedFast(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(m_simIntervalMs == 200);
}

void CMainFrame::OnSimResetAccount()
{
    if (AfxMessageBox(L"모의투자 계좌를 초기 상태(예수금 1억원)로 초기화하시겠습니까?",
        MB_YESNO | MB_ICONQUESTION) == IDYES)
    {
        m_engine.ResetAccount();
        RefreshAllViews(false);
    }
}

void CMainFrame::OnOrderQuickBuy()
{
    m_wndOrderEntry.ShowPane(TRUE, FALSE, TRUE);
    m_wndOrderEntry.SetOrderSide(OrderSide::Buy);
}

void CMainFrame::OnOrderQuickSell()
{
    m_wndOrderEntry.ShowPane(TRUE, FALSE, TRUE);
    m_wndOrderEntry.SetOrderSide(OrderSide::Sell);
}

void CMainFrame::OnHelpAboutHts()
{
    AfxMessageBox(
        L"Antigravity 증권 HTS Pro (MFC / Visual Studio 2022)\n\n"
        L"- 실시간 10단계 호가창 (호가 클릭 시 주문단가 자동입력)\n"
        L"- 실시간 캔들스틱 차트 + 이동평균선(MA5/20/60) + 거래량\n"
        L"- 지정가/시장가 매수·매도 및 미체결 자동체결 엔진\n"
        L"- 보유잔고/평가손익/체결내역/시세로그 실시간 연동",
        MB_ICONINFORMATION | MB_OK);
}
