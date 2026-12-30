/**
 * @file lv_example_nttuai_av.c
 * @brief 使用 LVGL FFmpeg 播放器播放 NTTUAI.mp4 影片
 */

#include "lv_example_nttuai_av.h"
#include <stdio.h>
#include <unistd.h>
#include "lvgl/lvgl.h"

#if LV_USE_FFMPEG

#if LV_FFMPEG_PLAYER_USE_LV_FS
    #define PATH_PREFIX "A:"
#else
    #define PATH_PREFIX ""
#endif

typedef struct {
    nttuai_av_finished_cb_t cb;
    void * user_data;
} finished_cb_ctx_t;

static finished_cb_ctx_t g_finished_ctx;

static void set_black_background(void)
{
    lv_obj_t * scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
}

static void show_error_label(const char * msg)
{
    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_obj_set_width(label, 960);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_label_set_text(label, msg);
    lv_obj_center(label);
}

static void player_ready_event_cb(lv_event_t * e)
{
    finished_cb_ctx_t * ctx = (finished_cb_ctx_t *)lv_event_get_user_data(e);
    if(ctx != NULL && ctx->cb != NULL) {
        ctx->cb(ctx->user_data);
    }
}

bool lv_example_nttuai_av(const char * video_path,
                          bool auto_restart,
                          nttuai_av_finished_cb_t on_finished,
                          void * user_data)
{
    set_black_background();

    /* 若傳入已包含 LVGL 磁碟代號 A:，先去掉前綴再檢查實體檔案是否可讀 */
    const char * fs_path = video_path;
    if(video_path != NULL && video_path[0] == 'A' && video_path[1] == ':') {
        fs_path = video_path + 2;
    }

    if(fs_path == NULL || fs_path[0] == '\0' || access(fs_path, R_OK) != 0) {
        fprintf(stderr,
                "[nttuai_av] 找不到影片檔案: %s\n"
                "請確認影片位於 project/nttuai_av/NTTUAI.mp4（工作目錄須為專案根目錄）\n",
                video_path != NULL ? video_path : "(null)");

        show_error_label(
            "MP4 video not found!\n\n"
            "Please place NTTUAI.mp4 at:\n"
            "  - project/nttuai_av/NTTUAI.mp4\n\n"
            "(Run from LVGL repository root directory)");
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
        fprintf(stderr, "[nttuai_av] 無法開啟或解碼影片: %s\n", lv_src);
        show_error_label(
            "Failed to open or decode MP4 video!\n\n"
            "Please verify the file format and FFmpeg codec support.");
        return false;
    }

    /* 註冊影片播畢回呼（auto_restart 為 false 時會收到 LV_EVENT_READY） */
    if(on_finished != NULL) {
        g_finished_ctx.cb = on_finished;
        g_finished_ctx.user_data = user_data;
        lv_obj_add_event_cb(player, player_ready_event_cb, LV_EVENT_READY, &g_finished_ctx);
    }

    lv_ffmpeg_player_set_auto_restart(player, auto_restart);
    lv_ffmpeg_player_set_cmd(player, LV_FFMPEG_PLAYER_CMD_START);
    lv_obj_center(player);
    return true;
}

#else

bool lv_example_nttuai_av(const char * video_path,
                          bool auto_restart,
                          nttuai_av_finished_cb_t on_finished,
                          void * user_data)
{
    (void)video_path;
    (void)auto_restart;
    (void)on_finished;
    (void)user_data;

    set_black_background();
    show_error_label("FFmpeg is not enabled in lv_conf.h");
    return false;
}

#endif
