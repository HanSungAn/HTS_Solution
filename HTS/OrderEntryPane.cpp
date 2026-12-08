#include "pch.h"
#include "OrderEntryPane.h"
#include "MarketEngine.h"
#include "Resource.h"

#define IDC_OE_BUY_TAB     4201
#define IDC_OE_SELL_TAB    4202
#define IDC_OE_TYPE        4203
#define IDC_OE_QTY         4204
#define IDC_OE_PCT10       4205
#define IDC_OE_PCT25       4206
#define IDC_OE_PCT50       4207
#define IDC_OE_PCT100      4208
#define IDC_OE_PRICE       4209
#define IDC_OE_PMINUS      4210
#define IDC_OE_PPLUS       4211
#define IDC_OE_PCUR        4212
#define IDC_OE_SUBMIT      4213

void CColorButton::DrawItem(LPDRAWITEMSTRUCT lpDIS)
{
    CDC* pDC = CDC::FromHandle(lpDIS->hDC);
    CRect rc(lpDIS->rcItem);

    COLORREF bg = m_bg;
    if (lpDIS->itemState & ODS_DISABLED)
    {
        bg = RGB(45, 50, 62);
    }
    else if (lpDIS->itemState & ODS_SELECTED)
    {
        int r = (std::max)(0, static_cast<int>(GetRValue(m_bg)) - 25);
        int g = (std::max)(0, static_cast<int>(GetGValue(m_bg)) - 25);
        int b = (std::max)(0, static_cast<int>(GetBValue(m_bg)) - 25);
        bg = RGB(r, g, b);
    }

    pDC->FillSolidRect(&rc, bg);

    CPen pen(PS_SOLID, 1, m_border);
    CPen* pOldPen = pDC->SelectObject(&pen);
    pDC->SelectStockObject(NULL_BRUSH);
    pDC->Rectangle(&rc);
    pDC->SelectObject(pOldPen);

    CString text;
    GetWindowText(text);

    pDC->SetBkMode(TRANSPARENT);
    pDC->SetTextColor((lpDIS->itemState & ODS_DISABLED) ? RGB(120, 130, 145) : m_text);
    pDC->DrawText(text, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

BEGIN_MESSAGE_MAP(COrderEntryPane, CDockablePane)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_PAINT()
    ON_WM_CTLCOLOR()
    ON_BN_CLICKED(IDC_OE_BUY_TAB, &COrderEntryPane::OnBtnBuyTab)
    ON_BN_CLICKED(IDC_OE_SELL_TAB, &COrderEntryPane::OnBtnSellTab)
    ON_CBN_SELCHANGE(IDC_OE_TYPE, &COrderEntryPane::OnOrderTypeChanged)
    ON_BN_CLICKED(IDC_OE_PCT10, &COrderEntryPane::OnBtnQtyPct10)
    ON_BN_CLICKED(IDC_OE_PCT25, &COrderEntryPane::OnBtnQtyPct25)
    ON_BN_CLICKED(IDC_OE_PCT50, &COrderEntryPane::OnBtnQtyPct50)
    ON_BN_CLICKED(IDC_OE_PCT100, &COrderEntryPane::OnBtnQtyPct100)
    ON_BN_CLICKED(IDC_OE_PMINUS, &COrderEntryPane::OnBtnPriceMinus)
    ON_BN_CLICKED(IDC_OE_PPLUS, &COrderEntryPane::OnBtnPricePlus)
    ON_BN_CLICKED(IDC_OE_PCUR, &COrderEntryPane::OnBtnPriceCurrent)
    ON_EN_CHANGE(IDC_OE_QTY, &COrderEntryPane::OnQtyOrPriceChanged)
    ON_EN_CHANGE(IDC_OE_PRICE, &COrderEntryPane::OnQtyOrPriceChanged)
    ON_BN_CLICKED(IDC_OE_SUBMIT, &COrderEntryPane::OnBtnSubmit)
END_MESSAGE_MAP()

int COrderEntryPane::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CDockablePane::OnCreate(lpCreateStruct) == -1)
        return -1;

    m_font.CreatePointFont(90, L"맑은 고딕");
    LOGFONT lf{};
    m_font.GetLogFont(&lf);
    lf.lfWeight = FW_BOLD;
    m_fontBold.CreateFontIndirect(&lf);

    m_bgBrush.CreateSolidBrush(RGB(20, 24, 33));
    m_editBrush.CreateSolidBrush(RGB(32, 38, 52));

    m_btnBuyTab.Create(L"매수", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 100, 32), this, IDC_OE_BUY_TAB);
    m_btnSellTab.Create(L"매도", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 100, 32), this, IDC_OE_SELL_TAB);
    m_btnBuyTab.SetFont(&m_fontBold);
    m_btnSellTab.SetFont(&m_fontBold);

    m_lblAccount.Create(L"계좌: 1001-2345-67 [위탁종합]", WS_CHILD | WS_VISIBLE, CRect(0, 0, 100, 22), this);
    m_lblAccount.SetFont(&m_font);

    m_lblStock.Create(L"종목: -", WS_CHILD | WS_VISIBLE, CRect(0, 0, 100, 24), this);
    m_lblStock.SetFont(&m_fontBold);

    m_lblType.Create(L"주문구분", WS_CHILD | WS_VISIBLE, CRect(0, 0, 76, 22), this);
    m_lblType.SetFont(&m_font);
    m_comboType.Create(WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, CRect(0, 0, 100, 100), this, IDC_OE_TYPE);
    m_comboType.SetFont(&m_font);
    m_comboType.AddString(L"지정가");
    m_comboType.AddString(L"시장가");
    m_comboType.SetCurSel(0);

    m_lblQty.Create(L"주문수량", WS_CHILD | WS_VISIBLE, CRect(0, 0, 76, 22), this);
    m_lblQty.SetFont(&m_font);
    m_editQty.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT | ES_NUMBER, CRect(0, 0, 100, 24), this, IDC_OE_QTY);
    m_editQty.SetFont(&m_fontBold);
    m_editQty.SetWindowText(L"10");

    const COLORREF subBtnBg = RGB(36, 44, 60);
    const COLORREF subBtnTxt = RGB(220, 228, 240);
    const COLORREF subBtnBrd = RGB(58, 70, 94);

    m_btnPct10.Create(L"10%", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 40, 24), this, IDC_OE_PCT10);
    m_btnPct25.Create(L"25%", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 40, 24), this, IDC_OE_PCT25);
    m_btnPct50.Create(L"50%", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 40, 24), this, IDC_OE_PCT50);
    m_btnPct100.Create(L"100%", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 40, 24), this, IDC_OE_PCT100);
    m_btnPct10.SetFont(&m_font);
    m_btnPct25.SetFont(&m_font);
    m_btnPct50.SetFont(&m_font);
    m_btnPct100.SetFont(&m_font);
    m_btnPct10.SetColors(subBtnBg, subBtnTxt, subBtnBrd);
    m_btnPct25.SetColors(subBtnBg, subBtnTxt, subBtnBrd);
    m_btnPct50.SetColors(subBtnBg, subBtnTxt, subBtnBrd);
    m_btnPct100.SetColors(subBtnBg, subBtnTxt, subBtnBrd);

    m_lblPrice.Create(L"주문단가", WS_CHILD | WS_VISIBLE, CRect(0, 0, 76, 22), this);
    m_lblPrice.SetFont(&m_font);
    m_editPrice.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT | ES_NUMBER, CRect(0, 0, 100, 24), this, IDC_OE_PRICE);
    m_editPrice.SetFont(&m_fontBold);

    m_btnPriceMinus.Create(L"-", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 30, 24), this, IDC_OE_PMINUS);
    m_btnPricePlus.Create(L"+", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 30, 24), this, IDC_OE_PPLUS);
    m_btnPriceCur.Create(L"현재가", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 60, 24), this, IDC_OE_PCUR);
    m_btnPriceMinus.SetFont(&m_fontBold);
    m_btnPricePlus.SetFont(&m_fontBold);
    m_btnPriceCur.SetFont(&m_font);
    m_btnPriceMinus.SetColors(subBtnBg, subBtnTxt, subBtnBrd);
    m_btnPricePlus.SetColors(subBtnBg, subBtnTxt, subBtnBrd);
    m_btnPriceCur.SetColors(subBtnBg, subBtnTxt, subBtnBrd);

    m_lblAvailable.Create(L"가능금액: -", WS_CHILD | WS_VISIBLE, CRect(0, 0, 100, 22), this);
    m_lblAvailable.SetFont(&m_font);

    m_lblTotal.Create(L"주문총액: -", WS_CHILD | WS_VISIBLE, CRect(0, 0, 100, 24), this);
    m_lblTotal.SetFont(&m_fontBold);

    m_btnSubmit.Create(L"현금 매수 주문", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 100, 38), this, IDC_OE_SUBMIT);
    m_btnSubmit.SetFont(&m_fontBold);

    m_lblStatus.Create(L"호가창에서 가격 클릭 시 단가가 자동 입력됩니다.", WS_CHILD | WS_VISIBLE, CRect(0, 0, 100, 40), this);
    m_lblStatus.SetFont(&m_font);

    UpdateVisualColors();
    return 0;
}

