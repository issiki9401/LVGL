/**
 * @file sw_page_stopwatch.c
 * @brief 碼表與倒數計時器頁面：支援雙模式切換、計圈記錄與快選倒數
 */

#include "smartwatch_internal.h"
#include <stdio.h>

#define MAX_LAPS 8

static bool     g_timer_mode = false;

/* 碼表狀態 */
static bool     g_sw_running = false;
static uint32_t g_sw_ms      = 0;
static uint32_t g_laps[MAX_LAPS];
static int      g_lap_count  = 0;

/* 計時器狀態 */
static bool     g_tm_running = false;
static bool     g_tm_done    = false;
static bool     g_tm_blink   = false;
static int32_t  g_tm_total_s = 180;
static int32_t  g_tm_rem_ms  = 180000;

/* 頂部分頁切換 */
static lv_obj_t * g_tab_bar;
static lv_obj_t * g_tab_sw;
static lv_obj_t * g_tab_sw_lbl;
static lv_obj_t * g_tab_tm;
static lv_obj_t * g_tab_tm_lbl;

/* 碼表元件 */
static lv_obj_t * g_sw_cont;
static lv_obj_t * g_sw_time_lbl;
static lv_obj_t * g_sw_btn_start;
static lv_obj_t * g_sw_btn_start_lbl;
static lv_obj_t * g_sw_btn_lap;
static lv_obj_t * g_sw_btn_lap_lbl;
static lv_obj_t * g_lap_list;

/* 計時器元件 */
static lv_obj_t * g_tm_cont;
static lv_obj_t * g_tm_arc;
static lv_obj_t * g_tm_time_lbl;
static lv_obj_t * g_tm_status_lbl;
static lv_obj_t * g_tm_preset_btns[3];
static lv_obj_t * g_tm_preset_lbls[3];
static lv_obj_t * g_tm_btn_start;
static lv_obj_t * g_tm_btn_start_lbl;
static lv_obj_t * g_tm_btn_reset;
static lv_obj_t * g_tm_btn_reset_lbl;

static void refresh_sw_display(void)
{
    uint32_t total_cs = g_sw_ms / 10;
    uint32_t cs  = total_cs % 100;
    uint32_t sec = (total_cs / 100) % 60;
    uint32_t min = (total_cs / 6000) % 100;
    lv_label_set_text_fmt(g_sw_time_lbl, "%02u:%02u.%02u", min, sec, cs);
}

static void refresh_tm_display(void)
{
    const sw_palette_t * p = sw_palette_get();
    int32_t rem_s = (g_tm_rem_ms + 999) / 1000;
    if(rem_s < 0) rem_s = 0;

    lv_arc_set_range(g_tm_arc, 0, g_tm_total_s);
    lv_arc_set_value(g_tm_arc, rem_s);
    lv_label_set_text_fmt(g_tm_time_lbl, "%02d:%02d", (int)(rem_s / 60), (int)(rem_s % 60));

    if(g_tm_done) {
        lv_label_set_text(g_tm_status_lbl, sw_tr("時間到!", "Time Up!"));
        lv_obj_set_style_text_color(g_tm_status_lbl, g_tm_blink ? p->danger : p->warning, 0);
        lv_obj_set_style_arc_color(g_tm_arc, g_tm_blink ? p->danger : p->warning, LV_PART_INDICATOR);
    } else if(g_tm_running) {
        lv_label_set_text(g_tm_status_lbl, sw_tr("倒數中", "Running"));
        lv_obj_set_style_text_color(g_tm_status_lbl, p->accent, 0);
        lv_obj_set_style_arc_color(g_tm_arc, p->accent, LV_PART_INDICATOR);
    } else {
        lv_label_set_text(g_tm_status_lbl, sw_tr("已就緒", "Ready"));
        lv_obj_set_style_text_color(g_tm_status_lbl, p->text_secondary, 0);
        lv_obj_set_style_arc_color(g_tm_arc, p->accent, LV_PART_INDICATOR);
    }
}

