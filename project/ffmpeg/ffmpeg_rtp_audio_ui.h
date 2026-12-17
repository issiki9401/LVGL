/**
 * @file ffmpeg_rtp_audio_ui.h
 * @brief 共用 FFmpeg RTP 音訊串流 LVGL 控制介面標頭檔
 */

#ifndef FFMPEG_RTP_AUDIO_UI_H
#define FFMPEG_RTP_AUDIO_UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    const char * title;
    const char * const * default_candidates;
    size_t candidate_count;
    bool strip_video;
} ffmpeg_rtp_audio_app_cfg_t;

/**
 * @brief 啟動 LVGL 視窗並在背景執行 FFmpeg RTP 音訊串流至 Windows VLC
 * @param argc 命令列參數個數
 * @param argv 命令列參數陣列
 * @param cfg  應用程式設定（標題、預設檔案候選清單、是否加上 -vn）
 * @return 結束碼（0 為正常）
 */
int ffmpeg_rtp_audio_run(int argc, char ** argv, const ffmpeg_rtp_audio_app_cfg_t * cfg);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*FFMPEG_RTP_AUDIO_UI_H*/
