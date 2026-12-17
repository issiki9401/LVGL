# LVGL FFmpeg 影音播放與 RTP/VLC 串流整合

本資料夾整理並實作了兩份課程簡報的內容：
1. **《LVGL播放mp3 by VLC, ffmpeg》**：透過 Linux `ffmpeg` 將 MP3 或 MP4 音訊以 RTP 串流傳送到 Windows VLC 播放。
2. **《LVGL播放mp4》**：啟用 LVGL FFmpeg 解碼與播放器，完成顯示圖片、播放 `birds.mp4` 與播放 `ai-robot.mp4`（含同步音訊串流）。

> [!IMPORTANT]
> 所有 LVGL 程式執行時的工作目錄**必須在 `~/LVGL`**（不可在 `~/LVGL/build`），否則 `A:lvgl/...` 等相對路徑會找不到檔案。

---

## 1. Windows 端前置步驟（接收端）

1. 安裝 VLC（例如 `vlc-3.0.21-win32.exe`）。
2. 設定防火牆（若連線被擋可暫時關閉防火牆／防毒軟體，或在 Windows 防火牆新增 **Inbound Rule 允許 UDP Port 1234**）。
3. 在 Windows `cmd` 開啟 VLC 監聽 RTP/UDP 串流：
   ```cmd
   "C:\Program Files (x86)\VideoLAN\VLC\VLC.exe" udp://@:1234 --sout-all --loop
   ```
   *(若想降低聲音延遲，可加上 `--network-caching=100`。)*

---

## 2. 上傳 `02.mp3` 與 `ai-robot.mp4`

在 Windows 使用 **Git Bash** 上傳檔案到伺服器（`220??` 請換成自己的 SSH Port）：

- **上傳 `02.mp3`**（供第二份簡報第 3 頁使用）：
  ```bash
  scp -P220?? 02.mp3 sshuser@es2.nttu.edu.tw:LVGL/
  ```
  *(也可放在 `~/LVGL/project/ffmpeg/02.mp3`)*

- **上傳 `ai-robot.mp4`**（供第一份簡報練習 3 與第二份簡報第 4 頁使用）：
  ```bash
  scp -P220?? ai-robot.mp4 sshuser@es2.nttu.edu.tw:LVGL/project/ffmpeg/
  ```
  *(也可放在 `~/LVGL/lvgl/examples/libs/ffmpeg/ai-robot.mp4`，程式會依序自動尋找。)*

---

## 3. 第二份簡報：FFmpeg RTP 音訊串流

預設目標 IP 為 `10.1.78.27`、Port 為 `1234`，可透過 `--ip` / `--port` 參數或環境變數 `RTP_TARGET_IP` / `RTP_TARGET_PORT` 更換。

### 串流 MP3 檔案（第 3 頁）
```bash
cd ~/LVGL
./project/ffmpeg/stream_mp3.sh
# 更換目標 IP 或加上循環播放：
./project/ffmpeg/stream_mp3.sh --loop --ip <你的Windows_IP>
# 或指定其他檔案：
./project/ffmpeg/stream_mp3.sh 02.mp3 <你的Windows_IP> 1234
```

### 抽取 MP4 純音訊串流（第 4 頁，`-vn`）
```bash
cd ~/LVGL
./project/ffmpeg/stream_mp4_audio.sh
# 循環播放並指定 IP：
./project/ffmpeg/stream_mp4_audio.sh --loop --ip <你的Windows_IP>
```

也可在 VS Code 透過 **Terminal → Run Task** 執行 `Stream MP3 Audio (RTP -> VLC)` 或 `Stream MP4 Audio (RTP -> VLC)`。

---

## 4. 第一份簡報與影音整合實作

已於 `lv_conf.h` 開啟 `LV_USE_FFMPEG 1` 與 `LV_FFMPEG_PLAYER_USE_LV_FS 1`，並於 `CMakeLists.txt` 加入 `/usr/include/freetype2` 與 `LV_USE_FFMPEG=ON`，建立三個獨立執行檔：

| 目標名稱 | 對應簡報 | 視窗大小 | 功能說明 |
| --- | --- | --- | --- |
| `ffmpeg_img` | 練習 1（第 10–11 頁） | `320x480` | 顯示 `lvgl/examples/libs/ffmpeg/ffmpeg.png` |
| `ffmpeg_birds` | 練習 2（第 12–13 頁） | `320x480` | 循環播放 `lvgl/examples/libs/ffmpeg/birds.mp4` |
| `ffmpeg_ai_robot` | 練習 3（第 14–17 頁）+ 簡報二第 4 頁 | `640x480` | 畫面播放 `ai-robot.mp4`，並同步於背景啟動 `ffmpeg -vn` 將音訊以 RTP 串流到 Windows VLC |

### 終端機執行方式
```bash
cd ~/LVGL
./bin/ffmpeg_img
./bin/ffmpeg_birds
./bin/ffmpeg_ai_robot
```

`ffmpeg_ai_robot` 支援額外參數：
```bash
./bin/ffmpeg_ai_robot --ip <你的Windows_IP> --port 1234
./bin/ffmpeg_ai_robot --no-audio   # 只播畫面、不啟動 RTP 音訊串流
```
或用環境變數：`RTP_TARGET_IP=<你的Windows_IP> ./bin/ffmpeg_ai_robot`。

### VS Code Debug 執行方式
在左側 **Run and Debug** 選單選擇以下任一組態並按下啟動（已設定 `"cwd": "${workspaceFolder}"`）：
- `Debug FFmpeg Image (練習1: ffmpeg.png)`
- `Debug FFmpeg Birds (練習2: birds.mp4)`
- `Debug FFmpeg AI Robot (練習3: ai-robot.mp4 + RTP音訊)`
