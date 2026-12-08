#pragma once

#include "MarketData.h"
#include <vector>

// ============================================================================
// WatchlistPane.h
// 좌측 도킹 패널(관심종목 / 실시간 시세)입니다.
// 종목명/코드 검색, 업종 필터, 상승/하락 컬러 커스텀 드로우 리스트를 제공하며
// 종목 선택 시 메인 프레임으로 WM_HTS_STOCK_SELECTED 메시지를 보냅니다.
// ============================================================================
class CWatchlistPane : public CDockablePane
{
public:
    CWatchlistPane() = default;
    virtual ~CWatchlistPane() = default;

    void RefreshStocks(const std::vector<StockInfo>& stocks, const CString& activeCode);
    virtual void OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler) override;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnPaint();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnSearchChanged();
    afx_msg void OnSectorChanged();
    afx_msg void OnListItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnListCustomDraw(NMHDR* pNMHDR, LRESULT* pResult);

    DECLARE_MESSAGE_MAP()

private:
    void RebuildList();

private:
    CEdit m_editSearch;
    CComboBox m_comboSector;
    CListCtrl m_list;
    CFont m_font;
    CBrush m_bgBrush;

    std::vector<StockInfo> m_cachedStocks;
    CString m_activeCode;
    bool m_updating = false;
};