static void rebuild_laps(void)
{
    const sw_palette_t * p = sw_palette_get();
    lv_obj_clean(g_lap_list);

    if(g_lap_count == 0) {
        lv_obj_t * empty = lv_label_create(g_lap_list);
        lv_obj_set_style_text_font(empty, sw_font_text(12), 0);
        lv_obj_set_style_text_color(empty, p->text_secondary, 0);
        lv_label_set_text(empty, sw_tr("尚無計圈紀錄", "No laps yet"));
        lv_obj_set_width(empty, LV_PCT(100));
        lv_obj_set_style_text_align(empty, LV_TEXT_ALIGN_CENTER, 0);
        return;
    }

    for(int i = g_lap_count - 1; i >= 0; i--) {
        lv_obj_t * row = lv_obj_create(g_lap_list);
        sw_obj_clean_box(row);
        lv_obj_set_size(row, LV_PCT(100), 26);
        lv_obj_set_style_bg_color(row, p->card_alt, 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(row, 8, 0);
        lv_obj_set_style_pad_hor(row, 10, 0);

        lv_obj_t * idx_lbl = lv_label_create(row);
        lv_obj_set_style_text_font(idx_lbl, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(idx_lbl, p->accent, 0);
        lv_label_set_text_fmt(idx_lbl, "#%d", i + 1);
        lv_obj_align(idx_lbl, LV_ALIGN_LEFT_MID, 0, 0);

        uint32_t cs_all = g_laps[i] / 10;
        lv_obj_t * val_lbl = lv_label_create(row);
        lv_obj_set_style_text_font(val_lbl, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(val_lbl, p->text_primary, 0);
        lv_label_set_text_fmt(val_lbl, "%02u:%02u.%02u",
                              (cs_all / 6000) % 100, (cs_all / 100) % 60, cs_all % 100);
        lv_obj_align(val_lbl, LV_ALIGN_RIGHT_MID, 0, 0);
    }
}

static void refresh_mode_ui(void)
{
    const sw_palette_t * p = sw_palette_get();

    if(g_timer_mode) {
        lv_obj_add_flag(g_sw_cont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_tm_cont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(g_tab_sw, p->card_alt, 0);
        lv_obj_set_style_text_color(g_tab_sw_lbl, p->text_secondary, 0);
        lv_obj_set_style_bg_color(g_tab_tm, p->accent, 0);
        lv_obj_set_style_text_color(g_tab_tm_lbl, lv_color_hex(0x0A0E14), 0);
    } else {
        lv_obj_remove_flag(g_sw_cont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(g_tm_cont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(g_tab_sw, p->accent, 0);
        lv_obj_set_style_text_color(g_tab_sw_lbl, lv_color_hex(0x0A0E14), 0);
        lv_obj_set_style_bg_color(g_tab_tm, p->card_alt, 0);
        lv_obj_set_style_text_color(g_tab_tm_lbl, p->text_secondary, 0);
    }
}

static void tab_sw_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_timer_mode = false;
    refresh_mode_ui();
}

static void tab_tm_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_timer_mode = true;
    refresh_mode_ui();
}

static void sw_start_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_sw_running = !g_sw_running;
    sw_page_stopwatch_update_i18n();
}

static void sw_lap_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    if(g_sw_running) {
        if(g_lap_count < MAX_LAPS) {
            g_laps[g_lap_count++] = g_sw_ms;
            rebuild_laps();
        }
    } else {
        g_sw_ms = 0;
        g_lap_count = 0;
        refresh_sw_display();
        rebuild_laps();
    }
}

static void tm_preset_cb(lv_event_t * e)
{
    intptr_t secs = (intptr_t)lv_event_get_user_data(e);
    g_tm_running = false;
    g_tm_done    = false;
    g_tm_total_s = (int32_t)secs;
    g_tm_rem_ms  = (int32_t)secs * 1000;
    refresh_tm_display();
    sw_page_stopwatch_update_i18n();
}

static void tm_start_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    if(g_tm_done) {
        g_tm_done   = false;
        g_tm_rem_ms = g_tm_total_s * 1000;
    }
    g_tm_running = !g_tm_running;
    refresh_tm_display();
    sw_page_stopwatch_update_i18n();
}

static void tm_reset_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_tm_running = false;
    g_tm_done    = false;
    g_tm_rem_ms  = g_tm_total_s * 1000;
    refresh_tm_display();
    sw_page_stopwatch_update_i18n();
}

/* 50ms 碼表與計時器精準定時器 */
static void sw_timer_cb(lv_timer_t * timer)
{
    LV_UNUSED(timer);
    static int blink_acc = 0;

    if(g_sw_running) {
        g_sw_ms += 50;
        refresh_sw_display();
    }

    if(g_tm_running) {
        g_tm_rem_ms -= 50;
        if(g_tm_rem_ms <= 0) {
            g_tm_rem_ms  = 0;
            g_tm_running = false;
            g_tm_done    = true;
            sw_page_stopwatch_update_i18n();
        }
        refresh_tm_display();
    } else if(g_tm_done) {
        blink_acc++;
        if(blink_acc % 8 == 0) {
            g_tm_blink = !g_tm_blink;
            refresh_tm_display();
        }
    }
}

