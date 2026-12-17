/**
 * @file lv_example_ffmpeg_ai_robot.h
 * @brief 第一份簡報練習 3：播放 ai-robot.mp4 影片範例標頭檔
 */

#ifndef LV_EXAMPLE_FFMPEG_AI_ROBOT_H
#define LV_EXAMPLE_FFMPEG_AI_ROBOT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/**
 * @brief 在目前畫面中央建立並啟動 ai-robot.mp4 FFmpeg 播放器
 * @param video_path MP4 影片檔案路徑（相對於 ~/LVGL 或絕對路徑）
 * @return true 檔案存在且成功建立播放器；false 檔案不存在（畫面顯示提示文字）
 */
bool lv_example_ffmpeg_ai_robot(const char * video_path);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_EXAMPLE_FFMPEG_AI_ROBOT_H*/
