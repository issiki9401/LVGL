/**
 * @file lv_example_ffmpeg_ai_robot.c
 * @brief 第一份簡報練習 3：使用 LVGL FFmpeg 播放器播放 ai-robot.mp4
 */

#include "lv_example_ffmpeg_ai_robot.h"
#include <stdio.h>
#include <unistd.h>
#include "lvgl/lvgl.h"

#if LV_USE_FFMPEG

#if LV_FFMPEG_PLAYER_USE_LV_FS
    #define PATH_PREFIX "A:"
#else
    #define PATH_PREFIX ""
#endif

bool lv_example_ffmpeg_ai_robot(const char * video_path)
{
    if(video_path == NULL || access(video_path, R_OK) != 0) {
        fprintf(stderr,
                "[ffmpeg_ai_robot] 找不到影片檔案: %s\n"
                "請將影片上傳至以下任一路徑（工作目錄須為 ~/LVGL）：\n"
                "  1. project/ffmpeg/TSMC.mp4\n"
                "  2. project/ffmpeg/ai-robot.mp4\n"
                "  3. lvgl/examples/libs/ffmpeg/ai-robot.mp4\n",
                video_path != NULL ? video_path : "(null)");

        lv_obj_t * label = lv_label_create(lv_screen_active());
        lv_obj_set_width(label, 580);
        lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_text(
            label,
            "MP4 video not found!\n\n"
            "Please upload TSMC.mp4 or ai-robot.mp4 to one of:\n"
            "  - project/ffmpeg/TSMC.mp4\n"
            "  - project/ffmpeg/ai-robot.mp4\n"
            "  - lvgl/examples/libs/ffmpeg/ai-robot.mp4\n\n"
            "(Run from ~/LVGL working directory)");
        lv_obj_center(label);
        return false;
    }

    char lv_src[512];
#if LV_FFMPEG_PLAYER_USE_LV_FS
    if(video_path[0] == 'A' && video_path[1] == ':') {
        snprintf(lv_src, sizeof(lv_src), "%s", video_path);
    }
    else {
        snprintf(lv_src, sizeof(lv_src), "%s%s", PATH_PREFIX, video_path);
    }
#else
    snprintf(lv_src, sizeof(lv_src), "%s", video_path);
#endif

    lv_obj_t * player = lv_ffmpeg_player_create(lv_screen_active());
    lv_ffmpeg_player_set_src(player, lv_src);
    lv_ffmpeg_player_set_auto_restart(player, true);
    lv_ffmpeg_player_set_cmd(player, LV_FFMPEG_PLAYER_CMD_START);
    lv_obj_center(player);
    return true;
}

#else

bool lv_example_ffmpeg_ai_robot(const char * video_path)
{
    (void)video_path;
    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "FFmpeg is not enabled in lv_conf.h");
    lv_obj_center(label);
    return false;
}

#endif
