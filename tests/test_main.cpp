// 自寫 assert harness：零第三方依賴，離線可建。
// 每個 CHECK 失敗印出行號並計數，最後以失敗數決定 exit code。

#include <iostream>
#include <stdexcept>
#include <string>

#include "transfer/engine.hpp"

namespace {

using namespace transfer;

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const char* expr, int line) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::cerr << "FAIL line " << line << ": " << expr << "\n";
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

FareResult calc(CardType card, std::vector<Leg> legs,
                const std::string& date = "2026-06-01",
                const PassPolicy* pass = nullptr, bool citizenCard = false) {
    FareRequest request;
    request.card = card;
    request.travelDate = date;
    request.citizenCard = citizenCard;
    request.legs = std::move(legs);
    return FareEngine{}.calculate(request, pass);
}

Leg leg(Region region, Mode mode, int fare, int gap = 0) {
    return Leg{region, mode, fare, gap};
}

void testTaipeiNewTaipeiMrtBus() {
    // 普通 8、學生 6、優待 4
    const auto adult = calc(CardType::Adult,
                            {leg(Region::TaipeiNewTaipei, Mode::MRT, 25),
                             leg(Region::TaipeiNewTaipei, Mode::Bus, 15, 10)});
    CHECK(adult.legs[1].discount == 8);
    CHECK(adult.legs[1].payable == 7);
    CHECK(adult.legs[1].ruleId.has_value());
    CHECK(adult.totalPayable == 32);

    const auto student = calc(CardType::Student,
                              {leg(Region::TaipeiNewTaipei, Mode::MRT, 25),
                               leg(Region::TaipeiNewTaipei, Mode::Bus, 15, 10)});
    CHECK(student.legs[1].discount == 6);

    const auto concession = calc(CardType::Concession,
                                 {leg(Region::TaipeiNewTaipei, Mode::MRT, 25),
                                  leg(Region::TaipeiNewTaipei, Mode::Bus, 15, 10)});
    CHECK(concession.legs[1].discount == 4);

    // 雙向：Bus -> MRT 同樣折 8
    const auto reverse = calc(CardType::Adult,
                              {leg(Region::TaipeiNewTaipei, Mode::Bus, 15),
                               leg(Region::TaipeiNewTaipei, Mode::MRT, 25, 10)});
    CHECK(reverse.legs[1].discount == 8);

    // 臺北 -> 新北分開標地區也涵蓋（雙北群組）
    const auto split = calc(CardType::Adult,
                            {leg(Region::Taipei, Mode::MRT, 25),
                             leg(Region::NewTaipei, Mode::Bus, 15, 10)});
    CHECK(split.legs[1].discount == 8);
}

void testWindowBoundary() {
    // 60 分鐘邊界內折、超過不折且狀態為 OutsideWindow
    const auto at60 = calc(CardType::Adult,
                           {leg(Region::TaipeiNewTaipei, Mode::MRT, 25),
                            leg(Region::TaipeiNewTaipei, Mode::Bus, 15, 60)});
    CHECK(at60.legs[1].discount == 8);

    const auto at61 = calc(CardType::Adult,
                           {leg(Region::TaipeiNewTaipei, Mode::MRT, 25),
                            leg(Region::TaipeiNewTaipei, Mode::Bus, 15, 61)});
    CHECK(at61.legs[1].discount == 0);
    CHECK(at61.legs[1].status == LegStatus::OutsideWindow);
    CHECK(!at61.legs[1].unverified);
}

void testMrtLrtAndYouBike() {
    const auto lrt = calc(CardType::Adult,
                          {leg(Region::TaipeiNewTaipei, Mode::MRT, 25),
                           leg(Region::TaipeiNewTaipei, Mode::LRT, 20, 10)});
    CHECK(lrt.legs[1].discount == 8);

    const auto lrtSenior = calc(CardType::Senior,
                                {leg(Region::TaipeiNewTaipei, Mode::LRT, 20),
                                 leg(Region::TaipeiNewTaipei, Mode::MRT, 25, 10)});
    CHECK(lrtSenior.legs[1].discount == 4);

    // YouBike 折 5（雙向）
    const auto bike = calc(CardType::Adult,
                           {leg(Region::TaipeiNewTaipei, Mode::Bus, 15),
                            leg(Region::TaipeiNewTaipei, Mode::YouBike, 10, 10)});
    CHECK(bike.legs[1].discount == 5);
    CHECK(bike.legs[1].payable == 5);

    const auto bikeFirst = calc(CardType::Adult,
                                {leg(Region::TaipeiNewTaipei, Mode::YouBike, 10),
                                 leg(Region::TaipeiNewTaipei, Mode::MRT, 25, 10)});
    CHECK(bikeFirst.legs[1].discount == 5);
}

