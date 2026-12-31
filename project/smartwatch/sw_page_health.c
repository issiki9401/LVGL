/**
 * @file sw_page_health.c
 * @brief 健康與運動頁面：活動三環進度條＋即時心率與動態波形折線圖
 */

#include "smartwatch_internal.h"
#include <stdio.h>

static lv_obj_t * g_title_lbl;

/* 活動三環卡片 */
static lv_obj_t * g_ring_card;
static lv_obj_t * g_arc_steps;
static lv_obj_t * g_arc_cal;
static lv_obj_t * g_arc_min;

static lv_obj_t * g_dot_steps;
static lv_obj_t * g_lbl_steps_key;
static lv_obj_t * g_lbl_steps_val;

static lv_obj_t * g_dot_cal;
static lv_obj_t * g_lbl_cal_key;
static lv_obj_t * g_lbl_cal_val;

static lv_obj_t * g_dot_min;
static lv_obj_t * g_lbl_min_key;
static lv_obj_t * g_lbl_min_val;

/* 心率波形卡片 */
static lv_obj_t *          g_hr_card;
static lv_obj_t *          g_hr_dot;
static lv_obj_t *          g_hr_val_lbl;
static lv_obj_t *          g_hr_unit_lbl;
static lv_obj_t *          g_hr_status_lbl;
static lv_obj_t *          g_measure_btn;
static lv_obj_t *          g_measure_btn_lbl;
static lv_obj_t *          g_hr_chart;
static lv_chart_series_t * g_hr_series;

static bool g_measuring = false;
static int  g_measure_ticks = 0;

/* 擬真心率波形（約 30 個循環樣本） */
static int g_wave_idx = 0;
static const int32_t g_hr_pattern[30] = {
    72, 73, 74, 73, 71, 70, 74, 88, 66, 75,
    76, 74, 72, 71, 72, 75, 92, 65, 76, 77,
    75, 73, 72, 74, 73, 86, 67, 74, 73, 72
};

static void measure_btn_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_measuring = true;
    g_measure_ticks = 12; /* 約 5 秒量測動畫 */
    sw_page_health_update_i18n();
}

static void refresh_ring_values(void)
{
    sw_state_t * s = sw_state_get();
    if(!g_arc_steps) return;

    lv_arc_set_value(g_arc_steps, s->steps);
    lv_arc_set_value(g_arc_cal, s->calories);
    lv_arc_set_value(g_arc_min, s->active_min);

    lv_label_set_text_fmt(g_lbl_steps_val, "%d / %d", (int)s->steps, (int)s->steps_goal);
    lv_label_set_text_fmt(g_lbl_cal_val, "%d kcal", (int)s->calories);
    lv_label_set_text_fmt(g_lbl_min_val, "%d / %d min", (int)s->active_min, (int)s->active_min_goal);
}

/* 400ms 心率波形推進定時器 */
static void hr_wave_timer_cb(lv_timer_t * timer)
{
    LV_UNUSED(timer);
    if(!g_hr_chart || !g_hr_series) return;

    sw_state_t * s = sw_state_get();
    int32_t val = g_hr_pattern[g_wave_idx % 30];
    g_wave_idx++;

    if(g_measuring) {
        val += 4 + (int32_t)lv_rand(-2, 3);
        g_measure_ticks--;
        if(g_measure_ticks <= 0) {
            g_measuring = false;
            s->heart_rate = 72 + (int32_t)lv_rand(0, 9);
            sw_page_health_update_i18n();
        }
    } else if(g_wave_idx % 10 == 0) {
        s->heart_rate = 71 + (int32_t)lv_rand(0, 7);
    }

    lv_chart_set_next_value(g_hr_chart, g_hr_series, val);
    lv_label_set_text_fmt(g_hr_val_lbl, "%d", (int)s->heart_rate);
}

