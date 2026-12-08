#include "pch.h"
#include "ChartWnd.h"

BEGIN_MESSAGE_MAP(CChartWnd, CWnd)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_MOUSEMOVE()
    ON_WM_MOUSELEAVE()
    ON_WM_MOUSEWHEEL()
    ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()

BOOL CChartWnd::Create(CWnd* pParentWnd, const CRect& rect, UINT nID)
{
    LPCTSTR cls = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_CROSS), nullptr, nullptr);
    return CWnd::Create(cls, L"ChartWnd", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, rect, pParentWnd, nID);
}

void CChartWnd::SetStock(const StockInfo* pStock)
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

BOOL CChartWnd::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

std::vector<CandleBar> CChartWnd::BuildDisplayCandles() const
{
    if (!m_hasStock || m_stock.candles.empty())
        return {};

    // 1분봉은 원본 캔들 그대로 사용, 5분봉/일봉은 지정 개수만큼 병합(OHLCV 집계)
    if (m_timeframe == 0)
        return m_stock.candles;

    int groupSize = (m_timeframe == 1) ? 3 : 6;
    std::vector<CandleBar> out;
    const auto& src = m_stock.candles;
    for (size_t i = 0; i < src.size(); i += groupSize)
    {
        CandleBar bar = src[i];
        size_t end = (std::min)(src.size(), i + groupSize);
        for (size_t j = i + 1; j < end; ++j)
        {
            bar.high = (std::max)(bar.high, src[j].high);
            bar.low = (std::min)(bar.low, src[j].low);
            bar.close = src[j].close;
            bar.volume += src[j].volume;
            bar.timeLabel = src[j].timeLabel;
        }
        out.push_back(bar);
    }
    return out;
}

void CChartWnd::DrawMovingAverage(CDC& dc, const std::vector<CandleBar>& bars, int startIdx, int count,
                                  int period, COLORREF color, const CRect& rcPlot,
                                  long long minP, long long maxP, double stepX)
{
    if (count < 2 || maxP <= minP) return;
    CPen pen(PS_SOLID, 1, color);
    CPen* pOldPen = dc.SelectObject(&pen);

    bool started = false;
    for (int i = 0; i < count; ++i)
    {
        int idx = startIdx + i;
        if (idx < period - 1) continue;

        double sum = 0.0;
        for (int k = 0; k < period; ++k)
            sum += static_cast<double>(bars[idx - k].close);
        double avg = sum / period;

        int x = rcPlot.left + static_cast<int>((i + 0.5) * stepX);
        double norm = (avg - minP) / static_cast<double>(maxP - minP);
        int y = rcPlot.bottom - static_cast<int>(norm * rcPlot.Height());

        if (!started)
        {
            dc.MoveTo(x, y);
            started = true;
        }
        else
        {
            dc.LineTo(x, y);
        }
    }
    dc.SelectObject(pOldPen);
}