void COrderEntryPane::OnUpdateCmdUI(CFrameWnd* pTarget, BOOL /*bDisableIfNoHndler*/)
{
    // 주문 버튼 핸들러가 COrderEntryPane 내부에 있으므로 bDisableIfNoHndler=FALSE로 유지
    CDockablePane::OnUpdateCmdUI(pTarget, FALSE);
}

void COrderEntryPane::OnSize(UINT nType, int cx, int cy)
{
    CDockablePane::OnSize(nType, cx, cy);
    if (cx <= 0 || cy <= 0 || !m_btnBuyTab.GetSafeHwnd()) return;

    const int pad = 10;
    const int fullW = cx - pad * 2;
    int y = pad;

    // Buy / Sell tabs
    int halfW = (fullW - 4) / 2;
    m_btnBuyTab.MoveWindow(pad, y, halfW, 32);
    m_btnSellTab.MoveWindow(pad + halfW + 4, y, fullW - halfW - 4, 32);
    y += 40;

    m_lblAccount.MoveWindow(pad, y, fullW, 22);
    y += 24;

    m_lblStock.MoveWindow(pad, y, fullW, 24);
    y += 30;

    const int lblW = 76;
    const int ctrlX = pad + lblW + 6;
    const int ctrlW = (std::max)(60, fullW - lblW - 6);

    m_lblType.MoveWindow(pad, y + 3, lblW, 22);
    m_comboType.MoveWindow(ctrlX, y, ctrlW, 120);
    y += 32;

    m_lblQty.MoveWindow(pad, y + 3, lblW, 22);
    m_editQty.MoveWindow(ctrlX, y, ctrlW, 24);
    y += 28;

    int pctW = (ctrlW - 9) / 4;
    m_btnPct10.MoveWindow(ctrlX, y, pctW, 24);
    m_btnPct25.MoveWindow(ctrlX + pctW + 3, y, pctW, 24);
    m_btnPct50.MoveWindow(ctrlX + (pctW + 3) * 2, y, pctW, 24);
    m_btnPct100.MoveWindow(ctrlX + (pctW + 3) * 3, y, ctrlW - (pctW + 3) * 3, 24);
    y += 32;

    m_lblPrice.MoveWindow(pad, y + 3, lblW, 22);
    int btnTickW = 28;
    int editPW = (std::max)(40, ctrlW - btnTickW * 2 - 6);
    m_editPrice.MoveWindow(ctrlX, y, editPW, 24);
    m_btnPriceMinus.MoveWindow(ctrlX + editPW + 3, y, btnTickW, 24);
    m_btnPricePlus.MoveWindow(ctrlX + editPW + btnTickW + 6, y, btnTickW, 24);
    y += 28;

    m_btnPriceCur.MoveWindow(ctrlX, y, ctrlW, 24);
    y += 34;

    m_lblAvailable.MoveWindow(pad, y, fullW, 22);
    y += 24;

    m_lblTotal.MoveWindow(pad, y, fullW, 24);
    y += 30;

    m_btnSubmit.MoveWindow(pad, y, fullW, 38);
    y += 46;

    m_lblStatus.MoveWindow(pad, y, fullW, (std::max)(40, cy - y - pad));
}

