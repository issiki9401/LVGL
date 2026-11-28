#include <stdint.h>
#include "lvgl/lvgl.h"
#include "src/hal/hal.h"
#include "lv_example_nttulogo.h"

int main(void) {
    /* 初始化 LVGL 與 480x320 SDL 視窗 */
    lv_init();
    sdl_hal_init(480, 320);

    /* 啟動 nttulogo 圖片著色範例 */
    lv_example_nttulogo();

    while(1) {
        uint32_t t = lv_timer_handler();
        if(t > 10) t = 10;
        lv_delay_ms(t);
    }
    return 0;
}
