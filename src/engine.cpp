#include "transfer/engine.hpp"

#include <algorithm>
#include <stdexcept>

namespace transfer {
namespace {

bool isValidDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (date[i] < '0' || date[i] > '9') {
            return false;
        }
    }
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    return month >= 1 && month <= 12 && day >= 1 && day <= 31;
}

void requireValidDate(const std::string& date, const char* field) {
    if (!date.empty() && !isValidDate(date)) {
        throw std::invalid_argument(std::string(field) + " 日期格式須為 YYYY-MM-DD：" + date);
    }
}

bool directionMatches(const TransferRule& rule, Mode from, Mode to) {
    if (rule.fromMode == from && rule.toMode == to) {
        return true;
    }
    return rule.bidirectional && rule.fromMode == to && rule.toMode == from;
}

bool inEffectivePeriod(const TransferRule& rule, const std::string& travelDate) {
    if (travelDate.empty()) {
        return true; // 未提供日期時不檢查生效期間（見 FareRequest 說明）
    }
    if (!rule.effectiveFrom.empty() && travelDate < rule.effectiveFrom) {
        return false;
    }
    if (!rule.effectiveTo.empty() && travelDate > rule.effectiveTo) {
        return false;
    }
    return true;
}

} // namespace

FareEngine::FareEngine(std::vector<TransferRule> rules) : rules_(std::move(rules)) {
    for (const TransferRule& rule : rules_) {
        if (rule.windowMinutes < 0) {
            throw std::invalid_argument("規則 " + rule.id + " 的時間窗不得為負");
        }
        for (const auto& [card, amount] : rule.discounts) {
            (void)card;
            if (amount < 0) {
                throw std::invalid_argument("規則 " + rule.id + " 的折扣不得為負");
            }
        }
        requireValidDate(rule.effectiveFrom, "effectiveFrom");
        requireValidDate(rule.effectiveTo, "effectiveTo");
    }
}

FareResult FareEngine::calculate(const FareRequest& request, const PassPolicy* pass) const {
    requireValidDate(request.travelDate, "travelDate");
    for (const Leg& leg : request.legs) {
        if (leg.baseFare < 0) {
            throw std::invalid_argument("原票價不得為負");
        }
        if (leg.gapMinutes < 0) {
            throw std::invalid_argument("距前趟分鐘數不得為負");
        }
    }

    FareResult result;
    for (std::size_t i = 0; i < request.legs.size(); ++i) {
        const Leg& leg = request.legs[i];
        LegResult legResult;
        legResult.leg = leg;

        if (pass != nullptr && pass->covers(leg)) {
            legResult.status = LegStatus::PassCovered;
            legResult.discount = leg.baseFare;
            legResult.payable = 0;
            legResult.note = "定期票涵蓋（" + pass->name() + "）";
        } else if (i == 0) {
            legResult.status = LegStatus::FirstLeg;
            legResult.discount = 0;
            legResult.payable = leg.baseFare;
            legResult.note = "首趟，無轉乘";
        } else {
            const Leg& prev = request.legs[i - 1];
            const TransferRule* best = nullptr;
            int bestDiscount = 0;
            bool anyRuleOutsideWindow = false;
            bool anyRuleIneligible = false;

            for (const TransferRule& rule : rules_) {
                if (!regionMatches(rule.region, prev.region) ||
                    !regionMatches(rule.region, leg.region)) {
                    continue;
                }
                if (!directionMatches(rule, prev.mode, leg.mode)) {
                    continue;
                }
                if (!inEffectivePeriod(rule, request.travelDate)) {
                    continue;
                }
                const auto it = rule.discounts.find(request.card);
                if (it == rule.discounts.end()) {
                    continue; // 該票種金額未驗證，不套用
                }
                if (leg.gapMinutes > rule.windowMinutes) {
                    anyRuleOutsideWindow = true;
                    continue;
                }
                if (rule.requiresCitizenCard && !request.citizenCard) {
                    anyRuleIneligible = true; // 有規則但資格不符（如未持市民卡）
                    continue;
                }
                if (best == nullptr || it->second > bestDiscount ||
                    (it->second == bestDiscount && rule.id < best->id)) {
                    best = &rule;
                    bestDiscount = it->second;
                }
            }

            if (best != nullptr) {
                legResult.status = LegStatus::TransferDiscount;
                legResult.ruleId = best->id;
                legResult.discount = std::min(bestDiscount, leg.baseFare); // 封頂，不為負
                legResult.payable = leg.baseFare - legResult.discount;
                legResult.note = best->note;
            } else if (anyRuleIneligible) {
                legResult.status = LegStatus::Ineligible;
                legResult.discount = 0;
                legResult.payable = leg.baseFare;
                legResult.note = "有轉乘優惠規則，但資格不符（如未持市民卡），無折扣";
            } else if (anyRuleOutsideWindow) {
                legResult.status = LegStatus::OutsideWindow;
                legResult.discount = 0;
                legResult.payable = leg.baseFare;
                legResult.note = "超過轉乘時間窗，無折扣";
            } else {
                legResult.status = LegStatus::NoVerifiedRule;
                legResult.unverified = true;
                legResult.discount = 0;
                legResult.payable = leg.baseFare;
                legResult.note = "無已驗證規則（不代表該地區沒有優惠）";
            }
        }

        result.totalBase += leg.baseFare;
        result.totalDiscount += legResult.discount;
        result.totalPayable += legResult.payable;
        result.legs.push_back(std::move(legResult));
    }
    return result;
}

} // namespace transfer
