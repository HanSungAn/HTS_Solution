#pragma once

#include "MarketEngine.h"
#include "CenterView.h"
#include "WatchlistPane.h"
#include "OrderEntryPane.h"
#include "AccountPane.h"

// ============================================================================
// MainFrm.h
// HTS 메인 프레임(CFrameWndEx)입니다.
// CMarketEngine을 소유하며, 중앙 뷰(CCenterView)와 좌/우/하단 도킹 패널을
// 배치하고 타이머(WM_TIMER) 및 패널 간 커스텀 메시지 라우팅을 총괄합니다.
// ============================================================================
class CMainFrame : public CFrameWndEx
{
public:
    CMainFrame() noexcept = default;
    virtual ~CMainFrame() = default;

    virtual BOOL PreCreateWindow(CREATESTRUCT& cs) override;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnDestroy();
    afx_msg void OnSetFocus(CWnd* pOldWnd);

    // Custom HTS messages
    afx_msg LRESULT OnStockSelected(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnPricePicked(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnOrderSubmitted(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCancelOrder(WPARAM wParam, LPARAM lParam);

    // Menu commands
    afx_msg void OnViewWatchlist();
    afx_msg void OnUpdateViewWatchlist(CCmdUI* pCmdUI);
    afx_msg void OnViewOrderEntry();
    afx_msg void OnUpdateViewOrderEntry(CCmdUI* pCmdUI);
    afx_msg void OnViewAccount();
    afx_msg void OnUpdateViewAccount(CCmdUI* pCmdUI);

    afx_msg void OnSimToggle();
    afx_msg void OnUpdateSimToggle(CCmdUI* pCmdUI);
    afx_msg void OnSimSpeedNormal();
    afx_msg void OnUpdateSimSpeedNormal(CCmdUI* pCmdUI);
    afx_msg void OnSimSpeedFast();
    afx_msg void OnUpdateSimSpeedFast(CCmdUI* pCmdUI);
    afx_msg void OnSimResetAccount();
    afx_msg void OnOrderQuickBuy();
    afx_msg void OnOrderQuickSell();
    afx_msg void OnHelpAboutHts();

    DECLARE_MESSAGE_MAP()

private:
    void RefreshAllViews(bool resetOrderPrice = false);
    void UpdateStatusBar();

private:
    CMFCMenuBar m_wndMenuBar;
    CMFCStatusBar m_wndStatusBar;

    CMarketEngine m_engine;
    CCenterView m_centerView;
    CWatchlistPane m_wndWatchlist;
    COrderEntryPane m_wndOrderEntry;
    CAccountPane m_wndAccount;

    bool m_simRunning = true;
    UINT m_simIntervalMs = 500;
};
