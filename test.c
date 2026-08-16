#include <stdio.h>
#include "analyzer.c"

int main() {
    // --- モックデータ（買い板が厚いパターン） ---
    double bids_p[] = {14.9, 14.8, 14.7};
    double bids_q[] = {25000.0, 10000.0, 10000.0}; // 合計: 45,000 LINK (最大買壁: $14.90)
    
    double asks_p[] = {15.1, 15.2, 15.3};
    double asks_q[] = {1500.0, 1500.0, 1500.0};    // 合計: 4,500 LINK

    // --- ヒストリカルデータの想定値 ---
    double current_price = 15.0; // 現在価格: $15.0
    double high_365d = 30.0;     // 過去1年の最高値: $30.0
    double low_365d = 10.0;      // 過去1年の最安値: $10.0

    AnalysisOutput res;

    // 新しい引数(current_price, high_365d, low_365d)を含めて呼び出し
    analyze_order_book(
        bids_p, bids_q, 3,
        asks_p, asks_q, 3,
        current_price,
        high_365d,
        low_365d,
        &res
    );

    printf("=== Test Result ===\n");
    printf("Bid Volume Sum     : %.2f LINK\n", res.bid_volume_sum);
    printf("Ask Volume Sum     : %.2f LINK\n", res.ask_volume_sum);
    printf("Imbalance Ratio    : %.4f\n", res.imbalance_ratio);
    printf("Max Bid Wall Price : $%.2f\n", res.max_bid_wall_price);
    printf("-----------------------------------\n");
    printf("Price Position (1Y): %.1f%%\n", res.price_position_pct);
    printf("Zone Status        : %d (0:Low, 1:Mid, 2:High)\n", res.zone_status);
    printf("Final Signal       : %d (1:Buy, -1:TakeProfit, -2:Caution, 0:Hold)\n", res.final_signal);

    return 0;
}