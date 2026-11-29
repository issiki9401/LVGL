#include "lvgl/lvgl.h"
#include "lv_example_get_started_csie.h"

#if LV_USE_LABEL

/**
 * 建立顯示 "CSIE" 標籤的基礎範例
 */
void lv_example_get_started_csie(void)
{
    /* 設定目前畫面背景顏色為深藍色 */
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x003a57), LV_PART_MAIN);

    /* 建立白色置中標籤並設定文字為 "CSIE" */
    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "CSIE");
    lv_obj_set_style_text_color(lv_screen_active(), lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);
}

#endif