void testTainan() {
    // TRA -> Bus 折 9，120 分鐘邊界
    const auto at120 = calc(CardType::Adult,
                            {leg(Region::Tainan, Mode::TRA, 30),
                             leg(Region::Tainan, Mode::Bus, 18, 120)});
    CHECK(at120.legs[1].discount == 9);
    CHECK(at120.legs[1].payable == 9);

    const auto at121 = calc(CardType::Adult,
                            {leg(Region::Tainan, Mode::TRA, 30),
                             leg(Region::Tainan, Mode::Bus, 18, 121)});
    CHECK(at121.legs[1].discount == 0);
    CHECK(at121.legs[1].status == LegStatus::OutsideWindow);

    // Bus -> TRA 單向不折
    const auto reverse = calc(CardType::Adult,
                              {leg(Region::Tainan, Mode::Bus, 18),
                               leg(Region::Tainan, Mode::TRA, 30, 10)});
    CHECK(reverse.legs[1].discount == 0);
    CHECK(reverse.legs[1].unverified);

    // Bus -> Bus 折 9
    const auto busBus = calc(CardType::Adult,
                             {leg(Region::Tainan, Mode::Bus, 18),
                              leg(Region::Tainan, Mode::Bus, 18, 10)});
    CHECK(busBus.legs[1].discount == 9);

    // 年度公告效期至 2026-12-31，之後不套用
    const auto expired = calc(CardType::Adult,
                              {leg(Region::Tainan, Mode::TRA, 30),
                               leg(Region::Tainan, Mode::Bus, 18, 10)},
                              "2027-01-01");
    CHECK(expired.legs[1].discount == 0);
    CHECK(expired.legs[1].unverified);
}

void testKaohsiung() {
    // YouBike -> MRT 折 5，反向不折
    const auto forward = calc(CardType::Adult,
                              {leg(Region::Kaohsiung, Mode::YouBike, 10),
                               leg(Region::Kaohsiung, Mode::MRT, 25, 10)});
    CHECK(forward.legs[1].discount == 5);

    const auto reverse = calc(CardType::Adult,
                              {leg(Region::Kaohsiung, Mode::MRT, 25),
                               leg(Region::Kaohsiung, Mode::YouBike, 10, 10)});
    CHECK(reverse.legs[1].discount == 0);
    CHECK(reverse.legs[1].unverified);

    // LRT <-> YouBike 雙向折 5
    const auto lrtBike = calc(CardType::Adult,
                              {leg(Region::Kaohsiung, Mode::LRT, 20),
                               leg(Region::Kaohsiung, Mode::YouBike, 10, 10)});
    CHECK(lrtBike.legs[1].discount == 5);
    const auto bikeLrt = calc(CardType::Adult,
                              {leg(Region::Kaohsiung, Mode::YouBike, 10),
                               leg(Region::Kaohsiung, Mode::LRT, 20, 10)});
    CHECK(bikeLrt.legs[1].discount == 5);

    // 市區公車 <-> YouBike 雙向折 5
    const auto busBike = calc(CardType::Adult,
                              {leg(Region::Kaohsiung, Mode::Bus, 15),
                               leg(Region::Kaohsiung, Mode::YouBike, 10, 10)});
    CHECK(busBike.legs[1].discount == 5);
    CHECK(busBike.legs[1].payable == 5);
    const auto bikeBus = calc(CardType::Student,
                              {leg(Region::Kaohsiung, Mode::YouBike, 10),
                               leg(Region::Kaohsiung, Mode::Bus, 15, 10)});
    CHECK(bikeBus.legs[1].discount == 5);
    CHECK(bikeBus.legs[1].payable == 10);
}

