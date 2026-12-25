#include <array>
#include <ctime>
#include <iostream>
#include <limits>
#include <optional>
#include <string>

#include "transfer/engine.hpp"

namespace {

using transfer::CardType;
using transfer::FareEngine;
using transfer::FareRequest;
using transfer::FareResult;
using transfer::Leg;
using transfer::LegStatus;
using transfer::Mode;
using transfer::Region;

const std::array<Region, 23> kRegions = {
    Region::TaipeiNewTaipei, Region::Taipei,       Region::NewTaipei,
    Region::Keelung,         Region::Taoyuan,      Region::HsinchuCity,
    Region::HsinchuCounty,   Region::Miaoli,       Region::Taichung,
    Region::Changhua,        Region::Nantou,       Region::Yunlin,
    Region::ChiayiCity,      Region::ChiayiCounty, Region::Tainan,
    Region::Kaohsiung,       Region::Pingtung,     Region::Yilan,
    Region::Hualien,         Region::Taitung,      Region::Penghu,
    Region::Kinmen,          Region::Lienchiang,
};

const std::array<Mode, 9> kModes = {
    Mode::MRT, Mode::LRT, Mode::Bus, Mode::HighwayBus, Mode::TRA,
    Mode::THSR, Mode::YouBike, Mode::Ferry, Mode::Gondola,
};

const std::array<CardType, 5> kCards = {
    CardType::Adult, CardType::Student, CardType::Concession,
    CardType::Child, CardType::Senior,
};

std::string today() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[16];
    if (std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local) == 0) {
        return "";
    }
    return buffer;
}

// 讀一個整數；EOF 回傳 nullopt（呼叫端安全結束），輸入錯誤提示重輸。
std::optional<int> readInt(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::cout << prompt << std::flush;
        int value = 0;
        if (std::cin >> value) {
            if (value >= minValue && value <= maxValue) {
                return value;
            }
            std::cout << "請輸入 " << minValue << " 到 " << maxValue << " 之間的整數。\n";
            continue;
        }
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "輸入格式錯誤，請重新輸入整數。\n";
    }
}

void printResult(const FareResult& result) {
    std::cout << "\n=== 明細 ===\n";
    for (std::size_t i = 0; i < result.legs.size(); ++i) {
        const auto& leg = result.legs[i];
        std::cout << "第 " << (i + 1) << " 趟 " << transfer::regionName(leg.leg.region)
                  << " " << transfer::modeName(leg.leg.mode) << "：原價 " << leg.leg.baseFare
                  << " 元，折扣 " << leg.discount << " 元，應付 " << leg.payable << " 元";
        switch (leg.status) {
        case LegStatus::TransferDiscount:
            std::cout << "（規則 " << leg.ruleId.value_or("") << "）";
            break;
        case LegStatus::PassCovered:
            std::cout << "（定期票涵蓋）";
            break;
        case LegStatus::NoVerifiedRule:
            std::cout << "（無已驗證規則，不代表該地區沒有優惠）";
            break;
        case LegStatus::OutsideWindow:
            std::cout << "（超過轉乘時間窗）";
            break;
        case LegStatus::Ineligible:
            std::cout << "（有轉乘規則，但資格不符，如未持市民卡）";
            break;
        case LegStatus::FirstLeg:
            std::cout << "（首趟）";
            break;
        }
        std::cout << "\n";
    }
    std::cout << "總原價 " << result.totalBase << " 元，總優惠 " << result.totalDiscount
              << " 元，總應付 " << result.totalPayable << " 元\n";
}

int runDemo() {
    FareRequest request;
    request.card = CardType::Adult;
    request.travelDate = today();
    request.legs = {
        Leg{Region::TaipeiNewTaipei, Mode::MRT, 25, 0},
        Leg{Region::TaipeiNewTaipei, Mode::Bus, 15, 10},
        Leg{Region::TaipeiNewTaipei, Mode::YouBike, 10, 10},
    };
    std::cout << "範例：雙北普通卡 捷運 25 元 -> 公車 15 元（間隔 10 分鐘）"
                 " -> 公共自行車 10 元（間隔 10 分鐘）\n";
    printResult(FareEngine{}.calculate(request));
    return 0;
}

