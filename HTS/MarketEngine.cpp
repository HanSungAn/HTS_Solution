#include "pch.h"
#include "MarketEngine.h"

CMarketEngine::CMarketEngine()
    : m_rng(20261208)
{
}

void CMarketEngine::Initialize()
{
    m_stocks.clear();

    m_kospi = { L"KOSPI", 2654.20, 2642.10 };
    m_kosdaq = { L"KOSDAQ", 846.85, 849.40 };

    InitStock(L"005930", L"삼성전자",     L"KOSPI",  L"IT/반도체", 74500);
    InitStock(L"000660", L"SK하이닉스",   L"KOSPI",  L"IT/반도체", 189500);
    InitStock(L"373220", L"LG에너지솔루션", L"KOSPI", L"2차전지",   392000);
    InitStock(L"005380", L"현대차",       L"KOSPI",  L"자동차",    246500);
    InitStock(L"035420", L"NAVER",        L"KOSPI",  L"플랫폼",    198200);
    InitStock(L"035720", L"카카오",       L"KOSPI",  L"플랫폼",    42850);
    InitStock(L"068270", L"셀트리온",     L"KOSPI",  L"바이오",    184300);
    InitStock(L"105560", L"KB금융",       L"KOSPI",  L"금융",      86400);
    InitStock(L"005490", L"POSCO홀딩스",  L"KOSPI",  L"2차전지",   348000);
    InitStock(L"086520", L"에코프로",     L"KOSDAQ", L"2차전지",   78200);
    InitStock(L"247540", L"에코프로비엠", L"KOSDAQ", L"2차전지",   156400);
    InitStock(L"196170", L"알테오젠",     L"KOSDAQ", L"바이오",    312500);

    m_activeCode = L"005930";

    ResetAccount();
    AppendLog(L"[시스템] 모의투자 시세 엔진이 시작되었습니다.");
}

void CMarketEngine::ResetAccount()
{
    m_cashBalance = GetInitialCash();
    m_holdings.clear();
    m_orders.clear();
    m_executions.clear();

    // Seed initial sample holdings so the portfolio looks realistic out of the box
    const StockInfo* samsung = FindStock(L"005930");
    if (samsung)
    {
        long long buyPrice = AlignToTick(samsung->currentPrice - GetKrxTickSize(samsung->currentPrice) * 6);
        long long qty = 120;
        m_holdings.push_back({ samsung->code, samsung->name, qty, buyPrice });
        m_cashBalance -= buyPrice * qty;
    }

    const StockInfo* hynix = FindStock(L"000660");
    if (hynix)
    {
        long long buyPrice = AlignToTick(hynix->currentPrice + GetKrxTickSize(hynix->currentPrice) * 3);
        long long qty = 35;
        m_holdings.push_back({ hynix->code, hynix->name, qty, buyPrice });
        m_cashBalance -= buyPrice * qty;
    }

    const StockInfo* naver = FindStock(L"035420");
    if (naver)
    {
        long long buyPrice = AlignToTick(naver->currentPrice - GetKrxTickSize(naver->currentPrice) * 4);
        long long qty = 40;
        m_holdings.push_back({ naver->code, naver->name, qty, buyPrice });
        m_cashBalance -= buyPrice * qty;
    }

    AppendLog(L"[계좌] 모의투자 계좌가 초기화되었습니다. (초기 예수금 100,000,000원)");
}