void testTaoyuanCitizenCard() {
    // 市民卡：公車 -> 機捷 普通 9／學生 7／敬老 5／兒童 5／優待 5
    const auto adult = calc(CardType::Adult,
                            {leg(Region::Taoyuan, Mode::Bus, 18),
                             leg(Region::Taoyuan, Mode::MRT, 50, 10)},
                            "2026-06-01", nullptr, true);
    CHECK(adult.legs[1].discount == 9);
    CHECK(adult.legs[1].payable == 41);
    CHECK(adult.legs[1].status == LegStatus::TransferDiscount);

    const auto student = calc(CardType::Student,
                              {leg(Region::Taoyuan, Mode::Bus, 18),
                               leg(Region::Taoyuan, Mode::MRT, 50, 10)},
                              "2026-06-01", nullptr, true);
    CHECK(student.legs[1].discount == 7);

    const auto senior = calc(CardType::Senior,
                             {leg(Region::Taoyuan, Mode::Bus, 18),
                              leg(Region::Taoyuan, Mode::MRT, 50, 10)},
                             "2026-06-01", nullptr, true);
    CHECK(senior.legs[1].discount == 5);

    const auto child = calc(CardType::Child,
                            {leg(Region::Taoyuan, Mode::Bus, 18),
                             leg(Region::Taoyuan, Mode::MRT, 50, 10)},
                            "2026-06-01", nullptr, true);
    CHECK(child.legs[1].discount == 5);

    const auto concession = calc(CardType::Concession,
                                 {leg(Region::Taoyuan, Mode::Bus, 18),
                                  leg(Region::Taoyuan, Mode::MRT, 50, 10)},
                                 "2026-06-01", nullptr, true);
    CHECK(concession.legs[1].discount == 5);

    // 非市民卡：不折，標記資格不符（非 unverified）
    const auto nonCitizen = calc(CardType::Adult,
                                 {leg(Region::Taoyuan, Mode::Bus, 18),
                                  leg(Region::Taoyuan, Mode::MRT, 50, 10)});
    CHECK(nonCitizen.legs[1].discount == 0);
    CHECK(nonCitizen.legs[1].payable == 50);
    CHECK(nonCitizen.legs[1].status == LegStatus::Ineligible);
    CHECK(!nonCitizen.legs[1].unverified);

    // 機捷 -> 公車反向不折（官方說明轉乘不啟動），即使持市民卡
    const auto reverse = calc(CardType::Adult,
                              {leg(Region::Taoyuan, Mode::MRT, 50),
                               leg(Region::Taoyuan, Mode::Bus, 18, 10)},
                              "2026-06-01", nullptr, true);
    CHECK(reverse.legs[1].discount == 0);
    CHECK(reverse.legs[1].unverified);

    // 超過 60 分鐘不折（市民卡）
    const auto late = calc(CardType::Adult,
                           {leg(Region::Taoyuan, Mode::Bus, 18),
                            leg(Region::Taoyuan, Mode::MRT, 50, 61)},
                           "2026-06-01", nullptr, true);
    CHECK(late.legs[1].discount == 0);
    CHECK(late.legs[1].status == LegStatus::OutsideWindow);

    // 60 分鐘邊界內折
    const auto at60 = calc(CardType::Adult,
                           {leg(Region::Taoyuan, Mode::Bus, 18),
                            leg(Region::Taoyuan, Mode::MRT, 50, 60)},
                           "2026-06-01", nullptr, true);
    CHECK(at60.legs[1].discount == 9);
}

void testCapAndUnverified() {
    // 折扣封頂：票價 5 元、規則折 8，應付 0 不為負
    const auto capped = calc(CardType::Adult,
                             {leg(Region::TaipeiNewTaipei, Mode::MRT, 25),
                              leg(Region::TaipeiNewTaipei, Mode::Bus, 5, 10)});
    CHECK(capped.legs[1].discount == 5);
    CHECK(capped.legs[1].payable == 0);

    // 無已驗證規則地區（台中）：折扣 0 且標記 unverified
    const auto unverified = calc(CardType::Adult,
                                 {leg(Region::Taichung, Mode::MRT, 25),
                                  leg(Region::Taichung, Mode::Bus, 15, 10)});
    CHECK(unverified.legs[1].discount == 0);
    CHECK(unverified.legs[1].payable == 15);
    CHECK(unverified.legs[1].unverified);
    CHECK(unverified.legs[1].status == LegStatus::NoVerifiedRule);
    CHECK(!unverified.legs[1].ruleId.has_value());
}

