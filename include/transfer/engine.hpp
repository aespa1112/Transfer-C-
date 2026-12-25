#pragma once

#include <optional>
#include <string>
#include <vector>

#include "transfer/pass.hpp"
#include "transfer/rules.hpp"
#include "transfer/types.hpp"

namespace transfer {

struct FareRequest {
    CardType card = CardType::Adult;
    // 乘車日期 "YYYY-MM-DD"，用於規則生效期間判斷。
    // 空字串表示不檢查生效期間（呼叫端應盡量傳入實際日期；CLI 傳入當日）。
    std::string travelDate;
    bool citizenCard = false; // 是否持該地區市民卡（requiresCitizenCard 規則的資格條件）
    std::vector<Leg> legs;
};

enum class LegStatus {
    FirstLeg,         // 首趟，無前趟可轉乘
    TransferDiscount, // 已套用轉乘規則
    OutsideWindow,    // 有已驗證規則，但超過轉乘時間窗
    Ineligible,       // 有已驗證規則，但資格不符（如未持市民卡）
    NoVerifiedRule,   // 無已驗證規則（unverified，不代表該地區沒有優惠）
    PassCovered,      // 定期票涵蓋，應付 0
};

struct LegResult {
    Leg leg;
    int discount = 0; // 含定期票涵蓋金額；discount + payable == baseFare
    int payable = 0;
    LegStatus status = LegStatus::FirstLeg;
    std::optional<std::string> ruleId; // 套用的規則 id（TransferDiscount 時有值）
    bool unverified = false;           // status == NoVerifiedRule
    std::string note;
};

struct FareResult {
    std::vector<LegResult> legs;
    int totalBase = 0;
    int totalDiscount = 0;
    int totalPayable = 0;
};

// 資料驅動規則引擎：逐趟找符合地區／運具方向／時間窗／生效期間／票種的規則，
// 多條符合取折扣最大者（同額取 id 較小者，結果確定），
// 折扣封頂於該趟票價，payable 永不為負。
class FareEngine {
public:
    explicit FareEngine(std::vector<TransferRule> rules = defaultRules());

    // pass 可為 nullptr。輸入不合法（負票價、負 gap、日期格式錯誤等）
    // 丟 std::invalid_argument。
    FareResult calculate(const FareRequest& request,
                         const PassPolicy* pass = nullptr) const;

    const std::vector<TransferRule>& rules() const { return rules_; }

private:
    std::vector<TransferRule> rules_;
};

} // namespace transfer
