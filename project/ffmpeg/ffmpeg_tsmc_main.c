/**
 * @file ffmpeg_tsmc_main.c
 * @brief 第一份簡報練習 3：640x480 LVGL 播放 TSMC.mp4 影片進入點
 */

#define _DEFAULT_SOURCE

#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "lvgl/lvgl.h"
#include "src/hal/hal.h"
#include "lv_example_ffmpeg_tsmc.h"

#define DEFAULT_VIDEO_PATH "project/ffmpeg/TSMC.mp4"

static volatile sig_atomic_t g_running = 1;

static void handle_exit_signal(int sig)
{
    (void)sig;
    g_running = 0;
}

static void print_usage(const char * prog)
{
    printf(
        "用法: %s [選項] [mp4檔案路徑]\n"
        "\n"
        "選項:\n"
        "  -h, --help    顯示此說明\n"
        "\n"
        "預設影片路徑: %s（工作目錄須為 ~/LVGL）\n",
        prog, DEFAULT_VIDEO_PATH);
}

int main(int argc, char ** argv)
{
    const char * video_path = NULL;

    for(int i = 1; i < argc; i++) {
        if(strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        else if(argv[i][0] == '-') {
            fprintf(stderr, "錯誤: 未知參數 '%s'\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
        else if(video_path == NULL) {
            video_path = argv[i];
        }
        else {
            fprintf(stderr, "錯誤: 過多位置參數 '%s'\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if(video_path == NULL) {
        video_path = DEFAULT_VIDEO_PATH;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_exit_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    /* 初始化 LVGL 與 640x480 SDL 視窗（需於 ~/LVGL 目錄執行） */
    lv_init();
    sdl_hal_init(640, 480);

    if(lv_example_ffmpeg_tsmc(video_path)) {
        printf("[ffmpeg_tsmc] 影片來源: %s\n", video_path);
    }

    while(g_running) {
        uint32_t t = lv_timer_handler();
        if(t > 10) t = 10;
        lv_delay_ms(t);
    }

    return 0;
}
