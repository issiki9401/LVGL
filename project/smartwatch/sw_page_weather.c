/**
 * @file sw_page_weather.c
 * @brief 天氣預報頁面：支援多城市切換、幾何天氣圖示、細部指標與 4 日預報
 */

#include "smartwatch_internal.h"
#include <stdio.h>

typedef enum {
    WEATHER_SUNNY = 0,
    WEATHER_CLOUDY = 1,
    WEATHER_RAINY = 2
} weather_kind_t;

typedef struct {
    const char *   city_zh;
    const char *   city_en;
    const char *   cond_zh;
    const char *   cond_en;
    weather_kind_t kind;
    int            temp_c;
    int            low_c;
    int            high_c;
    int            humidity;
    int            uv;
    int            wind_kmh;
    const char *   days_zh[4];
    const char *   days_en[4];
    int            f_low[4];
    int            f_high[4];
    weather_kind_t f_kind[4];
} city_weather_t;

static const city_weather_t g_cities[3] = {
    {
        .city_zh = "台東", .city_en = "Taitung",
        .cond_zh = "晴朗微風", .cond_en = "Sunny",
        .kind = WEATHER_SUNNY,
        .temp_c = 25, .low_c = 20, .high_c = 27,
        .humidity = 62, .uv = 6, .wind_kmh = 11,
        .days_zh = {"週五", "週六", "週日", "週一"},
        .days_en = {"Fri", "Sat", "Sun", "Mon"},
        .f_low   = {20, 21, 19, 18},
        .f_high  = {26, 27, 24, 23},
        .f_kind  = {WEATHER_SUNNY, WEATHER_SUNNY, WEATHER_CLOUDY, WEATHER_CLOUDY}
    },
    {
        .city_zh = "台北", .city_en = "Taipei",
        .cond_zh = "多雲短暫雨", .cond_en = "Showers",
        .kind = WEATHER_RAINY,
        .temp_c = 19, .low_c = 16, .high_c = 21,
        .humidity = 84, .uv = 2, .wind_kmh = 18,
        .days_zh = {"週五", "週六", "週日", "週一"},
        .days_en = {"Fri", "Sat", "Sun", "Mon"},
        .f_low   = {15, 16, 17, 16},
        .f_high  = {20, 21, 23, 22},
        .f_kind  = {WEATHER_RAINY, WEATHER_RAINY, WEATHER_CLOUDY, WEATHER_SUNNY}
    },
    {
        .city_zh = "東京", .city_en = "Tokyo",
        .cond_zh = "多雲時晴", .cond_en = "Partly Cloudy",
        .kind = WEATHER_CLOUDY,
        .temp_c = 11, .low_c = 6, .high_c = 13,
        .humidity = 51, .uv = 3, .wind_kmh = 14,
        .days_zh = {"週五", "週六", "週日", "週一"},
        .days_en = {"Fri", "Sat", "Sun", "Mon"},
        .f_low   = {5, 6, 7, 4},
        .f_high  = {12, 14, 13, 11},
        .f_kind  = {WEATHER_CLOUDY, WEATHER_SUNNY, WEATHER_SUNNY, WEATHER_RAINY}
    }
};

static int g_city_idx = 0;

static lv_obj_t * g_city_lbl;
static lv_obj_t * g_switch_btn;
static lv_obj_t * g_switch_btn_lbl;

static lv_obj_t * g_hero_card;
static lv_obj_t * g_icon_sun_halo;
static lv_obj_t * g_icon_sun_core;
static lv_obj_t * g_icon_cloud_a;
static lv_obj_t * g_icon_cloud_b;
static lv_obj_t * g_icon_rain[3];

static lv_obj_t * g_temp_lbl;
static lv_obj_t * g_cond_lbl;
static lv_obj_t * g_range_lbl;

static lv_obj_t * g_stat_cards[3];
static lv_obj_t * g_stat_keys[3];
static lv_obj_t * g_stat_vals[3];

static lv_obj_t * g_day_cards[4];
static lv_obj_t * g_day_lbls[4];
static lv_obj_t * g_day_dots[4];
static lv_obj_t * g_day_temps[4];

static lv_color_t kind_color(weather_kind_t k)
{
    const sw_palette_t * p = sw_palette_get();
    if(k == WEATHER_SUNNY)  return p->warning;
    if(k == WEATHER_CLOUDY) return p->text_secondary;
    return p->accent;
}

