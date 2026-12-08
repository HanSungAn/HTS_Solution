#pragma once

#include "MarketData.h"

class CMarketEngine;

/// <summary>
/// Windows 테마의 흰 배경 덮어쓰기를 방지하기 위해 BS_OWNERDRAW로
/// 지정한 배경색/글자색/테두리를 직접 그리는 커스텀 버튼입니다.
/// </summary>
class CColorButton : public CButton
{
public:
    void SetColors(COLORREF bg, COLORREF text, COLORREF border = RGB(55, 65, 85))
    {
        m_bg = bg;
        m_text = text;
        m_border = border;
        if (GetSafeHwnd()) Invalidate(FALSE);
    }

protected:
    virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct) override;

private:
    COLORREF m_bg = RGB(45, 55, 72);
    COLORREF m_text = RGB(255, 255, 255);
    COLORREF m_border = RGB(65, 78, 102);
};

// ============================================================================
// OrderEntryPane.h
// 우측 도킹 패널(주식 주문)입니다.
// 매수/매도 전환, 지정가/시장가, 수량 비율 버튼(10~100%), KRX 호가 +/- 버튼 및
// 주문 실행 기능을 제공합니다.
// ============================================================================
class COrderEntryPane : public CDockablePane
{
public:
    COrderEntryPane() = default;
    virtual ~COrderEntryPane() = default;

    void SetEngine(CMarketEngine* pEngine) { m_pEngine = pEngine; }
    void RefreshContext(bool resetPriceToCurrent = false);
    void SetPickedPrice(long long price);
    void SetOrderSide(OrderSide side);
    virtual void OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler) override;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnPaint();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);

    afx_msg void OnBtnBuyTab();
    afx_msg void OnBtnSellTab();
    afx_msg void OnOrderTypeChanged();
    afx_msg void OnBtnQtyPct10();
    afx_msg void OnBtnQtyPct25();
    afx_msg void OnBtnQtyPct50();
    afx_msg void OnBtnQtyPct100();
    afx_msg void OnBtnPriceMinus();
    afx_msg void OnBtnPricePlus();
    afx_msg void OnBtnPriceCurrent();
    afx_msg void OnQtyOrPriceChanged();
    afx_msg void OnBtnSubmit();

    DECLARE_MESSAGE_MAP()

private:
    void ApplyPctQuantity(double pct);
    void UpdateEstimate();
    void UpdateVisualColors();
    long long ParseEditNumber(CEdit& edit) const;

private:
    CMarketEngine* m_pEngine = nullptr;
    OrderSide m_side = OrderSide::Buy;

    CFont m_font;
    CFont m_fontBold;
    CBrush m_bgBrush;
    CBrush m_editBrush;

    CColorButton m_btnBuyTab;
    CColorButton m_btnSellTab;
    CStatic m_lblAccount;
    CStatic m_lblStock;
    CStatic m_lblType;
    CComboBox m_comboType;
    CStatic m_lblQty;
    CEdit m_editQty;
    CColorButton m_btnPct10;
    CColorButton m_btnPct25;
    CColorButton m_btnPct50;
    CColorButton m_btnPct100;
    CStatic m_lblPrice;
    CEdit m_editPrice;
    CColorButton m_btnPriceMinus;
    CColorButton m_btnPricePlus;
    CColorButton m_btnPriceCur;
    CStatic m_lblAvailable;
    CStatic m_lblTotal;
    CColorButton m_btnSubmit;
    CStatic m_lblStatus;
};
