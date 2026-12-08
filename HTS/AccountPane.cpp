#include "pch.h"
#include "AccountPane.h"
#include "MarketEngine.h"
#include "Resource.h"

#define IDC_ACC_TAB       4301
#define IDC_ACC_HOLDINGS  4302
#define IDC_ACC_ORDERS    4303
#define IDC_ACC_EXECS     4304
#define IDC_ACC_LOGS      4305

BEGIN_MESSAGE_MAP(CAccountPane, CDockablePane)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_PAINT()
    ON_WM_CTLCOLOR()
    ON_NOTIFY(TCN_SELCHANGE, IDC_ACC_TAB, &CAccountPane::OnTabChanged)
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_ACC_HOLDINGS, &CAccountPane::OnHoldingsCustomDraw)
    ON_NOTIFY(NM_DBLCLK, IDC_ACC_ORDERS, &CAccountPane::OnOrdersDblClick)
    ON_NOTIFY(NM_DBLCLK, IDC_ACC_HOLDINGS, &CAccountPane::OnHoldingsDblClick)
END_MESSAGE_MAP()

int CAccountPane::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CDockablePane::OnCreate(lpCreateStruct) == -1)
        return -1;

    m_font.CreatePointFont(90, L"맑은 고딕");
    LOGFONT lf{};
    m_font.GetLogFont(&lf);
    lf.lfWeight = FW_BOLD;
    m_fontBold.CreateFontIndirect(&lf);
    m_bgBrush.CreateSolidBrush(RGB(20, 24, 33));

    m_lblSummary.Create(L"예수금: -", WS_CHILD | WS_VISIBLE, CRect(0, 0, 100, 24), this);
    m_lblSummary.SetFont(&m_fontBold);

    m_tab.Create(WS_CHILD | WS_VISIBLE | TCS_TABS, CRect(0, 0, 100, 26), this, IDC_ACC_TAB);
    m_tab.SetFont(&m_font);
    m_tab.InsertItem(0, L"보유잔고");
    m_tab.InsertItem(1, L"미체결 / 주문내역 (더블클릭 취소)");
    m_tab.InsertItem(2, L"체결내역");
    m_tab.InsertItem(3, L"시세/주문 로그");

    DWORD listStyle = WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS;
    DWORD exStyle = LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES;

    // Holdings
    m_listHoldings.Create(listStyle | WS_VISIBLE, CRect(0, 0, 100, 100), this, IDC_ACC_HOLDINGS);
    m_listHoldings.SetFont(&m_font);
    m_listHoldings.SetExtendedStyle(exStyle);
    m_listHoldings.SetBkColor(RGB(20, 24, 33));
    m_listHoldings.SetTextBkColor(RGB(20, 24, 33));
    m_listHoldings.SetTextColor(RGB(226, 232, 240));
    m_listHoldings.InsertColumn(0, L"종목코드", LVCFMT_CENTER, 88);
    m_listHoldings.InsertColumn(1, L"종목명",   LVCFMT_LEFT,   115);
    m_listHoldings.InsertColumn(2, L"보유수량", LVCFMT_RIGHT,  88);
    m_listHoldings.InsertColumn(3, L"매입단가", LVCFMT_RIGHT,  90);
    m_listHoldings.InsertColumn(4, L"현재가",   LVCFMT_RIGHT,  90);
    m_listHoldings.InsertColumn(5, L"평가금액", LVCFMT_RIGHT,  110);
    m_listHoldings.InsertColumn(6, L"평가손익", LVCFMT_RIGHT,  105);
    m_listHoldings.InsertColumn(7, L"수익률",   LVCFMT_RIGHT,  80);

    // Orders
    m_listOrders.Create(listStyle, CRect(0, 0, 100, 100), this, IDC_ACC_ORDERS);
    m_listOrders.SetFont(&m_font);
    m_listOrders.SetExtendedStyle(exStyle);
    m_listOrders.SetBkColor(RGB(20, 24, 33));
    m_listOrders.SetTextBkColor(RGB(20, 24, 33));
    m_listOrders.SetTextColor(RGB(226, 232, 240));
    m_listOrders.InsertColumn(0, L"주문번호",   LVCFMT_CENTER, 72);
    m_listOrders.InsertColumn(1, L"주문시간",   LVCFMT_CENTER, 76);
    m_listOrders.InsertColumn(2, L"종목명",     LVCFMT_LEFT,   110);
    m_listOrders.InsertColumn(3, L"구분",       LVCFMT_CENTER, 64);
    m_listOrders.InsertColumn(4, L"주문단가",   LVCFMT_RIGHT,  90);
    m_listOrders.InsertColumn(5, L"주문수량",   LVCFMT_RIGHT,  76);
    m_listOrders.InsertColumn(6, L"미체결수량", LVCFMT_RIGHT,  84);
    m_listOrders.InsertColumn(7, L"상태",       LVCFMT_CENTER, 80);

    // Executions
    m_listExecs.Create(listStyle, CRect(0, 0, 100, 100), this, IDC_ACC_EXECS);
    m_listExecs.SetFont(&m_font);
    m_listExecs.SetExtendedStyle(exStyle);
    m_listExecs.SetBkColor(RGB(20, 24, 33));
    m_listExecs.SetTextBkColor(RGB(20, 24, 33));
    m_listExecs.SetTextColor(RGB(226, 232, 240));
    m_listExecs.InsertColumn(0, L"체결시간", LVCFMT_CENTER, 80);
    m_listExecs.InsertColumn(1, L"주문번호", LVCFMT_CENTER, 76);
    m_listExecs.InsertColumn(2, L"종목명",   LVCFMT_LEFT,   110);
    m_listExecs.InsertColumn(3, L"매매구분", LVCFMT_CENTER, 70);
    m_listExecs.InsertColumn(4, L"체결가",   LVCFMT_RIGHT,  95);
    m_listExecs.InsertColumn(5, L"체결수량", LVCFMT_RIGHT,  80);
    m_listExecs.InsertColumn(6, L"체결금액", LVCFMT_RIGHT,  115);

    // Logs
    m_listLogs.Create(WS_CHILD | WS_VSCROLL | LBS_NOINTEGRALHEIGHT, CRect(0, 0, 100, 100), this, IDC_ACC_LOGS);
    m_listLogs.SetFont(&m_font);

    ShowActiveTab();
    return 0;
}

