#include <stdio.h>
#include <stdlib.h>

#ifdef __EMSCRIPTEN__
  #include <emscripten.h>
#else
  #define EMSCRIPTEN_KEEPALIVE
#endif

// JSへ返却する出力構造体
typedef struct {
    double bid_volume_sum;      // 買板合計量
    double ask_volume_sum;      // 売板合計量
    double imbalance_ratio;     // 板不均衡度 (-1.0 ~ 1.0)
    double max_bid_wall_price;  // 最大買壁価格
    double price_position_pct;  // 過去1年の価格位置 (0% ~ 100%)
    int zone_status;            // 0:安値圏, 1:中値圏, 2:高値圏
    int final_signal;           // 1:買い増し, -1:一時利確, -2:見せ板警戒, 0:静観
} AnalysisOutput;

EMSCRIPTEN_KEEPALIVE
void analyze_order_book(
    const double* bids_p, const double* bids_q, int bids_count,
    const double* asks_p, const double* asks_q, int asks_count,
    double current_price,
    double high_365d,
    double low_365d,
    AnalysisOutput* output
) {
    // 1. 板の合計と最大買壁の算出
    double bid_sum = 0.0, ask_sum = 0.0;
    double max_bid_qty = 0.0;
    double max_bid_price = 0.0;

    for (int i = 0; i < bids_count; i++) {
        bid_sum += bids_q[i];
        if (bids_q[i] > max_bid_qty) {
            max_bid_qty = bids_q[i];
            max_bid_price = bids_p[i];
        }
    }
    for (int i = 0; i < asks_count; i++) {
        ask_sum += asks_q[i];
    }

    output->bid_volume_sum = bid_sum;
    output->ask_volume_sum = ask_sum;
    
    // 不均衡度: (買 - 売) / (買 + 売)
    double total_vol = bid_sum + ask_sum;
    output->imbalance_ratio = (total_vol > 0.0) ? ((bid_sum - ask_sum) / total_vol) : 0.0;
    output->max_bid_wall_price = max_bid_price;

    // 2. 過去1年（365日）の価格位置（パーセンタイル）算出
    double range = high_365d - low_365d;
    if (range > 0.0) {
        output->price_position_pct = ((current_price - low_365d) / range) * 100.0;
    } else {
        output->price_position_pct = 50.0;
    }

    // 3. ゾーン判定
    if (output->price_position_pct <= 25.0) {
        output->zone_status = 0; // 安値圏 (割安)
    } else if (output->price_position_pct >= 75.0) {
        output->zone_status = 2; // 高値圏 (割高)
    } else {
        output->zone_status = 1; // 中値圏
    }

    // 4. 【価格位置 × 板圧力】による最終戦略判定
    int signal = 0;
    if (output->zone_status == 0) {
        // 安値圏
        if (output->imbalance_ratio > 0.3) {
            signal = 1;  // 【1: 絶好の買い増し】底打ち＆サポート強力
        } else {
            signal = 0;  // 安値圏だが売り圧優勢のため静観
        }
    } else if (output->zone_status == 2) {
        // 高値圏
        if (output->imbalance_ratio < -0.2) {
            signal = -1; // 【-1: 一時利確（枚数増）】売り圧強。利確して下での買い直しに備える
        } else if (output->imbalance_ratio > 0.4) {
            signal = -2; // 【-2: 天井・見せ板警戒】高値圏での強買い板はハメコミ警戒
        }
    } else {
        // 中値圏
        signal = 0;     // 【0: 静観・定額積立】
    }

    output->final_signal = signal;
}