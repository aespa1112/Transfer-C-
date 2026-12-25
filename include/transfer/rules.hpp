#pragma once

#include <map>
#include <string>
#include <vector>

#include "transfer/types.hpp"

namespace transfer {

// 一條資料驅動的轉乘優惠規則。折扣金額只放在這裡的資料，
// 計算邏輯不寫死任何地區／運具的折扣數字。
struct TransferRule {
    std::string id;
    Region region;
    Mode fromMode;
    Mode toMode;
    bool bidirectional = false; // true 時 from<->to 雙向皆適用
    int windowMinutes = 0;      // 轉乘時間窗（含邊界，gap <= window 適用）
    // 依票種的折扣金額（新台幣）。未列出的票種表示該票種金額未驗證，
    // 引擎不會套用本規則（標記 unverified），不自行推測。
    std::map<CardType, int> discounts;
    std::string effectiveFrom; // "YYYY-MM-DD"，可空（無起始限制）
    std::string effectiveTo;   // "YYYY-MM-DD"，可空（無結束限制）
    std::string sourceUrl;     // 官方來源
    std::string note;
    bool requiresCitizenCard = false; // true 時僅限持該地區市民卡者（如桃園市民卡）
};

// 已驗證種子規則（附來源與生效期間）。未驗證的縣市／組合不在此列，
// 寧可標記 unverified 也不編造金額。清單見 README。
std::vector<TransferRule> defaultRules();

} // namespace transfer