void CAccountPane::OnUpdateCmdUI(CFrameWnd* pTarget, BOOL /*bDisableIfNoHndler*/)
{
    // 패널 내부 컨트롤이 idle 시 자동 비활성화되지 않도록 FALSE 전달
    CDockablePane::OnUpdateCmdUI(pTarget, FALSE);
}

void CAccountPane::OnSize(UINT nType, int cx, int cy)
{
    CDockablePane::OnSize(nType, cx, cy);
    if (cx <= 0 || cy <= 0 || !m_tab.GetSafeHwnd()) return;

    const int summaryH = 26;
    const int tabH = 26;
    m_lblSummary.MoveWindow(10, 4, cx - 20, summaryH - 4);
    m_tab.MoveWindow(0, summaryH, cx, tabH);

    CRect rcBody(0, summaryH + tabH, cx, (std::max)(summaryH + tabH, cy));
    m_listHoldings.MoveWindow(rcBody);
    m_listOrders.MoveWindow(rcBody);
    m_listExecs.MoveWindow(rcBody);
    m_listLogs.MoveWindow(rcBody);
}

void CAccountPane::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    dc.FillSolidRect(&rc, RGB(20, 24, 33));
}

HBRUSH CAccountPane::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    if (nCtlColor == CTLCOLOR_STATIC)
    {
        pDC->SetBkColor(RGB(20, 24, 33));
        pDC->SetTextColor(RGB(235, 240, 248));
        return m_bgBrush;
    }
    if (nCtlColor == CTLCOLOR_LISTBOX)
    {
        pDC->SetBkColor(RGB(20, 24, 33));
        pDC->SetTextColor(RGB(190, 205, 225));
        return m_bgBrush;
    }
    return CDockablePane::OnCtlColor(pDC, pWnd, nCtlColor);
}

