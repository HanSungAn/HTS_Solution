#pragma once

#include "MarketData.h"

// ============================================================================
// ChartWnd.h
// 실시간 캔들스틱(양봉/음봉), 이동평균선(MA5/20/60), 거래량 바를 그리는
// 더블 버퍼링 GDI 차트 컨트롤입니다. 마우스 십자선 OHLCV 조회와 휠/버튼 줌,
// 타임프레임(1분/5분/일봉) 전환을 지원합니다.
// ============================================================================
class CChartWnd : public CWnd
{
public:
    CChartWnd() = default;
    virtual ~CChartWnd() = default;

    BOOL Create(CWnd* pParentWnd, const CRect& rect, UINT nID);
    void SetStock(const StockInfo* pStock);

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnMouseLeave();
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);

    DECLARE_MESSAGE_MAP()

private:
    std::vector<CandleBar> BuildDisplayCandles() const;
    void DrawMovingAverage(CDC& dc, const std::vector<CandleBar>& bars, int startIdx, int count,
                           int period, COLORREF color, const CRect& rcPlot,
                           long long minP, long long maxP, double stepX);

private:
    StockInfo m_stock;
    bool m_hasStock = false;
    int m_visibleCount = 60;
    int m_timeframe = 0; // 0: 1분, 1: 5분, 2: 일봉
    CPoint m_mousePt{ -1, -1 };
    bool m_trackingMouse = false;

    CRect m_tfRects[3];
    CRect m_zoomInRect;
    CRect m_zoomOutRect;
};
