#pragma once

#include "MarketData.h"

class CMarketEngine;

// ============================================================================
// AccountPane.h
// 하단 도킹 패널(계좌 / 잔고 / 체결)입니다.
// 상단 계좌 요약 바와 4개 탭(보유잔고, 미체결/주문내역, 체결내역, 시세/주문 로그)을
// 관리하며 미체결 더블클릭 취소 및 보유종목 더블클릭 전환을 지원합니다.
// ============================================================================
class CAccountPane : public CDockablePane
{
public:
    CAccountPane() = default;
    virtual ~CAccountPane() = default;

    void SetEngine(CMarketEngine* pEngine) { m_pEngine = pEngine; }
    void RefreshAll();
    virtual void OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler) override;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnPaint();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnTabChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnHoldingsCustomDraw(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnOrdersDblClick(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnHoldingsDblClick(NMHDR* pNMHDR, LRESULT* pResult);

    DECLARE_MESSAGE_MAP()

private:
    void RefreshSummary();
    void RefreshHoldings();
    void RefreshOrders();
    void RefreshExecutions();
    void RefreshLogs();
    void ShowActiveTab();

private:
    CMarketEngine* m_pEngine = nullptr;
    CFont m_font;
    CFont m_fontBold;
    CBrush m_bgBrush;

    CStatic m_lblSummary;
    CTabCtrl m_tab;
    CListCtrl m_listHoldings;
    CListCtrl m_listOrders;
    CListCtrl m_listExecs;
    CListBox m_listLogs;
};