void CAccountPane::ShowActiveTab()
{
    int sel = m_tab.GetCurSel();
    m_listHoldings.ShowWindow(sel == 0 ? SW_SHOW : SW_HIDE);
    m_listOrders.ShowWindow(sel == 1 ? SW_SHOW : SW_HIDE);
    m_listExecs.ShowWindow(sel == 2 ? SW_SHOW : SW_HIDE);
    m_listLogs.ShowWindow(sel == 3 ? SW_SHOW : SW_HIDE);
}

void CAccountPane::OnTabChanged(NMHDR* /*pNMHDR*/, LRESULT* pResult)
{
    *pResult = 0;
    ShowActiveTab();
}

void CAccountPane::RefreshAll()
{
    if (!m_pEngine || !GetSafeHwnd()) return;
    RefreshSummary();
    RefreshHoldings();
    RefreshOrders();
    RefreshExecutions();
    RefreshLogs();
}

void CAccountPane::RefreshSummary()
{
    long long cash = m_pEngine->GetCashBalance();
    long long evalAmt = m_pEngine->GetTotalEvalAmount();
    long long buyAmt = m_pEngine->GetTotalPurchaseAmount();
    long long pnl = m_pEngine->GetTotalProfitLoss();
    double rate = m_pEngine->GetTotalProfitRate();
    long long totalAsset = cash + evalAmt;

    CString txt;
    txt.Format(L"예수금: %s원   |   주식평가: %s원   |   총자산: %s원   |   매입원금: %s원   |   평가손익: %s원 (%+.2f%%)",
        FormatComma(cash).GetString(),
        FormatComma(evalAmt).GetString(),
        FormatComma(totalAsset).GetString(),
        FormatComma(buyAmt).GetString(),
        FormatSignedComma(pnl).GetString(),
        rate);
    m_lblSummary.SetWindowText(txt);
}

void CAccountPane::RefreshHoldings()
{
    const auto& holdings = m_pEngine->GetHoldings();
    m_listHoldings.SetRedraw(FALSE);

    bool sameCount = (m_listHoldings.GetItemCount() == static_cast<int>(holdings.size()));
    if (!sameCount)
        m_listHoldings.DeleteAllItems();

    for (int i = 0; i < static_cast<int>(holdings.size()); ++i)
    {
        const auto& h = holdings[i];
        const StockInfo* s = m_pEngine->FindStock(h.stockCode);
        long long curPrice = s ? s->currentPrice : h.avgPrice;
        long long evalAmt = curPrice * h.qty;
        long long pnl = (curPrice - h.avgPrice) * h.qty;
        double rate = (h.avgPrice > 0)
            ? (static_cast<double>(curPrice - h.avgPrice) / static_cast<double>(h.avgPrice)) * 100.0
            : 0.0;

        CString rateStr;
        rateStr.Format(L"%+.2f%%", rate);

        if (!sameCount)
            m_listHoldings.InsertItem(i, h.stockCode);
        else
            m_listHoldings.SetItemText(i, 0, h.stockCode);

        m_listHoldings.SetItemText(i, 1, h.stockName);
        m_listHoldings.SetItemText(i, 2, FormatComma(h.qty));
        m_listHoldings.SetItemText(i, 3, FormatComma(h.avgPrice));
        m_listHoldings.SetItemText(i, 4, FormatComma(curPrice));
        m_listHoldings.SetItemText(i, 5, FormatComma(evalAmt));
        m_listHoldings.SetItemText(i, 6, FormatSignedComma(pnl));
        m_listHoldings.SetItemText(i, 7, rateStr);
        m_listHoldings.SetItemData(i, static_cast<DWORD_PTR>(pnl > 0 ? 1 : (pnl < 0 ? -1 : 0)));
    }

    m_listHoldings.SetRedraw(TRUE);
    m_listHoldings.Invalidate(FALSE);
}

