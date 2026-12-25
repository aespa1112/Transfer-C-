#pragma once

#include <set>
#include <string>

#include "transfer/types.hpp"

namespace transfer {

// 定期票（TPASS 區域定期票等）抽象介面。
// 本批只做介面與通用 RegionalPass，不編造任何 TPASS 票價／涵蓋範圍資料；
// 實際 TPASS 方案資料待官方來源驗證後以 RegionalPass 實例填入。
class PassPolicy {
public:
    virtual ~PassPolicy() = default;
    virtual std::string id() const = 0;
    virtual std::string name() const = 0;
    virtual int price() const = 0;     // 票價（新台幣）
    virtual int validDays() const = 0; // 效期天數
    virtual bool covers(const Leg& leg) const = 0;
};

// 通用區域定期票：涵蓋地區與運具集合內的趟次應付 0，且不套轉乘折扣。
class RegionalPass final : public PassPolicy {
public:
    RegionalPass(std::string id, std::string name, int price, int validDays,
                 std::set<Region> regions, std::set<Mode> modes);

    std::string id() const override { return id_; }
    std::string name() const override { return name_; }
    int price() const override { return price_; }
    int validDays() const override { return validDays_; }
    bool covers(const Leg& leg) const override;

private:
    std::string id_;
    std::string name_;
    int price_;
    int validDays_;
    std::set<Region> regions_;
    std::set<Mode> modes_;
};

// TPASS 2.0 常客回饋介面 stub：回饋是月結回饋、不是單趟折扣，
// 因此與單趟 FareEngine 分開。回饋級距待官方資料驗證後再提供實作，
// 本批不寫死任何未驗證數字，也沒有具體實作類別。
class RebatePolicy {
public:
    virtual ~RebatePolicy() = default;
    virtual std::string id() const = 0;
    virtual std::string name() const = 0;
    // 依當月累計應付金額與趟數估算月結回饋（新台幣）。
    virtual int estimateMonthlyRebate(int monthlyPayable, int tripCount) const = 0;
};

} // namespace transfer
