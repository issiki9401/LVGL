/**
 * @file freetype_cjk_main.c
 * @brief FreeType CJK 多國語言字型範例獨立進入點
 */

#include <stdint.h>
#include "lvgl/lvgl.h"
#include "src/hal/hal.h"
#include "lv_example_freetype_cjk.h"

int main(void)
{
    /* 初始化 LVGL 與 480x320 SDL 視窗 */
    lv_init();
    sdl_hal_init(480, 320);

    /* 啟動 FreeType CJK 字型範例 */
    lv_example_freetype_cjk();

    while(1) {
        uint32_t t = lv_timer_handler();
        if(t > 10) t = 10;
        lv_delay_ms(t);
    }
    return 0;
}
