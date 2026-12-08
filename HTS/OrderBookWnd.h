#pragma once

#include "MarketData.h"

// ============================================================================
// OrderBookWnd.h
// 실시간 10단계 매도/매수 호가창 커스텀 컨트롤입니다.
// 더블 버퍼링 GDI로 호가 잔량 바 그래프와 현재가를 강조 표시하며,
// 호가 행 클릭 시 메인 프레임으로 WM_HTS_PRICE_PICKED 메시지를 전송합니다.
// ============================================================================
class COrderBookWnd : public CWnd
{
public:
    COrderBookWnd() = default;
    virtual ~COrderBookWnd() = default;

    BOOL Create(CWnd* pParentWnd, const CRect& rect, UINT nID);
    void SetStock(const StockInfo* pStock);

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnMouseLeave();
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);

    DECLARE_MESSAGE_MAP()

private:
    int HitTestRow(CPoint pt) const;

private:
    StockInfo m_stock;
    bool m_hasStock = false;
    int m_hoverRow = -1; // 0..9 = asks[9..0], 10..19 = bids[0..9]
    bool m_trackingMouse = false;
    CRect m_rowRects[20];
};
