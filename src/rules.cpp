#include "transfer/rules.hpp"

namespace transfer {
namespace {

// 未區分票種的折扣：五種票種同額。
std::map<CardType, int> allCards(int amount) {
    return {{CardType::Adult, amount},
            {CardType::Student, amount},
            {CardType::Concession, amount},
            {CardType::Child, amount},
            {CardType::Senior, amount}};
}

} // namespace

std::vector<TransferRule> defaultRules() {
    std::vector<TransferRule> rules;

    // 1. 雙北 MRT <-> Bus，60 分鐘雙向，普通 8／學生 6／優待 4。
    //    兒童／敬老金額未在已驗證來源中列明，不推測（該票種標記 unverified）。
    rules.push_back(TransferRule{
        "taipei-newtaipei-mrt-bus",
        Region::TaipeiNewTaipei,
        Mode::MRT,
        Mode::Bus,
        true,
        60,
        {{CardType::Adult, 8}, {CardType::Student, 6}, {CardType::Concession, 4}},
        "",
        "",
        "https://www.gov.taipei/News_Content.aspx?n=EEC70A4186D4C828&sms=87415A8B9CE81B16&s=368ADCCC65AB0818",
        "雙北捷運與公車雙向轉乘優惠；另見北捷英文頁 https://english.metro.taipei/cp.aspx?n=BECC2E7AC426F659&s=98639C1CC8FAE752",
    });

    // 2. 雙北 MRT <-> LRT，60 分鐘雙向，普通／學生 8，優待／敬老／兒童 4。
    rules.push_back(TransferRule{
        "taipei-newtaipei-mrt-lrt",
        Region::TaipeiNewTaipei,
        Mode::MRT,
        Mode::LRT,
        true,
        60,
        {{CardType::Adult, 8},
         {CardType::Student, 8},
         {CardType::Concession, 4},
         {CardType::Senior, 4},
         {CardType::Child, 4}},
        "",
        "",
        "https://english.metro.taipei/cp.aspx?n=BECC2E7AC426F659&s=98639C1CC8FAE752",
        "雙北捷運與輕軌雙向轉乘優惠",
    });

    // 3. 雙北 MRT／Bus／LRT <-> YouBike，60 分鐘雙向折 5。
    for (const Mode mode : {Mode::MRT, Mode::Bus, Mode::LRT}) {
        TransferRule rule;
        rule.region = Region::TaipeiNewTaipei;
        rule.fromMode = mode;
        rule.toMode = Mode::YouBike;
        rule.bidirectional = true;
        rule.windowMinutes = 60;
        rule.discounts = allCards(5);
        rule.sourceUrl =
            "https://laws.gov.taipei/Law/LawSearch/LawPrint/FL088207?type=0&date=20180411";
        rule.note = "雙北大眾運輸與公共自行車雙向轉乘優惠";
        rule.id = std::string("taipei-newtaipei-") +
                  (mode == Mode::MRT ? "mrt" : mode == Mode::Bus ? "bus" : "lrt") +
                  "-youbike";
        rules.push_back(rule);
    }

    // 4. 台南 TRA -> Bus 單向、Bus -> Bus，120 分鐘折 9，年度公告至 2026-12-31。
    //    注意：Bus -> TRA 不折（單向）。
    rules.push_back(TransferRule{
        "tainan-tra-bus",
        Region::Tainan,
        Mode::TRA,
        Mode::Bus,
        false,
        120,
        allCards(9),
        "",
        "2026-12-31",
        "https://2384.tainan.gov.tw/newtnbusweb/priceInfo.html?Lang=zh",
        "台南台鐵轉市區公車單向優惠（年度公告，效期至 2026-12-31）",
    });
    rules.push_back(TransferRule{
        "tainan-bus-bus",
        Region::Tainan,
        Mode::Bus,
        Mode::Bus,
        false,
        120,
        allCards(9),
        "",
        "2026-12-31",
        "https://2384.tainan.gov.tw/newtnbusweb/priceInfo.html?Lang=zh",
        "台南市區公車轉乘優惠（年度公告，效期至 2026-12-31）",
    });

    // 5. 高雄 YouBike -> MRT 單向折 5（高捷普卡頁面僅述此方向，反向不折）；
    //    LRT <-> YouBike 雙向折 5。皆 60 分鐘。
    rules.push_back(TransferRule{
        "kaohsiung-youbike-mrt",
        Region::Kaohsiung,
        Mode::YouBike,
        Mode::MRT,
        false,
        60,
        allCards(5),
        "",
        "",
        "https://www.krtc.com.tw/Ticket/ticket_more?id=215a6712bfd64bd5af798c0630152ac5",
        "高雄公共自行車轉捷運單向優惠（依高捷普卡頁面僅述此方向）",
    });
    rules.push_back(TransferRule{
        "kaohsiung-lrt-youbike",
        Region::Kaohsiung,
        Mode::LRT,
        Mode::YouBike,
        true,
        60,
        allCards(5),
        "",
        "",
        "https://www.krtc.com.tw/Ticket/KLRT_ticket_more?id=17d6c6052e1c44829fee85176138f725",
        "高雄輕軌與公共自行車雙向轉乘優惠",
    });

    return rules;
}

} // namespace transfer
