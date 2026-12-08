#include "pch.h"
#include "WatchlistPane.h"
#include "Resource.h"

#define IDC_WL_SEARCH  4101
#define IDC_WL_SECTOR  4102
#define IDC_WL_LIST    4103

BEGIN_MESSAGE_MAP(CWatchlistPane, CDockablePane)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_PAINT()
    ON_WM_CTLCOLOR()
    ON_EN_CHANGE(IDC_WL_SEARCH, &CWatchlistPane::OnSearchChanged)
    ON_CBN_SELCHANGE(IDC_WL_SECTOR, &CWatchlistPane::OnSectorChanged)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_WL_LIST, &CWatchlistPane::OnListItemChanged)
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_WL_LIST, &CWatchlistPane::OnListCustomDraw)
END_MESSAGE_MAP()

int CWatchlistPane::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CDockablePane::OnCreate(lpCreateStruct) == -1)
        return -1;

    m_font.CreatePointFont(90, L"맑은 고딕");
    m_bgBrush.CreateSolidBrush(RGB(20, 24, 33));

    m_editSearch.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        CRect(0, 0, 100, 24), this, IDC_WL_SEARCH);
    m_editSearch.SetFont(&m_font);
    m_editSearch.SetCueBanner(L"종목명 / 코드 검색");

    m_comboSector.Create(WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
        CRect(0, 0, 100, 200), this, IDC_WL_SECTOR);
    m_comboSector.SetFont(&m_font);
    const wchar_t* sectors[] = { L"전체 업종", L"IT/반도체", L"2차전지", L"플랫폼", L"바이오", L"자동차", L"금융" };
    for (auto s : sectors) m_comboSector.AddString(s);
    m_comboSector.SetCurSel(0);

    m_list.Create(WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        CRect(0, 0, 100, 100), this, IDC_WL_LIST);
    m_list.SetFont(&m_font);
    m_list.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);
    m_list.SetBkColor(RGB(20, 24, 33));
    m_list.SetTextBkColor(RGB(20, 24, 33));
    m_list.SetTextColor(RGB(226, 232, 240));

    m_list.InsertColumn(0, L"종목명", LVCFMT_LEFT, 96);
    m_list.InsertColumn(1, L"현재가", LVCFMT_RIGHT, 72);
    m_list.InsertColumn(2, L"등락률", LVCFMT_RIGHT, 62);
    m_list.InsertColumn(3, L"거래량", LVCFMT_RIGHT, 74);

    return 0;
}

void CWatchlistPane::OnUpdateCmdUI(CFrameWnd* pTarget, BOOL /*bDisableIfNoHndler*/)
{
    // 메인 프레임에 핸들러가 없는 자식 컨트롤이 idle 시 자동 비활성화되지 않도록 FALSE 전달
    CDockablePane::OnUpdateCmdUI(pTarget, FALSE);
}

void CWatchlistPane::OnSize(UINT nType, int cx, int cy)
{
    CDockablePane::OnSize(nType, cx, cy);
    if (cx <= 0 || cy <= 0) return;

    const int pad = 6;
    const int topH = 26;
    int halfW = (cx - pad * 3) / 2;

    if (m_editSearch.GetSafeHwnd())
        m_editSearch.MoveWindow(pad, pad, halfW, topH);
    if (m_comboSector.GetSafeHwnd())
        m_comboSector.MoveWindow(pad * 2 + halfW, pad, cx - pad * 3 - halfW, 180);
    if (m_list.GetSafeHwnd())
        m_list.MoveWindow(0, topH + pad * 2, cx, (std::max)(0, cy - (topH + pad * 2)));
}

void CWatchlistPane::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    dc.FillSolidRect(&rc, RGB(20, 24, 33));
}

HBRUSH CWatchlistPane::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    if (nCtlColor == CTLCOLOR_EDIT)
    {
        pDC->SetTextColor(RGB(226, 232, 240));
        pDC->SetBkColor(RGB(30, 36, 48));
        return m_bgBrush;
    }
    return CDockablePane::OnCtlColor(pDC, pWnd, nCtlColor);
}

void CWatchlistPane::RefreshStocks(const std::vector<StockInfo>& stocks, const CString& activeCode)
{
    m_cachedStocks = stocks;
    m_activeCode = activeCode;
    RebuildList();
}