void CMarketEngine::InitStock(const wchar_t* code, const wchar_t* name, const wchar_t* market,
                              const wchar_t* sector, long long basePrice)
{
    StockInfo s;
    s.code = code;
    s.name = name;
    s.market = market;
    s.sector = sector;
    s.prevClose = AlignToTick(basePrice);
    s.upperLimit = AlignToTick(static_cast<long long>(s.prevClose * 1.30));
    s.lowerLimit = AlignToTick(static_cast<long long>(s.prevClose * 0.70));

    // Generate 80 historical candlesticks
    std::normal_distribution<double> pctDist(0.0003, 0.0085);
    std::uniform_int_distribution<long long> volDist(8000, 95000);

    long long price = AlignToTick(static_cast<long long>(basePrice * 0.96));
    for (int i = 0; i < 80; ++i)
    {
        CandleBar bar;
        bar.open = price;
        double move = pctDist(m_rng);
        long long delta = static_cast<long long>(price * move);
        long long closeP = AlignToTick(price + delta);
        if (closeP < s.lowerLimit) closeP = s.lowerLimit;
        if (closeP > s.upperLimit) closeP = s.upperLimit;

        long long tick = GetKrxTickSize(closeP);
        long long wickUp = tick * (1 + (m_rng() % 5));
        long long wickDn = tick * (1 + (m_rng() % 5));

        bar.close = closeP;
        bar.high = (std::max)(bar.open, bar.close) + wickUp;
        bar.low = (std::max)(tick, (std::min)(bar.open, bar.close) - wickDn);
        bar.volume = volDist(m_rng);

        int totalMin = 9 * 60 + i * 5;
        int hh = (totalMin / 60) % 24;
        int mm = totalMin % 60;
        bar.timeLabel.Format(L"%02d:%02d", hh, mm);

        s.candles.push_back(bar);
        price = closeP;
    }

    // Set current day stats from last candle
    const auto& last = s.candles.back();
    s.openPrice = s.candles[65].open;
    s.currentPrice = last.close;
    s.highPrice = s.currentPrice;
    s.lowPrice = s.currentPrice;
    for (size_t i = 65; i < s.candles.size(); ++i)
    {
        s.highPrice = (std::max)(s.highPrice, s.candles[i].high);
        s.lowPrice = (std::min)(s.lowPrice, s.candles[i].low);
        s.totalVolume += s.candles[i].volume;
        s.totalValueKRW += s.candles[i].volume * s.candles[i].close;
    }

    RebuildOrderBook(s);
    m_stocks.push_back(std::move(s));
}

void CMarketEngine::RebuildOrderBook(StockInfo& stock)
{
    long long mid = stock.currentPrice;
    long long tick = GetKrxTickSize(mid);

    std::uniform_int_distribution<long long> qtyDist(120, 4800);

    stock.totalAskVol = 0;
    stock.totalBidVol = 0;

    // Asks: [0] = mid + tick (or mid), [9] = mid + 10*tick
    long long askPrice = mid;
    for (int i = 0; i < 10; ++i)
    {
        askPrice = AlignToTick(askPrice + GetKrxTickSize(askPrice));
        if (askPrice > stock.upperLimit) askPrice = stock.upperLimit;
        stock.asks[i].price = askPrice;
        stock.asks[i].volume = qtyDist(m_rng);
        stock.totalAskVol += stock.asks[i].volume;
    }

    // Bids: [0] = mid, [9] = 9 ticks below
    long long bidPrice = mid;
    for (int i = 0; i < 10; ++i)
    {
        if (i > 0)
        {
            long long t = GetKrxTickSize(bidPrice - 1);
            bidPrice = AlignToTick(bidPrice - t);
        }
        if (bidPrice < stock.lowerLimit) bidPrice = stock.lowerLimit;
        stock.bids[i].price = bidPrice;
        stock.bids[i].volume = qtyDist(m_rng);
        stock.totalBidVol += stock.bids[i].volume;
    }
}

