/**
 * @file sw_page_music.c
 * @brief 音樂控制頁面：漸層專輯卡片、曲目切換、播放進度與音量滑桿
 */

#include "smartwatch_internal.h"
#include <stdio.h>

typedef struct {
    const char * title_zh;
    const char * title_en;
    const char * artist_zh;
    const char * artist_en;
    int32_t      duration_s;
    uint32_t     color_a;
    uint32_t     color_b;
} track_t;

static const track_t g_tracks[4] = {
    {"夜空微光", "Midnight Glow",   "林晨・Synth",     "Lin Chen · Synth",   225, 0x243B6B, 0x6C3A9B},
    {"海邊晨跑", "Coastal Run",     "山海樂團",        "Ocean Echo",         198, 0x0B4F6C, 0x01BAEF},
    {"城市咖啡", "Rainy Cafe",      "Lo-Fi 精選",      "Lo-Fi Collective",   244, 0x4A2C2A, 0xC86D51},
    {"星河漫步", "Orbit Drift",     "電子實驗室",      "Nova Lab",           212, 0x1B4332, 0x2D6A4F}
};

static int     g_track_idx = 0;
static bool    g_playing   = true;
static int32_t g_pos_s     = 84;
static int32_t g_volume    = 72;

static lv_obj_t * g_title_lbl;
static lv_obj_t * g_album_card;
static lv_obj_t * g_disc_circle;
static lv_obj_t * g_disc_icon;
static lv_obj_t * g_track_lbl;
static lv_obj_t * g_artist_lbl;
static lv_obj_t * g_prog_bar;
static lv_obj_t * g_pos_lbl;
static lv_obj_t * g_dur_lbl;

static lv_obj_t * g_btn_prev;
static lv_obj_t * g_btn_play;
static lv_obj_t * g_btn_play_icon;
static lv_obj_t * g_btn_next;

static lv_obj_t * g_vol_icon;
static lv_obj_t * g_vol_slider;
static lv_obj_t * g_vol_lbl;

static void refresh_music(void)
{
    sw_state_t * s = sw_state_get();
    const track_t * t = &g_tracks[g_track_idx];

    lv_obj_set_style_bg_color(g_album_card, lv_color_hex(t->color_a), 0);
    lv_obj_set_style_bg_grad_color(g_album_card, lv_color_hex(t->color_b), 0);

    lv_label_set_text(g_track_lbl, (s->lang == SW_LANG_ZH) ? t->title_zh : t->title_en);
    lv_label_set_text(g_artist_lbl, (s->lang == SW_LANG_ZH) ? t->artist_zh : t->artist_en);

    lv_bar_set_range(g_prog_bar, 0, t->duration_s);
    lv_bar_set_value(g_prog_bar, g_pos_s, LV_ANIM_OFF);

    lv_label_set_text_fmt(g_pos_lbl, "%02d:%02d", (int)(g_pos_s / 60), (int)(g_pos_s % 60));
    lv_label_set_text_fmt(g_dur_lbl, "%02d:%02d", (int)(t->duration_s / 60), (int)(t->duration_s % 60));

    lv_label_set_text(g_btn_play_icon, g_playing ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
    lv_label_set_text_fmt(g_vol_lbl, "%d%%", (int)g_volume);
}

static void prev_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_track_idx = (g_track_idx + 3) % 4;
    g_pos_s = 0;
    refresh_music();
}

static void next_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_track_idx = (g_track_idx + 1) % 4;
    g_pos_s = 0;
    refresh_music();
}

static void play_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_playing = !g_playing;
    refresh_music();
}

static void vol_slider_cb(lv_event_t * e)
{
    lv_obj_t * slider = lv_event_get_target_obj(e);
    g_volume = lv_slider_get_value(slider);
    lv_label_set_text_fmt(g_vol_lbl, "%d%%", (int)g_volume);
}