void CWatchlistPane::RebuildList()
{
    if (!m_list.GetSafeHwnd()) return;

    CString filterText;
    m_editSearch.GetWindowText(filterText);
    filterText.Trim();
    filterText.MakeUpper();

    int selSector = m_comboSector.GetCurSel();
    CString sectorFilter;
    if (selSector > 0)
        m_comboSector.GetLBText(selSector, sectorFilter);

    m_updating = true;
    m_list.SetRedraw(FALSE);

    std::vector<int> matchingIndices;
    for (int i = 0; i < static_cast<int>(m_cachedStocks.size()); ++i)
    {
        const auto& s = m_cachedStocks[i];
        if (!sectorFilter.IsEmpty() && s.sector != sectorFilter)
            continue;
        if (!filterText.IsEmpty())
        {
            CString nameUpper = s.name;
            nameUpper.MakeUpper();
            if (nameUpper.Find(filterText) < 0 && s.code.Find(filterText) < 0)
                continue;
        }
        matchingIndices.push_back(i);
    }

    // 필터 결과가 이전과 동일하면 DeleteAllItems 없이 텍스트만 갱신해 스크롤/선택 깜빡임 방지
    bool sameLayout = (m_list.GetItemCount() == static_cast<int>(matchingIndices.size()));
    if (sameLayout)
    {
        for (int row = 0; row < static_cast<int>(matchingIndices.size()); ++row)
        {
            if (static_cast<int>(m_list.GetItemData(row)) != matchingIndices[row])
            {
                sameLayout = false;
                break;
            }
        }
    }

    if (!sameLayout)
        m_list.DeleteAllItems();

    for (int row = 0; row < static_cast<int>(matchingIndices.size()); ++row)
    {
        int idx = matchingIndices[row];
        const auto& s = m_cachedStocks[idx];

        CString rateStr;
        rateStr.Format(L"%+.2f%%", s.ChangeRate());

        if (!sameLayout)
        {
            int inserted = m_list.InsertItem(row, s.name);
            m_list.SetItemData(inserted, static_cast<DWORD_PTR>(idx));
        }
        else
        {
            m_list.SetItemText(row, 0, s.name);
        }

        m_list.SetItemText(row, 1, FormatComma(s.currentPrice));
        m_list.SetItemText(row, 2, rateStr);
        m_list.SetItemText(row, 3, FormatComma(s.totalVolume));

        if (s.code == m_activeCode)
        {
            m_list.SetItemState(row, LVIS_SELECTED, LVIS_SELECTED);
        }
    }

    m_list.SetRedraw(TRUE);
    m_list.Invalidate(FALSE);
    m_updating = false;
}

void CWatchlistPane::OnSearchChanged()
{
    RebuildList();
}

void CWatchlistPane::OnSectorChanged()
{
    RebuildList();
}

void CWatchlistPane::OnListItemChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
    *pResult = 0;
    if (m_updating) return;

    LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
    if ((pNMLV->uChanged & LVIF_STATE) && (pNMLV->uNewState & LVIS_SELECTED))
    {
        int idx = static_cast<int>(m_list.GetItemData(pNMLV->iItem));
        CWnd* pMain = AfxGetMainWnd();
        if (pMain)
        {
            pMain->PostMessage(WM_HTS_STOCK_SELECTED, static_cast<WPARAM>(idx), 0);
        }
    }
}

void CWatchlistPane::OnListCustomDraw(NMHDR* pNMHDR, LRESULT* pResult)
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
        int idx = static_cast<int>(m_list.GetItemData(row));
        if (idx >= 0 && idx < static_cast<int>(m_cachedStocks.size()))
        {
            const auto& s = m_cachedStocks[idx];
            bool isSelected = (s.code == m_activeCode);
            pLVCD->clrTextBk = isSelected ? RGB(38, 52, 78) : ((row % 2 == 0) ? RGB(20, 24, 33) : RGB(24, 29, 40));

            if (pLVCD->iSubItem == 1 || pLVCD->iSubItem == 2)
            {
                long long chg = s.Change();
                if (chg > 0)      pLVCD->clrText = RGB(248, 81, 73);
                else if (chg < 0) pLVCD->clrText = RGB(74, 158, 255);
                else              pLVCD->clrText = RGB(215, 222, 232);
            }
            else if (pLVCD->iSubItem == 3)
            {
                pLVCD->clrText = RGB(145, 158, 178);
            }
            else
            {
                pLVCD->clrText = RGB(235, 240, 248);
            }
        }
        *pResult = CDRF_NEWFONT;
    }
}
