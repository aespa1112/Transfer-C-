#include "transfer/types.hpp"

namespace transfer {

std::string modeName(Mode mode) {
    switch (mode) {
    case Mode::MRT: return "捷運";
    case Mode::LRT: return "輕軌";
    case Mode::Bus: return "市區公車";
    case Mode::HighwayBus: return "公路/國道客運";
    case Mode::TRA: return "台鐵";
    case Mode::THSR: return "高鐵";
    case Mode::YouBike: return "公共自行車";
    case Mode::Ferry: return "渡輪";
    case Mode::Gondola: return "纜車";
    }
    return "未知運具";
}

std::string regionName(Region region) {
    switch (region) {
    case Region::Taipei: return "臺北市";
    case Region::NewTaipei: return "新北市";
    case Region::Keelung: return "基隆市";
    case Region::Taoyuan: return "桃園市";
    case Region::HsinchuCity: return "新竹市";
    case Region::HsinchuCounty: return "新竹縣";
    case Region::Miaoli: return "苗栗縣";
    case Region::Taichung: return "臺中市";
    case Region::Changhua: return "彰化縣";
    case Region::Nantou: return "南投縣";
    case Region::Yunlin: return "雲林縣";
    case Region::ChiayiCity: return "嘉義市";
    case Region::ChiayiCounty: return "嘉義縣";
    case Region::Tainan: return "臺南市";
    case Region::Kaohsiung: return "高雄市";
    case Region::Pingtung: return "屏東縣";
    case Region::Yilan: return "宜蘭縣";
    case Region::Hualien: return "花蓮縣";
    case Region::Taitung: return "臺東縣";
    case Region::Penghu: return "澎湖縣";
    case Region::Kinmen: return "金門縣";
    case Region::Lienchiang: return "連江縣";
    case Region::TaipeiNewTaipei: return "雙北";
    }
    return "未知地區";
}

std::string cardTypeName(CardType card) {
    switch (card) {
    case CardType::Adult: return "普通";
    case CardType::Student: return "學生";
    case CardType::Concession: return "優待/社福";
    case CardType::Child: return "兒童";
    case CardType::Senior: return "敬老";
    }
    return "未知票種";
}

bool regionMatches(Region ruleRegion, Region legRegion) {
    if (ruleRegion == legRegion) {
        return true;
    }
    if (ruleRegion == Region::TaipeiNewTaipei) {
        return legRegion == Region::Taipei || legRegion == Region::NewTaipei;
    }
    return false;
}

} // namespace transfer