void CMarketEngine::StepSimulation()
{
    ++m_tickCounter;

    // Update KOSPI / KOSDAQ slightly
    std::normal_distribution<double> idxDist(0.0, 0.45);
    m_kospi.value = (std::max)(1000.0, m_kospi.value + idxDist(m_rng));
    m_kosdaq.value = (std::max)(400.0, m_kosdaq.value + idxDist(m_rng) * 0.4);

    // 10틱마다 새 캔들 생성, 그 외에는 현재 진행 중인 마지막 캔들의 고/저/종가/거래량 누적
    std::uniform_int_distribution<int> movePick(0, 99);
    std::uniform_int_distribution<long long> tradeVolDist(15, 650);

    for (auto& stock : m_stocks)
    {
        int r = movePick(m_rng);
        long long tick = GetKrxTickSize(stock.currentPrice);
        long long delta = 0;
        if (r < 28)       delta = tick;
        else if (r < 54)  delta = -tick;
        else if (r < 60)  delta = tick * 2;
        else if (r < 65)  delta = -tick * 2;

        long long nextPrice = AlignToTick(stock.currentPrice + delta);
        if (nextPrice > stock.upperLimit) nextPrice = stock.upperLimit;
        if (nextPrice < stock.lowerLimit) nextPrice = stock.lowerLimit;

        long long tradeVol = tradeVolDist(m_rng);
        stock.currentPrice = nextPrice;
        stock.highPrice = (std::max)(stock.highPrice, nextPrice);
        stock.lowPrice = (std::min)(stock.lowPrice, nextPrice);
        stock.totalVolume += tradeVol;
        stock.totalValueKRW += tradeVol * nextPrice;

        // Update current candle or start a new candle every 10 ticks
        if (stock.candles.empty() || (m_tickCounter % 10 == 0))
        {
            CandleBar bar;
            bar.open = nextPrice;
            bar.high = nextPrice;
            bar.low = nextPrice;
            bar.close = nextPrice;
            bar.volume = tradeVol;
            bar.timeLabel = CurrentTimeStr().Left(5);
            stock.candles.push_back(bar);
            if (stock.candles.size() > 160)
                stock.candles.erase(stock.candles.begin());
        }
        else
        {
            CandleBar& bar = stock.candles.back();
            bar.close = nextPrice;
            bar.high = (std::max)(bar.high, nextPrice);
            bar.low = (std::min)(bar.low, nextPrice);
            bar.volume += tradeVol;
        }

        RebuildOrderBook(stock);
        MatchPendingOrders(stock);
    }
}

const StockInfo* CMarketEngine::FindStock(const CString& code) const
{
    for (const auto& s : m_stocks)
    {
        if (s.code == code) return &s;
    }
    return nullptr;
}

StockInfo* CMarketEngine::FindStockMutable(const CString& code)
{
    for (auto& s : m_stocks)
    {
        if (s.code == code) return &s;
    }
    return nullptr;
}

void CMarketEngine::SetActiveStockCode(const CString& code)
{
    if (FindStock(code) != nullptr)
        m_activeCode = code;
}

long long CMarketEngine::GetTotalEvalAmount() const
{
    long long total = 0;
    for (const auto& h : m_holdings)
    {
        const StockInfo* s = FindStock(h.stockCode);
        if (s) total += s->currentPrice * h.qty;
    }
    return total;
}

long long CMarketEngine::GetTotalPurchaseAmount() const
{
    long long total = 0;
    for (const auto& h : m_holdings)
    {
        total += h.avgPrice * h.qty;
    }
    return total;
}

long long CMarketEngine::GetTotalProfitLoss() const
{
    return GetTotalEvalAmount() - GetTotalPurchaseAmount();
}

double CMarketEngine::GetTotalProfitRate() const
{
    long long purchase = GetTotalPurchaseAmount();
    if (purchase <= 0) return 0.0;
    return (static_cast<double>(GetTotalProfitLoss()) / static_cast<double>(purchase)) * 100.0;
}

long long CMarketEngine::GetHoldingQty(const CString& code) const
{
    for (const auto& h : m_holdings)
    {
        if (h.stockCode == code) return h.qty;
    }
    return 0;
}

