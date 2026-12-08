#include "pch.h"
#include "OrderBookWnd.h"
#include "Resource.h"

BEGIN_MESSAGE_MAP(COrderBookWnd, CWnd)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_MOUSEMOVE()
    ON_WM_MOUSELEAVE()
    ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()

BOOL COrderBookWnd::Create(CWnd* pParentWnd, const CRect& rect, UINT nID)
{
    LPCTSTR cls = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS,
        ::LoadCursor(nullptr, IDC_HAND), nullptr, nullptr);
    return CWnd::Create(cls, L"OrderBook", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, rect, pParentWnd, nID);
}

void COrderBookWnd::SetStock(const StockInfo* pStock)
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
    if (GetSafeHwnd())
        Invalidate(FALSE);
}

BOOL COrderBookWnd::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

void COrderBookWnd::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    if (rc.Width() <= 0 || rc.Height() <= 0) return;

    CDC memDC;
    memDC.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    CBitmap* pOldBmp = memDC.SelectObject(&bmp);

    // Background
    const COLORREF bgMain = RGB(20, 24, 33);
    const COLORREF bgHeader = RGB(28, 34, 46);
    const COLORREF borderCol = RGB(43, 51, 68);
    const COLORREF bgAsk = RGB(20, 32, 50);
    const COLORREF bgBid = RGB(45, 22, 28);
    const COLORREF barAsk = RGB(36, 74, 128);
    const COLORREF barBid = RGB(125, 38, 48);
    const COLORREF colUp = RGB(248, 81, 73);
    const COLORREF colDn = RGB(74, 158, 255);
    const COLORREF colFlat = RGB(215, 222, 232);
    const COLORREF colMuted = RGB(140, 152, 172);
    const COLORREF colGold = RGB(250, 204, 21);

    memDC.FillSolidRect(&rc, bgMain);

    CFont fontNormal, fontBold, fontSmall;
    fontNormal.CreatePointFont(90, L"맑은 고딕");
    fontSmall.CreatePointFont(80, L"맑은 고딕");
    LOGFONT lf{};
    fontNormal.GetLogFont(&lf);
    lf.lfWeight = FW_BOLD;
    fontBold.CreateFontIndirect(&lf);

    memDC.SetBkMode(TRANSPARENT);

    const int headerH = 26;
    const int footerH = 28;
    const int bodyH = (std::max)(100, rc.Height() - headerH - footerH);
    const int rowH = bodyH / 20;

    const int col1W = static_cast<int>(rc.Width() * 0.30);
    const int col2W = static_cast<int>(rc.Width() * 0.40);
    const int col3W = rc.Width() - col1W - col2W;

    // Header
    CRect rcHdr(0, 0, rc.Width(), headerH);
    memDC.FillSolidRect(&rcHdr, bgHeader);
    CFont* pOldFont = memDC.SelectObject(&fontBold);
    memDC.SetTextColor(colMuted);
    memDC.DrawText(L"매도잔량", CRect(0, 0, col1W, headerH), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    memDC.DrawText(L"호가 (10단계)", CRect(col1W, 0, col1W + col2W, headerH), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    memDC.DrawText(L"매수잔량", CRect(col1W + col2W, 0, rc.Width(), headerH), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    CPen gridPen(PS_SOLID, 1, borderCol);
    CPen* pOldPen = memDC.SelectObject(&gridPen);
    memDC.MoveTo(0, headerH - 1);
    memDC.LineTo(rc.Width(), headerH - 1);

    // 0~9행: 매도10호가 -> 매도1호가 (위에서 아래로 내려올수록 현재가에 근접)
    // 10~19행: 매수1호가 -> 매수10호가
    if (m_hasStock)
    {
        long long maxVol = 1;
        for (int i = 0; i < 10; ++i)
        {
            maxVol = (std::max)(maxVol, m_stock.asks[i].volume);
            maxVol = (std::max)(maxVol, m_stock.bids[i].volume);
        }

        for (int row = 0; row < 20; ++row)
        {
            int y = headerH + row * rowH;
            int h = (row == 19) ? (rc.Height() - footerH - y) : rowH;
            CRect rcRow(0, y, rc.Width(), y + h);
            m_rowRects[row] = rcRow;

            bool isAsk = (row < 10);
            const OrderBookLevel& lvl = isAsk ? m_stock.asks[9 - row] : m_stock.bids[row - 10];

            // Row background
            COLORREF rowBg = isAsk ? bgAsk : bgBid;
            if (row == m_hoverRow)
                rowBg = isAsk ? RGB(30, 48, 76) : RGB(68, 30, 38);

            CRect rcPriceCell(col1W, y, col1W + col2W, y + h);
            memDC.FillSolidRect(0, y, col1W, h, isAsk ? RGB(17, 23, 34) : bgMain);
            memDC.FillSolidRect(&rcPriceCell, rowBg);
            memDC.FillSolidRect(col1W + col2W, y, col3W, h, isAsk ? bgMain : RGB(24, 18, 24));

            // Depth bar
            double ratio = static_cast<double>(lvl.volume) / static_cast<double>(maxVol);
            if (isAsk)
            {
                int barW = static_cast<int>((col1W - 6) * ratio);
                if (barW > 0)
                    memDC.FillSolidRect(col1W - barW - 2, y + 2, barW, (std::max)(2, h - 4), barAsk);
            }
            else
            {
                int barW = static_cast<int>((col3W - 6) * ratio);
                if (barW > 0)
                    memDC.FillSolidRect(col1W + col2W + 2, y + 2, barW, (std::max)(2, h - 4), barBid);
            }

            // Grid lines
            memDC.SelectObject(&gridPen);
            memDC.MoveTo(0, y + h - 1);
            memDC.LineTo(rc.Width(), y + h - 1);
            memDC.MoveTo(col1W, y);
            memDC.LineTo(col1W, y + h);
            memDC.MoveTo(col1W + col2W, y);
            memDC.LineTo(col1W + col2W, y + h);

            // Highlight current price
            if (lvl.price == m_stock.currentPrice)
            {
                CPen goldPen(PS_SOLID, 2, colGold);
                memDC.SelectObject(&goldPen);
                memDC.SelectStockObject(NULL_BRUSH);
                memDC.Rectangle(rcPriceCell.left + 1, rcPriceCell.top + 1, rcPriceCell.right - 1, rcPriceCell.bottom - 1);
            }

            // Volume text
            memDC.SelectObject(&fontNormal);
            memDC.SetTextColor(isAsk ? RGB(170, 205, 255) : RGB(255, 185, 185));
            CString volStr = FormatComma(lvl.volume);
            if (isAsk)
            {
                memDC.DrawText(volStr, CRect(4, y, col1W - 6, y + h), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            }
            else
            {
                memDC.DrawText(volStr, CRect(col1W + col2W + 6, y, rc.Width() - 4, y + h), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }

            // Price & change %
            COLORREF priceCol = colFlat;
            if (lvl.price > m_stock.prevClose) priceCol = colUp;
            else if (lvl.price < m_stock.prevClose) priceCol = colDn;

            double pct = (m_stock.prevClose > 0)
                ? (static_cast<double>(lvl.price - m_stock.prevClose) / static_cast<double>(m_stock.prevClose)) * 100.0
                : 0.0;

            memDC.SelectObject(&fontBold);
            memDC.SetTextColor(priceCol);
            CString priceStr = FormatComma(lvl.price);
            memDC.DrawText(priceStr, CRect(col1W + 6, y, col1W + col2W - 48, y + h), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            memDC.SelectObject(&fontSmall);
            CString pctStr;
            pctStr.Format(L"%+.2f%%", pct);
            memDC.DrawText(pctStr, CRect(col1W + col2W - 46, y, col1W + col2W - 4, y + h), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        }

        // Footer
        int fy = rc.Height() - footerH;
        CRect rcFtr(0, fy, rc.Width(), rc.Height());
        memDC.FillSolidRect(&rcFtr, bgHeader);
        memDC.SelectObject(&gridPen);
        memDC.MoveTo(0, fy);
        memDC.LineTo(rc.Width(), fy);

        memDC.SelectObject(&fontBold);
        memDC.SetTextColor(colDn);
        memDC.DrawText(FormatComma(m_stock.totalAskVol), CRect(4, fy, col1W - 6, rc.Height()), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        memDC.SetTextColor(colMuted);
        memDC.DrawText(L"총잔량", CRect(col1W, fy, col1W + col2W, rc.Height()), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        memDC.SetTextColor(colUp);
        memDC.DrawText(FormatComma(m_stock.totalBidVol), CRect(col1W + col2W + 6, fy, rc.Width() - 4, rc.Height()), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    memDC.SelectObject(pOldPen);
    memDC.SelectObject(pOldFont);

    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}

int COrderBookWnd::HitTestRow(CPoint pt) const
{
    for (int i = 0; i < 20; ++i)
    {
        if (m_rowRects[i].PtInRect(pt))
            return i;
    }
    return -1;
}

void COrderBookWnd::OnMouseMove(UINT nFlags, CPoint point)
{
    if (!m_trackingMouse)
    {
        TRACKMOUSEEVENT tme{ sizeof(TRACKMOUSEEVENT), TME_LEAVE, m_hWnd, 0 };
        TrackMouseEvent(&tme);
        m_trackingMouse = true;
    }

    int row = HitTestRow(point);
    if (row != m_hoverRow)
    {
        m_hoverRow = row;
        Invalidate(FALSE);
    }
    CWnd::OnMouseMove(nFlags, point);
}

void COrderBookWnd::OnMouseLeave()
{
    m_trackingMouse = false;
    if (m_hoverRow != -1)
    {
        m_hoverRow = -1;
        Invalidate(FALSE);
    }
    CWnd::OnMouseLeave();
}

void COrderBookWnd::OnLButtonDown(UINT nFlags, CPoint point)
{
    int row = HitTestRow(point);
    if (row >= 0 && m_hasStock)
    {
        // 클릭한 호가 행의 가격을 주문창 단가로 전달하기 위해 메인 프레임에 메시지 전송
        long long pickedPrice = (row < 10)
            ? m_stock.asks[9 - row].price
            : m_stock.bids[row - 10].price;

        CWnd* pMain = AfxGetMainWnd();
        if (pMain)
        {
            pMain->PostMessage(WM_HTS_PRICE_PICKED, static_cast<WPARAM>(pickedPrice), 0);
        }
    }
    CWnd::OnLButtonDown(nFlags, point);
}