void testRegionalPass() {
    RegionalPass pass{"test-pass", "測試定期票", 1200, 30,
                      {Region::TaipeiNewTaipei}, {Mode::MRT, Mode::Bus}};
    const auto result = calc(CardType::Adult,
                             {leg(Region::TaipeiNewTaipei, Mode::MRT, 25),
                              leg(Region::TaipeiNewTaipei, Mode::Bus, 15, 10),
                              leg(Region::TaipeiNewTaipei, Mode::YouBike, 10, 10)},
                             "2026-06-01", &pass);
    CHECK(result.legs[0].status == LegStatus::PassCovered);
    CHECK(result.legs[0].payable == 0);
    CHECK(result.legs[1].status == LegStatus::PassCovered);
    CHECK(result.legs[1].payable == 0);
    // 未涵蓋的 YouBike 仍可吃前趟 Bus 的轉乘折 5
    CHECK(result.legs[2].discount == 5);
    CHECK(result.legs[2].payable == 5);
    CHECK(result.totalPayable == 5);
    CHECK(pass.price() == 1200);
    CHECK(pass.validDays() == 30);
}

void testInvalidInput() {
    bool threw = false;
    try {
        (void)calc(CardType::Adult, {leg(Region::Taipei, Mode::MRT, -1)});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        (void)calc(CardType::Adult,
                   {leg(Region::Taipei, Mode::MRT, 25),
                    leg(Region::Taipei, Mode::Bus, 15, -5)});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        (void)calc(CardType::Adult, {leg(Region::Taipei, Mode::MRT, 25)}, "2026/06/01");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

void testDemoAndFirstLeg() {
    // --demo 範例：25 + 7 + 5 = 37，優惠 13
    const auto demo = calc(CardType::Adult,
                           {leg(Region::TaipeiNewTaipei, Mode::MRT, 25),
                            leg(Region::TaipeiNewTaipei, Mode::Bus, 15, 10),
                            leg(Region::TaipeiNewTaipei, Mode::YouBike, 10, 10)});
    CHECK(demo.totalBase == 50);
    CHECK(demo.totalDiscount == 13);
    CHECK(demo.totalPayable == 37);
    CHECK(demo.legs[0].status == LegStatus::FirstLeg);

    // 0 趟與 1 趟
    const auto empty = calc(CardType::Adult, {});
    CHECK(empty.totalPayable == 0);
    const auto single = calc(CardType::Adult, {leg(Region::Tainan, Mode::Bus, 18)});
    CHECK(single.totalPayable == 18);
    CHECK(single.totalDiscount == 0);
}

void testMaxDiscountWins() {
    // 自訂規則：多條符合取折扣最大者
    TransferRule small;
    small.id = "a-small";
    small.region = Region::Taichung;
    small.fromMode = Mode::MRT;
    small.toMode = Mode::Bus;
    small.windowMinutes = 60;
    small.discounts = {{CardType::Adult, 3}};
    TransferRule big = small;
    big.id = "b-big";
    big.discounts = {{CardType::Adult, 7}};

    FareRequest request;
    request.card = CardType::Adult;
    request.travelDate = "2026-06-01";
    request.legs = {leg(Region::Taichung, Mode::MRT, 25),
                    leg(Region::Taichung, Mode::Bus, 15, 10)};
    const auto result = FareEngine{{small, big}}.calculate(request);
    CHECK(result.legs[1].discount == 7);
    CHECK(result.legs[1].ruleId.value_or("") == "b-big");
}

} // namespace

int main() {
    testTaipeiNewTaipeiMrtBus();
    testWindowBoundary();
    testMrtLrtAndYouBike();
    testTainan();
    testKaohsiung();
    testTaoyuanCitizenCard();
    testCapAndUnverified();
    testRegionalPass();
    testInvalidInput();
    testDemoAndFirstLeg();
    testMaxDiscountWins();

    std::cout << g_checks << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? 0 : 1;
}