void sw_page_stopwatch_create(lv_obj_t * parent)
{
    /* 頂部雙模式膠囊切換列 */
    g_tab_bar = lv_obj_create(parent);
    sw_obj_clean_box(g_tab_bar);
    lv_obj_set_size(g_tab_bar, 240, 34);
    lv_obj_set_style_radius(g_tab_bar, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(g_tab_bar, 1, 0);
    lv_obj_set_style_bg_opa(g_tab_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(g_tab_bar, 3, 0);
    lv_obj_align(g_tab_bar, LV_ALIGN_TOP_MID, 0, 14);
    lv_obj_set_flex_flow(g_tab_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(g_tab_bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    g_tab_sw = lv_button_create(g_tab_bar);
    lv_obj_set_size(g_tab_sw, 114, 26);
    lv_obj_set_style_radius(g_tab_sw, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_tab_sw, 0, 0);
    lv_obj_set_style_pad_all(g_tab_sw, 0, 0);
    lv_obj_add_event_cb(g_tab_sw, tab_sw_cb, LV_EVENT_CLICKED, NULL);
    g_tab_sw_lbl = lv_label_create(g_tab_sw);
    lv_obj_center(g_tab_sw_lbl);

    g_tab_tm = lv_button_create(g_tab_bar);
    lv_obj_set_size(g_tab_tm, 114, 26);
    lv_obj_set_style_radius(g_tab_tm, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_tab_tm, 0, 0);
    lv_obj_set_style_pad_all(g_tab_tm, 0, 0);
    lv_obj_add_event_cb(g_tab_tm, tab_tm_cb, LV_EVENT_CLICKED, NULL);
    g_tab_tm_lbl = lv_label_create(g_tab_tm);
    lv_obj_center(g_tab_tm_lbl);

    /* ── 碼表容器 ── */
    g_sw_cont = lv_obj_create(parent);
    sw_obj_clean_box(g_sw_cont);
    lv_obj_set_size(g_sw_cont, SW_W, 286);
    lv_obj_align(g_sw_cont, LV_ALIGN_TOP_MID, 0, 52);

    g_sw_time_lbl = lv_label_create(g_sw_cont);
    lv_obj_set_style_text_font(g_sw_time_lbl, &lv_font_montserrat_44, 0);
    lv_obj_set_width(g_sw_time_lbl, 290);
    lv_obj_set_style_text_align(g_sw_time_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(g_sw_time_lbl, LV_ALIGN_TOP_MID, 0, 18);

    lv_obj_t * sw_btns = lv_obj_create(g_sw_cont);
    sw_obj_clean_box(sw_btns);
    lv_obj_set_size(sw_btns, 268, 42);
    lv_obj_align(sw_btns, LV_ALIGN_TOP_MID, 0, 82);
    lv_obj_set_flex_flow(sw_btns, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(sw_btns, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    g_sw_btn_start = lv_button_create(sw_btns);
    lv_obj_set_size(g_sw_btn_start, 126, 38);
    lv_obj_set_style_radius(g_sw_btn_start, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_sw_btn_start, 0, 0);
    lv_obj_add_event_cb(g_sw_btn_start, sw_start_cb, LV_EVENT_CLICKED, NULL);
    g_sw_btn_start_lbl = lv_label_create(g_sw_btn_start);
    lv_obj_center(g_sw_btn_start_lbl);

    g_sw_btn_lap = lv_button_create(sw_btns);
    lv_obj_set_size(g_sw_btn_lap, 126, 38);
    lv_obj_set_style_radius(g_sw_btn_lap, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_sw_btn_lap, 0, 0);
    lv_obj_set_style_border_width(g_sw_btn_lap, 1, 0);
    lv_obj_add_event_cb(g_sw_btn_lap, sw_lap_cb, LV_EVENT_CLICKED, NULL);
    g_sw_btn_lap_lbl = lv_label_create(g_sw_btn_lap);
    lv_obj_center(g_sw_btn_lap_lbl);

    g_lap_list = lv_obj_create(g_sw_cont);
    lv_obj_set_size(g_lap_list, 268, 134);
    lv_obj_align(g_lap_list, LV_ALIGN_TOP_MID, 0, 138);
    lv_obj_set_style_radius(g_lap_list, 14, 0);
    lv_obj_set_style_border_width(g_lap_list, 1, 0);
    lv_obj_set_style_bg_opa(g_lap_list, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(g_lap_list, 8, 0);
    lv_obj_set_flex_flow(g_lap_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(g_lap_list, 6, 0);
    lv_obj_set_scrollbar_mode(g_lap_list, LV_SCROLLBAR_MODE_AUTO);

    /* ── 計時器容器 ── */
    g_tm_cont = lv_obj_create(parent);
    sw_obj_clean_box(g_tm_cont);
    lv_obj_set_size(g_tm_cont, SW_W, 286);
    lv_obj_align(g_tm_cont, LV_ALIGN_TOP_MID, 0, 52);
    lv_obj_add_flag(g_tm_cont, LV_OBJ_FLAG_HIDDEN);

    g_tm_arc = lv_arc_create(g_tm_cont);
    lv_obj_set_size(g_tm_arc, 156, 156);
    lv_arc_set_rotation(g_tm_arc, 270);
    lv_arc_set_bg_angles(g_tm_arc, 0, 360);
    lv_obj_set_style_arc_width(g_tm_arc, 9, LV_PART_MAIN);
    lv_obj_set_style_arc_width(g_tm_arc, 9, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(g_tm_arc, true, LV_PART_INDICATOR);
    lv_obj_remove_style(g_tm_arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(g_tm_arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(g_tm_arc, LV_ALIGN_TOP_MID, 0, 8);

    g_tm_time_lbl = lv_label_create(g_tm_arc);
    lv_obj_set_style_text_font(g_tm_time_lbl, &lv_font_montserrat_36, 0);
    lv_obj_align(g_tm_time_lbl, LV_ALIGN_CENTER, 0, -8);

    g_tm_status_lbl = lv_label_create(g_tm_arc);
    lv_obj_align(g_tm_status_lbl, LV_ALIGN_CENTER, 0, 26);

    /* 快選 1m / 3m / 5m */
    lv_obj_t * presets = lv_obj_create(g_tm_cont);
    sw_obj_clean_box(presets);
    lv_obj_set_size(presets, 240, 34);
    lv_obj_align(presets, LV_ALIGN_TOP_MID, 0, 178);
    lv_obj_set_flex_flow(presets, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(presets, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    static const int preset_secs[3] = {60, 180, 300};
    static const char * preset_txt[3] = {"1m", "3m", "5m"};
    for(int i = 0; i < 3; i++) {
        g_tm_preset_btns[i] = lv_button_create(presets);
        lv_obj_set_size(g_tm_preset_btns[i], 70, 30);
        lv_obj_set_style_radius(g_tm_preset_btns[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_shadow_width(g_tm_preset_btns[i], 0, 0);
        lv_obj_set_style_border_width(g_tm_preset_btns[i], 1, 0);
        lv_obj_set_style_pad_all(g_tm_preset_btns[i], 0, 0);
        lv_obj_add_event_cb(g_tm_preset_btns[i], tm_preset_cb, LV_EVENT_CLICKED, (void *)(intptr_t)preset_secs[i]);

        g_tm_preset_lbls[i] = lv_label_create(g_tm_preset_btns[i]);
        lv_obj_set_style_text_font(g_tm_preset_lbls[i], &lv_font_montserrat_14, 0);
        lv_label_set_text(g_tm_preset_lbls[i], preset_txt[i]);
        lv_obj_center(g_tm_preset_lbls[i]);
    }

    lv_obj_t * tm_btns = lv_obj_create(g_tm_cont);
    sw_obj_clean_box(tm_btns);
    lv_obj_set_size(tm_btns, 268, 42);
    lv_obj_align(tm_btns, LV_ALIGN_TOP_MID, 0, 224);
    lv_obj_set_flex_flow(tm_btns, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(tm_btns, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    g_tm_btn_start = lv_button_create(tm_btns);
    lv_obj_set_size(g_tm_btn_start, 126, 38);
    lv_obj_set_style_radius(g_tm_btn_start, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_tm_btn_start, 0, 0);
    lv_obj_add_event_cb(g_tm_btn_start, tm_start_cb, LV_EVENT_CLICKED, NULL);
    g_tm_btn_start_lbl = lv_label_create(g_tm_btn_start);
    lv_obj_center(g_tm_btn_start_lbl);

    g_tm_btn_reset = lv_button_create(tm_btns);
    lv_obj_set_size(g_tm_btn_reset, 126, 38);
    lv_obj_set_style_radius(g_tm_btn_reset, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_tm_btn_reset, 0, 0);
    lv_obj_set_style_border_width(g_tm_btn_reset, 1, 0);
    lv_obj_add_event_cb(g_tm_btn_reset, tm_reset_cb, LV_EVENT_CLICKED, NULL);
    g_tm_btn_reset_lbl = lv_label_create(g_tm_btn_reset);
    lv_obj_center(g_tm_btn_reset_lbl);

    refresh_sw_display();
    refresh_tm_display();
    lv_timer_create(sw_timer_cb, 50, NULL);
}

void sw_page_stopwatch_update_i18n(void)
{
    const lv_font_t * f12 = sw_font_text(12);
    const lv_font_t * f14 = sw_font_text(14);

    lv_obj_set_style_text_font(g_tab_sw_lbl, f12, 0);
    lv_label_set_text(g_tab_sw_lbl, sw_tr("碼表", "Stopwatch"));
    lv_obj_set_style_text_font(g_tab_tm_lbl, f12, 0);
    lv_label_set_text(g_tab_tm_lbl, sw_tr("計時器", "Timer"));

    lv_obj_set_style_text_font(g_sw_btn_start_lbl, f14, 0);
    lv_label_set_text(g_sw_btn_start_lbl, g_sw_running ? sw_tr("暫停", "Pause") : sw_tr("開始", "Start"));
    lv_obj_set_style_text_font(g_sw_btn_lap_lbl, f14, 0);
    lv_label_set_text(g_sw_btn_lap_lbl, g_sw_running ? sw_tr("計圈", "Lap") : sw_tr("歸零", "Reset"));

    lv_obj_set_style_text_font(g_tm_status_lbl, f12, 0);
    lv_obj_set_style_text_font(g_tm_btn_start_lbl, f14, 0);
    lv_label_set_text(g_tm_btn_start_lbl, g_tm_running ? sw_tr("暫停", "Pause") : sw_tr("開始", "Start"));
    lv_obj_set_style_text_font(g_tm_btn_reset_lbl, f14, 0);
    lv_label_set_text(g_tm_btn_reset_lbl, sw_tr("重設", "Reset"));

    refresh_tm_display();
    rebuild_laps();
}

void sw_page_stopwatch_update_theme(void)
{
    const sw_palette_t * p = sw_palette_get();

    lv_obj_set_style_bg_color(g_tab_bar, p->card, 0);
    lv_obj_set_style_border_color(g_tab_bar, p->border, 0);

    lv_obj_set_style_text_color(g_sw_time_lbl, p->text_primary, 0);
    lv_obj_set_style_bg_color(g_sw_btn_start, p->success, 0);
    lv_obj_set_style_text_color(g_sw_btn_start_lbl, lv_color_hex(0x0A0E14), 0);
    lv_obj_set_style_bg_color(g_sw_btn_lap, p->card, 0);
    lv_obj_set_style_border_color(g_sw_btn_lap, p->border, 0);
    lv_obj_set_style_text_color(g_sw_btn_lap_lbl, p->text_primary, 0);

    lv_obj_set_style_bg_color(g_lap_list, p->card, 0);
    lv_obj_set_style_border_color(g_lap_list, p->border, 0);

    lv_obj_set_style_arc_color(g_tm_arc, p->card_alt, LV_PART_MAIN);
    lv_obj_set_style_text_color(g_tm_time_lbl, p->text_primary, 0);

    for(int i = 0; i < 3; i++) {
        lv_obj_set_style_bg_color(g_tm_preset_btns[i], p->card, 0);
        lv_obj_set_style_border_color(g_tm_preset_btns[i], p->border, 0);
        lv_obj_set_style_text_color(g_tm_preset_lbls[i], p->text_primary, 0);
    }

    lv_obj_set_style_bg_color(g_tm_btn_start, p->accent, 0);
    lv_obj_set_style_text_color(g_tm_btn_start_lbl, lv_color_hex(0x0A0E14), 0);
    lv_obj_set_style_bg_color(g_tm_btn_reset, p->card, 0);
    lv_obj_set_style_border_color(g_tm_btn_reset, p->border, 0);
    lv_obj_set_style_text_color(g_tm_btn_reset_lbl, p->text_primary, 0);

    refresh_mode_ui();
    refresh_tm_display();
    rebuild_laps();
}
