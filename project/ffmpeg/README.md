# LVGL FFmpeg 圖片與影片播放整合

本資料夾保留了 LVGL FFmpeg 圖片顯示與影片播放的 3 個實作項目，並已整合進 VS Code **Run and Debug** 清單。

> [!IMPORTANT]
> 所有 LVGL 程式執行時的工作目錄**必須在 `~/LVGL`**（不可在 `~/LVGL/build`），否則相對路徑會找不到檔案。

---

## 1. 偵錯清單（VS Code Run and Debug）

| 偵錯清單項目 | 執行檔 | 視窗大小 | 使用檔案 | 說明 |
| --- | --- | --- | --- | --- |
| `Debug FFmpeg Image (顯示 ffmpeg.png)` | `bin/ffmpeg_img` | `320x480` | `lvgl/examples/libs/ffmpeg/ffmpeg.png` | 呼叫 `lv_example_ffmpeg_1()` 顯示圖片 |
| `Debug FFmpeg Birds (播放 birds.mp4)` | `bin/ffmpeg_birds` | `320x480` | `lvgl/examples/libs/ffmpeg/birds.mp4` | 呼叫 `lv_example_ffmpeg_2()` 循環播放影片 |
| `Debug FFmpeg TSMC (播放 TSMC.mp4)` | `bin/ffmpeg_tsmc` | `640x480` | `project/ffmpeg/TSMC.mp4` | 640×480 視窗循環播放 `TSMC.mp4` 影片 |

---

## 2. 終端機執行方式

```bash
cd ~/LVGL

./bin/ffmpeg_img
./bin/ffmpeg_birds
./bin/ffmpeg_tsmc
```
