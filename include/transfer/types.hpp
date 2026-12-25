#pragma once

#include <string>

namespace transfer {

// 全台運具。新增運具時在此加列舉值，並在 types.cpp 補名稱。
enum class Mode {
    MRT,         // 捷運
    LRT,         // 輕軌
    Bus,         // 市區公車
    HighwayBus,  // 公路／國道客運
    TRA,         // 台鐵
    THSR,        // 高鐵
    YouBike,     // 公共自行車
    Ferry,       // 渡輪
    Gondola,     // 纜車
};

// 全台 22 縣市，外加跨區群組（轉乘優惠常以生活圈為單位公告）。
enum class Region {
    Taipei,          // 臺北市
    NewTaipei,       // 新北市
    Keelung,         // 基隆市
    Taoyuan,         // 桃園市
    HsinchuCity,     // 新竹市
    HsinchuCounty,   // 新竹縣
    Miaoli,          // 苗栗縣
    Taichung,        // 臺中市
    Changhua,        // 彰化縣
    Nantou,          // 南投縣
    Yunlin,          // 雲林縣
    ChiayiCity,      // 嘉義市
    ChiayiCounty,    // 嘉義縣
    Tainan,          // 臺南市
    Kaohsiung,       // 高雄市
    Pingtung,        // 屏東縣
    Yilan,           // 宜蘭縣
    Hualien,         // 花蓮縣
    Taitung,         // 臺東縣
    Penghu,          // 澎湖縣
    Kinmen,          // 金門縣
    Lienchiang,      // 連江縣
    TaipeiNewTaipei, // 雙北（跨區群組）
};

enum class CardType {
    Adult,      // 普通
    Student,    // 學生
    Concession, // 優待／社福
    Child,      // 兒童
    Senior,     // 敬老
};

// 一趟行程。baseFare 為使用者輸入的原票價（整數新台幣），
// gapMinutes 為距前一趟下車的分鐘數（第一趟忽略其值，但仍不得為負）。
struct Leg {
    Region region;
    Mode mode;
    int baseFare;
    int gapMinutes = 0;
};

std::string modeName(Mode mode);
std::string regionName(Region region);
std::string cardTypeName(CardType card);

// 規則地區是否涵蓋該趟地區（雙北群組涵蓋臺北／新北／雙北）。
bool regionMatches(Region ruleRegion, Region legRegion);

} // namespace transfer
