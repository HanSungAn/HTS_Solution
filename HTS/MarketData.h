#pragma once

#include <afxstr.h>
#include <vector>
#include <cmath>

// ============================================================================
// MarketData.h
// HTS 전역에서 사용하는 시세, 호가, 캔들, 주문, 체결, 보유잔고 데이터 모델 및
// KRX 호가 단위 계산 / 숫자 포맷팅 유틸리티 함수를 정의합니다.
// ============================================================================

/// <summary>KRX 주식 가격대별 호가 단위(Tick Size)를 반환합니다.</summary>
inline long long GetKrxTickSize(long long price)
{
    if (price < 2000)   return 1;
    if (price < 5000)   return 5;
    if (price < 20000)  return 10;
    if (price < 50000)  return 50;
    if (price < 200000) return 100;
    if (price < 500000) return 500;
    return 1000;
}

/// <summary>주어진 가격을 KRX 호가 단위에 맞게 내림 정렬합니다.</summary>
inline long long AlignToTick(long long price)
{
    if (price <= 0) return 100;
    long long tick = GetKrxTickSize(price);
    return (price / tick) * tick;
}

/// <summary>정수에 천 단위 쉼표(,)를 삽입한 문자열을 반환합니다.</summary>
inline CString FormatComma(long long val)
{
    bool neg = val < 0;
    unsigned long long absVal = neg ? static_cast<unsigned long long>(-val) : static_cast<unsigned long long>(val);
    CString raw;
    raw.Format(L"%llu", absVal);

    CString out;
    int len = raw.GetLength();
    int count = 0;
    for (int i = len - 1; i >= 0; --i)
    {
        if (count > 0 && count % 3 == 0)
            out = L',' + out;
        out = raw[i] + out;
        ++count;
    }
    if (neg) out = L'-' + out;
    return out;
}

/// <summary>양수일 때 '+' 부호를 포함해 천 단위 쉼표 문자열을 반환합니다.</summary>
inline CString FormatSignedComma(long long val)
{
    if (val > 0) return L"+" + FormatComma(val);
    return FormatComma(val);
}

/// <summary>차트 1개 봉(OHLCV) 데이터</summary>
struct CandleBar
{
    long long open = 0;
    long long high = 0;
    long long low = 0;
    long long close = 0;
    long long volume = 0;
    CString timeLabel;
};

/// <summary>10단계 호가창의 단일 가격/잔량 레벨</summary>
struct OrderBookLevel
{
    long long price = 0;
    long long volume = 0;
};

/// <summary>종목별 실시간 시세, 일중 고저가, 10단계 호가 및 캔들 히스토리</summary>
struct StockInfo
{
    CString code;
    CString name;
    CString market;
    CString sector;

    long long prevClose = 0;
    long long openPrice = 0;
    long long highPrice = 0;
    long long lowPrice = 0;
    long long currentPrice = 0;
    long long upperLimit = 0;
    long long lowerLimit = 0;
    long long totalVolume = 0;
    long long totalValueKRW = 0; // in KRW

    OrderBookLevel asks[10]; // [0] = best ask (lowest), [9] = highest ask
    OrderBookLevel bids[10]; // [0] = best bid (highest), [9] = lowest bid
    long long totalAskVol = 0;
    long long totalBidVol = 0;

    std::vector<CandleBar> candles;

    long long Change() const { return currentPrice - prevClose; }
    double ChangeRate() const
    {
        if (prevClose <= 0) return 0.0;
        return (static_cast<double>(currentPrice - prevClose) / static_cast<double>(prevClose)) * 100.0;
    }
};

/// <summary>주문 매매 구분 (매수 / 매도)</summary>
enum class OrderSide
{
    Buy = 0,
    Sell = 1
};

/// <summary>주문 유형 (지정가 / 시장가)</summary>
enum class OrderType
{
    Limit = 0,
    Market = 1
};

/// <summary>주문 진행 상태 (미체결 / 체결완료 / 취소됨)</summary>
enum class OrderStatus
{
    Pending = 0,
    Filled = 1,
    Cancelled = 2
};

/// <summary>접수된 주문 레코드 (미체결 및 완료 내역 공용)</summary>
struct OrderRecord
{
    long long orderId = 0;
    CString stockCode;
    CString stockName;
    OrderSide side = OrderSide::Buy;
    OrderType type = OrderType::Limit;
    long long orderPrice = 0;
    long long orderQty = 0;
    long long remainQty = 0;
    long long filledQty = 0;
    OrderStatus status = OrderStatus::Pending;
    CString orderTime;
};

/// <summary>체결 완료 건별 내역 레코드</summary>
struct ExecutionRecord
{
    long long execId = 0;
    long long orderId = 0;
    CString stockCode;
    CString stockName;
    OrderSide side = OrderSide::Buy;
    long long execPrice = 0;
    long long execQty = 0;
    CString execTime;
};

/// <summary>계좌 보유 종목 잔고 레코드</summary>
struct HoldingRecord
{
    CString stockCode;
    CString stockName;
    long long qty = 0;
    long long avgPrice = 0;
};

/// <summary>시장 지수(KOSPI / KOSDAQ) 정보</summary>
struct MarketIndexInfo
{
    CString name;
    double value = 0.0;
    double prevValue = 0.0;

    double Change() const { return value - prevValue; }
    double ChangeRate() const { return prevValue > 0.0 ? (Change() / prevValue) * 100.0 : 0.0; }
};
