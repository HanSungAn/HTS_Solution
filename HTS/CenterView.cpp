#include "pch.h"
#include "CenterView.h"

BEGIN_MESSAGE_MAP(CCenterView, CWnd)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CCenterView::Create(CWnd* pParentWnd, UINT nID)
{
    LPCTSTR cls = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW), nullptr, nullptr);
    return CWnd::Create(cls, L"CenterView",
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        CRect(0, 0, 0, 0), pParentWnd, nID);
}

int CCenterView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;

    m_orderBook.Create(this, CRect(0, 0, 0, 0), 2001);
    m_chart.Create(this, CRect(0, 0, 0, 0), 2002);
    return 0;
}

void CCenterView::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    if (cx <= 0 || cy <= 0) return;

    const int bannerH = 60;
    const int bookW = (std::min)(330, (std::max)(250, cx / 3));

    if (m_orderBook.GetSafeHwnd())
        m_orderBook.MoveWindow(0, bannerH, bookW, (std::max)(0, cy - bannerH));
    if (m_chart.GetSafeHwnd())
        m_chart.MoveWindow(bookW + 2, bannerH, (std::max)(0, cx - bookW - 2), (std::max)(0, cy - bannerH));
}

void CCenterView::UpdateStock(const StockInfo* pStock)
{
    if (pStock)
    {
        m_stock = *pStock;
        m_hasStock = true;
    }
    else
    {
        m_hasStock = false;
    }
    m_orderBook.SetStock(pStock);
    m_chart.SetStock(pStock);
    // 차트/호가창 깜빡임을 줄이기 위해 상단 시세 배너 영역만 부분 무효화
    if (GetSafeHwnd())
        InvalidateRect(CRect(0, 0, 4000, 60), FALSE);
}

BOOL CCenterView::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

void CCenterView::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    if (rc.Width() <= 0 || rc.Height() <= 0) return;

    const int bannerH = 60;
    CRect rcBanner(0, 0, rc.Width(), bannerH);

    CDC memDC;
    memDC.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), bannerH);
    CBitmap* pOldBmp = memDC.SelectObject(&bmp);

    const COLORREF bgBanner = RGB(22, 27, 38);
    const COLORREF borderCol = RGB(43, 51, 68);
    const COLORREF colUp = RGB(248, 81, 73);
    const COLORREF colDn = RGB(74, 158, 255);
    const COLORREF colFlat = RGB(226, 232, 240);
    const COLORREF colMuted = RGB(145, 158, 178);

    memDC.FillSolidRect(&rcBanner, bgBanner);
    CPen pen(PS_SOLID, 1, borderCol);
    CPen* pOldPen = memDC.SelectObject(&pen);
    memDC.MoveTo(0, bannerH - 1);
    memDC.LineTo(rc.Width(), bannerH - 1);

    memDC.SetBkMode(TRANSPARENT);

    if (m_hasStock)
    {
        CFont fontTitle, fontPrice, fontSub, fontSmall;
        fontTitle.CreatePointFont(125, L"맑은 고딕");
        fontPrice.CreatePointFont(145, L"맑은 고딕");
        fontSub.CreatePointFont(95, L"맑은 고딕");
        fontSmall.CreatePointFont(85, L"맑은 고딕");

        LOGFONT lf{};
        fontTitle.GetLogFont(&lf);
        lf.lfWeight = FW_BOLD;
        CFont fontTitleBold;
        fontTitleBold.CreateFontIndirect(&lf);

        fontPrice.GetLogFont(&lf);
        lf.lfWeight = FW_BOLD;
        CFont fontPriceBold;
        fontPriceBold.CreateFontIndirect(&lf);

        // Name & Code
        CFont* pOldFont = memDC.SelectObject(&fontTitleBold);
        memDC.SetTextColor(RGB(245, 248, 255));
        memDC.DrawText(m_stock.name, CRect(14, 8, 230, 34), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        memDC.SelectObject(&fontSmall);
        memDC.SetTextColor(colMuted);
        CString sub;
        sub.Format(L"%s  |  %s  |  %s", m_stock.code.GetString(), m_stock.market.GetString(), m_stock.sector.GetString());
        memDC.DrawText(sub, CRect(14, 34, 240, 54), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // Current price & change
        long long chg = m_stock.Change();
        double rate = m_stock.ChangeRate();
        COLORREF pCol = (chg > 0) ? colUp : ((chg < 0) ? colDn : colFlat);

        memDC.SelectObject(&fontPriceBold);
        memDC.SetTextColor(pCol);
        memDC.DrawText(FormatComma(m_stock.currentPrice), CRect(245, 6, 390, 38), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        memDC.SelectObject(&fontSub);
        CString chgStr;
        const wchar_t* arrow = (chg > 0) ? L"▲" : ((chg < 0) ? L"▼" : L"-");
        chgStr.Format(L"%s %s (%+.2f%%)", arrow, FormatComma(std::abs(chg)).GetString(), rate);
        memDC.DrawText(chgStr, CRect(245, 36, 390, 56), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        // OHLC / Volume stats
        int sx = 420;
        if (rc.Width() > 500)
        {
            memDC.SelectObject(&fontSmall);
            CString line1, line2;
            line1.Format(L"전일 %s   시가 %s   고가 %s   저가 %s",
                FormatComma(m_stock.prevClose).GetString(),
                FormatComma(m_stock.openPrice).GetString(),
                FormatComma(m_stock.highPrice).GetString(),
                FormatComma(m_stock.lowPrice).GetString());
            line2.Format(L"거래량 %s주   상한 %s   하한 %s",
                FormatComma(m_stock.totalVolume).GetString(),
                FormatComma(m_stock.upperLimit).GetString(),
                FormatComma(m_stock.lowerLimit).GetString());

            memDC.SetTextColor(colMuted);
            memDC.DrawText(line1, CRect(sx, 10, rc.Width() - 12, 30), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            memDC.DrawText(line2, CRect(sx, 32, rc.Width() - 12, 52), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }

        memDC.SelectObject(pOldFont);
    }

    memDC.SelectObject(pOldPen);
    dc.BitBlt(0, 0, rc.Width(), bannerH, &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);

    // Fill 2px separator between orderBook and chart
    if (rc.Height() > bannerH)
    {
        const int bookW = (std::min)(330, (std::max)(250, rc.Width() / 3));
        dc.FillSolidRect(bookW, bannerH, 2, rc.Height() - bannerH, RGB(43, 51, 68));
    }
}
