/**
 * @file lv_example_ffmpeg_tsmc.c
 * @brief 第一份簡報練習 3：使用 LVGL FFmpeg 播放器播放 TSMC.mp4
 */

#include "lv_example_ffmpeg_tsmc.h"
#include <stdio.h>
#include <unistd.h>
#include "lvgl/lvgl.h"

#if LV_USE_FFMPEG

#if LV_FFMPEG_PLAYER_USE_LV_FS
    #define PATH_PREFIX "A:"
#else
    #define PATH_PREFIX ""
#endif

static void show_error_label(const char * msg)
{
    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_obj_set_width(label, 580);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(label, msg);
    lv_obj_center(label);
}

bool lv_example_ffmpeg_tsmc(const char * video_path)
{
    /* 若傳入已包含 LVGL 磁碟代號 A:，先去掉前綴再檢查實體檔案是否可讀 */
    const char * fs_path = video_path;
    if(video_path != NULL && video_path[0] == 'A' && video_path[1] == ':') {
        fs_path = video_path + 2;
    }

    if(fs_path == NULL || fs_path[0] == '\0' || access(fs_path, R_OK) != 0) {
        fprintf(stderr,
                "[ffmpeg_tsmc] 找不到影片檔案: %s\n"
                "請確認影片位於 project/ffmpeg/TSMC.mp4（工作目錄須為 ~/LVGL）\n",
                video_path != NULL ? video_path : "(null)");

        show_error_label(
            "MP4 video not found!\n\n"
            "Please place TSMC.mp4 at:\n"
            "  - project/ffmpeg/TSMC.mp4\n\n"
            "(Run from ~/LVGL working directory)");
        return false;
    }

    char lv_src[512];
#if LV_FFMPEG_PLAYER_USE_LV_FS
    snprintf(lv_src, sizeof(lv_src), "%s%s", PATH_PREFIX, fs_path);
#else
    snprintf(lv_src, sizeof(lv_src), "%s", fs_path);
#endif

    lv_obj_t * player = lv_ffmpeg_player_create(lv_screen_active());
    lv_result_t res = lv_ffmpeg_player_set_src(player, lv_src);
    if(res != LV_RESULT_OK) {
        lv_obj_delete(player);
        fprintf(stderr, "[ffmpeg_tsmc] 無法開啟或解碼影片: %s\n", lv_src);
        show_error_label(
            "Failed to open or decode MP4 video!\n\n"
            "Please verify the file format and FFmpeg codec support.");
        return false;
    }

    lv_ffmpeg_player_set_auto_restart(player, true);
    lv_ffmpeg_player_set_cmd(player, LV_FFMPEG_PLAYER_CMD_START);
    lv_obj_center(player);
    return true;
}

#else

bool lv_example_ffmpeg_tsmc(const char * video_path)
{
    (void)video_path;
    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "FFmpeg is not enabled in lv_conf.h");
    lv_obj_center(label);
    return false;
}

#endif