void sw_page_music_create(lv_obj_t * parent)
{
    g_title_lbl = lv_label_create(parent);
    lv_obj_align(g_title_lbl, LV_ALIGN_TOP_LEFT, 22, 16);

    /* 漸層專輯卡片 */
    g_album_card = lv_obj_create(parent);
    sw_obj_clean_box(g_album_card);
    lv_obj_set_size(g_album_card, 286, 114);
    lv_obj_set_style_radius(g_album_card, 20, 0);
    lv_obj_set_style_bg_opa(g_album_card, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_grad_dir(g_album_card, LV_GRAD_DIR_HOR, 0);
    lv_obj_align(g_album_card, LV_ALIGN_TOP_MID, 0, 52);

    g_disc_circle = lv_obj_create(g_album_card);
    sw_obj_clean_box(g_disc_circle);
    lv_obj_set_size(g_disc_circle, 74, 74);
    lv_obj_set_style_radius(g_disc_circle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(g_disc_circle, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(g_disc_circle, LV_OPA_40, 0);
    lv_obj_set_style_border_width(g_disc_circle, 2, 0);
    lv_obj_set_style_border_color(g_disc_circle, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_opa(g_disc_circle, LV_OPA_40, 0);
    lv_obj_align(g_disc_circle, LV_ALIGN_LEFT_MID, 18, 0);

    g_disc_icon = lv_label_create(g_disc_circle);
    lv_obj_set_style_text_font(g_disc_icon, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(g_disc_icon, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(g_disc_icon, LV_SYMBOL_AUDIO);
    lv_obj_center(g_disc_icon);

    g_track_lbl = lv_label_create(g_album_card);
    lv_obj_set_width(g_track_lbl, 168);
    lv_label_set_long_mode(g_track_lbl, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_color(g_track_lbl, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_pos(g_track_lbl, 108, 30);

    g_artist_lbl = lv_label_create(g_album_card);
    lv_obj_set_width(g_artist_lbl, 168);
    lv_label_set_long_mode(g_artist_lbl, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_color(g_artist_lbl, lv_color_hex(0xE0E6F0), 0);
    lv_obj_set_pos(g_artist_lbl, 108, 60);

    /* 播放進度列 */
    g_prog_bar = lv_bar_create(parent);
    lv_obj_set_size(g_prog_bar, 276, 8);
    lv_obj_set_style_radius(g_prog_bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(g_prog_bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    lv_obj_align(g_prog_bar, LV_ALIGN_TOP_MID, 0, 184);

    g_pos_lbl = lv_label_create(parent);
    lv_obj_set_style_text_font(g_pos_lbl, &lv_font_montserrat_12, 0);
    lv_obj_align(g_pos_lbl, LV_ALIGN_TOP_LEFT, 22, 198);

    g_dur_lbl = lv_label_create(parent);
    lv_obj_set_style_text_font(g_dur_lbl, &lv_font_montserrat_12, 0);
    lv_obj_align(g_dur_lbl, LV_ALIGN_TOP_RIGHT, -22, 198);

    /* 播放控制 3 顆圓鈕 */
    lv_obj_t * ctrl_row = lv_obj_create(parent);
    sw_obj_clean_box(ctrl_row);
    lv_obj_set_size(ctrl_row, 232, 68);
    lv_obj_align(ctrl_row, LV_ALIGN_TOP_MID, 0, 218);
    lv_obj_set_flex_flow(ctrl_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ctrl_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    g_btn_prev = lv_button_create(ctrl_row);
    lv_obj_set_size(g_btn_prev, 52, 52);
    lv_obj_set_style_radius(g_btn_prev, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_btn_prev, 0, 0);
    lv_obj_set_style_border_width(g_btn_prev, 1, 0);
    lv_obj_add_event_cb(g_btn_prev, prev_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * prev_icon = lv_label_create(g_btn_prev);
    lv_obj_set_style_text_font(prev_icon, &lv_font_montserrat_18, 0);
    lv_label_set_text(prev_icon, LV_SYMBOL_PREV);
    lv_obj_center(prev_icon);

    g_btn_play = lv_button_create(ctrl_row);
    lv_obj_set_size(g_btn_play, 66, 66);
    lv_obj_set_style_radius(g_btn_play, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_btn_play, 0, 0);
    lv_obj_add_event_cb(g_btn_play, play_cb, LV_EVENT_CLICKED, NULL);

    g_btn_play_icon = lv_label_create(g_btn_play);
    lv_obj_set_style_text_font(g_btn_play_icon, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(g_btn_play_icon, lv_color_hex(0x0A0E14), 0);
    lv_obj_center(g_btn_play_icon);

    g_btn_next = lv_button_create(ctrl_row);
    lv_obj_set_size(g_btn_next, 52, 52);
    lv_obj_set_style_radius(g_btn_next, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_btn_next, 0, 0);
    lv_obj_set_style_border_width(g_btn_next, 1, 0);
    lv_obj_add_event_cb(g_btn_next, next_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * next_icon = lv_label_create(g_btn_next);
    lv_obj_set_style_text_font(next_icon, &lv_font_montserrat_18, 0);
    lv_label_set_text(next_icon, LV_SYMBOL_NEXT);
    lv_obj_center(next_icon);

    /* 底部音量列 */
    g_vol_icon = lv_label_create(parent);
    lv_obj_set_style_text_font(g_vol_icon, &lv_font_montserrat_16, 0);
    lv_label_set_text(g_vol_icon, LV_SYMBOL_VOLUME_MAX);
    lv_obj_align(g_vol_icon, LV_ALIGN_TOP_LEFT, 24, 303);

    g_vol_slider = lv_slider_create(parent);
    lv_obj_set_size(g_vol_slider, 194, 10);
    lv_slider_set_range(g_vol_slider, 0, 100);
    lv_slider_set_value(g_vol_slider, g_volume, LV_ANIM_OFF);
    lv_obj_align(g_vol_slider, LV_ALIGN_TOP_LEFT, 54, 307);
    lv_obj_add_event_cb(g_vol_slider, vol_slider_cb, LV_EVENT_VALUE_CHANGED, NULL);

    g_vol_lbl = lv_label_create(parent);
    lv_obj_set_style_text_font(g_vol_lbl, &lv_font_montserrat_12, 0);
    lv_obj_align(g_vol_lbl, LV_ALIGN_TOP_RIGHT, -22, 304);

    refresh_music();
}

void sw_page_music_update_i18n(void)
{
    lv_obj_set_style_text_font(g_title_lbl, sw_font_text(16), 0);
    lv_label_set_text(g_title_lbl, sw_tr("音樂控制", "Music"));

    lv_obj_set_style_text_font(g_track_lbl, sw_font_text(20), 0);
    lv_obj_set_style_text_font(g_artist_lbl, sw_font_text(14), 0);

    refresh_music();
}

void sw_page_music_update_theme(void)
{
    const sw_palette_t * p = sw_palette_get();

    lv_obj_set_style_text_color(g_title_lbl, p->text_primary, 0);
    lv_obj_set_style_bg_color(g_prog_bar, p->card_alt, LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_prog_bar, p->accent, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(g_pos_lbl, p->text_secondary, 0);
    lv_obj_set_style_text_color(g_dur_lbl, p->text_secondary, 0);

    lv_obj_set_style_bg_color(g_btn_prev, p->card, 0);
    lv_obj_set_style_border_color(g_btn_prev, p->border, 0);
    lv_obj_set_style_text_color(g_btn_prev, p->text_primary, 0);

    lv_obj_set_style_bg_color(g_btn_play, p->accent, 0);

    lv_obj_set_style_bg_color(g_btn_next, p->card, 0);
    lv_obj_set_style_border_color(g_btn_next, p->border, 0);
    lv_obj_set_style_text_color(g_btn_next, p->text_primary, 0);

    lv_obj_set_style_text_color(g_vol_icon, p->text_secondary, 0);
    lv_obj_set_style_text_color(g_vol_lbl, p->text_secondary, 0);
    lv_obj_set_style_bg_color(g_vol_slider, p->card_alt, LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_vol_slider, p->accent, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(g_vol_slider, p->text_primary, LV_PART_KNOB);

    refresh_music();
}

void sw_page_music_tick(void)
{
    if(!g_playing || !g_prog_bar) return;

    g_pos_s++;
    if(g_pos_s >= g_tracks[g_track_idx].duration_s) {
        g_track_idx = (g_track_idx + 1) % 4;
        g_pos_s = 0;
    }
    refresh_music();
}
