# LVGL FFmpeg 影音播放與 RTP/VLC 串流整合

本資料夾整理並實作了兩份課程簡報的 5 個測試與實作項目，並已全部加入 VS Code **Run and Debug** 清單。

> [!IMPORTANT]
> 所有 LVGL 程式執行時的工作目錄**必須在 `~/LVGL`**（不可在 `~/LVGL/build`），否則相對路徑會找不到檔案。

---

## 1. Windows 本地前置步驟（接收端，必須在 Windows 執行）

在啟動需要聲音的項目（`Debug 1`、`Debug 2`、`Debug 5`）前，請先在 **Windows 本地端** 完成：

1. 安裝 VLC（例如 `vlc-3.0.21-win32.exe`）。
2. 在 Windows 防火牆新增 **Inbound Rule 允許 UDP Port 1234**（或暫時關閉防火牆／防毒軟體）。
3. 在 Windows `cmd` 查詢本機 IP（`ipconfig`），並執行以下指令啟動 VLC 監聽：
   ```cmd
   "C:\Program Files (x86)\VideoLAN\VLC\VLC.exe" udp://@:1234 --sout-all --loop
   ```
   *(若想降低聲音延遲，可加上 `--network-caching=100`。)*

---

## 2. 偵錯清單（VS Code Run and Debug）

所有 5 個項目都已加入 `.vscode/launch.json`，`Debug 1`、`Debug 2`、`Debug 5` 啟動時會提示確認 Windows 接收 IP（預設 `10.1.78.27`，直接按 Enter 即可）：

| 偵錯清單項目 | 執行檔 | 視窗大小 | 使用檔案 | 說明 |
| --- | --- | --- | --- | --- |
| `Debug 1: FFmpeg 串流 02.mp3 -> VLC (簡報二 測試1)` | `bin/ffmpeg_stream_mp3` | `480x260` | `project/ffmpeg/02.mp3` | 開啟控制介面並自動將 `02.mp3` 透過 RTP 串流到 Windows VLC（含 Restart / Stop 按鈕） |
| `Debug 2: FFmpeg 串流 TSMC.mp4 純音訊 -> VLC (簡報二 測試2)` | `bin/ffmpeg_stream_mp4_audio` | `480x260` | `project/ffmpeg/TSMC.mp4` | 開啟控制介面並自動抽取 `TSMC.mp4` 純音訊（`-vn`）透過 RTP 串流到 Windows VLC |
| `Debug 3: FFmpeg 顯示 ffmpeg.png (簡報一 練習1)` | `bin/ffmpeg_img` | `320x480` | `lvgl/examples/libs/ffmpeg/ffmpeg.png` | 呼叫 `lv_example_ffmpeg_1()` 顯示圖片 |
| `Debug 4: FFmpeg 播放 birds.mp4 (簡報一 練習2)` | `bin/ffmpeg_birds` | `320x480` | `lvgl/examples/libs/ffmpeg/birds.mp4` | 呼叫 `lv_example_ffmpeg_2()` 循環播放影片 |
| `Debug 5: FFmpeg 播放 TSMC.mp4 + RTP音訊 (簡報一 練習3 整合版)` | `bin/ffmpeg_ai_robot` | `640x480` | `project/ffmpeg/TSMC.mp4` | 640×480 視窗循環播放 `TSMC.mp4` 畫面，並同步於背景以 `-vn` 串流聲音到 Windows VLC |

---

## 3. 終端機執行方式

```bash
cd ~/LVGL

# 簡報二 測試 1（純 CLI 腳本或 LVGL 控制介面）
./project/ffmpeg/stream_mp3.sh --ip <你的Windows_IP>
./bin/ffmpeg_stream_mp3 --ip <你的Windows_IP>

# 簡報二 測試 2（純 CLI 腳本或 LVGL 控制介面）
./project/ffmpeg/stream_mp4_audio.sh --ip <你的Windows_IP>
./bin/ffmpeg_stream_mp4_audio --ip <你的Windows_IP>

# 簡報一 練習 1~3
./bin/ffmpeg_img
./bin/ffmpeg_birds
./bin/ffmpeg_ai_robot --ip <你的Windows_IP>
./bin/ffmpeg_ai_robot --no-audio   # 只播畫面、不串流音訊
```