void CChartWnd::OnPaint()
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

    const COLORREF bgMain = RGB(17, 21, 29);
    const COLORREF bgBar = RGB(24, 30, 42);
    const COLORREF gridCol = RGB(34, 42, 58);
    const COLORREF colBull = RGB(242, 68, 78);   // 양봉 빨강
    const COLORREF colBear = RGB(58, 142, 246);  // 음봉 파랑
    const COLORREF colMuted = RGB(145, 158, 178);
    const COLORREF colText = RGB(226, 232, 240);
    const COLORREF colMA5 = RGB(250, 204, 21);
    const COLORREF colMA20 = RGB(236, 72, 153);
    const COLORREF colMA60 = RGB(34, 211, 238);

    memDC.FillSolidRect(&rc, bgMain);
    memDC.SetBkMode(TRANSPARENT);

    CFont fontNormal, fontSmall, fontBold;
    fontNormal.CreatePointFont(85, L"맑은 고딕");
    fontSmall.CreatePointFont(78, L"맑은 고딕");
    LOGFONT lf{};
    fontNormal.GetLogFont(&lf);
    lf.lfWeight = FW_BOLD;
    fontBold.CreateFontIndirect(&lf);

    const int topBarH = 30;
    const int rightAxisW = 72;
    const int bottomAxisH = 22;

    // Top control bar
    CRect rcTop(0, 0, rc.Width(), topBarH);
    memDC.FillSolidRect(&rcTop, bgBar);

    const wchar_t* tfLabels[3] = { L"1분", L"5분", L"일봉" };
    int bx = 8;
    CFont* pOldFont = memDC.SelectObject(&fontBold);
    for (int i = 0; i < 3; ++i)
    {
        m_tfRects[i] = CRect(bx, 4, bx + 42, topBarH - 4);
        memDC.FillSolidRect(&m_tfRects[i], (m_timeframe == i) ? RGB(47, 102, 204) : RGB(36, 44, 60));
        memDC.SetTextColor((m_timeframe == i) ? RGB(255, 255, 255) : colMuted);
        memDC.DrawText(tfLabels[i], &m_tfRects[i], DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        bx += 46;
    }

    // Zoom buttons
    m_zoomInRect = CRect(bx + 6, 4, bx + 32, topBarH - 4);
    m_zoomOutRect = CRect(bx + 36, 4, bx + 62, topBarH - 4);
    memDC.FillSolidRect(&m_zoomInRect, RGB(36, 44, 60));
    memDC.FillSolidRect(&m_zoomOutRect, RGB(36, 44, 60));
    memDC.SetTextColor(colText);
    memDC.DrawText(L"+", &m_zoomInRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    memDC.DrawText(L"-", &m_zoomOutRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // MA Legend
    memDC.SelectObject(&fontSmall);
    int lx = bx + 76;
    memDC.SetTextColor(colMA5);
    memDC.DrawText(L"MA5", CRect(lx, 0, lx + 34, topBarH), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    memDC.SetTextColor(colMA20);
    memDC.DrawText(L"MA20", CRect(lx + 34, 0, lx + 74, topBarH), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    memDC.SetTextColor(colMA60);
    memDC.DrawText(L"MA60", CRect(lx + 74, 0, lx + 114, topBarH), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    auto bars = BuildDisplayCandles();
    if (!bars.empty())
    {
        // 화면에 보이는 마지막 m_visibleCount개의 캔들 범위에서 최소/최대 가격 및 최대 거래량 계산
        int total = static_cast<int>(bars.size());
        int count = (std::min)(total, m_visibleCount);
        int startIdx = total - count;

        int plotH = (std::max)(80, rc.Height() - topBarH - bottomAxisH);
        int priceH = static_cast<int>(plotH * 0.76);
        int volH = plotH - priceH - 8;

        CRect rcPrice(8, topBarH + 6, rc.Width() - rightAxisW, topBarH + 6 + priceH);
        CRect rcVol(8, rcPrice.bottom + 8, rc.Width() - rightAxisW, topBarH + plotH);

        long long minP = bars[startIdx].low;
        long long maxP = bars[startIdx].high;
        long long maxV = 1;
        for (int i = startIdx; i < total; ++i)
        {
            minP = (std::min)(minP, bars[i].low);
            maxP = (std::max)(maxP, bars[i].high);
            maxV = (std::max)(maxV, bars[i].volume);
        }
        long long pad = (std::max)(10LL, (maxP - minP) / 10);
        minP = (std::max)(1LL, minP - pad);
        maxP += pad;

        // Grid lines & Y-axis labels
        CPen gridPen(PS_DOT, 1, gridCol);
        CPen* pOldPen = memDC.SelectObject(&gridPen);
        memDC.SelectObject(&fontSmall);
        memDC.SetTextColor(colMuted);

        const int gridRows = 5;
        for (int g = 0; g <= gridRows; ++g)
        {
            int y = rcPrice.top + (rcPrice.Height() * g) / gridRows;
            memDC.MoveTo(rcPrice.left, y);
            memDC.LineTo(rcPrice.right, y);

            long long pVal = maxP - ((maxP - minP) * g) / gridRows;
            CRect rcLbl(rcPrice.right + 4, y - 8, rc.Width() - 2, y + 8);
            memDC.DrawText(FormatComma(pVal), &rcLbl, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }

        // Border around price & vol areas
        CPen borderPen(PS_SOLID, 1, RGB(46, 56, 76));
        memDC.SelectObject(&borderPen);
        memDC.MoveTo(rcPrice.right, topBarH);
        memDC.LineTo(rcPrice.right, rc.Height() - bottomAxisH);
        memDC.MoveTo(0, rc.Height() - bottomAxisH);
        memDC.LineTo(rc.Width(), rc.Height() - bottomAxisH);

        double stepX = static_cast<double>(rcPrice.Width()) / static_cast<double>(count);
        int candleW = (std::max)(2, static_cast<int>(stepX * 0.65));

        auto priceToY = [&](long long p) -> int {
            if (maxP <= minP) return rcPrice.bottom;
            double norm = static_cast<double>(p - minP) / static_cast<double>(maxP - minP);
            return rcPrice.bottom - static_cast<int>(norm * rcPrice.Height());
        };

        // Candles & Volume
        for (int i = 0; i < count; ++i)
        {
            const CandleBar& b = bars[startIdx + i];
            int cx = rcPrice.left + static_cast<int>((i + 0.5) * stepX);
            bool bull = (b.close >= b.open);
            COLORREF cCol = bull ? colBull : colBear;

            int yHigh = priceToY(b.high);
            int yLow = priceToY(b.low);
            int yOpen = priceToY(b.open);
            int yClose = priceToY(b.close);

            CPen wickPen(PS_SOLID, 1, cCol);
            memDC.SelectObject(&wickPen);
            memDC.MoveTo(cx, yHigh);
            memDC.LineTo(cx, yLow);

            int bodyTop = (std::min)(yOpen, yClose);
            int bodyBot = (std::max)(yOpen, yClose);
            if (bodyBot - bodyTop < 2) bodyBot = bodyTop + 2;
            memDC.FillSolidRect(cx - candleW / 2, bodyTop, candleW, bodyBot - bodyTop, cCol);

            // Volume bar
            int vh = static_cast<int>((static_cast<double>(b.volume) / static_cast<double>(maxV)) * volH);
            if (vh < 1) vh = 1;
            memDC.FillSolidRect(cx - candleW / 2, rcVol.bottom - vh, candleW, vh, cCol);

            // X-axis time label periodically
            if (i % (std::max)(1, count / 6) == 0)
            {
                memDC.SetTextColor(colMuted);
                memDC.DrawText(b.timeLabel, CRect(cx - 22, rc.Height() - bottomAxisH + 2, cx + 22, rc.Height()),
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
        }

        // Moving Averages
        DrawMovingAverage(memDC, bars, startIdx, count, 5, colMA5, rcPrice, minP, maxP, stepX);
        DrawMovingAverage(memDC, bars, startIdx, count, 20, colMA20, rcPrice, minP, maxP, stepX);
        DrawMovingAverage(memDC, bars, startIdx, count, 60, colMA60, rcPrice, minP, maxP, stepX);

        // Current price tag on right axis
        int curY = priceToY(m_stock.currentPrice);
        if (curY >= rcPrice.top && curY <= rcPrice.bottom)
        {
            COLORREF tagCol = (m_stock.Change() >= 0) ? colBull : colBear;
            CRect rcTag(rcPrice.right + 2, curY - 9, rc.Width() - 2, curY + 9);
            memDC.FillSolidRect(&rcTag, tagCol);
            memDC.SelectObject(&fontBold);
            memDC.SetTextColor(RGB(255, 255, 255));
            memDC.DrawText(FormatComma(m_stock.currentPrice), &rcTag, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        // Crosshair & OHLCV header readout
        int hoverIdx = total - 1;
        if (m_mousePt.x >= rcPrice.left && m_mousePt.x <= rcPrice.right &&
            m_mousePt.y >= rcPrice.top && m_mousePt.y <= rcVol.bottom)
        {
            CPen crossPen(PS_DOT, 1, RGB(120, 135, 160));
            memDC.SelectObject(&crossPen);
            memDC.MoveTo(m_mousePt.x, rcPrice.top);
            memDC.LineTo(m_mousePt.x, rcVol.bottom);
            memDC.MoveTo(rcPrice.left, m_mousePt.y);
            memDC.LineTo(rcPrice.right, m_mousePt.y);

            int rel = static_cast<int>((m_mousePt.x - rcPrice.left) / stepX);
            if (rel >= 0 && rel < count)
                hoverIdx = startIdx + rel;
        }

        const CandleBar& hb = bars[hoverIdx];
        CString ohlc;
        ohlc.Format(L"[%s] 시:%s  고:%s  저:%s  종:%s  거래량:%s",
            hb.timeLabel.GetString(),
            FormatComma(hb.open).GetString(),
            FormatComma(hb.high).GetString(),
            FormatComma(hb.low).GetString(),
            FormatComma(hb.close).GetString(),
            FormatComma(hb.volume).GetString());

        memDC.SelectObject(&fontSmall);
        memDC.SetTextColor(colText);
        memDC.DrawText(ohlc, CRect(lx + 124, 0, rc.Width() - 8, topBarH), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        memDC.SelectObject(pOldPen);
    }

    memDC.SelectObject(pOldFont);
    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}

void CChartWnd::OnMouseMove(UINT nFlags, CPoint point)
{
    if (!m_trackingMouse)
    {
        TRACKMOUSEEVENT tme{ sizeof(TRACKMOUSEEVENT), TME_LEAVE, m_hWnd, 0 };
        TrackMouseEvent(&tme);
        m_trackingMouse = true;
    }
    m_mousePt = point;
    Invalidate(FALSE);
    CWnd::OnMouseMove(nFlags, point);
}

void CChartWnd::OnMouseLeave()
{
    m_trackingMouse = false;
    m_mousePt = CPoint(-1, -1);
    Invalidate(FALSE);
    CWnd::OnMouseLeave();
}

BOOL CChartWnd::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
    if (zDelta > 0)
        m_visibleCount = (std::max)(20, m_visibleCount - 8);
    else
        m_visibleCount = (std::min)(140, m_visibleCount + 8);
    Invalidate(FALSE);
    return CWnd::OnMouseWheel(nFlags, zDelta, pt);
}

void CChartWnd::OnLButtonDown(UINT nFlags, CPoint point)
{
    for (int i = 0; i < 3; ++i)
    {
        if (m_tfRects[i].PtInRect(point))
        {
            m_timeframe = i;
            Invalidate(FALSE);
            return;
        }
    }
    if (m_zoomInRect.PtInRect(point))
    {
        m_visibleCount = (std::max)(20, m_visibleCount - 10);
        Invalidate(FALSE);
        return;
    }
    if (m_zoomOutRect.PtInRect(point))
    {
        m_visibleCount = (std::min)(140, m_visibleCount + 10);
        Invalidate(FALSE);
        return;
    }
    CWnd::OnLButtonDown(nFlags, point);
}
