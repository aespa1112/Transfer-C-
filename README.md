# Transfer-C- — 全台交通工具轉乘票價計算

C++20 專案：輸入一串行程（地區、運具、原票價、距前趟分鐘數）與票種，
依資料驅動的轉乘優惠規則逐趟計算折扣與應付金額，並預留 TPASS 擴充介面。

舊版（台北 MRT／Ubike／BUS 寫死折扣）保留在 `legacy/`，已知缺陷
（搭乘次數少算 1、MRT-BUS 折扣寫死舊的 7 元、無時間窗、無地區／票種、
金額可扣成負數）已在本版修正。

## 建置與執行

需求：CMake 3.16+、支援 C++20 的編譯器。core 零第三方依賴，離線可建。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/transfer-calc --demo   # 雙北範例
./build/transfer-calc          # 互動模式
./build/transfer-calc --help
```

Windows（MSVC）：`cmake -S . -B build` 後以 Visual Studio 或
`cmake --build build --config Release` 建置，執行檔在 `build/Release/`。

### 範例（`--demo`）

雙北普通卡：捷運 25 元 → 公車 15 元（間隔 10 分鐘，轉乘折 8，應付 7）
→ 公共自行車 10 元（間隔 10 分鐘，轉乘折 5，應付 5）。
總原價 50 元、總優惠 13 元、總應付 **37 元**。

互動模式依序選地區、票種、趟數，再逐趟選運具／原票價／距前趟分鐘數，
最後印每趟明細（原價、折扣、應付、套用規則或標記）與總計。
輸入錯誤會提示重輸；EOF 安全結束。

## 架構

- `include/transfer/` + `src/`：`transfer_core` 靜態函式庫（純 C++20）。
  - `types.hpp`：`Mode`（捷運、輕軌、市區公車、公路／國道客運、台鐵、
    高鐵、公共自行車、渡輪、纜車）、`Region`（全台 22 縣市＋雙北跨區群組）、
    `CardType`（普通、學生、優待／社福、兒童、敬老）、`Leg`（一趟行程）。
  - `rules.hpp` / `rules.cpp`：`TransferRule` 資料結構與已驗證種子規則
    `defaultRules()`。折扣金額只放在規則資料，計算邏輯不寫死數字。
  - `engine.hpp` / `engine.cpp`：`FareEngine` 逐趟找符合地區／運具方向／
    時間窗／生效期間／票種的規則，多條符合取折扣最大者；折扣封頂於該趟
    票價（應付不為負）；規則可帶資格條件（`requiresCitizenCard`，如桃園市民卡），資格不符標記
    `Ineligible`；無已驗證規則時折扣 0 並標記 `unverified`
    （不代表該地區沒有優惠）；有規則但超過時間窗標記 `OutsideWindow`。
    負票價、負間隔、日期格式錯誤丟 `std::invalid_argument`。
  - `pass.hpp` / `pass.cpp`：TPASS 擴充介面（見下）。
- `src/main.cpp`：繁中 CLI（互動／`--demo`／`--help`）。
- `tests/test_main.cpp`：自寫 assert harness，`ctest` 執行，不用 FetchContent。
- `legacy/`：舊版 `main.cpp`／`T.h`／`T.cpp`（歷史保留，不參與建置）。

## 已驗證規則

金額單位：新台幣。時間窗含邊界（間隔 ≤ 時間窗適用）。

| 規則 id | 地區 | 方向 | 時間窗 | 折扣 | 生效期間 | 來源 |
|---|---|---|---|---|---|---|
| `taipei-newtaipei-mrt-bus` | 雙北 | 捷運 ↔ 公車（雙向） | 60 分 | 普通 8／學生 6／優待 4 | — | [臺北市政府](https://www.gov.taipei/News_Content.aspx?n=EEC70A4186D4C828&sms=87415A8B9CE81B16&s=368ADCCC65AB0818)、[北捷](https://english.metro.taipei/cp.aspx?n=BECC2E7AC426F659&s=98639C1CC8FAE752) |
| `taipei-newtaipei-mrt-lrt` | 雙北 | 捷運 ↔ 輕軌（雙向） | 60 分 | 普通／學生 8；優待／敬老／兒童 4 | — | [北捷](https://english.metro.taipei/cp.aspx?n=BECC2E7AC426F659&s=98639C1CC8FAE752) |
| `taipei-newtaipei-mrt-youbike`、`-bus-youbike`、`-lrt-youbike` | 雙北 | 捷運／公車／輕軌 ↔ 公共自行車（雙向） | 60 分 | 5（不分票種） | — | [臺北市法規](https://laws.gov.taipei/Law/LawSearch/LawPrint/FL088207?type=0&date=20180411) |
| `tainan-tra-bus` | 臺南 | 台鐵 → 公車（單向，公車 → 台鐵不折） | 120 分 | 9（不分票種） | 至 2026-12-31（年度公告） | [臺南市公車](https://2384.tainan.gov.tw/newtnbusweb/priceInfo.html?Lang=zh) |
| `tainan-bus-bus` | 臺南 | 公車 → 公車 | 120 分 | 9（不分票種） | 至 2026-12-31（年度公告） | [臺南市公車](https://2384.tainan.gov.tw/newtnbusweb/priceInfo.html?Lang=zh) |
| `kaohsiung-youbike-mrt` | 高雄 | 公共自行車 → 捷運（單向，依高捷普卡頁面僅述此方向） | 60 分 | 5（不分票種） | — | [高雄捷運](https://www.krtc.com.tw/Ticket/ticket_more?id=215a6712bfd64bd5af798c0630152ac5) |
| `kaohsiung-lrt-youbike` | 高雄 | 輕軌 ↔ 公共自行車（雙向） | 60 分 | 5（不分票種） | — | [高雄捷運輕軌](https://www.krtc.com.tw/Ticket/KLRT_ticket_more?id=17d6c6052e1c44829fee85176138f725) |
| `taoyuan-bus-mrt-citizen` | 桃園 | 市區公車 → 機場捷運（單向，機捷 → 公車不折） | 60 分 | 普通 9／學生 7／兒童 5／敬老 5／優待（愛心）5，**僅限桃園市民卡** | — | [桃園捷運](https://www.tymetro.com.tw/tymetro-new/tw/_images/document/ticketson03/tab05/03.pdf)、[桃園市政府](https://typass.tycg.gov.tw/frequently-question/index?forWhat=transit) |
| `kaohsiung-bus-youbike` | 高雄 | 市區公車 ↔ 公共自行車（雙向） | 60 分 | 5（不分票種） | 2025-06-01 起 | [高雄市公車電子票證使用說明](https://kbus.com.tw/upload/ckeditor/files/%E9%9B%BB%E5%AD%90%E7%A5%A8%E8%AD%89%E6%9A%A8%E8%A1%8C%E5%8B%95%E6%94%AF%E4%BB%98%E4%BD%BF%E7%94%A8%E8%AA%AA%E6%98%8E0601%E8%B5%B7.pdf) |

桃園規則限市民卡：`FareRequest.citizenCard` 為資格條件，CLI 在地區選桃園時
會詢問是否持市民卡。未持市民卡時不套用，明細標記 `Ineligible`（資格不符），
與「無已驗證規則」區分。反向機捷 → 公車官方說明轉乘不啟動（公車端套基本
里程半價，屬票價政策），因此只做單向。

註：雙北捷運 ↔ 公車的兒童／敬老金額未在已驗證來源中列明，該票種不套用
此規則並標記 `unverified`，不自行推測。

### 查證紀錄（確認無常態固定折扣，不建規則）

以下組合已查證官方來源，結論是無常態轉乘折扣、或非固定金額，
因此不建規則（不用假設金額硬湊）：

- 高雄捷運 ↔ 公車：現行轉乘優惠僅限公共自行車相關
  （[一卡通優惠頁](https://www.i-pass.com.tw/Preferential/Detail/GMZTMNQWERQDL64mh9Ji)
  與高雄公車電子票證使用說明皆無捷運 ↔ 公車折扣）。
- 臺中捷運 ↔ 公車：無常態電子票證轉乘折扣；優惠是市民雙十公車
  （票價政策、非轉乘）與 TPASS 定期票。
- 宜花東台鐵 → 客運／公車：基本里程或一段票免費，金額依地區票價而定、
  非固定折扣，且多為連假期間措施
  （[公路局](https://www.thb.gov.tw/News_Content_Table.aspx?n=7839&sms=13275&s=312721)：
  國道客運／台鐵／高鐵 10 小時內轉乘在地客運享一段票或基本里程免費，
  連假期間）。現行固定折扣模型無法誠實表達，待擴充「基本里程免費型」規則。
- 雙北幹線／快速／跳蛙公車 ↔ 一般公車折 8／6／4：需路線層級指定
  （幹線路線清單），現行運具層級模型無法區分，待 `Leg` 增加路線屬性後
  再擴充；不建公車 → 公車全域規則。

### 待驗證清單（金額未驗證，不編造規則）

以下組合目前無已驗證規則，計算時折扣 0 並標記 `unverified`，
待取得官方來源後再加入 `defaultRules()`：

- 基隆、新竹（市／縣）、苗栗、彰化、南投、雲林、嘉義（市／縣）、屏東、
  宜蘭、花蓮、臺東、澎湖、金門、連江的轉乘優惠（未查到常態轉乘折扣
  官方來源；嘉義市區公車電子票證免費至 2026-12-31 是票價政策、非轉乘）
- 台鐵／高鐵／公路客運／渡輪／纜車與其他運具的轉乘優惠
  （臺南台鐵 → 公車、桃園公車 → 機捷除外；宜花東見上方查證紀錄）

## TPASS 擴充介面

- `PassPolicy`：定期票抽象介面（id、名稱、價格、效期天數、`covers(Leg)`）。
- `RegionalPass`：通用區域定期票實作（涵蓋地區與運具集合）。
  被涵蓋的趟次應付 0、不套轉乘折扣，明細標記「定期票涵蓋」；
  `FareEngine::calculate(request, pass)` 接受可選的定期票。
  本版不內建任何 TPASS 方案資料（票價／涵蓋範圍待官方驗證後填入）。
- `RebatePolicy`：TPASS 2.0 常客回饋介面 stub。回饋屬月結回饋、
  不是單趟折扣，因此與單趟引擎分開；回饋級距待官方資料驗證後
  再提供實作，本版不寫死未驗證數字。

## 已知限制

- 原票價由使用者輸入，尚未接 TDX 票價查詢；起訖站自動查價不在本版範圍。
- 未驗證縣市／組合不折扣並標記 `unverified`（見待驗證清單）。
- TPASS 2.0 月結回饋未實作（僅介面）；TPASS 區域定期票無內建方案資料。
- 轉乘判斷只看相鄰兩趟與間隔分鐘數，不處理站點距離、進出站紀錄、
  同站轉乘限制等細部條件。
- 乘車日期由呼叫端傳入（CLI 傳當日）；未傳日期時不檢查規則生效期間。

## 未來擴充路線

1. 接 TDX（運輸資料流通服務）票價／路線查詢，自動帶入原票價。
2. 填入已驗證的 TPASS 區域定期票方案資料（以 `RegionalPass` 實例呈現），
   CLI 增加選購／套用定期票流程與損益比較。
3. 官方級距驗證後實作 TPASS 2.0 `RebatePolicy` 月結回饋估算。
4. 逐縣市驗證待驗證清單的轉乘優惠並加入種子規則（含來源與生效期間）。
