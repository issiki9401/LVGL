/**
 * @file sw_page_watchface.c
 * @brief 主錶盤頁面：支援「數位運動風」與「指針經典風」雙錶盤即時切換
 */

#include "smartwatch_internal.h"
#include <stdio.h>
#include <time.h>

/* 頂部共用狀態列元件 */
static lv_obj_t * g_icon_bt;
static lv_obj_t * g_icon_dnd;
static lv_obj_t * g_notif_badge;
static lv_obj_t * g_notif_lbl;
static lv_obj_t * g_icon_bat;
static lv_obj_t * g_bat_lbl;

/* 數位錶盤元件 */
static lv_obj_t * g_digital_cont;
static lv_obj_t * g_time_hm_lbl;
static lv_obj_t * g_time_sec_lbl;
static lv_obj_t * g_date_lbl;
static lv_obj_t * g_step_card;
static lv_obj_t * g_step_arc;
static lv_obj_t * g_step_val_lbl;
static lv_obj_t * g_step_title_lbl;
static lv_obj_t * g_hr_card;
static lv_obj_t * g_hr_icon_lbl;
static lv_obj_t * g_hr_val_lbl;
static lv_obj_t * g_hr_title_lbl;
static lv_obj_t * g_cal_card;
static lv_obj_t * g_cal_bar;
static lv_obj_t * g_cal_val_lbl;
static lv_obj_t * g_cal_title_lbl;
static lv_obj_t * g_btn_to_analog;
static lv_obj_t * g_btn_to_analog_lbl;

/* 指針錶盤元件 */
static lv_obj_t *          g_analog_cont;
static lv_obj_t *          g_scale;
static lv_obj_t *          g_hour_hand;
static lv_obj_t *          g_min_hand;
static lv_obj_t *          g_sec_hand;
static lv_obj_t *          g_center_cap;
static lv_obj_t *          g_analog_date_box;
static lv_obj_t *          g_analog_date_lbl;
static lv_obj_t *          g_analog_sub_lbl;
static lv_obj_t *          g_btn_to_digital;
static lv_obj_t *          g_btn_to_digital_lbl;
static lv_point_precise_t  g_hour_pts[2];
static lv_point_precise_t  g_min_pts[2];
static lv_point_precise_t  g_sec_pts[2];

/* 取得目前系統時間 */
static void get_now(struct tm * out)
{
    time_t t = time(NULL);
    struct tm * info = localtime(&t);
    if(info != NULL) {
        *out = *info;
    } else {
        out->tm_year = 126;
        out->tm_mon  = 11;
        out->tm_mday = 31;
        out->tm_wday = 4;
        out->tm_hour = 9;
        out->tm_min  = 30;
        out->tm_sec  = 0;
    }
}

static void toggle_face_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_state_t * s = sw_state_get();
    sw_set_face((s->face == SW_FACE_DIGITAL) ? SW_FACE_ANALOG : SW_FACE_DIGITAL);
}

