/**
 * @file ffmpeg_birds_main.c
 * @brief 第一份簡報練習 2：使用 FFmpeg 播放 birds.mp4 影片（獨立進入點）
 */

#include <stdint.h>
#include "lvgl/lvgl.h"
#include "lvgl/examples/lv_examples.h"
#include "src/hal/hal.h"

int main(void)
{
    /* 初始化 LVGL 與 320x480 SDL 視窗（需於 ~/LVGL 目錄執行） */
    lv_init();
    sdl_hal_init(320, 480);

    /* 啟動 FFmpeg 影片範例（播放 A:lvgl/examples/libs/ffmpeg/birds.mp4） */
    lv_example_ffmpeg_2();

    while(1) {
        uint32_t t = lv_timer_handler();
        if(t > 10) t = 10;
        lv_delay_ms(t);
    }
    return 0;
}