void CAccountPane::RefreshOrders()
{
    const auto& orders = m_pEngine->GetOrders();
    int curCount = m_listOrders.GetItemCount();
    int newCount = static_cast<int>(orders.size());

    // 타이머 갱신 시 사용자의 행 선택이 풀리지 않도록 개수가 같으면 제자리 갱신하고,
    // 개수가 바뀔 때는 기존 선택된 orderId를 기억했다가 복원합니다.
    long long selectedOrderId = -1;
    POSITION pos = m_listOrders.GetFirstSelectedItemPosition();
    if (pos)
    {
        int selIdx = m_listOrders.GetNextSelectedItem(pos);
        selectedOrderId = static_cast<long long>(m_listOrders.GetItemData(selIdx));
    }

    bool sameCount = (curCount == newCount);
    m_listOrders.SetRedraw(FALSE);
    if (!sameCount)
        m_listOrders.DeleteAllItems();

    for (int i = 0; i < newCount; ++i)
    {
        const auto& o = orders[i];
        CString idStr;
        idStr.Format(L"%lld", o.orderId);
        CString sideStr = (o.side == OrderSide::Buy) ? L"매수" : L"매도";
        CString statusStr = L"미체결";
        if (o.status == OrderStatus::Filled) statusStr = L"체결완료";
        else if (o.status == OrderStatus::Cancelled) statusStr = L"취소됨";

        if (!sameCount)
            m_listOrders.InsertItem(i, idStr);
        else
            m_listOrders.SetItemText(i, 0, idStr);

        m_listOrders.SetItemText(i, 1, o.orderTime);
        m_listOrders.SetItemText(i, 2, o.stockName);
        m_listOrders.SetItemText(i, 3, sideStr);
        m_listOrders.SetItemText(i, 4, FormatComma(o.orderPrice));
        m_listOrders.SetItemText(i, 5, FormatComma(o.orderQty));
        m_listOrders.SetItemText(i, 6, FormatComma(o.remainQty));
        m_listOrders.SetItemText(i, 7, statusStr);
        m_listOrders.SetItemData(i, static_cast<DWORD_PTR>(o.orderId));

        if (!sameCount && o.orderId == selectedOrderId)
            m_listOrders.SetItemState(i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }

    m_listOrders.SetRedraw(TRUE);
    if (sameCount)
        m_listOrders.Invalidate(FALSE);
}

void CAccountPane::RefreshExecutions()
{
    const auto& execs = m_pEngine->GetExecutions();
    int newCount = static_cast<int>(execs.size());
    if (m_listExecs.GetItemCount() == newCount)
        return;

    long long selectedExecId = -1;
    POSITION pos = m_listExecs.GetFirstSelectedItemPosition();
    if (pos)
    {
        int selIdx = m_listExecs.GetNextSelectedItem(pos);
        selectedExecId = static_cast<long long>(m_listExecs.GetItemData(selIdx));
    }

    m_listExecs.SetRedraw(FALSE);
    m_listExecs.DeleteAllItems();

    for (int i = 0; i < newCount; ++i)
    {
        const auto& e = execs[i];
        CString idStr;
        idStr.Format(L"%lld", e.orderId);
        CString sideStr = (e.side == OrderSide::Buy) ? L"매수" : L"매도";

        m_listExecs.InsertItem(i, e.execTime);
        m_listExecs.SetItemText(i, 1, idStr);
        m_listExecs.SetItemText(i, 2, e.stockName);
        m_listExecs.SetItemText(i, 3, sideStr);
        m_listExecs.SetItemText(i, 4, FormatComma(e.execPrice));
        m_listExecs.SetItemText(i, 5, FormatComma(e.execQty));
        m_listExecs.SetItemText(i, 6, FormatComma(e.execPrice * e.execQty));
        m_listExecs.SetItemData(i, static_cast<DWORD_PTR>(e.execId));

        if (e.execId == selectedExecId)
            m_listExecs.SetItemState(i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }

    m_listExecs.SetRedraw(TRUE);
}

void CAccountPane::RefreshLogs()
{
    const auto& logs = m_pEngine->GetMarketLogs();
    int newCount = static_cast<int>(logs.size());
    if (m_listLogs.GetCount() == newCount)
    {
        if (newCount == 0) return;
        CString firstLine;
        m_listLogs.GetText(0, firstLine);
        if (firstLine == logs.front())
            return;
    }

    CString selectedText;
    int curSel = m_listLogs.GetCurSel();
    if (curSel != LB_ERR)
        m_listLogs.GetText(curSel, selectedText);

    m_listLogs.SetRedraw(FALSE);
    m_listLogs.ResetContent();
    int restoreIdx = LB_ERR;
    int idx = 0;
    for (const auto& line : logs)
    {
        m_listLogs.AddString(line);
        if (!selectedText.IsEmpty() && line == selectedText && restoreIdx == LB_ERR)
            restoreIdx = idx;
        ++idx;
    }
    if (restoreIdx != LB_ERR)
        m_listLogs.SetCurSel(restoreIdx);
    m_listLogs.SetRedraw(TRUE);
}

void CAccountPane::OnHoldingsCustomDraw(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMLVCUSTOMDRAW pLVCD = reinterpret_cast<LPNMLVCUSTOMDRAW>(pNMHDR);
    *pResult = CDRF_DODEFAULT;

    if (pLVCD->nmcd.dwDrawStage == CDDS_PREPAINT)
    {
        *pResult = CDRF_NOTIFYITEMDRAW;
    }
    else if (pLVCD->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
    {
        *pResult = CDRF_NOTIFYSUBITEMDRAW;
    }
    else if (pLVCD->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM))
    {
        int row = static_cast<int>(pLVCD->nmcd.dwItemSpec);
        long sign = static_cast<long>(m_listHoldings.GetItemData(row));
        pLVCD->clrTextBk = (row % 2 == 0) ? RGB(20, 24, 33) : RGB(24, 29, 40);

        if (pLVCD->iSubItem == 6 || pLVCD->iSubItem == 7)
        {
            if (sign > 0)      pLVCD->clrText = RGB(248, 81, 73);
            else if (sign < 0) pLVCD->clrText = RGB(74, 158, 255);
            else               pLVCD->clrText = RGB(215, 222, 232);
        }
        else
        {
            pLVCD->clrText = RGB(230, 236, 245);
        }
        *pResult = CDRF_NEWFONT;
    }
}

void CAccountPane::OnOrdersDblClick(NMHDR* pNMHDR, LRESULT* pResult)
{
    *pResult = 0;
    LPNMITEMACTIVATE pAct = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
    if (pAct->iItem < 0 || !m_pEngine) return;

    long long orderId = static_cast<long long>(m_listOrders.GetItemData(pAct->iItem));
    CString msg;
    if (m_pEngine->CancelOrder(orderId, msg))
    {
        RefreshAll();
        CWnd* pMain = AfxGetMainWnd();
        if (pMain) pMain->PostMessage(WM_HTS_CANCEL_ORDER, 0, 0);
    }
}

void CAccountPane::OnHoldingsDblClick(NMHDR* pNMHDR, LRESULT* pResult)
{
    *pResult = 0;
    LPNMITEMACTIVATE pAct = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
    if (pAct->iItem < 0 || !m_pEngine) return;

    CString code = m_listHoldings.GetItemText(pAct->iItem, 0);
    const auto& stocks = m_pEngine->GetStocks();
    for (int i = 0; i < static_cast<int>(stocks.size()); ++i)
    {
        if (stocks[i].code == code)
        {
            CWnd* pMain = AfxGetMainWnd();
            if (pMain) pMain->PostMessage(WM_HTS_STOCK_SELECTED, static_cast<WPARAM>(i), 0);
            break;
        }
    }
}
