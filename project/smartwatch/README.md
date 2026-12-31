# LVGL 智慧手錶專案（Smartwatch Demo）

以 **Redmi Watch 2 Lite（320×360 圓角方形）** 為規格參考，結合 LVGL 官網 Smartwatch Demo 風格打造的完整多頁面智慧手錶模擬器。

---

## 1. 功能特色

- **雙錶盤即時切換**：數位運動風（大時間＋步數弧＋心率＋熱量）⇄ 經典指針風（`lv_scale` 刻度與時/分/秒指針＋內嵌日期窗）。
- **繁體中文 / English 雙語即時切換**：於控制中心點擊「介面語言」即可立即切換全頁面文字與字型（透過 FreeType 載入 Noto Sans/Serif CJK 字型，英文自動使用 Montserrat）。
- **雙主題配色切換**：AMOLED 黑（Obsidian）⇄ 午夜藍（Midnight）。
- **完整 7 大互動頁面（十字＋橫向 Tileview 滑動導覽）**：
  - 向上滑動：**控制中心**（藍牙、勿擾、抬腕亮屏、全白手電筒、亮度遮罩滑桿、語言/錶盤/主題切換）
  - 向下滑動：**通知中心**（可捲動卡片清單、單則刪除、模擬新通知、全部清除、同步主錶盤未讀紅點）
  - 向左滑動：**音樂控制**（漸層專輯卡、上下首、播放/暫停、進度條、音量滑桿）
  - 向右滑動依序：**健康與運動**（三環進度＋即時心率動態折線圖）→ **天氣預報**（多城市切換、幾何天氣圖示、4 日預報）→ **碼表與計時器**（50ms 碼表＋計圈紀錄、倒數環＋1m/3m/5m 快選）

---

## 2. 頁面配置圖

```text
                [ 控制中心 / 設定 ]
                        ▲
  [ 音樂控制 ] ◀ [ 主錶盤 (數位/指針) ] ▶ [ 健康運動 ] ▶ [ 天氣預報 ] ▶ [ 碼表/計時 ]
                        ▼
                   [ 通知中心 ]
```

底部 5 顆頁點指示器可直接點擊跳轉橫向頁面；鍵盤支援方向鍵切頁、`ESC` / `Home` 鍵返回主錶盤（或關閉手電筒）。

---

## 3. 編譯與執行方式

### 方式一：VS Code 一鍵啟動（WSL2）
1. 在 VS Code 開啟 `C:\Users\1\Documents\Github\LVGL`。
2. 切換到左側 **Run and Debug**，選擇 **`WSL: smartwatch (智慧手錶 320x360)`**。
3. 按下 **F5** 即可自動編譯並啟動。

### 方式二：WSL 終端機手動編譯與執行
```bash
cmake -S /mnt/c/Users/1/Documents/Github/LVGL -B "$HOME/lvgl-build"
cmake --build "$HOME/lvgl-build" --target smartwatch -j$(nproc)
cd /mnt/c/Users/1/Documents/Github/LVGL
./bin/smartwatch
```

### 命令列測試參數
```bash
./bin/smartwatch --page=health --lang=en --theme=midnight
./bin/smartwatch --page=watchface --face=analog --screenshot=analog.bmp
```

支援參數：
- `--page=watchface|control|health|weather|music|stopwatch|notifications`
- `--lang=zh|en`
- `--face=digital|analog`
- `--theme=amoled|midnight`
- `--screenshot=<檔案路徑.bmp>`

---

## 4. 檔案結構

| 檔案 | 說明 |
| --- | --- |
| `smartwatch.h` | 公開介面宣告 |
| `smartwatch_internal.h` | 內部共用狀態、色票、字型與頁面介面 |
| `smartwatch_app.c` | 主控制器（Tileview、頁點列、亮度/手電筒遮罩、FreeType 載入） |
| `smartwatch_main.c` | 320×360 SDL2 進入點與命令列參數處理 |
| `sw_page_watchface.c` | 主錶盤（數位／指針雙樣式） |
| `sw_page_control.c` | 控制中心與設定（含雙語切換） |
| `sw_page_health.c` | 健康與運動（三環＋心率波形圖） |
| `sw_page_weather.c` | 天氣預報（多城市＋幾何天氣圖示） |
| `sw_page_music.c` | 音樂控制 |
| `sw_page_stopwatch.c` | 碼表與倒數計時器 |
| `sw_page_notifications.c` | 通知中心 |