static void update_weather_icon(weather_kind_t k)
{
    if(k == WEATHER_SUNNY) {
        lv_obj_remove_flag(g_icon_sun_halo, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_icon_sun_core, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(g_icon_cloud_a, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(g_icon_cloud_b, LV_OBJ_FLAG_HIDDEN);
        for(int i = 0; i < 3; i++) lv_obj_add_flag(g_icon_rain[i], LV_OBJ_FLAG_HIDDEN);
    } else if(k == WEATHER_CLOUDY) {
        lv_obj_remove_flag(g_icon_sun_halo, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_icon_sun_core, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_icon_cloud_a, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_icon_cloud_b, LV_OBJ_FLAG_HIDDEN);
        for(int i = 0; i < 3; i++) lv_obj_add_flag(g_icon_rain[i], LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(g_icon_sun_halo, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(g_icon_sun_core, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_icon_cloud_a, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_icon_cloud_b, LV_OBJ_FLAG_HIDDEN);
        for(int i = 0; i < 3; i++) lv_obj_remove_flag(g_icon_rain[i], LV_OBJ_FLAG_HIDDEN);
    }
}

static void refresh_weather(void)
{
    sw_state_t * s = sw_state_get();
    const city_weather_t * c = &g_cities[g_city_idx];

    lv_label_set_text(g_city_lbl, (s->lang == SW_LANG_ZH) ? c->city_zh : c->city_en);
    lv_label_set_text(g_cond_lbl, (s->lang == SW_LANG_ZH) ? c->cond_zh : c->cond_en);
    lv_label_set_text_fmt(g_temp_lbl, "%d°", c->temp_c);
    lv_label_set_text_fmt(g_range_lbl, "H %d°  /  L %d°", c->high_c, c->low_c);

    lv_label_set_text_fmt(g_stat_vals[0], "%d%%", c->humidity);
    lv_label_set_text_fmt(g_stat_vals[1], "%d", c->uv);
    lv_label_set_text_fmt(g_stat_vals[2], "%d km/h", c->wind_kmh);

    for(int i = 0; i < 4; i++) {
        lv_label_set_text(g_day_lbls[i], (s->lang == SW_LANG_ZH) ? c->days_zh[i] : c->days_en[i]);
        lv_obj_set_style_bg_color(g_day_dots[i], kind_color(c->f_kind[i]), 0);
        lv_label_set_text_fmt(g_day_temps[i], "%d/%d°", c->f_low[i], c->f_high[i]);
    }
    update_weather_icon(c->kind);
}

static void switch_city_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_city_idx = (g_city_idx + 1) % 3;
    refresh_weather();
}

void sw_page_weather_create(lv_obj_t * parent)
{
    /* 頂部城市列 */
    g_city_lbl = lv_label_create(parent);
    lv_obj_align(g_city_lbl, LV_ALIGN_TOP_LEFT, 22, 16);

    g_switch_btn = lv_button_create(parent);
    lv_obj_set_size(g_switch_btn, 92, 26);
    lv_obj_set_style_radius(g_switch_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_switch_btn, 0, 0);
    lv_obj_set_style_border_width(g_switch_btn, 1, 0);
    lv_obj_set_style_pad_all(g_switch_btn, 0, 0);
    lv_obj_align(g_switch_btn, LV_ALIGN_TOP_RIGHT, -18, 14);
    lv_obj_add_event_cb(g_switch_btn, switch_city_cb, LV_EVENT_CLICKED, NULL);

    g_switch_btn_lbl = lv_label_create(g_switch_btn);
    lv_obj_center(g_switch_btn_lbl);

    /* 主天氣卡片 */
    g_hero_card = lv_obj_create(parent);
    sw_obj_clean_box(g_hero_card);
    lv_obj_set_size(g_hero_card, 286, 118);
    lv_obj_set_style_radius(g_hero_card, 18, 0);
    lv_obj_set_style_border_width(g_hero_card, 1, 0);
    lv_obj_set_style_bg_opa(g_hero_card, LV_OPA_COVER, 0);
    lv_obj_align(g_hero_card, LV_ALIGN_TOP_MID, 0, 48);

    /* 左側純 LVGL 幾何天氣圖示 */
    lv_obj_t * icon_box = lv_obj_create(g_hero_card);
    sw_obj_clean_box(icon_box);
    lv_obj_set_size(icon_box, 100, 90);
    lv_obj_align(icon_box, LV_ALIGN_LEFT_MID, 14, 0);

    g_icon_sun_halo = lv_obj_create(icon_box);
    sw_obj_clean_box(g_icon_sun_halo);
    lv_obj_set_size(g_icon_sun_halo, 66, 66);
    lv_obj_set_style_radius(g_icon_sun_halo, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(g_icon_sun_halo, lv_color_hex(0xFFB703), 0);
    lv_obj_set_style_bg_opa(g_icon_sun_halo, LV_OPA_30, 0);
    lv_obj_set_pos(g_icon_sun_halo, 12, 8);

    g_icon_sun_core = lv_obj_create(icon_box);
    sw_obj_clean_box(g_icon_sun_core);
    lv_obj_set_size(g_icon_sun_core, 44, 44);
    lv_obj_set_style_radius(g_icon_sun_core, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(g_icon_sun_core, lv_color_hex(0xFFB703), 0);
    lv_obj_set_style_bg_opa(g_icon_sun_core, LV_OPA_COVER, 0);
    lv_obj_set_pos(g_icon_sun_core, 23, 19);

    g_icon_cloud_b = lv_obj_create(icon_box);
    sw_obj_clean_box(g_icon_cloud_b);
    lv_obj_set_size(g_icon_cloud_b, 42, 42);
    lv_obj_set_style_radius(g_icon_cloud_b, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(g_icon_cloud_b, lv_color_hex(0xD8E2EE), 0);
    lv_obj_set_style_bg_opa(g_icon_cloud_b, LV_OPA_COVER, 0);
    lv_obj_set_pos(g_icon_cloud_b, 30, 22);

    g_icon_cloud_a = lv_obj_create(icon_box);
    sw_obj_clean_box(g_icon_cloud_a);
    lv_obj_set_size(g_icon_cloud_a, 76, 32);
    lv_obj_set_style_radius(g_icon_cloud_a, 16, 0);
    lv_obj_set_style_bg_color(g_icon_cloud_a, lv_color_hex(0xE8EEF5), 0);
    lv_obj_set_style_bg_opa(g_icon_cloud_a, LV_OPA_COVER, 0);
    lv_obj_set_pos(g_icon_cloud_a, 12, 36);

    for(int i = 0; i < 3; i++) {
        g_icon_rain[i] = lv_obj_create(icon_box);
        sw_obj_clean_box(g_icon_rain[i]);
        lv_obj_set_size(g_icon_rain[i], 6, 12);
        lv_obj_set_style_radius(g_icon_rain[i], 3, 0);
        lv_obj_set_style_bg_color(g_icon_rain[i], lv_color_hex(0x00D2FF), 0);
        lv_obj_set_style_bg_opa(g_icon_rain[i], LV_OPA_COVER, 0);
        lv_obj_set_pos(g_icon_rain[i], 26 + i * 20, 72);
    }

    /* 右側氣溫與狀態 */
    g_temp_lbl = lv_label_create(g_hero_card);
    lv_obj_set_style_text_font(g_temp_lbl, &lv_font_montserrat_44, 0);
    lv_obj_set_pos(g_temp_lbl, 134, 14);

    g_cond_lbl = lv_label_create(g_hero_card);
    lv_obj_set_pos(g_cond_lbl, 136, 66);

    g_range_lbl = lv_label_create(g_hero_card);
    lv_obj_set_style_text_font(g_range_lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_pos(g_range_lbl, 136, 88);

    /* 中間 3 格指標卡 */
    lv_obj_t * stat_row = lv_obj_create(parent);
    sw_obj_clean_box(stat_row);
    lv_obj_set_size(stat_row, 286, 64);
    lv_obj_align(stat_row, LV_ALIGN_TOP_MID, 0, 176);
    lv_obj_set_flex_flow(stat_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(stat_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(stat_row, 8, 0);

    for(int i = 0; i < 3; i++) {
        g_stat_cards[i] = lv_obj_create(stat_row);
        sw_obj_clean_box(g_stat_cards[i]);
        lv_obj_set_size(g_stat_cards[i], 90, 62);
        lv_obj_set_style_radius(g_stat_cards[i], 14, 0);
        lv_obj_set_style_border_width(g_stat_cards[i], 1, 0);
        lv_obj_set_style_bg_opa(g_stat_cards[i], LV_OPA_COVER, 0);

        g_stat_vals[i] = lv_label_create(g_stat_cards[i]);
        lv_obj_set_style_text_font(g_stat_vals[i], &lv_font_montserrat_16, 0);
        lv_obj_align(g_stat_vals[i], LV_ALIGN_TOP_MID, 0, 12);

        g_stat_keys[i] = lv_label_create(g_stat_cards[i]);
        lv_obj_align(g_stat_keys[i], LV_ALIGN_BOTTOM_MID, 0, -10);
    }

    /* 底部 4 日預報橫列 */
    lv_obj_t * forecast_row = lv_obj_create(parent);
    sw_obj_clean_box(forecast_row);
    lv_obj_set_size(forecast_row, 286, 82);
    lv_obj_align(forecast_row, LV_ALIGN_TOP_MID, 0, 250);
    lv_obj_set_flex_flow(forecast_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(forecast_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(forecast_row, 6, 0);

    for(int i = 0; i < 4; i++) {
        g_day_cards[i] = lv_obj_create(forecast_row);
        sw_obj_clean_box(g_day_cards[i]);
        lv_obj_set_size(g_day_cards[i], 67, 80);
        lv_obj_set_style_radius(g_day_cards[i], 14, 0);
        lv_obj_set_style_border_width(g_day_cards[i], 1, 0);
        lv_obj_set_style_bg_opa(g_day_cards[i], LV_OPA_COVER, 0);

        g_day_lbls[i] = lv_label_create(g_day_cards[i]);
        lv_obj_align(g_day_lbls[i], LV_ALIGN_TOP_MID, 0, 10);

        g_day_dots[i] = lv_obj_create(g_day_cards[i]);
        sw_obj_clean_box(g_day_dots[i]);
        lv_obj_set_size(g_day_dots[i], 14, 14);
        lv_obj_set_style_radius(g_day_dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(g_day_dots[i], LV_OPA_COVER, 0);
        lv_obj_center(g_day_dots[i]);

        g_day_temps[i] = lv_label_create(g_day_cards[i]);
        lv_obj_set_style_text_font(g_day_temps[i], &lv_font_montserrat_12, 0);
        lv_obj_align(g_day_temps[i], LV_ALIGN_BOTTOM_MID, 0, -10);
    }

    refresh_weather();
}

void sw_page_weather_update_i18n(void)
{
    const lv_font_t * f12 = sw_font_text(12);
    const lv_font_t * f14 = sw_font_text(14);
    const lv_font_t * f16 = sw_font_text(16);

    lv_obj_set_style_text_font(g_city_lbl, f16, 0);
    lv_obj_set_style_text_font(g_switch_btn_lbl, f12, 0);
    lv_label_set_text(g_switch_btn_lbl, sw_tr("切換城市", "Next City"));

    lv_obj_set_style_text_font(g_cond_lbl, f14, 0);

    const char * keys_zh[3] = {"濕度", "紫外線", "風速"};
    const char * keys_en[3] = {"Humidity", "UV Index", "Wind"};
    for(int i = 0; i < 3; i++) {
        lv_obj_set_style_text_font(g_stat_keys[i], f12, 0);
        lv_label_set_text(g_stat_keys[i], sw_tr(keys_zh[i], keys_en[i]));
    }

    for(int i = 0; i < 4; i++) {
        lv_obj_set_style_text_font(g_day_lbls[i], f12, 0);
    }

    refresh_weather();
}

void sw_page_weather_update_theme(void)
{
    const sw_palette_t * p = sw_palette_get();

    lv_obj_set_style_text_color(g_city_lbl, p->text_primary, 0);
    lv_obj_set_style_bg_color(g_switch_btn, p->card, 0);
    lv_obj_set_style_border_color(g_switch_btn, p->border, 0);
    lv_obj_set_style_text_color(g_switch_btn_lbl, p->accent, 0);

    lv_obj_set_style_bg_color(g_hero_card, p->card, 0);
    lv_obj_set_style_border_color(g_hero_card, p->border, 0);
    lv_obj_set_style_text_color(g_temp_lbl, p->text_primary, 0);
    lv_obj_set_style_text_color(g_cond_lbl, p->accent, 0);
    lv_obj_set_style_text_color(g_range_lbl, p->text_secondary, 0);

    for(int i = 0; i < 3; i++) {
        lv_obj_set_style_bg_color(g_stat_cards[i], p->card, 0);
        lv_obj_set_style_border_color(g_stat_cards[i], p->border, 0);
        lv_obj_set_style_text_color(g_stat_vals[i], p->text_primary, 0);
        lv_obj_set_style_text_color(g_stat_keys[i], p->text_secondary, 0);
    }

    for(int i = 0; i < 4; i++) {
        lv_obj_set_style_bg_color(g_day_cards[i], p->card, 0);
        lv_obj_set_style_border_color(g_day_cards[i], p->border, 0);
        lv_obj_set_style_text_color(g_day_lbls[i], p->text_secondary, 0);
        lv_obj_set_style_text_color(g_day_temps[i], p->text_primary, 0);
    }

    refresh_weather();
}
