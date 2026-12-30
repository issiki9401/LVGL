# NTTUAI.mp4 LVGL 影音播放批次程式

本資料夾整合了 `NTTUAI.mp4`（1036×720、H.264 + AAC 48kHz）、LVGL FFmpeg 影片播放器，以及**兩組互相獨立**的影音同步批次程式：**本機 WSL2（WSLg）專用版**與**遠端 Linux（SSH + XLaunch）專用版**。

---

## 1. 檔案清單

| 檔案 | 說明 |
| --- | --- |
| `NTTUAI.mp4` | 作業指定影片檔（1036×720，約 3 分 06 秒，含影像與音訊軌） |
| `lv_example_nttuai_av.h` / `.c` | LVGL `lv_ffmpeg_player` 封裝模組（支援播畢回呼與錯誤提示） |
| `nttuai_av_main.c` | 1036×720 視窗進入點（支援 `--with-audio`、`--audio-delay`、`--loop`） |
| `run_nttuai_av_wsl.sh` | **本機 WSL2 + WSLg 專用**批次程式（支援 Git Bash 與 WSL Bash） |
| `run_nttuai_av_wsl.bat` | `run_nttuai_av_wsl.sh` 的 Windows 雙擊啟動包裝檔 |
| `run_nttuai_av_remote.sh` | **遠端 Linux（SSH + XLaunch）專用**批次程式（完全對齊教材架構，可直接繳交） |
| `run_nttuai_av_remote.bat` | `run_nttuai_av_remote.sh` 的 Windows 雙擊啟動包裝檔（雙擊會提示輸入遠端主機） |

---

## 2. 執行方式

### 方式一：本機 WSL2 + WSLg 播放

- **Git Bash**：
  ```bash
  cd /c/Users/1/Documents/Github/LVGL
  bash project/nttuai_av/run_nttuai_av_wsl.sh
  ```
  調整影音同步延遲（預設 `0.5` 秒；聲音太早調大、太晚調小）：
  ```bash
  AUDIO_START_DELAY=0.8 bash project/nttuai_av/run_nttuai_av_wsl.sh
  ```
- **Windows 雙擊**：直接雙擊 `project/nttuai_av/run_nttuai_av_wsl.bat`。

### 方式二：遠端 Linux 執行＋本機 XLaunch（VcXsrv）輸出畫面

對應教材《LVGL播放mp4 有影音》第 3 頁的 SSH X11 Forwarding 架構（**作業繳交請直接上傳 `run_nttuai_av_remote.sh`**）：

1. 先開啟 Windows 本機 **XLaunch（VcXsrv）**：Display number 設為 `0`，並勾選 **Disable access control**。
2. 啟動方式（擇一）：
   - **Git Bash**：
     ```bash
     cd /c/Users/1/Documents/Github/LVGL
     bash project/nttuai_av/run_nttuai_av_remote.sh --ssh <使用者>@<遠端主機>
     ```
     （亦可填 `~/.ssh/config` 主機別名，例如 `--ssh myhost`。）
   - **Windows 雙擊**：直接雙擊 `project/nttuai_av/run_nttuai_av_remote.bat`，依提示輸入遠端 SSH 主機。

常用選項與對應環境變數：

| 選項 | 環境變數 | 說明 |
| --- | --- | --- |
| `--ssh <user@host>` | `SSH_TARGET` | 遠端 SSH 目標 |
| `--ssh-port <port>` | `SSH_PORT` | 指定 SSH 連接埠 |
| `--display <addr>` | `DISPLAY` | X11 顯示位址（預設 `localhost:0.0`） |
| `--remote-dir <dir>` | `REMOTE_DIR` | 遠端專案資料夾名稱（預設 `LVGL`） |
| `--remote-bin <path>` | `REMOTE_LVGL_BIN` | 遠端 LVGL 執行檔（預設依序嘗試 `./bin/nttuai_av`、`./bin/main`） |
| `--remote-video <path>` | `REMOTE_VIDEO_PATH` | 傳給遠端 `./bin/nttuai_av` 的影片路徑參數（選填） |
| `--delay <秒>` | `AUDIO_START_DELAY` | 聲音啟動延遲（預設 `1.5` 秒） |
| `--keep-shell` | `SSH_KEEP_SHELL=1` | 遠端播放器結束後保留登入 shell（對應教材 `exec $SHELL -l`） |
| `--dry-run` | — | 僅驗證影片與音軌並印出將執行的命令，不實際播放 |

### 方式三：VS Code 一鍵偵錯啟動（本機 WSL2）

1. 在 VS Code 開啟 `C:\Users\1\Documents\Github\LVGL` 資料夾。
2. 切換到左側 **Run and Debug（執行與偵錯）**。
3. 下拉選單選擇 **`WSL: nttuai_av (播放 NTTUAI.mp4 影音)`**（已設為第一筆）。
4. 按 **F5** 即可自動編譯並同步播放畫面與聲音；關閉視窗或按下 Stop 時會自動清理 `ffplay.exe` 背景音訊。

> [!NOTE]
> `nttuai_av` 預設不開啟內建音訊，避免與批次腳本的 `ffplay` 重複播音；VS Code 偵錯設定已自動帶入 `--with-audio` 參數。
