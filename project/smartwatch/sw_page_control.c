/**
 * @file sw_page_control.c
 * @brief 控制中心與設定頁面：快捷開關、亮度滑桿、雙語切換、錶盤風格與主題切換
 */

#include "smartwatch_internal.h"
#include <stdio.h>

static lv_obj_t * g_title_lbl;
static lv_obj_t * g_back_btn;

/* 2x2 快捷開關磁貼 */
static lv_obj_t * g_tile_bt;
static lv_obj_t * g_tile_bt_icon;
static lv_obj_t * g_tile_bt_lbl;

static lv_obj_t * g_tile_dnd;
static lv_obj_t * g_tile_dnd_icon;
static lv_obj_t * g_tile_dnd_lbl;

static lv_obj_t * g_tile_wake;
static lv_obj_t * g_tile_wake_icon;
static lv_obj_t * g_tile_wake_lbl;

static lv_obj_t * g_tile_flash;
static lv_obj_t * g_tile_flash_icon;
static lv_obj_t * g_tile_flash_lbl;

/* 亮度控制卡片 */
static lv_obj_t * g_bright_card;
static lv_obj_t * g_bright_icon;
static lv_obj_t * g_bright_slider;
static lv_obj_t * g_bright_val_lbl;

/* 3 條設定列 */
static lv_obj_t * g_row_lang;
static lv_obj_t * g_lang_key_lbl;
static lv_obj_t * g_lang_btn;
static lv_obj_t * g_lang_btn_lbl;

static lv_obj_t * g_row_face;
static lv_obj_t * g_face_key_lbl;
static lv_obj_t * g_face_btn;
static lv_obj_t * g_face_btn_lbl;

static lv_obj_t * g_row_theme;
static lv_obj_t * g_theme_key_lbl;
static lv_obj_t * g_theme_btn;
static lv_obj_t * g_theme_btn_lbl;

static void back_home_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_goto_tile(1, 1, LV_ANIM_ON);
}

static void toggle_bt_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_state_t * s = sw_state_get();
    s->bt_on = !s->bt_on;
    sw_page_control_sync_controls();
    sw_refresh_status_bar();
}

static void toggle_dnd_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_state_t * s = sw_state_get();
    s->dnd_on = !s->dnd_on;
    sw_page_control_sync_controls();
    sw_refresh_status_bar();
}

static void toggle_wake_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_state_t * s = sw_state_get();
    s->raise_wake_on = !s->raise_wake_on;
    sw_page_control_sync_controls();
}

static void flashlight_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_set_flashlight(true);
}

static void bright_slider_cb(lv_event_t * e)
{
    lv_obj_t * slider = lv_event_get_target_obj(e);
    int32_t val = lv_slider_get_value(slider);
    sw_set_brightness(val);
    if(g_bright_val_lbl) {
        lv_label_set_text_fmt(g_bright_val_lbl, "%d%%", (int)val);
    }
}

static void toggle_lang_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_state_t * s = sw_state_get();
    sw_set_lang((s->lang == SW_LANG_ZH) ? SW_LANG_EN : SW_LANG_ZH);
}

static void toggle_face_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_state_t * s = sw_state_get();
    sw_set_face((s->face == SW_FACE_DIGITAL) ? SW_FACE_ANALOG : SW_FACE_DIGITAL);
}

static void toggle_theme_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_state_t * s = sw_state_get();
    sw_set_theme((s->theme == SW_THEME_AMOLED) ? SW_THEME_MIDNIGHT : SW_THEME_AMOLED);
}

