#pragma once

#include "MarketData.h"
#include <vector>
#include <map>
#include <deque>
#include <random>

// ============================================================================
// MarketEngine.h
// 모의투자 시세 틱 생성, 10단계 호가 재구성, 지정가/시장가 주문 검증 및 체결,
// 계좌 예수금/보유잔고/평가손익을 관리하는 핵심 비즈니스 로직 엔진입니다.
// ============================================================================
class CMarketEngine
{
public:
    CMarketEngine();
    ~CMarketEngine() = default;

    /// <summary>초기 종목 12개, 지수, 과거 캔들 및 샘플 계좌 잔고를 생성합니다.</summary>
    void Initialize();
    /// <summary>예수금 1억원 및 초기 샘플 보유 종목 상태로 계좌를 리셋합니다.</summary>
    void ResetAccount();
    /// <summary>타이머 틱마다 호출되어 전 종목 시세/호가/캔들을 갱신하고 미체결 주문을 매칭합니다.</summary>
    void StepSimulation();

    // Stocks
    const std::vector<StockInfo>& GetStocks() const { return m_stocks; }
    const StockInfo* FindStock(const CString& code) const;
    StockInfo* FindStockMutable(const CString& code);

    const CString& GetActiveStockCode() const { return m_activeCode; }
    void SetActiveStockCode(const CString& code);
    const StockInfo* GetActiveStock() const { return FindStock(m_activeCode); }

    // Indices
    const MarketIndexInfo& GetKospi() const { return m_kospi; }
    const MarketIndexInfo& GetKosdaq() const { return m_kosdaq; }

    // Account & Orders
    long long GetCashBalance() const { return m_cashBalance; }
    long long GetInitialCash() const { return 100000000LL; } // 1억원
    long long GetTotalEvalAmount() const;
    long long GetTotalPurchaseAmount() const;
    long long GetTotalProfitLoss() const;
    double GetTotalProfitRate() const;

    const std::vector<HoldingRecord>& GetHoldings() const { return m_holdings; }
    const std::vector<OrderRecord>& GetOrders() const { return m_orders; }
    const std::vector<ExecutionRecord>& GetExecutions() const { return m_executions; }
    const std::deque<CString>& GetMarketLogs() const { return m_logs; }

    long long GetHoldingQty(const CString& code) const;

    // 주문 접수 및 취소
    bool SubmitOrder(const CString& code, OrderSide side, OrderType type, long long price, long long qty, CString& outMessage);
    bool CancelOrder(long long orderId, CString& outMessage);

private:
    /// <summary>종목별 80개 초기 캔들(랜덤 워크)과 호가창을 생성합니다.</summary>
    void InitStock(const wchar_t* code, const wchar_t* name, const wchar_t* market,
                   const wchar_t* sector, long long basePrice);
    /// <summary>현재가를 기준으로 매도 10호가 / 매수 10호가를 KRX 호가 단위에 맞춰 재구성합니다.</summary>
    void RebuildOrderBook(StockInfo& stock);
    /// <summary>주문 체결을 반영하여 예수금, 보유잔고(평균단가) 및 체결내역을 업데이트합니다.</summary>
    void ExecuteFill(OrderRecord& order, long long fillPrice, long long fillQty);
    /// <summary>시세 변동 후 해당 종목의 미체결 지정가 주문이 체결 조건을 만족하는지 검사합니다.</summary>
    void MatchPendingOrders(const StockInfo& stock);
    void AppendLog(const CString& msg);
    CString CurrentTimeStr() const;

private:
    std::vector<StockInfo> m_stocks;
    CString m_activeCode;

    MarketIndexInfo m_kospi;
    MarketIndexInfo m_kosdaq;

    long long m_cashBalance = 100000000LL;
    long long m_nextOrderId = 10001;
    long long m_nextExecId = 50001;
    int m_tickCounter = 0;

    std::vector<HoldingRecord> m_holdings;
    std::vector<OrderRecord> m_orders;
    std::vector<ExecutionRecord> m_executions;
    std::deque<CString> m_logs;

    std::mt19937 m_rng;
};