bool CMarketEngine::SubmitOrder(const CString& code, OrderSide side, OrderType type,
                                long long price, long long qty, CString& outMessage)
{
    const StockInfo* stock = FindStock(code);
    if (!stock)
    {
        outMessage = L"유효하지 않은 종목코드입니다.";
        return false;
    }
    if (qty <= 0)
    {
        outMessage = L"주문 수량은 1주 이상이어야 합니다.";
        return false;
    }

    long long execRefPrice = (type == OrderType::Market)
        ? (side == OrderSide::Buy ? stock->asks[0].price : stock->bids[0].price)
        : AlignToTick(price);

    if (execRefPrice <= 0)
    {
        outMessage = L"주문 가격이 올바르지 않습니다.";
        return false;
    }

    if (type == OrderType::Limit && (execRefPrice > stock->upperLimit || execRefPrice < stock->lowerLimit))
    {
        outMessage.Format(L"주문 가격이 상/하한가 범위(%s ~ %s원)를 벗어났습니다.",
            FormatComma(stock->lowerLimit).GetString(),
            FormatComma(stock->upperLimit).GetString());
        return false;
    }

    // 매수 주문 시 주문 시점에 예수금을 먼저 예약 차감하여 중복 주문을 방지하고,
    // 매도 주문 시 기존 미체결 매도 수량을 제외한 잔여 보유 수량만 허용합니다.
    if (side == OrderSide::Buy)
    {
        long long requiredCash = execRefPrice * qty;
        if (requiredCash > m_cashBalance)
        {
            outMessage.Format(L"주문가능금액이 부족합니다. (필요: %s원 / 가능: %s원)",
                FormatComma(requiredCash).GetString(),
                FormatComma(m_cashBalance).GetString());
            return false;
        }
        // Reserve cash on buy order
        m_cashBalance -= requiredCash;
    }
    else
    {
        long long held = GetHoldingQty(code);
        // Check open sell orders for this stock
        long long openSellQty = 0;
        for (const auto& o : m_orders)
        {
            if (o.stockCode == code && o.side == OrderSide::Sell && o.status == OrderStatus::Pending)
                openSellQty += o.remainQty;
        }
        if (qty > (held - openSellQty))
        {
            outMessage.Format(L"매도 가능 수량이 부족합니다. (가능: %lld주)", (std::max)(0LL, held - openSellQty));
            return false;
        }
    }

    OrderRecord ord;
    ord.orderId = m_nextOrderId++;
    ord.stockCode = stock->code;
    ord.stockName = stock->name;
    ord.side = side;
    ord.type = type;
    ord.orderPrice = execRefPrice;
    ord.orderQty = qty;
    ord.remainQty = qty;
    ord.filledQty = 0;
    ord.status = OrderStatus::Pending;
    ord.orderTime = CurrentTimeStr();

    m_orders.insert(m_orders.begin(), ord);

    CString sideStr = (side == OrderSide::Buy) ? L"매수" : L"매도";
    CString typeStr = (type == OrderType::Market) ? L"시장가" : L"지정가";
    CString logMsg;
    logMsg.Format(L"[주문접수 #%lld] %s %s %s %lld주 @ %s원",
        ord.orderId, stock->name.GetString(), sideStr.GetString(), typeStr.GetString(),
        qty, FormatComma(execRefPrice).GetString());
    AppendLog(logMsg);

    // 시장가이거나, 지정가가 상대 최우선 호가(매도1호가/매수1호가)를 교차하면 즉시 체결 처리
    bool immediateFill = (type == OrderType::Market);
    if (!immediateFill)
    {
        if (side == OrderSide::Buy && execRefPrice >= stock->asks[0].price)
            immediateFill = true;
        else if (side == OrderSide::Sell && execRefPrice <= stock->bids[0].price)
            immediateFill = true;
    }

    if (immediateFill)
    {
        long long fillP = (side == OrderSide::Buy) ? stock->asks[0].price : stock->bids[0].price;
        if (type == OrderType::Limit)
        {
            // Fill at better of limit and best quote
            fillP = (side == OrderSide::Buy)
                ? (std::min)(execRefPrice, stock->asks[0].price)
                : (std::max)(execRefPrice, stock->bids[0].price);
        }
        ExecuteFill(m_orders.front(), fillP, qty);
        outMessage.Format(L"%s %s %lld주 @ %s원 체결 완료!",
            stock->name.GetString(), sideStr.GetString(), qty, FormatComma(fillP).GetString());
    }
    else
    {
        outMessage.Format(L"%s %s %lld주 @ %s원 미체결 접수 (#%lld)",
            stock->name.GetString(), sideStr.GetString(), qty, FormatComma(execRefPrice).GetString(), ord.orderId);
    }

    return true;
}