int runInteractive() {
    std::cout << "全台交通工具轉乘票價計算（原票價由使用者輸入；"
                 "無已驗證規則的組合不折扣並會標記）\n";

    std::cout << "請選擇地區：\n";
    for (std::size_t i = 0; i < kRegions.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << transfer::regionName(kRegions[i]) << "\n";
    }
    const auto regionIndex = readInt("地區編號：", 1, static_cast<int>(kRegions.size()));
    if (!regionIndex) {
        std::cout << "\n輸入結束，程式結束。\n";
        return 0;
    }
    const Region region = kRegions[static_cast<std::size_t>(*regionIndex - 1)];

    std::cout << "請選擇票種：\n";
    for (std::size_t i = 0; i < kCards.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << transfer::cardTypeName(kCards[i]) << "\n";
    }
    const auto cardIndex = readInt("票種編號：", 1, static_cast<int>(kCards.size()));
    if (!cardIndex) {
        std::cout << "\n輸入結束，程式結束。\n";
        return 0;
    }

    bool citizenCard = false;
    if (region == Region::Taoyuan) {
        const auto citizen = readInt("是否持桃園市民卡？（1=是，0=否）：", 0, 1);
        if (!citizen) {
            std::cout << "\n輸入結束，程式結束。\n";
            return 0;
        }
        citizenCard = *citizen == 1;
    }

    const auto tripCount = readInt("請輸入搭乘趟數（0-100）：", 0, 100);
    if (!tripCount) {
        std::cout << "\n輸入結束，程式結束。\n";
        return 0;
    }
    if (*tripCount == 0) {
        std::cout << "搭乘 0 趟，總應付 0 元。\n";
        return 0;
    }

    FareRequest request;
    request.card = kCards[static_cast<std::size_t>(*cardIndex - 1)];
    request.travelDate = today();
    request.citizenCard = citizenCard;

    for (int i = 0; i < *tripCount; ++i) {
        std::cout << "第 " << (i + 1) << " 趟，請選擇運具：\n";
        for (std::size_t m = 0; m < kModes.size(); ++m) {
            std::cout << "  " << (m + 1) << ". " << transfer::modeName(kModes[m]) << "\n";
        }
        const auto modeIndex = readInt("運具編號：", 1, static_cast<int>(kModes.size()));
        if (!modeIndex) {
            std::cout << "\n輸入結束，程式結束。\n";
            return 0;
        }
        const auto fare = readInt("請輸入原票價（元，0 以上）：", 0, 100000);
        if (!fare) {
            std::cout << "\n輸入結束，程式結束。\n";
            return 0;
        }
        int gap = 0;
        if (i > 0) {
            const auto gapInput =
                readInt("距前一趟下車分鐘數（0 以上）：", 0, 100000);
            if (!gapInput) {
                std::cout << "\n輸入結束，程式結束。\n";
                return 0;
            }
            gap = *gapInput;
        }
        request.legs.push_back(Leg{region,
                                   kModes[static_cast<std::size_t>(*modeIndex - 1)],
                                   *fare, gap});
    }

    printResult(FareEngine{}.calculate(request));
    return 0;
}

void printHelp() {
    std::cout << "用法：transfer-calc [--help | --demo]\n"
                 "  （無參數）  互動式輸入地區、票種與各趟行程，計算轉乘後票價\n"
                 "  --demo      跑一組雙北範例（捷運 25 -> 公車 15 -> 公共自行車 10，"
                 "普通卡，總應付 37 元、優惠 13 元）\n"
                 "  --help      顯示本說明\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 1) {
        return runInteractive();
    }
    if (argc == 2) {
        const std::string arg = argv[1];
        if (arg == "--help" || arg == "-h") {
            printHelp();
            return 0;
        }
        if (arg == "--demo") {
            return runDemo();
        }
    }
    std::cerr << "未知參數。\n";
    printHelp();
    return 2;
}