/* 建立快捷磁貼按鈕（圖示與文字分開建立，避免 FreeType 與 LV_SYMBOL 衝突） */
static lv_obj_t * create_quick_tile(lv_obj_t * parent, const char * icon_sym,
                                    lv_obj_t ** out_icon, lv_obj_t ** out_lbl,
                                    lv_event_cb_t cb)
{
    lv_obj_t * btn = lv_button_create(parent);
    lv_obj_set_size(btn, 136, 52);
    lv_obj_set_style_radius(btn, 16, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_pad_hor(btn, 14, 0);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(btn, 10, 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * icon = lv_label_create(btn);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_18, 0);
    lv_label_set_text(icon, icon_sym);

    lv_obj_t * lbl = lv_label_create(btn);

    *out_icon = icon;
    *out_lbl  = lbl;
    return btn;
}

/* 建立單條設定列 */
static lv_obj_t * create_setting_row(lv_obj_t * parent, lv_obj_t ** out_key,
                                     lv_obj_t ** out_btn, lv_obj_t ** out_btn_lbl,
                                     lv_event_cb_t cb)
{
    lv_obj_t * row = lv_obj_create(parent);
    sw_obj_clean_box(row);
    lv_obj_set_size(row, 284, 36);
    lv_obj_set_style_radius(row, 12, 0);
    lv_obj_set_style_border_width(row, 1, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(row, 12, 0);

    lv_obj_t * key = lv_label_create(row);
    lv_obj_align(key, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t * btn = lv_button_create(row);
    lv_obj_set_size(btn, 118, 26);
    lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_align(btn, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * blbl = lv_label_create(btn);
    lv_obj_center(blbl);

    *out_key     = key;
    *out_btn     = btn;
    *out_btn_lbl = blbl;
    return row;
}

void sw_page_control_create(lv_obj_t * parent)
{
    /* 頂部標題列 */
    g_title_lbl = lv_label_create(parent);
    lv_obj_align(g_title_lbl, LV_ALIGN_TOP_LEFT, 22, 16);

    g_back_btn = lv_button_create(parent);
    lv_obj_set_size(g_back_btn, 32, 26);
    lv_obj_set_style_radius(g_back_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_back_btn, 0, 0);
    lv_obj_align(g_back_btn, LV_ALIGN_TOP_RIGHT, -20, 14);
    lv_obj_add_event_cb(g_back_btn, back_home_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * back_icon = lv_label_create(g_back_btn);
    lv_obj_set_style_text_font(back_icon, &lv_font_montserrat_14, 0);
    lv_label_set_text(back_icon, LV_SYMBOL_DOWN);
    lv_obj_center(back_icon);

    /* 2x2 快捷開關區 */
    lv_obj_t * grid = lv_obj_create(parent);
    sw_obj_clean_box(grid);
    lv_obj_set_size(grid, 284, 112);
    lv_obj_align(grid, LV_ALIGN_TOP_MID, 0, 48);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(grid, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(grid, 8, 0);
    lv_obj_set_style_pad_column(grid, 10, 0);

    g_tile_bt    = create_quick_tile(grid, LV_SYMBOL_BLUETOOTH, &g_tile_bt_icon, &g_tile_bt_lbl, toggle_bt_cb);
    g_tile_dnd   = create_quick_tile(grid, LV_SYMBOL_BELL, &g_tile_dnd_icon, &g_tile_dnd_lbl, toggle_dnd_cb);
    g_tile_wake  = create_quick_tile(grid, LV_SYMBOL_EYE_OPEN, &g_tile_wake_icon, &g_tile_wake_lbl, toggle_wake_cb);
    g_tile_flash = create_quick_tile(grid, LV_SYMBOL_CHARGE, &g_tile_flash_icon, &g_tile_flash_lbl, flashlight_cb);

    /* 亮度調整卡片 */
    g_bright_card = lv_obj_create(parent);
    sw_obj_clean_box(g_bright_card);
    lv_obj_set_size(g_bright_card, 284, 40);
    lv_obj_set_style_radius(g_bright_card, 14, 0);
    lv_obj_set_style_border_width(g_bright_card, 1, 0);
    lv_obj_set_style_bg_opa(g_bright_card, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(g_bright_card, 12, 0);
    lv_obj_align(g_bright_card, LV_ALIGN_TOP_MID, 0, 168);

    g_bright_icon = lv_label_create(g_bright_card);
    lv_obj_set_style_text_font(g_bright_icon, &lv_font_montserrat_16, 0);
    lv_label_set_text(g_bright_icon, LV_SYMBOL_IMAGE);
    lv_obj_align(g_bright_icon, LV_ALIGN_LEFT_MID, 0, 0);

    g_bright_slider = lv_slider_create(g_bright_card);
    lv_obj_set_size(g_bright_slider, 180, 10);
    lv_slider_set_range(g_bright_slider, 20, 100);
    lv_slider_set_value(g_bright_slider, 100, LV_ANIM_OFF);
    lv_obj_align(g_bright_slider, LV_ALIGN_LEFT_MID, 28, 0);
    lv_obj_add_event_cb(g_bright_slider, bright_slider_cb, LV_EVENT_VALUE_CHANGED, NULL);

    g_bright_val_lbl = lv_label_create(g_bright_card);
    lv_obj_set_style_text_font(g_bright_val_lbl, &lv_font_montserrat_12, 0);
    lv_label_set_text(g_bright_val_lbl, "100%");
    lv_obj_align(g_bright_val_lbl, LV_ALIGN_RIGHT_MID, 0, 0);

    /* 語言 / 錶盤 / 主題設定列 */
    lv_obj_t * rows = lv_obj_create(parent);
    sw_obj_clean_box(rows);
    lv_obj_set_size(rows, 284, 120);
    lv_obj_align(rows, LV_ALIGN_TOP_MID, 0, 216);
    lv_obj_set_flex_flow(rows, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(rows, 6, 0);

    g_row_lang  = create_setting_row(rows, &g_lang_key_lbl, &g_lang_btn, &g_lang_btn_lbl, toggle_lang_cb);
    g_row_face  = create_setting_row(rows, &g_face_key_lbl, &g_face_btn, &g_face_btn_lbl, toggle_face_cb);
    g_row_theme = create_setting_row(rows, &g_theme_key_lbl, &g_theme_btn, &g_theme_btn_lbl, toggle_theme_cb);
}

static void style_tile(lv_obj_t * btn, lv_obj_t * icon, lv_obj_t * lbl,
                       bool active, lv_color_t active_color)
{
    const sw_palette_t * p = sw_palette_get();
    if(active) {
        lv_obj_set_style_bg_color(btn, active_color, 0);
        lv_obj_set_style_border_color(btn, active_color, 0);
        lv_obj_set_style_text_color(icon, lv_color_hex(0x0A0E14), 0);
        lv_obj_set_style_text_color(lbl, lv_color_hex(0x0A0E14), 0);
    } else {
        lv_obj_set_style_bg_color(btn, p->card, 0);
        lv_obj_set_style_border_color(btn, p->border, 0);
        lv_obj_set_style_text_color(icon, p->text_secondary, 0);
        lv_obj_set_style_text_color(lbl, p->text_primary, 0);
    }
}

void sw_page_control_sync_controls(void)
{
    sw_state_t * s = sw_state_get();
    const sw_palette_t * p = sw_palette_get();

    if(!g_tile_bt) return;

    style_tile(g_tile_bt, g_tile_bt_icon, g_tile_bt_lbl, s->bt_on, p->accent);
    style_tile(g_tile_dnd, g_tile_dnd_icon, g_tile_dnd_lbl, s->dnd_on, p->accent_alt);
    style_tile(g_tile_wake, g_tile_wake_icon, g_tile_wake_lbl, s->raise_wake_on, p->success);
    style_tile(g_tile_flash, g_tile_flash_icon, g_tile_flash_lbl, s->flashlight_on, p->warning);

    if(g_bright_slider) {
        lv_slider_set_value(g_bright_slider, s->brightness, LV_ANIM_OFF);
    }
    if(g_bright_val_lbl) {
        lv_label_set_text_fmt(g_bright_val_lbl, "%d%%", (int)s->brightness);
    }

    if(g_lang_btn_lbl) {
        lv_label_set_text(g_lang_btn_lbl, (s->lang == SW_LANG_ZH) ? "繁體中文" : "English");
    }
    if(g_face_btn_lbl) {
        lv_label_set_text(g_face_btn_lbl,
                          (s->face == SW_FACE_DIGITAL) ? sw_tr("數位", "Digital") : sw_tr("指針", "Analog"));
    }
    if(g_theme_btn_lbl) {
        lv_label_set_text(g_theme_btn_lbl,
                          (s->theme == SW_THEME_AMOLED) ? sw_tr("AMOLED 黑", "Obsidian") : sw_tr("午夜藍", "Midnight"));
    }
}

void sw_page_control_update_i18n(void)
{
    const lv_font_t * f12 = sw_font_text(12);
    const lv_font_t * f14 = sw_font_text(14);
    const lv_font_t * f16 = sw_font_text(16);

    lv_obj_set_style_text_font(g_title_lbl, f16, 0);
    lv_label_set_text(g_title_lbl, sw_tr("控制中心", "Control Center"));

    lv_obj_set_style_text_font(g_tile_bt_lbl, f14, 0);
    lv_label_set_text(g_tile_bt_lbl, sw_tr("藍牙", "Bluetooth"));

    lv_obj_set_style_text_font(g_tile_dnd_lbl, f14, 0);
    lv_label_set_text(g_tile_dnd_lbl, sw_tr("勿擾", "DND"));

    lv_obj_set_style_text_font(g_tile_wake_lbl, f14, 0);
    lv_label_set_text(g_tile_wake_lbl, sw_tr("抬腕亮屏", "Wake"));

    lv_obj_set_style_text_font(g_tile_flash_lbl, f14, 0);
    lv_label_set_text(g_tile_flash_lbl, sw_tr("手電筒", "Torch"));

    lv_obj_set_style_text_font(g_lang_key_lbl, f14, 0);
    lv_label_set_text(g_lang_key_lbl, sw_tr("介面語言", "Language"));
    lv_obj_set_style_text_font(g_lang_btn_lbl, f12, 0);

    lv_obj_set_style_text_font(g_face_key_lbl, f14, 0);
    lv_label_set_text(g_face_key_lbl, sw_tr("錶盤樣式", "Watch Face"));
    lv_obj_set_style_text_font(g_face_btn_lbl, f12, 0);

    lv_obj_set_style_text_font(g_theme_key_lbl, f14, 0);
    lv_label_set_text(g_theme_key_lbl, sw_tr("主題配色", "Theme"));
    lv_obj_set_style_text_font(g_theme_btn_lbl, f12, 0);

    sw_page_control_sync_controls();
}

void sw_page_control_update_theme(void)
{
    const sw_palette_t * p = sw_palette_get();

    lv_obj_set_style_text_color(g_title_lbl, p->text_primary, 0);
    lv_obj_set_style_bg_color(g_back_btn, p->card_alt, 0);
    lv_obj_set_style_text_color(g_back_btn, p->text_primary, 0);

    lv_obj_set_style_bg_color(g_bright_card, p->card, 0);
    lv_obj_set_style_border_color(g_bright_card, p->border, 0);
    lv_obj_set_style_text_color(g_bright_icon, p->warning, 0);
    lv_obj_set_style_text_color(g_bright_val_lbl, p->text_secondary, 0);
    lv_obj_set_style_bg_color(g_bright_slider, p->card_alt, LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_bright_slider, p->accent, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(g_bright_slider, p->text_primary, LV_PART_KNOB);

    lv_obj_t * rows[3] = {g_row_lang, g_row_face, g_row_theme};
    lv_obj_t * keys[3] = {g_lang_key_lbl, g_face_key_lbl, g_theme_key_lbl};
    lv_obj_t * btns[3] = {g_lang_btn, g_face_btn, g_theme_btn};
    lv_obj_t * blbls[3] = {g_lang_btn_lbl, g_face_btn_lbl, g_theme_btn_lbl};

    for(int i = 0; i < 3; i++) {
        lv_obj_set_style_bg_color(rows[i], p->card, 0);
        lv_obj_set_style_border_color(rows[i], p->border, 0);
        lv_obj_set_style_text_color(keys[i], p->text_primary, 0);
        lv_obj_set_style_bg_color(btns[i], p->card_alt, 0);
        lv_obj_set_style_text_color(blbls[i], p->accent, 0);
    }

    sw_page_control_sync_controls();
}