bool CMarketEngine::CancelOrder(long long orderId, CString& outMessage)
{
    for (auto& o : m_orders)
    {
        if (o.orderId == orderId)
        {
            if (o.status != OrderStatus::Pending)
            {
                outMessage = L"이미 체결되었거나 취소된 주문입니다.";
                return false;
            }
            if (o.side == OrderSide::Buy)
            {
                // Refund reserved cash
                m_cashBalance += o.orderPrice * o.remainQty;
            }
            o.remainQty = 0;
            o.status = OrderStatus::Cancelled;

            CString logMsg;
            logMsg.Format(L"[주문취소 #%lld] %s 주문이 취소되었습니다.", o.orderId, o.stockName.GetString());
            AppendLog(logMsg);
            outMessage = logMsg;
            return true;
        }
    }
    outMessage = L"해당 주문을 찾을 수 없습니다.";
    return false;
}

void CMarketEngine::ExecuteFill(OrderRecord& order, long long fillPrice, long long fillQty)
{
    order.filledQty += fillQty;
    order.remainQty -= fillQty;
    if (order.remainQty <= 0)
    {
        order.remainQty = 0;
        order.status = OrderStatus::Filled;
    }

    if (order.side == OrderSide::Buy)
    {
        // Refund price improvement if filled below reserved orderPrice
        long long diff = (order.orderPrice - fillPrice) * fillQty;
        if (diff > 0) m_cashBalance += diff;

        bool found = false;
        for (auto& h : m_holdings)
        {
            if (h.stockCode == order.stockCode)
            {
                long long totalCost = h.avgPrice * h.qty + fillPrice * fillQty;
                h.qty += fillQty;
                h.avgPrice = totalCost / h.qty;
                found = true;
                break;
            }
        }
        if (!found)
        {
            m_holdings.push_back({ order.stockCode, order.stockName, fillQty, fillPrice });
        }
    }
    else
    {
        m_cashBalance += fillPrice * fillQty;
        for (size_t i = 0; i < m_holdings.size(); ++i)
        {
            if (m_holdings[i].stockCode == order.stockCode)
            {
                m_holdings[i].qty -= fillQty;
                if (m_holdings[i].qty <= 0)
                    m_holdings.erase(m_holdings.begin() + i);
                break;
            }
        }
    }

    ExecutionRecord exec;
    exec.execId = m_nextExecId++;
    exec.orderId = order.orderId;
    exec.stockCode = order.stockCode;
    exec.stockName = order.stockName;
    exec.side = order.side;
    exec.execPrice = fillPrice;
    exec.execQty = fillQty;
    exec.execTime = CurrentTimeStr();
    m_executions.insert(m_executions.begin(), exec);

    CString sideStr = (order.side == OrderSide::Buy) ? L"매수체결" : L"매도체결";
    CString logMsg;
    logMsg.Format(L"[%s #%lld] %s %lld주 @ %s원",
        sideStr.GetString(), order.orderId, order.stockName.GetString(),
        fillQty, FormatComma(fillPrice).GetString());
    AppendLog(logMsg);
}

void CMarketEngine::MatchPendingOrders(const StockInfo& stock)
{
    for (auto& o : m_orders)
    {
        if (o.status != OrderStatus::Pending || o.stockCode != stock.code)
            continue;

        if (o.side == OrderSide::Buy && o.orderPrice >= stock.asks[0].price)
        {
            ExecuteFill(o, stock.asks[0].price, o.remainQty);
        }
        else if (o.side == OrderSide::Sell && o.orderPrice <= stock.bids[0].price)
        {
            ExecuteFill(o, stock.bids[0].price, o.remainQty);
        }
    }
}

void CMarketEngine::AppendLog(const CString& msg)
{
    CString line;
    line.Format(L"%s  %s", CurrentTimeStr().GetString(), msg.GetString());
    m_logs.push_front(line);
    if (m_logs.size() > 200)
        m_logs.pop_back();
}

CString CMarketEngine::CurrentTimeStr() const
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    CString str;
    str.Format(L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    return str;
}
