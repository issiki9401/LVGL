/**
 * @file get_started_csie_main.c
 * @brief CSIE 標籤入門範例獨立進入點
 */

#include <stdint.h>
#include "lvgl/lvgl.h"
#include "src/hal/hal.h"
#include "lv_example_get_started_csie.h"

int main(void)
{
    /* 初始化 LVGL 與 320x240 SDL 視窗 */
    lv_init();
    sdl_hal_init(320, 240);

    /* 啟動 CSIE 標籤範例 */
    lv_example_get_started_csie();

    while(1) {
        uint32_t t = lv_timer_handler();
        if(t > 10) t = 10;
        lv_delay_ms(t);
    }
    return 0;
}