void COrderEntryPane::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    dc.FillSolidRect(&rc, RGB(20, 24, 33));
}

HBRUSH COrderEntryPane::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    if (nCtlColor == CTLCOLOR_STATIC)
    {
        pDC->SetBkColor(RGB(20, 24, 33));
        if (pWnd == &m_lblStock)
            pDC->SetTextColor(RGB(250, 204, 21));
        else if (pWnd == &m_lblTotal)
            pDC->SetTextColor(RGB(245, 248, 255));
        else if (pWnd == &m_lblStatus)
            pDC->SetTextColor(RGB(140, 210, 170));
        else
            pDC->SetTextColor(RGB(185, 198, 218));
        return m_bgBrush;
    }
    if (nCtlColor == CTLCOLOR_EDIT)
    {
        pDC->SetTextColor(RGB(245, 248, 255));
        pDC->SetBkColor(RGB(32, 38, 52));
        return m_editBrush;
    }
    return CDockablePane::OnCtlColor(pDC, pWnd, nCtlColor);
}

void COrderEntryPane::UpdateVisualColors()
{
    if (!m_btnSubmit.GetSafeHwnd()) return;

    if (m_side == OrderSide::Buy)
    {
        m_btnBuyTab.SetColors(RGB(210, 52, 58), RGB(255, 255, 255), RGB(240, 80, 85));
        m_btnSellTab.SetColors(RGB(36, 44, 60), RGB(160, 175, 195), RGB(58, 70, 94));

        m_btnSubmit.SetWindowText(L"현금 매수 주문");
        m_btnSubmit.SetColors(RGB(210, 52, 58), RGB(255, 255, 255), RGB(240, 80, 85));
    }
    else
    {
        m_btnBuyTab.SetColors(RGB(36, 44, 60), RGB(160, 175, 195), RGB(58, 70, 94));
        m_btnSellTab.SetColors(RGB(45, 108, 223), RGB(255, 255, 255), RGB(80, 140, 250));

        m_btnSubmit.SetWindowText(L"현금 매도 주문");
        m_btnSubmit.SetColors(RGB(45, 108, 223), RGB(255, 255, 255), RGB(80, 140, 250));
    }
}

