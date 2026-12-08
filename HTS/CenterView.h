#pragma once

#include "MarketData.h"
#include "OrderBookWnd.h"
#include "ChartWnd.h"

// ============================================================================
// CenterView.h
// 메인 프레임 중앙 영역을 담당하는 컨테이너 뷰입니다.
// 상단 종목 시세 배너(60px)와 좌측 10단계 호가창(COrderBookWnd),
// 우측 캔들스틱 차트(CChartWnd)를 배치하고 시세 갱신을 전파합니다.
// ============================================================================
class CCenterView : public CWnd
{
public:
    CCenterView() = default;
    virtual ~CCenterView() = default;

    BOOL Create(CWnd* pParentWnd, UINT nID);
    void UpdateStock(const StockInfo* pStock);

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);

    DECLARE_MESSAGE_MAP()

private:
    COrderBookWnd m_orderBook;
    CChartWnd m_chart;
    StockInfo m_stock;
    bool m_hasStock = false;
};
