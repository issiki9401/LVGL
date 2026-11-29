/**
 * @file get_started_keypad_main.c
 * @brief 3x4 手機數字鍵盤入門範例獨立進入點
 */

#include <stdint.h>
#include "lvgl/lvgl.h"
#include "src/hal/hal.h"
#include "lv_example_get_started_keypad.h"

int main(void)
{
    /* 初始化 LVGL 與 280x420 SDL 視窗 */
    lv_init();
    sdl_hal_init(280, 420);

    /* 啟動數字鍵盤範例 */
    lv_example_get_started_keypad();

    while(1) {
        uint32_t t = lv_timer_handler();
        if(t > 10) t = 10;
        lv_delay_ms(t);
    }
    return 0;
}
