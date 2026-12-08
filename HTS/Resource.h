#pragma once

#define IDR_MAINFRAME                   128
#define IDS_APP_TITLE                   100

// Menu & Command IDs
#define ID_VIEW_WATCHLIST               32771
#define ID_VIEW_ORDERENTRY              32772
#define ID_VIEW_ACCOUNT                 32773
#define ID_SIM_TOGGLE                   32774
#define ID_SIM_SPEED_FAST               32775
#define ID_SIM_SPEED_NORMAL             32776
#define ID_SIM_RESET_ACCOUNT            32777
#define ID_ORDER_QUICK_BUY              32778
#define ID_ORDER_QUICK_SELL             32779
#define ID_HELP_ABOUT_HTS               32780

// Status bar indicators
#define ID_INDICATOR_MARKET_STATUS      32801
#define ID_INDICATOR_KOSPI              32802
#define ID_INDICATOR_KOSDAQ             32803
#define ID_INDICATOR_CASH               32804
#define ID_INDICATOR_TIME               32805

// Dockable Pane IDs
#define ID_PANE_WATCHLIST               4001
#define ID_PANE_ORDERENTRY              4002
#define ID_PANE_ACCOUNT                 4003

// Custom Window Messages
#define WM_HTS_STOCK_SELECTED           (WM_APP + 101)
#define WM_HTS_PRICE_PICKED             (WM_APP + 102)
#define WM_HTS_MARKET_TICK              (WM_APP + 103)
#define WM_HTS_ORDER_SUBMITTED          (WM_APP + 104)
#define WM_HTS_CANCEL_ORDER             (WM_APP + 105)
