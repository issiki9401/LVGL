# NTTUAI.mp4 LVGL 影音播放批次程式

本資料夾整合了 `NTTUAI.mp4`（1036×720、H.264 + AAC 48kHz）、LVGL FFmpeg 影片播放器與音訊同步批次腳本，採 **WSL2 + WSLg** 顯示畫面、搭配 **Windows `ffplay`** 播放聲音（依教材《LVGL播放mp4 有影音》架構實作，無需開啟 XLaunch）。

---

## 1. 檔案清單

| 檔案 | 說明 |
| --- | --- |
| `NTTUAI.mp4` | 作業指定影片檔（1036×720，約 3 分 06 秒，含影像與音訊軌） |
| `lv_example_nttuai_av.h` / `.c` | LVGL `lv_ffmpeg_player` 封裝模組（支援播畢回呼與錯誤提示） |
| `nttuai_av_main.c` | 1036×720 視窗進入點（支援 `--with-audio`、`--audio-delay`、`--loop`） |
| `run_nttuai_av.sh` | 主要批次程式（支援 Git Bash 與 WSL Bash，含音軌驗證、延遲同步與自動清理） |
| `run_nttuai_av.bat` | Windows 雙擊／CMD 啟動包裝檔（自動呼叫 Git Bash 執行 `run_nttuai_av.sh`） |

---

## 2. 執行方式

### 方式一：Git Bash 執行批次程式（對應教材作法）

```bash
cd /c/Users/1/Documents/Github/LVGL
bash project/nttuai_av/run_nttuai_av.sh
```

若覺得影音略微不同步，可直接調整 `AUDIO_START_DELAY`（預設 `0.5` 秒）：
- **聲音比畫面早**：調大數字（例如 `0.8`、`1.0`）
- **聲音比畫面晚**：調小數字（例如 `0.2`、`0.0`）

```bash
AUDIO_START_DELAY=0.8 bash project/nttuai_av/run_nttuai_av.sh
```

### 方式二：Windows 雙擊執行

直接雙擊 `project/nttuai_av/run_nttuai_av.bat`，會自動定位 Git Bash 並啟動播放。

### 方式三：VS Code 一鍵偵錯啟動

1. 切換到 VS Code 左側 **Run and Debug（執行與偵錯）**。
2. 下拉選單選擇 **`WSL: nttuai_av (播放 NTTUAI.mp4 影音)`**（已設為第一筆）。
3. 按 **F5** 即可自動編譯並同步播放畫面與聲音；關閉視窗或按下 Stop 時會自動清理 `ffplay.exe` 背景音訊。

> [!NOTE]
> `nttuai_av` 預設不開啟內建音訊，避免與 `run_nttuai_av.sh` 的 `ffplay` 重複播音；VS Code 偵錯設定已自動帶入 `--with-audio` 參數。
