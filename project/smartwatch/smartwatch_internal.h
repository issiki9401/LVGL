/**
 * @file smartwatch_internal.h
 * @brief 智慧手錶內部共用結構、主題色票、字型與各頁面介面宣告
 */

#ifndef SMARTWATCH_INTERNAL_H
#define SMARTWATCH_INTERNAL_H

#include "lvgl/lvgl.h"
#include "smartwatch.h"
#include <stdbool.h>
#include <stdint.h>

/* 螢幕尺寸常數（Redmi Watch 2 Lite 規格：320×360） */
#define SW_W 320
#define SW_H 360

/* Tileview 水平頁面數量（音樂、主錶盤、健康、天氣、碼表） */
#define SW_HORIZ_PAGE_COUNT 5

/* 介面語言列舉 */
typedef enum {
    SW_LANG_ZH = 0,
    SW_LANG_EN = 1
} sw_lang_t;

/* 錶盤風格列舉 */
typedef enum {
    SW_FACE_DIGITAL = 0,
    SW_FACE_ANALOG  = 1
} sw_face_t;

/* 主題配色列舉 */
typedef enum {
    SW_THEME_AMOLED   = 0,
    SW_THEME_MIDNIGHT = 1
} sw_theme_t;

/* 主題色票結構 */
typedef struct {
    lv_color_t bg;             /* 主背景色 */
    lv_color_t card;           /* 卡片背景色 */
    lv_color_t card_alt;       /* 次要卡片／按鈕背景色 */
    lv_color_t border;         /* 邊框細線色 */
    lv_color_t text_primary;   /* 主文字色 */
    lv_color_t text_secondary; /* 次要說明文字色 */
    lv_color_t accent;         /* 主強調色 */
    lv_color_t accent_alt;     /* 次強調色 */
    lv_color_t success;        /* 運動／正常狀態綠 */
    lv_color_t warning;        /* 熱量／警告橘黃 */
    lv_color_t danger;         /* 心率／危險珊瑚紅 */
} sw_palette_t;

/* 多字級 FreeType 字型快取結構 */
typedef struct {
    lv_font_t * zh_12;
    lv_font_t * zh_14;
    lv_font_t * zh_16;
    lv_font_t * zh_20;
    lv_font_t * zh_24;
    bool        loaded;
} sw_fonts_t;

/* 全域共用狀態結構 */
typedef struct {
    sw_lang_t  lang;
    sw_face_t  face;
    sw_theme_t theme;

    int32_t brightness;       /* 20..100 */
    bool    bt_on;
    bool    dnd_on;
    bool    raise_wake_on;
    bool    flashlight_on;

    int32_t battery_pct;
    int32_t steps;
    int32_t steps_goal;
    int32_t calories;
    int32_t calories_goal;
    int32_t active_min;
    int32_t active_min_goal;
    int32_t heart_rate;
    int32_t unread_notifs;

    sw_fonts_t fonts;

    lv_obj_t * root;
    lv_obj_t * tileview;
    lv_obj_t * tile_control;       /* (1, 0) */
    lv_obj_t * tile_music;         /* (0, 1) */
    lv_obj_t * tile_watchface;     /* (1, 1) */
    lv_obj_t * tile_health;        /* (2, 1) */
    lv_obj_t * tile_weather;       /* (3, 1) */
    lv_obj_t * tile_stopwatch;     /* (4, 1) */
    lv_obj_t * tile_notifications; /* (1, 2) */

    lv_obj_t * dot_bar;
    lv_obj_t * dots[SW_HORIZ_PAGE_COUNT];
    lv_obj_t * dim_overlay;
    lv_obj_t * flashlight_overlay;
} sw_state_t;

/* 共用狀態與輔助函式 */
sw_state_t *         sw_state_get(void);
const sw_palette_t * sw_palette_get(void);
const lv_font_t *    sw_font_text(int size);
const char *         sw_tr(const char * zh, const char * en);

void sw_apply_all_i18n(void);
void sw_apply_all_theme(void);
void sw_refresh_status_bar(void);

void sw_set_brightness(int32_t pct);
void sw_set_flashlight(bool on);
void sw_set_face(sw_face_t face);
void sw_set_lang(sw_lang_t lang);
void sw_set_theme(sw_theme_t theme);
void sw_goto_tile(uint32_t col, uint32_t row, lv_anim_enable_t anim);

/* 共用樣式小工具：清除捲動與預設框線 */
static inline void sw_obj_clean_box(lv_obj_t * obj)
{
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_radius(obj, 0, 0);
}

/* 主錶盤頁面 */
void sw_page_watchface_create(lv_obj_t * parent);
void sw_page_watchface_update_i18n(void);
void sw_page_watchface_update_theme(void);
void sw_page_watchface_update_face(void);
void sw_page_watchface_update_status(void);
void sw_page_watchface_tick(void);

/* 控制中心頁面 */
void sw_page_control_create(lv_obj_t * parent);
void sw_page_control_update_i18n(void);
void sw_page_control_update_theme(void);
void sw_page_control_sync_controls(void);

/* 健康與運動頁面 */
void sw_page_health_create(lv_obj_t * parent);
void sw_page_health_update_i18n(void);
void sw_page_health_update_theme(void);
void sw_page_health_tick(void);

/* 天氣預報頁面 */
void sw_page_weather_create(lv_obj_t * parent);
void sw_page_weather_update_i18n(void);
void sw_page_weather_update_theme(void);

/* 音樂控制頁面 */
void sw_page_music_create(lv_obj_t * parent);
void sw_page_music_update_i18n(void);
void sw_page_music_update_theme(void);
void sw_page_music_tick(void);

/* 碼表與計時器頁面 */
void sw_page_stopwatch_create(lv_obj_t * parent);
void sw_page_stopwatch_update_i18n(void);
void sw_page_stopwatch_update_theme(void);

/* 通知中心頁面 */
void sw_page_notifications_create(lv_obj_t * parent);
void sw_page_notifications_update_i18n(void);
void sw_page_notifications_update_theme(void);

#endif /* SMARTWATCH_INTERNAL_H */