static void update_time_and_data(void)
{
    sw_state_t * s = sw_state_get();
    struct tm now;
    get_now(&now);

    static const char * wday_zh[7] = {"日", "一", "二", "三", "四", "五", "六"};
    static const char * wday_en[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char * mon_en[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

    if(g_time_hm_lbl) {
        lv_label_set_text_fmt(g_time_hm_lbl, "%02d:%02d", now.tm_hour, now.tm_min);
    }
    if(g_time_sec_lbl) {
        lv_label_set_text_fmt(g_time_sec_lbl, ":%02d", now.tm_sec);
    }
    if(g_date_lbl) {
        if(s->lang == SW_LANG_ZH) {
            lv_label_set_text_fmt(g_date_lbl, "%d月%d日 星期%s",
                                  now.tm_mon + 1, now.tm_mday, wday_zh[now.tm_wday % 7]);
        } else {
            lv_label_set_text_fmt(g_date_lbl, "%s, %s %d",
                                  wday_en[now.tm_wday % 7], mon_en[now.tm_mon % 12], now.tm_mday);
        }
    }

    if(g_step_arc) {
        lv_arc_set_value(g_step_arc, s->steps);
    }
    if(g_step_val_lbl) {
        lv_label_set_text_fmt(g_step_val_lbl, "%d", (int)s->steps);
    }
    if(g_hr_val_lbl) {
        lv_label_set_text_fmt(g_hr_val_lbl, "%d", (int)s->heart_rate);
    }
    if(g_cal_bar) {
        lv_bar_set_value(g_cal_bar, s->calories, LV_ANIM_OFF);
    }
    if(g_cal_val_lbl) {
        lv_label_set_text_fmt(g_cal_val_lbl, "%d", (int)s->calories);
    }

    /* 更新指針錶盤 */
    if(g_scale && g_hour_hand && g_min_hand && g_sec_hand) {
        int32_t hour_val = (now.tm_hour % 12) * 5 + (now.tm_min / 12);
        lv_scale_set_line_needle_value(g_scale, g_hour_hand, 50, hour_val);
        lv_scale_set_line_needle_value(g_scale, g_min_hand, 74, now.tm_min);
        lv_scale_set_line_needle_value(g_scale, g_sec_hand, 86, now.tm_sec);
    }
    if(g_analog_date_lbl) {
        lv_label_set_text_fmt(g_analog_date_lbl, "%s %d", wday_en[now.tm_wday % 7], now.tm_mday);
    }
    if(g_analog_sub_lbl) {
        lv_label_set_text_fmt(g_analog_sub_lbl, "%d  |  %d BPM", (int)s->steps, (int)s->heart_rate);
    }
}

void sw_page_watchface_update_status(void)
{
    sw_state_t * s = sw_state_get();
    const sw_palette_t * p = sw_palette_get();

    if(g_icon_bt) {
        lv_obj_set_style_text_color(g_icon_bt, s->bt_on ? p->accent : p->text_secondary, 0);
        lv_obj_set_style_opa(g_icon_bt, s->bt_on ? LV_OPA_COVER : LV_OPA_40, 0);
    }
    if(g_icon_dnd) {
        if(s->dnd_on) {
            lv_obj_remove_flag(g_icon_dnd, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_text_color(g_icon_dnd, p->accent_alt, 0);
        } else {
            lv_obj_add_flag(g_icon_dnd, LV_OBJ_FLAG_HIDDEN);
        }
    }
    if(g_notif_badge && g_notif_lbl) {
        if(s->unread_notifs > 0) {
            lv_obj_remove_flag(g_notif_badge, LV_OBJ_FLAG_HIDDEN);
            lv_label_set_text_fmt(g_notif_lbl, "%d", (int)s->unread_notifs);
            lv_obj_align(g_notif_badge, LV_ALIGN_LEFT_MID, s->dnd_on ? 42 : 22, 0);
        } else {
            lv_obj_add_flag(g_notif_badge, LV_OBJ_FLAG_HIDDEN);
        }
    }
    if(g_icon_bat) {
        const char * sym = LV_SYMBOL_BATTERY_FULL;
        if(s->battery_pct < 25)      sym = LV_SYMBOL_BATTERY_EMPTY;
        else if(s->battery_pct < 50) sym = LV_SYMBOL_BATTERY_1;
        else if(s->battery_pct < 75) sym = LV_SYMBOL_BATTERY_2;
        else if(s->battery_pct < 90) sym = LV_SYMBOL_BATTERY_3;
        lv_label_set_text(g_icon_bat, sym);
        lv_obj_set_style_text_color(g_icon_bat, (s->battery_pct < 25) ? p->danger : p->success, 0);
    }
    if(g_bat_lbl) {
        lv_label_set_text_fmt(g_bat_lbl, "%d%%", (int)s->battery_pct);
        lv_obj_set_style_text_color(g_bat_lbl, p->text_secondary, 0);
    }
}

/* 建立底部風格切換膠囊按鈕 */
static lv_obj_t * create_face_switch_btn(lv_obj_t * parent, lv_obj_t ** out_lbl)
{
    lv_obj_t * btn = lv_button_create(parent);
    lv_obj_set_size(btn, 128, 28);
    lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -24);
    lv_obj_add_event_cb(btn, toggle_face_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * lbl = lv_label_create(btn);
    lv_obj_center(lbl);
    *out_lbl = lbl;
    return btn;
}

void sw_page_watchface_create(lv_obj_t * parent)
{
    sw_state_t * s = sw_state_get();

    /* ── 數位錶盤容器 ── */
    g_digital_cont = lv_obj_create(parent);
    sw_obj_clean_box(g_digital_cont);
    lv_obj_set_size(g_digital_cont, SW_W, SW_H);

    /* 大時間顯示 */
    g_time_hm_lbl = lv_label_create(g_digital_cont);
    lv_obj_set_style_text_font(g_time_hm_lbl, &lv_font_montserrat_48, 0);
    lv_label_set_text(g_time_hm_lbl, "09:30");
    lv_obj_align(g_time_hm_lbl, LV_ALIGN_TOP_MID, -22, 66);

    g_time_sec_lbl = lv_label_create(g_digital_cont);
    lv_obj_set_style_text_font(g_time_sec_lbl, &lv_font_montserrat_22, 0);
    lv_label_set_text(g_time_sec_lbl, ":00");
    lv_obj_align_to(g_time_sec_lbl, g_time_hm_lbl, LV_ALIGN_OUT_RIGHT_BOTTOM, 4, -7);

    /* 日期與星期 */
    g_date_lbl = lv_label_create(g_digital_cont);
    lv_obj_set_width(g_date_lbl, 260);
    lv_obj_set_style_text_align(g_date_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(g_date_lbl, LV_ALIGN_TOP_MID, 0, 128);

    /* 底部 3 格並排數據卡：步數 / 心率 / 卡路里 */
    lv_obj_t * row = lv_obj_create(g_digital_cont);
    sw_obj_clean_box(row);
    lv_obj_set_size(row, 286, 108);
    lv_obj_align(row, LV_ALIGN_TOP_MID, 0, 174);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 7, 0);

    /* 卡片 1：步數 */
    g_step_card = lv_obj_create(row);
    sw_obj_clean_box(g_step_card);
    lv_obj_set_size(g_step_card, 90, 102);
    lv_obj_set_style_radius(g_step_card, 16, 0);
    lv_obj_set_style_border_width(g_step_card, 1, 0);
    lv_obj_set_style_bg_opa(g_step_card, LV_OPA_COVER, 0);

    g_step_arc = lv_arc_create(g_step_card);
    lv_obj_set_size(g_step_arc, 54, 54);
    lv_arc_set_range(g_step_arc, 0, s->steps_goal);
    lv_arc_set_value(g_step_arc, s->steps);
    lv_arc_set_rotation(g_step_arc, 270);
    lv_arc_set_bg_angles(g_step_arc, 0, 360);
    lv_obj_set_style_arc_width(g_step_arc, 5, LV_PART_MAIN);
    lv_obj_set_style_arc_width(g_step_arc, 5, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(g_step_arc, true, LV_PART_INDICATOR);
    lv_obj_remove_style(g_step_arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(g_step_arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(g_step_arc, LV_ALIGN_TOP_MID, 0, 12);

    g_step_val_lbl = lv_label_create(g_step_card);
    lv_obj_set_style_text_font(g_step_val_lbl, &lv_font_montserrat_14, 0);
    lv_label_set_text_fmt(g_step_val_lbl, "%d", (int)s->steps);
    lv_obj_align(g_step_val_lbl, LV_ALIGN_TOP_MID, 0, 31);

    g_step_title_lbl = lv_label_create(g_step_card);
    lv_obj_align(g_step_title_lbl, LV_ALIGN_BOTTOM_MID, 0, -10);

    /* 卡片 2：心率 */
    g_hr_card = lv_obj_create(row);
    sw_obj_clean_box(g_hr_card);
    lv_obj_set_size(g_hr_card, 90, 102);
    lv_obj_set_style_radius(g_hr_card, 16, 0);
    lv_obj_set_style_border_width(g_hr_card, 1, 0);
    lv_obj_set_style_bg_opa(g_hr_card, LV_OPA_COVER, 0);

    g_hr_icon_lbl = lv_label_create(g_hr_card);
    lv_obj_set_style_text_font(g_hr_icon_lbl, &lv_font_montserrat_20, 0);
    lv_label_set_text(g_hr_icon_lbl, LV_SYMBOL_CHARGE);
    lv_obj_align(g_hr_icon_lbl, LV_ALIGN_TOP_MID, 0, 12);

    g_hr_val_lbl = lv_label_create(g_hr_card);
    lv_obj_set_style_text_font(g_hr_val_lbl, &lv_font_montserrat_26, 0);
    lv_label_set_text_fmt(g_hr_val_lbl, "%d", (int)s->heart_rate);
    lv_obj_align(g_hr_val_lbl, LV_ALIGN_TOP_MID, 0, 40);

    g_hr_title_lbl = lv_label_create(g_hr_card);
    lv_obj_align(g_hr_title_lbl, LV_ALIGN_BOTTOM_MID, 0, -10);

    /* 卡片 3：卡路里 */
    g_cal_card = lv_obj_create(row);
    sw_obj_clean_box(g_cal_card);
    lv_obj_set_size(g_cal_card, 90, 102);
    lv_obj_set_style_radius(g_cal_card, 16, 0);
    lv_obj_set_style_border_width(g_cal_card, 1, 0);
    lv_obj_set_style_bg_opa(g_cal_card, LV_OPA_COVER, 0);

    g_cal_val_lbl = lv_label_create(g_cal_card);
    lv_obj_set_style_text_font(g_cal_val_lbl, &lv_font_montserrat_24, 0);
    lv_label_set_text_fmt(g_cal_val_lbl, "%d", (int)s->calories);
    lv_obj_align(g_cal_val_lbl, LV_ALIGN_TOP_MID, 0, 18);

    g_cal_bar = lv_bar_create(g_cal_card);
    lv_obj_set_size(g_cal_bar, 68, 7);
    lv_bar_set_range(g_cal_bar, 0, s->calories_goal);
    lv_bar_set_value(g_cal_bar, s->calories, LV_ANIM_OFF);
    lv_obj_set_style_radius(g_cal_bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(g_cal_bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    lv_obj_align(g_cal_bar, LV_ALIGN_TOP_MID, 0, 56);

    g_cal_title_lbl = lv_label_create(g_cal_card);
    lv_obj_align(g_cal_title_lbl, LV_ALIGN_BOTTOM_MID, 0, -10);

    /* 切換至指針錶盤按鈕 */
    g_btn_to_analog = create_face_switch_btn(g_digital_cont, &g_btn_to_analog_lbl);

    /* ── 指針錶盤容器（對齊 LVGL 官網 Demo 風格） ── */
    g_analog_cont = lv_obj_create(parent);
    sw_obj_clean_box(g_analog_cont);
    lv_obj_set_size(g_analog_cont, SW_W, SW_H);
    lv_obj_add_flag(g_analog_cont, LV_OBJ_FLAG_HIDDEN);

    g_scale = lv_scale_create(g_analog_cont);
    lv_obj_set_size(g_scale, 232, 232);
    lv_scale_set_mode(g_scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_label_show(g_scale, true);
    lv_scale_set_total_tick_count(g_scale, 61);
    lv_scale_set_major_tick_every(g_scale, 5);
    lv_scale_set_range(g_scale, 0, 60);
    lv_scale_set_angle_range(g_scale, 360);
    lv_scale_set_rotation(g_scale, 270);
    lv_obj_set_style_radius(g_scale, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_clip_corner(g_scale, true, 0);
    lv_obj_set_style_bg_opa(g_scale, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(g_scale, 2, 0);
    lv_obj_set_style_pad_all(g_scale, 0, 0);
    lv_obj_set_style_length(g_scale, 8, LV_PART_INDICATOR);
    lv_obj_set_style_line_width(g_scale, 2, LV_PART_INDICATOR);
    lv_obj_set_style_text_font(g_scale, &lv_font_montserrat_12, LV_PART_INDICATOR);
    lv_obj_set_style_length(g_scale, 4, LV_PART_ITEMS);
    lv_obj_set_style_line_width(g_scale, 1, LV_PART_ITEMS);
    lv_obj_set_style_arc_width(g_scale, 0, LV_PART_MAIN);
    lv_obj_align(g_scale, LV_ALIGN_TOP_MID, 0, 44);

    static const char * hour_ticks[] = {
        "12", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", NULL
    };
    lv_scale_set_text_src(g_scale, hour_ticks);

    /* 錶盤內嵌日期小視窗 */
    g_analog_date_box = lv_obj_create(g_scale);
    sw_obj_clean_box(g_analog_date_box);
    lv_obj_set_size(g_analog_date_box, 54, 22);
    lv_obj_set_style_radius(g_analog_date_box, 6, 0);
    lv_obj_set_style_border_width(g_analog_date_box, 1, 0);
    lv_obj_set_style_bg_opa(g_analog_date_box, LV_OPA_COVER, 0);
    lv_obj_align(g_analog_date_box, LV_ALIGN_CENTER, 46, 0);

    g_analog_date_lbl = lv_label_create(g_analog_date_box);
    lv_obj_set_style_text_font(g_analog_date_lbl, &lv_font_montserrat_12, 0);
    lv_label_set_text(g_analog_date_lbl, "Thu 31");
    lv_obj_center(g_analog_date_lbl);

    /* 錶盤內嵌步數/心率微字 */
    g_analog_sub_lbl = lv_label_create(g_scale);
    lv_obj_set_style_text_font(g_analog_sub_lbl, &lv_font_montserrat_12, 0);
    lv_label_set_text(g_analog_sub_lbl, "7842  |  74 BPM");
    lv_obj_align(g_analog_sub_lbl, LV_ALIGN_CENTER, 0, 38);

    /* 指針（使用 mutable 點陣列，避免定時器重複配置記憶體） */
    g_hour_hand = lv_line_create(g_scale);
    lv_line_set_points_mutable(g_hour_hand, g_hour_pts, 2);
    lv_obj_set_style_line_width(g_hour_hand, 5, 0);
    lv_obj_set_style_line_rounded(g_hour_hand, true, 0);

    g_min_hand = lv_line_create(g_scale);
    lv_line_set_points_mutable(g_min_hand, g_min_pts, 2);
    lv_obj_set_style_line_width(g_min_hand, 3, 0);
    lv_obj_set_style_line_rounded(g_min_hand, true, 0);

    g_sec_hand = lv_line_create(g_scale);
    lv_line_set_points_mutable(g_sec_hand, g_sec_pts, 2);
    lv_obj_set_style_line_width(g_sec_hand, 2, 0);
    lv_obj_set_style_line_rounded(g_sec_hand, true, 0);

    /* 中心軸心圓蓋（置於所有指針之上） */
    g_center_cap = lv_obj_create(g_scale);
    sw_obj_clean_box(g_center_cap);
    lv_obj_set_size(g_center_cap, 12, 12);
    lv_obj_set_style_radius(g_center_cap, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(g_center_cap, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(g_center_cap, 2, 0);
    lv_obj_center(g_center_cap);
    lv_obj_move_foreground(g_center_cap);

    g_btn_to_digital = create_face_switch_btn(g_analog_cont, &g_btn_to_digital_lbl);

    /* ── 頂部共用狀態列（置於兩錶盤之上） ── */
    lv_obj_t * status_bar = lv_obj_create(parent);
    sw_obj_clean_box(status_bar);
    lv_obj_set_size(status_bar, 276, 24);
    lv_obj_align(status_bar, LV_ALIGN_TOP_MID, 0, 12);

    g_icon_bt = lv_label_create(status_bar);
    lv_obj_set_style_text_font(g_icon_bt, &lv_font_montserrat_14, 0);
    lv_label_set_text(g_icon_bt, LV_SYMBOL_BLUETOOTH);
    lv_obj_align(g_icon_bt, LV_ALIGN_LEFT_MID, 0, 0);

    g_icon_dnd = lv_label_create(status_bar);
    lv_obj_set_style_text_font(g_icon_dnd, &lv_font_montserrat_14, 0);
    lv_label_set_text(g_icon_dnd, LV_SYMBOL_BELL);
    lv_obj_align(g_icon_dnd, LV_ALIGN_LEFT_MID, 20, 0);

    g_notif_badge = lv_obj_create(status_bar);
    sw_obj_clean_box(g_notif_badge);
    lv_obj_set_size(g_notif_badge, 20, 16);
    lv_obj_set_style_radius(g_notif_badge, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(g_notif_badge, LV_OPA_COVER, 0);
    lv_obj_align(g_notif_badge, LV_ALIGN_LEFT_MID, 42, 0);

    g_notif_lbl = lv_label_create(g_notif_badge);
    lv_obj_set_style_text_font(g_notif_lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(g_notif_lbl, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(g_notif_lbl);

    g_bat_lbl = lv_label_create(status_bar);
    lv_obj_set_style_text_font(g_bat_lbl, &lv_font_montserrat_12, 0);
    lv_obj_align(g_bat_lbl, LV_ALIGN_RIGHT_MID, -26, 0);

    g_icon_bat = lv_label_create(status_bar);
    lv_obj_set_style_text_font(g_icon_bat, &lv_font_montserrat_16, 0);
    lv_obj_align(g_icon_bat, LV_ALIGN_RIGHT_MID, 0, 0);

    update_time_and_data();
    sw_page_watchface_update_status();
}

void sw_page_watchface_update_face(void)
{
    sw_state_t * s = sw_state_get();
    if(!g_digital_cont || !g_analog_cont) return;

    if(s->face == SW_FACE_DIGITAL) {
        lv_obj_remove_flag(g_digital_cont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(g_analog_cont, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(g_digital_cont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_analog_cont, LV_OBJ_FLAG_HIDDEN);
    }
    update_time_and_data();
}

void sw_page_watchface_update_i18n(void)
{
    const lv_font_t * f12 = sw_font_text(12);
    const lv_font_t * f14 = sw_font_text(14);
    const lv_font_t * f16 = sw_font_text(16);

    if(g_date_lbl) {
        lv_obj_set_style_text_font(g_date_lbl, f16, 0);
    }
    if(g_step_title_lbl) {
        lv_obj_set_style_text_font(g_step_title_lbl, f12, 0);
        lv_label_set_text(g_step_title_lbl, sw_tr("步數", "Steps"));
    }
    if(g_hr_title_lbl) {
        lv_obj_set_style_text_font(g_hr_title_lbl, f12, 0);
        lv_label_set_text(g_hr_title_lbl, sw_tr("心率 BPM", "HR BPM"));
    }
    if(g_cal_title_lbl) {
        lv_obj_set_style_text_font(g_cal_title_lbl, f12, 0);
        lv_label_set_text(g_cal_title_lbl, sw_tr("卡路里", "kcal"));
    }
    if(g_btn_to_analog_lbl) {
        lv_obj_set_style_text_font(g_btn_to_analog_lbl, f12, 0);
        lv_label_set_text(g_btn_to_analog_lbl, sw_tr("切換指針錶盤", "Analog Face"));
    }
    if(g_btn_to_digital_lbl) {
        lv_obj_set_style_text_font(g_btn_to_digital_lbl, f12, 0);
        lv_label_set_text(g_btn_to_digital_lbl, sw_tr("切換數位錶盤", "Digital Face"));
    }
    (void)f14;
    update_time_and_data();
}

void sw_page_watchface_update_theme(void)
{
    const sw_palette_t * p = sw_palette_get();

    lv_obj_set_style_text_color(g_time_hm_lbl, p->text_primary, 0);
    lv_obj_set_style_text_color(g_time_sec_lbl, p->accent, 0);
    lv_obj_set_style_text_color(g_date_lbl, p->text_secondary, 0);

    lv_obj_t * cards[3] = {g_step_card, g_hr_card, g_cal_card};
    for(int i = 0; i < 3; i++) {
        lv_obj_set_style_bg_color(cards[i], p->card, 0);
        lv_obj_set_style_border_color(cards[i], p->border, 0);
    }

    lv_obj_set_style_arc_color(g_step_arc, p->card_alt, LV_PART_MAIN);
    lv_obj_set_style_arc_color(g_step_arc, p->accent, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(g_step_val_lbl, p->text_primary, 0);
    lv_obj_set_style_text_color(g_step_title_lbl, p->text_secondary, 0);

    lv_obj_set_style_text_color(g_hr_icon_lbl, p->danger, 0);
    lv_obj_set_style_text_color(g_hr_val_lbl, p->text_primary, 0);
    lv_obj_set_style_text_color(g_hr_title_lbl, p->text_secondary, 0);

    lv_obj_set_style_text_color(g_cal_val_lbl, p->warning, 0);
    lv_obj_set_style_bg_color(g_cal_bar, p->card_alt, LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_cal_bar, p->warning, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(g_cal_title_lbl, p->text_secondary, 0);

    lv_obj_t * btns[2] = {g_btn_to_analog, g_btn_to_digital};
    lv_obj_t * blbls[2] = {g_btn_to_analog_lbl, g_btn_to_digital_lbl};
    for(int i = 0; i < 2; i++) {
        lv_obj_set_style_bg_color(btns[i], p->card, 0);
        lv_obj_set_style_border_color(btns[i], p->border, 0);
        lv_obj_set_style_text_color(blbls[i], p->accent, 0);
    }

    /* 指針錶盤配色 */
    lv_obj_set_style_bg_color(g_scale, p->card, 0);
    lv_obj_set_style_border_color(g_scale, p->border, 0);
    lv_obj_set_style_line_color(g_scale, p->accent, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(g_scale, p->text_primary, LV_PART_INDICATOR);
    lv_obj_set_style_line_color(g_scale, p->text_secondary, LV_PART_ITEMS);

    lv_obj_set_style_bg_color(g_analog_date_box, p->card_alt, 0);
    lv_obj_set_style_border_color(g_analog_date_box, p->border, 0);
    lv_obj_set_style_text_color(g_analog_date_lbl, p->text_primary, 0);
    lv_obj_set_style_text_color(g_analog_sub_lbl, p->text_secondary, 0);

    lv_obj_set_style_line_color(g_hour_hand, p->text_primary, 0);
    lv_obj_set_style_line_color(g_min_hand, p->accent, 0);
    lv_obj_set_style_line_color(g_sec_hand, p->warning, 0);
    lv_obj_set_style_bg_color(g_center_cap, p->bg, 0);
    lv_obj_set_style_border_color(g_center_cap, p->warning, 0);

    lv_obj_set_style_bg_color(g_notif_badge, p->danger, 0);
    sw_page_watchface_update_status();
}

void sw_page_watchface_tick(void)
{
    update_time_and_data();
}
