#include "transfer/pass.hpp"

#include <stdexcept>
#include <utility>

namespace transfer {

RegionalPass::RegionalPass(std::string id, std::string name, int price, int validDays,
                           std::set<Region> regions, std::set<Mode> modes)
    : id_(std::move(id)), name_(std::move(name)), price_(price),
      validDays_(validDays), regions_(std::move(regions)), modes_(std::move(modes)) {
    if (price_ < 0) {
        throw std::invalid_argument("定期票價格不得為負");
    }
    if (validDays_ <= 0) {
        throw std::invalid_argument("定期票效期天數必須為正");
    }
}

bool RegionalPass::covers(const Leg& leg) const {
    if (modes_.count(leg.mode) == 0) {
        return false;
    }
    for (const Region region : regions_) {
        if (regionMatches(region, leg.region)) {
            return true;
        }
    }
    return false;
}

} // namespace transfer