void COrderEntryPane::SetOrderSide(OrderSide side)
{
    m_side = side;
    UpdateVisualColors();
    RefreshContext(false);
}

void COrderEntryPane::SetPickedPrice(long long price)
{
    if (!m_editPrice.GetSafeHwnd()) return;
    if (m_comboType.GetCurSel() == 1)
    {
        m_comboType.SetCurSel(0);
        m_editPrice.EnableWindow(TRUE);
    }
    CString s;
    s.Format(L"%lld", price);
    m_editPrice.SetWindowText(s);
    UpdateEstimate();
}

void COrderEntryPane::RefreshContext(bool resetPriceToCurrent)
{
    if (!m_pEngine || !GetSafeHwnd()) return;
    const StockInfo* s = m_pEngine->GetActiveStock();
    if (!s) return;

    CString stockLbl;
    stockLbl.Format(L"종목: %s (%s)", s->name.GetString(), s->code.GetString());
    m_lblStock.SetWindowText(stockLbl);

    if (resetPriceToCurrent)
    {
        CString pStr;
        pStr.Format(L"%lld", s->currentPrice);
        m_editPrice.SetWindowText(pStr);
    }

    CString avail;
    if (m_side == OrderSide::Buy)
    {
        avail.Format(L"주문가능금액: %s원", FormatComma(m_pEngine->GetCashBalance()).GetString());
    }
    else
    {
        long long held = m_pEngine->GetHoldingQty(s->code);
        avail.Format(L"매도가능수량: %s주", FormatComma(held).GetString());
    }
    m_lblAvailable.SetWindowText(avail);
    UpdateEstimate();
}

long long COrderEntryPane::ParseEditNumber(CEdit& edit) const
{
    CString str;
    edit.GetWindowText(str);
    str.Remove(L',');
    str.Trim();
    if (str.IsEmpty()) return 0;
    return _wtoll(str);
}

void COrderEntryPane::UpdateEstimate()
{
    if (!m_pEngine || !m_lblTotal.GetSafeHwnd()) return;
    const StockInfo* s = m_pEngine->GetActiveStock();
    if (!s) return;

    long long qty = ParseEditNumber(m_editQty);
    long long price = (m_comboType.GetCurSel() == 1) ? s->currentPrice : ParseEditNumber(m_editPrice);
    long long total = qty * price;

    CString str;
    str.Format(L"주문총액: %s원", FormatComma(total).GetString());
    m_lblTotal.SetWindowText(str);
}