static lv_obj_t * create_ring_arc(lv_obj_t * parent, int32_t size, int32_t max_val, int32_t val)
{
    lv_obj_t * arc = lv_arc_create(parent);
    lv_obj_set_size(arc, size, size);
    lv_arc_set_range(arc, 0, max_val);
    lv_arc_set_value(arc, val);
    lv_arc_set_rotation(arc, 270);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_obj_set_style_arc_width(arc, 8, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
    lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_center(arc);
    return arc;
}

static void create_legend_row(lv_obj_t * parent, int32_t y,
                              lv_obj_t ** out_dot, lv_obj_t ** out_key, lv_obj_t ** out_val)
{
    lv_obj_t * dot = lv_obj_create(parent);
    sw_obj_clean_box(dot);
    lv_obj_set_size(dot, 8, 8);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_pos(dot, 128, y + 5);

    lv_obj_t * key = lv_label_create(parent);
    lv_obj_set_pos(key, 142, y);

    lv_obj_t * val = lv_label_create(parent);
    lv_obj_set_style_text_font(val, &lv_font_montserrat_12, 0);
    lv_obj_set_pos(val, 142, y + 17);

    *out_dot = dot;
    *out_key = key;
    *out_val = val;
}

void sw_page_health_create(lv_obj_t * parent)
{
    sw_state_t * s = sw_state_get();

    /* 頁面標題 */
    g_title_lbl = lv_label_create(parent);
    lv_obj_align(g_title_lbl, LV_ALIGN_TOP_LEFT, 22, 16);

    /* 上方活動三環卡片 */
    g_ring_card = lv_obj_create(parent);
    sw_obj_clean_box(g_ring_card);
    lv_obj_set_size(g_ring_card, 286, 124);
    lv_obj_set_style_radius(g_ring_card, 18, 0);
    lv_obj_set_style_border_width(g_ring_card, 1, 0);
    lv_obj_set_style_bg_opa(g_ring_card, LV_OPA_COVER, 0);
    lv_obj_align(g_ring_card, LV_ALIGN_TOP_MID, 0, 48);

    lv_obj_t * ring_box = lv_obj_create(g_ring_card);
    sw_obj_clean_box(ring_box);
    lv_obj_set_size(ring_box, 108, 108);
    lv_obj_align(ring_box, LV_ALIGN_LEFT_MID, 10, 0);

    g_arc_steps = create_ring_arc(ring_box, 104, s->steps_goal, s->steps);
    g_arc_cal   = create_ring_arc(ring_box, 78, s->calories_goal, s->calories);
    g_arc_min   = create_ring_arc(ring_box, 52, s->active_min_goal, s->active_min);

    create_legend_row(g_ring_card, 12, &g_dot_steps, &g_lbl_steps_key, &g_lbl_steps_val);
    create_legend_row(g_ring_card, 48, &g_dot_cal,   &g_lbl_cal_key,   &g_lbl_cal_val);
    create_legend_row(g_ring_card, 84, &g_dot_min,   &g_lbl_min_key,   &g_lbl_min_val);

    /* 下方心率與折線圖卡片 */
    g_hr_card = lv_obj_create(parent);
    sw_obj_clean_box(g_hr_card);
    lv_obj_set_size(g_hr_card, 286, 152);
    lv_obj_set_style_radius(g_hr_card, 18, 0);
    lv_obj_set_style_border_width(g_hr_card, 1, 0);
    lv_obj_set_style_bg_opa(g_hr_card, LV_OPA_COVER, 0);
    lv_obj_align(g_hr_card, LV_ALIGN_TOP_MID, 0, 182);

    g_hr_dot = lv_obj_create(g_hr_card);
    sw_obj_clean_box(g_hr_dot);
    lv_obj_set_size(g_hr_dot, 10, 10);
    lv_obj_set_style_radius(g_hr_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(g_hr_dot, LV_OPA_COVER, 0);
    lv_obj_set_pos(g_hr_dot, 14, 18);

    g_hr_val_lbl = lv_label_create(g_hr_card);
    lv_obj_set_style_text_font(g_hr_val_lbl, &lv_font_montserrat_30, 0);
    lv_label_set_text_fmt(g_hr_val_lbl, "%d", (int)s->heart_rate);
    lv_obj_set_pos(g_hr_val_lbl, 30, 8);

    g_hr_unit_lbl = lv_label_create(g_hr_card);
    lv_obj_set_style_text_font(g_hr_unit_lbl, &lv_font_montserrat_12, 0);
    lv_label_set_text(g_hr_unit_lbl, "BPM");
    lv_obj_align_to(g_hr_unit_lbl, g_hr_val_lbl, LV_ALIGN_OUT_RIGHT_BOTTOM, 4, -5);

    g_hr_status_lbl = lv_label_create(g_hr_card);
    lv_obj_set_pos(g_hr_status_lbl, 14, 42);

    g_measure_btn = lv_button_create(g_hr_card);
    lv_obj_set_size(g_measure_btn, 84, 30);
    lv_obj_set_style_radius(g_measure_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_measure_btn, 0, 0);
    lv_obj_set_style_pad_all(g_measure_btn, 0, 0);
    lv_obj_align(g_measure_btn, LV_ALIGN_TOP_RIGHT, -12, 14);
    lv_obj_add_event_cb(g_measure_btn, measure_btn_cb, LV_EVENT_CLICKED, NULL);

    g_measure_btn_lbl = lv_label_create(g_measure_btn);
    lv_obj_center(g_measure_btn_lbl);

    /* 動態心率折線圖 */
    g_hr_chart = lv_chart_create(g_hr_card);
    lv_obj_set_size(g_hr_chart, 258, 76);
    lv_obj_align(g_hr_chart, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_chart_set_type(g_hr_chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(g_hr_chart, 30);
    lv_chart_set_range(g_hr_chart, LV_CHART_AXIS_PRIMARY_Y, 58, 102);
    lv_chart_set_div_line_count(g_hr_chart, 3, 0);
    lv_obj_set_style_size(g_hr_chart, 0, 0, LV_PART_INDICATOR);
    lv_obj_set_style_line_width(g_hr_chart, 2, LV_PART_ITEMS);
    lv_obj_set_style_border_width(g_hr_chart, 0, 0);
    lv_obj_set_style_radius(g_hr_chart, 10, 0);
    lv_obj_set_style_pad_all(g_hr_chart, 4, 0);

    g_hr_series = lv_chart_add_series(g_hr_chart, lv_color_hex(0xFF4D6D), LV_CHART_AXIS_PRIMARY_Y);
    for(int i = 0; i < 30; i++) {
        lv_chart_set_next_value(g_hr_chart, g_hr_series, g_hr_pattern[i]);
    }

    refresh_ring_values();
    lv_timer_create(hr_wave_timer_cb, 400, NULL);
}

void sw_page_health_update_i18n(void)
{
    const lv_font_t * f12 = sw_font_text(12);
    const lv_font_t * f16 = sw_font_text(16);

    lv_obj_set_style_text_font(g_title_lbl, f16, 0);
    lv_label_set_text(g_title_lbl, sw_tr("健康與運動", "Health & Fitness"));

    lv_obj_set_style_text_font(g_lbl_steps_key, f12, 0);
    lv_label_set_text(g_lbl_steps_key, sw_tr("步數", "Steps"));

    lv_obj_set_style_text_font(g_lbl_cal_key, f12, 0);
    lv_label_set_text(g_lbl_cal_key, sw_tr("消耗熱量", "Calories"));

    lv_obj_set_style_text_font(g_lbl_min_key, f12, 0);
    lv_label_set_text(g_lbl_min_key, sw_tr("活動時間", "Active Min"));

    lv_obj_set_style_text_font(g_hr_status_lbl, f12, 0);
    lv_label_set_text(g_hr_status_lbl,
                      g_measuring ? sw_tr("即時量測中...", "Measuring...") : sw_tr("靜息心率・正常", "Resting · Normal"));

    lv_obj_set_style_text_font(g_measure_btn_lbl, f12, 0);
    lv_label_set_text(g_measure_btn_lbl,
                      g_measuring ? sw_tr("量測中", "Active") : sw_tr("測量", "Measure"));

    refresh_ring_values();
}

void sw_page_health_update_theme(void)
{
    const sw_palette_t * p = sw_palette_get();

    lv_obj_set_style_text_color(g_title_lbl, p->text_primary, 0);

    lv_obj_set_style_bg_color(g_ring_card, p->card, 0);
    lv_obj_set_style_border_color(g_ring_card, p->border, 0);

    lv_obj_set_style_arc_color(g_arc_steps, p->card_alt, LV_PART_MAIN);
    lv_obj_set_style_arc_color(g_arc_steps, p->success, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(g_arc_cal, p->card_alt, LV_PART_MAIN);
    lv_obj_set_style_arc_color(g_arc_cal, p->warning, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(g_arc_min, p->card_alt, LV_PART_MAIN);
    lv_obj_set_style_arc_color(g_arc_min, p->accent, LV_PART_INDICATOR);

    lv_obj_set_style_bg_color(g_dot_steps, p->success, 0);
    lv_obj_set_style_bg_color(g_dot_cal, p->warning, 0);
    lv_obj_set_style_bg_color(g_dot_min, p->accent, 0);

    lv_obj_set_style_text_color(g_lbl_steps_key, p->text_secondary, 0);
    lv_obj_set_style_text_color(g_lbl_cal_key, p->text_secondary, 0);
    lv_obj_set_style_text_color(g_lbl_min_key, p->text_secondary, 0);
    lv_obj_set_style_text_color(g_lbl_steps_val, p->text_primary, 0);
    lv_obj_set_style_text_color(g_lbl_cal_val, p->text_primary, 0);
    lv_obj_set_style_text_color(g_lbl_min_val, p->text_primary, 0);

    lv_obj_set_style_bg_color(g_hr_card, p->card, 0);
    lv_obj_set_style_border_color(g_hr_card, p->border, 0);
    lv_obj_set_style_bg_color(g_hr_dot, p->danger, 0);
    lv_obj_set_style_text_color(g_hr_val_lbl, p->text_primary, 0);
    lv_obj_set_style_text_color(g_hr_unit_lbl, p->text_secondary, 0);
    lv_obj_set_style_text_color(g_hr_status_lbl, p->text_secondary, 0);

    lv_obj_set_style_bg_color(g_measure_btn, p->danger, 0);
    lv_obj_set_style_text_color(g_measure_btn_lbl, lv_color_hex(0xFFFFFF), 0);

    lv_obj_set_style_bg_color(g_hr_chart, p->card_alt, 0);
    lv_obj_set_style_line_color(g_hr_chart, p->border, LV_PART_MAIN);
    lv_chart_set_series_color(g_hr_chart, g_hr_series, p->danger);
}

void sw_page_health_tick(void)
{
    refresh_ring_values();
}
