#include "lvgl/lvgl.h"
#include "lv_example_get_started_keypad.h"
#include <stdint.h>

#if LV_USE_BUTTON && LV_USE_TEXTAREA

/**********************
 *  STATIC VARIABLES
 **********************/

static lv_obj_t * ta;

/* 數字鍵盤按鈕文字設定 */
static const char * number_labels[] = {
    "1", "2", "3",
    "4", "5", "6",
    "7", "8", "9",
    "0"
};

/**********************
 *  STATIC FUNCTIONS
 **********************/

static void btn_event_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * btn = lv_event_get_target_obj(e);

    if(code == LV_EVENT_CLICKED) {
        uint32_t btn_id = (uint32_t)(uintptr_t)lv_obj_get_user_data(btn);

        /* 將對應按鈕的數字追加到上方文字框 */
        if(ta != NULL) {
            lv_textarea_add_text(ta, number_labels[btn_id]);
        }

        /* 點擊後暫時切換按鈕顏色樣式 */
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x808080), LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x0096FF), LV_STATE_PRESSED);
    }
}

/**
 * 建立 3x4 手機數字鍵盤與上方數字顯示框
 */
void lv_example_get_started_keypad(void)
{
    const int MARGIN_X = 25;    /* 左右留白 25px */
    const int MARGIN_TOP = 25;  /* 頂部留白 25px */
    const int TA_HEIGHT = 45;   /* 輸入框高度 */
    const int GAP = 15;         /* 輸入框與按鈕間距 */

    /* 建立上方數字顯示框 (寬 230, 高 45) */
    ta = lv_textarea_create(lv_screen_active());
    lv_obj_set_pos(ta, MARGIN_X, MARGIN_TOP);
    lv_obj_set_size(ta, 230, TA_HEIGHT);
    lv_textarea_set_one_line(ta, true);
    lv_obj_set_style_text_align(ta, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_font(ta, &lv_font_montserrat_24, 0);

    const int BUTTON_SIZE = 70; /* 按鈕 70x70 */
    const int SPACING = 10;     /* 按鈕間距 10px */
    const int START_X = MARGIN_X;
    const int START_Y = MARGIN_TOP + TA_HEIGHT + GAP; /* 25 + 45 + 15 = 85px */

    /* 依手機按鍵配置建立 3x4 按鈕網格 */
    for(int row = 0; row < 4; row++) {
        for(int col = 0; col < 3; col++) {
            /* 最後一列僅保留中間的 '0' 按鈕 */
            if(row == 3 && col != 1) continue;

            int index;
            if(row == 3) {
                index = 9; /* 底部中間位置為 '0' */
            } else {
                index = row * 3 + col; /* 依序對應 1-9 */
            }

            lv_obj_t * btn = lv_button_create(lv_screen_active());

            /* 計算按鈕座標與大小 */
            int x = START_X + (col * (BUTTON_SIZE + SPACING));
            int y = START_Y + (row * (BUTTON_SIZE + SPACING));
            lv_obj_set_pos(btn, x, y);
            lv_obj_set_size(btn, BUTTON_SIZE, BUTTON_SIZE);

            /* 設定按鈕圓角與顏色 */
            lv_obj_set_style_radius(btn, 10, 0);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0x0096FF), LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0x808080), LV_STATE_PRESSED);

            /* 註冊事件回呼並記錄按鈕索引 */
            lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_ALL, NULL);
            lv_obj_set_user_data(btn, (void *)(uintptr_t)index);

            /* 建立並置中按鈕文字標籤 */
            lv_obj_t * label = lv_label_create(btn);
            lv_label_set_text(label, number_labels[index]);
            lv_obj_center(label);

            /* 設定標籤字型與文字顏色 */
            lv_obj_set_style_text_font(label, &lv_font_montserrat_24, 0);
            lv_obj_set_style_text_color(label, lv_color_hex(0xFFFFFF), 0);
        }
    }
}

#endif