void COrderEntryPane::OnBtnBuyTab()
{
    SetOrderSide(OrderSide::Buy);
}

void COrderEntryPane::OnBtnSellTab()
{
    SetOrderSide(OrderSide::Sell);
}

void COrderEntryPane::OnOrderTypeChanged()
{
    bool isMarket = (m_comboType.GetCurSel() == 1);
    m_editPrice.EnableWindow(!isMarket);
    if (isMarket && m_pEngine && m_pEngine->GetActiveStock())
    {
        CString pStr;
        pStr.Format(L"%lld", m_pEngine->GetActiveStock()->currentPrice);
        m_editPrice.SetWindowText(pStr);
    }
    UpdateEstimate();
}

void COrderEntryPane::ApplyPctQuantity(double pct)
{
    if (!m_pEngine) return;
    const StockInfo* s = m_pEngine->GetActiveStock();
    if (!s) return;

    long long maxQty = 0;
    if (m_side == OrderSide::Buy)
    {
        long long price = (m_comboType.GetCurSel() == 1) ? s->currentPrice : ParseEditNumber(m_editPrice);
        if (price <= 0) price = s->currentPrice;
        if (price > 0)
            maxQty = m_pEngine->GetCashBalance() / price;
    }
    else
    {
        maxQty = m_pEngine->GetHoldingQty(s->code);
    }

    long long q = static_cast<long long>(maxQty * pct);
    if (q < 1 && maxQty > 0) q = 1;
    CString qStr;
    qStr.Format(L"%lld", q);
    m_editQty.SetWindowText(qStr);
    UpdateEstimate();
}

void COrderEntryPane::OnBtnQtyPct10()  { ApplyPctQuantity(0.10); }
void COrderEntryPane::OnBtnQtyPct25()  { ApplyPctQuantity(0.25); }
void COrderEntryPane::OnBtnQtyPct50()  { ApplyPctQuantity(0.50); }
void COrderEntryPane::OnBtnQtyPct100() { ApplyPctQuantity(1.00); }

void COrderEntryPane::OnBtnPriceMinus()
{
    long long p = ParseEditNumber(m_editPrice);
    if (p <= 0 && m_pEngine && m_pEngine->GetActiveStock())
        p = m_pEngine->GetActiveStock()->currentPrice;
    long long tick = GetKrxTickSize(p - 1);
    p = (std::max)(tick, AlignToTick(p - tick));
    SetPickedPrice(p);
}

void COrderEntryPane::OnBtnPricePlus()
{
    long long p = ParseEditNumber(m_editPrice);
    if (p <= 0 && m_pEngine && m_pEngine->GetActiveStock())
        p = m_pEngine->GetActiveStock()->currentPrice;
    long long tick = GetKrxTickSize(p);
    p = AlignToTick(p + tick);
    SetPickedPrice(p);
}

void COrderEntryPane::OnBtnPriceCurrent()
{
    if (m_pEngine && m_pEngine->GetActiveStock())
        SetPickedPrice(m_pEngine->GetActiveStock()->currentPrice);
}

void COrderEntryPane::OnQtyOrPriceChanged()
{
    UpdateEstimate();
}

void COrderEntryPane::OnBtnSubmit()
{
    if (!m_pEngine) return;
    const StockInfo* s = m_pEngine->GetActiveStock();
    if (!s) return;

    OrderType type = (m_comboType.GetCurSel() == 1) ? OrderType::Market : OrderType::Limit;
    long long qty = ParseEditNumber(m_editQty);
    long long price = (type == OrderType::Market) ? s->currentPrice : ParseEditNumber(m_editPrice);

    CString msg;
    bool ok = m_pEngine->SubmitOrder(s->code, m_side, type, price, qty, msg);
    m_lblStatus.SetWindowText(msg);

    if (!ok)
    {
        AfxMessageBox(msg, MB_ICONWARNING | MB_OK);
    }

    CWnd* pMain = AfxGetMainWnd();
    if (pMain)
    {
        pMain->PostMessage(WM_HTS_ORDER_SUBMITTED, 0, 0);
    }
}
