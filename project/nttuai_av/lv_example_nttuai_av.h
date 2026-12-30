/**
 * @file lv_example_nttuai_av.h
 * @brief NTTUAI.mp4 LVGL FFmpeg 播放器標頭檔
 */

#ifndef LV_EXAMPLE_NTTUAI_AV_H
#define LV_EXAMPLE_NTTUAI_AV_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/**
 * @brief 影片播放完畢時的回呼函式型別
 */
typedef void (*nttuai_av_finished_cb_t)(void * user_data);

/**
 * @brief 建立並啟動 NTTUAI.mp4 LVGL FFmpeg 播放器
 * @param video_path MP4 影片路徑（相對於專案根目錄或絕對路徑，可含 A: 前綴）
 * @param auto_restart 是否循環播放（false 代表播完一次後觸發 on_finished）
 * @param on_finished 影片播放完畢時的回呼函式（可為 NULL）
 * @param user_data 傳遞給 on_finished 的使用者資料指標
 * @return true 成功建立並開始播放；false 檔案不存在或解碼失敗
 */
bool lv_example_nttuai_av(const char * video_path,
                          bool auto_restart,
                          nttuai_av_finished_cb_t on_finished,
                          void * user_data);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_EXAMPLE_NTTUAI_AV_H*/
