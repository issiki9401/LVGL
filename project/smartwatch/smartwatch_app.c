/**
 * @file smartwatch_app.c
 * @brief 智慧手錶主控制器：管理狀態、雙語字型、主題色票、Tileview 導覽與全域遮罩
 */

#include "smartwatch_internal.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* 全域狀態實例 */
static sw_state_t g_state;
static bool       g_inited = false;

/* AMOLED 純黑與午夜藍雙主題色票 */
static const sw_palette_t g_palettes[2] = {
    /* SW_THEME_AMOLED：深黑運動風 */
    {
        .bg             = LV_COLOR_MAKE(0x05, 0x07, 0x0A),
        .card           = LV_COLOR_MAKE(0x14, 0x18, 0x20),
        .card_alt       = LV_COLOR_MAKE(0x1F, 0x25, 0x31),
        .border         = LV_COLOR_MAKE(0x28, 0x31, 0x40),
        .text_primary   = LV_COLOR_MAKE(0xF5, 0xF7, 0xFA),
        .text_secondary = LV_COLOR_MAKE(0x8E, 0x9B, 0xAD),
        .accent         = LV_COLOR_MAKE(0x00, 0xD2, 0xFF),
        .accent_alt     = LV_COLOR_MAKE(0x6C, 0x63, 0xFF),
        .success        = LV_COLOR_MAKE(0x2E, 0xE5, 0x9D),
        .warning        = LV_COLOR_MAKE(0xFF, 0x9F, 0x1C),
        .danger         = LV_COLOR_MAKE(0xFF, 0x4D, 0x6D),
    },
    /* SW_THEME_MIDNIGHT：質感午夜藍 */
    {
        .bg             = LV_COLOR_MAKE(0x0A, 0x13, 0x24),
        .card           = LV_COLOR_MAKE(0x13, 0x22, 0x3C),
        .card_alt       = LV_COLOR_MAKE(0x1D, 0x32, 0x56),
        .border         = LV_COLOR_MAKE(0x2B, 0x45, 0x70),
        .text_primary   = LV_COLOR_MAKE(0xF0, 0xF5, 0xFF),
        .text_secondary = LV_COLOR_MAKE(0x90, 0xA8, 0xCC),
        .accent         = LV_COLOR_MAKE(0x4E, 0xC8, 0xFF),
        .accent_alt     = LV_COLOR_MAKE(0xA0, 0x78, 0xFF),
        .success        = LV_COLOR_MAKE(0x38, 0xE8, 0xB0),
        .warning        = LV_COLOR_MAKE(0xFF, 0xB7, 0x4D),
        .danger         = LV_COLOR_MAKE(0xFF, 0x5C, 0x7A),
    }
};

/* 尋找系統或專案內可用的繁體中文字型 */
static const char * find_cjk_font_path(void)
{
    static const char * candidates[] = {
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "./project/pc_monitor/NotoSerifCJK-Regular.ttc",
        "../project/pc_monitor/NotoSerifCJK-Regular.ttc",
        "/usr/share/fonts/opentype/noto/NotoSerifCJK-Regular.ttc",
        "/home/sshuser/LVGL/project/pc_monitor/NotoSerifCJK-Regular.ttc"
    };
    for(size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        if(access(candidates[i], R_OK) == 0) {
            return candidates[i];
        }
    }
    return NULL;
}

/* 載入多字級 FreeType 中文字型（失敗時自動退回 Montserrat） */
static void load_cjk_fonts(void)
{
#if LV_USE_FREETYPE
    const char * path = find_cjk_font_path();
    if(path != NULL) {
        g_state.fonts.zh_12 = lv_freetype_font_create(path, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 12, LV_FREETYPE_FONT_STYLE_NORMAL);
        g_state.fonts.zh_14 = lv_freetype_font_create(path, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 14, LV_FREETYPE_FONT_STYLE_NORMAL);
        g_state.fonts.zh_16 = lv_freetype_font_create(path, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
        g_state.fonts.zh_20 = lv_freetype_font_create(path, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 20, LV_FREETYPE_FONT_STYLE_NORMAL);
        g_state.fonts.zh_24 = lv_freetype_font_create(path, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 24, LV_FREETYPE_FONT_STYLE_NORMAL);
        g_state.fonts.loaded = (g_state.fonts.zh_14 != NULL);
        if(g_state.fonts.loaded) {
            LV_LOG_USER("smartwatch: 已載入中文字型 %s", path);
            return;
        }
    }
    LV_LOG_WARN("smartwatch: 無法載入 FreeType CJK 字型，改用內建 Montserrat");
#else
    LV_LOG_WARN("smartwatch: 未啟用 FreeType，改用內建 Montserrat");
#endif
    g_state.fonts.loaded = false;
}

sw_state_t * sw_state_get(void)
{
    return &g_state;
}

const sw_palette_t * sw_palette_get(void)
{
    return &g_palettes[(g_state.theme == SW_THEME_MIDNIGHT) ? 1 : 0];
}

const lv_font_t * sw_font_text(int size)
{
    if(g_state.lang == SW_LANG_ZH && g_state.fonts.loaded) {
        if(size <= 12 && g_state.fonts.zh_12) return g_state.fonts.zh_12;
        if(size <= 14 && g_state.fonts.zh_14) return g_state.fonts.zh_14;
        if(size <= 16 && g_state.fonts.zh_16) return g_state.fonts.zh_16;
        if(size <= 20 && g_state.fonts.zh_20) return g_state.fonts.zh_20;
        if(g_state.fonts.zh_24) return g_state.fonts.zh_24;
    }

    if(size <= 12) return &lv_font_montserrat_12;
    if(size <= 14) return &lv_font_montserrat_14;
    if(size <= 16) return &lv_font_montserrat_16;
    if(size <= 20) return &lv_font_montserrat_20;
    return &lv_font_montserrat_24;
}

const char * sw_tr(const char * zh, const char * en)
{
    return (g_state.lang == SW_LANG_ZH) ? zh : en;
}

/* 更新底部 5 顆水平頁點指示器 */
static void update_page_dots(void)
{
    if(!g_state.tileview || !g_state.dot_bar) return;

    lv_obj_t * active = lv_tileview_get_tile_active(g_state.tileview);
    const sw_palette_t * p = sw_palette_get();

    int active_idx = -1;
    if(active == g_state.tile_music)          active_idx = 0;
    else if(active == g_state.tile_watchface) active_idx = 1;
    else if(active == g_state.tile_health)    active_idx = 2;
    else if(active == g_state.tile_weather)   active_idx = 3;
    else if(active == g_state.tile_stopwatch) active_idx = 4;

    if(active_idx < 0) {
        lv_obj_add_flag(g_state.dot_bar, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_obj_remove_flag(g_state.dot_bar, LV_OBJ_FLAG_HIDDEN);
    for(int i = 0; i < SW_HORIZ_PAGE_COUNT; i++) {
        if(i == active_idx) {
            lv_obj_set_size(g_state.dots[i], 14, 6);
            lv_obj_set_style_bg_color(g_state.dots[i], p->accent, 0);
            lv_obj_set_style_bg_opa(g_state.dots[i], LV_OPA_COVER, 0);
        } else {
            lv_obj_set_size(g_state.dots[i], 6, 6);
            lv_obj_set_style_bg_color(g_state.dots[i], p->text_secondary, 0);
            lv_obj_set_style_bg_opa(g_state.dots[i], LV_OPA_50, 0);
        }
    }
}

static void tileview_changed_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    update_page_dots();
}

static void dot_clicked_cb(lv_event_t * e)
{
    intptr_t col = (intptr_t)lv_event_get_user_data(e);
    sw_goto_tile((uint32_t)col, 1, LV_ANIM_ON);
}

static void flashlight_clicked_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    sw_set_flashlight(false);
}

/* 1 秒系統定時器：更新錶盤時間、健康數值與音樂播放進度 */
static void sys_timer_cb(lv_timer_t * timer)
{
    LV_UNUSED(timer);
    static int sec_acc = 0;
    sec_acc++;

    /* 每 5 秒微幅模擬步數、熱量與心率變化 */
    if(sec_acc % 5 == 0) {
        g_state.steps += 2 + (int32_t)(lv_rand(0, 4));
        if(g_state.steps > g_state.steps_goal) {
            g_state.steps = g_state.steps_goal;
        }
        g_state.calories = (g_state.steps * 44) / 1000;
    }

    sw_page_watchface_tick();
    sw_page_health_tick();
    sw_page_music_tick();
}

void sw_refresh_status_bar(void)
{
    sw_page_watchface_update_status();
}

void sw_apply_all_i18n(void)
{
    if(!g_inited) return;
    sw_page_watchface_update_i18n();
    sw_page_control_update_i18n();
    sw_page_health_update_i18n();
    sw_page_weather_update_i18n();
    sw_page_music_update_i18n();
    sw_page_stopwatch_update_i18n();
    sw_page_notifications_update_i18n();
}

void sw_apply_all_theme(void)
{
    if(!g_inited) return;
    const sw_palette_t * p = sw_palette_get();

    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_color(g_state.root, p->bg, 0);
    lv_obj_set_style_border_color(g_state.root, p->border, 0);
    lv_obj_set_style_bg_color(g_state.tileview, p->bg, 0);

    lv_obj_set_style_bg_color(g_state.tile_control, p->bg, 0);
    lv_obj_set_style_bg_color(g_state.tile_music, p->bg, 0);
    lv_obj_set_style_bg_color(g_state.tile_watchface, p->bg, 0);
    lv_obj_set_style_bg_color(g_state.tile_health, p->bg, 0);
    lv_obj_set_style_bg_color(g_state.tile_weather, p->bg, 0);
    lv_obj_set_style_bg_color(g_state.tile_stopwatch, p->bg, 0);
    lv_obj_set_style_bg_color(g_state.tile_notifications, p->bg, 0);

    sw_page_watchface_update_theme();
    sw_page_control_update_theme();
    sw_page_health_update_theme();
    sw_page_weather_update_theme();
    sw_page_music_update_theme();
    sw_page_stopwatch_update_theme();
    sw_page_notifications_update_theme();
    update_page_dots();
}

void sw_set_brightness(int32_t pct)
{
    if(pct < 20) pct = 20;
    if(pct > 100) pct = 100;
    g_state.brightness = pct;

    if(g_state.dim_overlay) {
        /* 100% 時完全透明；20% 時疊加約 175/255 黑色遮罩 */
        uint8_t opa = (uint8_t)(((100 - pct) * 175) / 80);
        lv_obj_set_style_bg_opa(g_state.dim_overlay, opa, 0);
    }
}

void sw_set_flashlight(bool on)
{
    g_state.flashlight_on = on;
    if(!g_state.flashlight_overlay) return;
    if(on) {
        lv_obj_remove_flag(g_state.flashlight_overlay, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(g_state.flashlight_overlay);
    } else {
        lv_obj_add_flag(g_state.flashlight_overlay, LV_OBJ_FLAG_HIDDEN);
    }
}

void sw_set_face(sw_face_t face)
{
    g_state.face = face;
    if(!g_inited) return;
    sw_page_watchface_update_face();
    sw_page_control_sync_controls();
}

void sw_set_lang(sw_lang_t lang)
{
    g_state.lang = lang;
    if(!g_inited) return;
    sw_apply_all_i18n();
    sw_page_control_sync_controls();
}

void sw_set_theme(sw_theme_t theme)
{
    g_state.theme = theme;
    if(!g_inited) return;
    sw_apply_all_theme();
    sw_page_control_sync_controls();
}

void sw_goto_tile(uint32_t col, uint32_t row, lv_anim_enable_t anim)
{
    if(!g_state.tileview) return;
    lv_tileview_set_tile_by_index(g_state.tileview, col, row, anim);
    update_page_dots();
}

void lv_smartwatch_goto_page(const char * page_name)
{
    if(!page_name || !g_inited) return;

    if(strcmp(page_name, "control") == 0)            sw_goto_tile(1, 0, LV_ANIM_OFF);
    else if(strcmp(page_name, "music") == 0)         sw_goto_tile(0, 1, LV_ANIM_OFF);
    else if(strcmp(page_name, "watchface") == 0)     sw_goto_tile(1, 1, LV_ANIM_OFF);
    else if(strcmp(page_name, "health") == 0)        sw_goto_tile(2, 1, LV_ANIM_OFF);
    else if(strcmp(page_name, "weather") == 0)       sw_goto_tile(3, 1, LV_ANIM_OFF);
    else if(strcmp(page_name, "stopwatch") == 0)     sw_goto_tile(4, 1, LV_ANIM_OFF);
    else if(strcmp(page_name, "notifications") == 0) sw_goto_tile(1, 2, LV_ANIM_OFF);
}

void lv_smartwatch_set_lang_by_name(const char * lang)
{
    if(!lang) return;
    if(strcmp(lang, "en") == 0 || strcmp(lang, "EN") == 0) {
        sw_set_lang(SW_LANG_EN);
    } else if(strcmp(lang, "zh") == 0 || strcmp(lang, "ZH") == 0) {
        sw_set_lang(SW_LANG_ZH);
    }
}

void lv_smartwatch_set_face_by_name(const char * face)
{
    if(!face) return;
    if(strcmp(face, "analog") == 0) {
        sw_set_face(SW_FACE_ANALOG);
    } else if(strcmp(face, "digital") == 0) {
        sw_set_face(SW_FACE_DIGITAL);
    }
}

void lv_smartwatch_set_theme_by_name(const char * theme)
{
    if(!theme) return;
    if(strcmp(theme, "midnight") == 0) {
        sw_set_theme(SW_THEME_MIDNIGHT);
    } else if(strcmp(theme, "amoled") == 0) {
        sw_set_theme(SW_THEME_AMOLED);
    }
}

void lv_smartwatch_handle_key(uint32_t key)
{
    if(!g_inited || !g_state.tileview) return;

    if(g_state.flashlight_on) {
        if(key == LV_KEY_ESC || key == LV_KEY_ENTER || key == LV_KEY_HOME) {
            sw_set_flashlight(false);
        }
        return;
    }

    lv_obj_t * active = lv_tileview_get_tile_active(g_state.tileview);
    uint32_t col = 1;
    uint32_t row = 1;

    if(active == g_state.tile_control)            { col = 1; row = 0; }
    else if(active == g_state.tile_music)         { col = 0; row = 1; }
    else if(active == g_state.tile_watchface)     { col = 1; row = 1; }
    else if(active == g_state.tile_health)        { col = 2; row = 1; }
    else if(active == g_state.tile_weather)       { col = 3; row = 1; }
    else if(active == g_state.tile_stopwatch)     { col = 4; row = 1; }
    else if(active == g_state.tile_notifications) { col = 1; row = 2; }

    switch(key) {
        case LV_KEY_ESC:
        case LV_KEY_HOME:
            sw_goto_tile(1, 1, LV_ANIM_ON);
            break;
        case LV_KEY_LEFT:
            if(row == 1 && col > 0) sw_goto_tile(col - 1, 1, LV_ANIM_ON);
            break;
        case LV_KEY_RIGHT:
            if(row == 1 && col < 4) sw_goto_tile(col + 1, 1, LV_ANIM_ON);
            break;
        case LV_KEY_UP:
            if(col == 1 && row > 0) sw_goto_tile(1, row - 1, LV_ANIM_ON);
            break;
        case LV_KEY_DOWN:
            if(col == 1 && row < 2) sw_goto_tile(1, row + 1, LV_ANIM_ON);
            break;
        default:
            break;
    }
}

/* 鍵盤事件監聽（掛載於主畫面，輔助方向鍵與 ESC 快捷導覽） */
static void root_key_cb(lv_event_t * e)
{
    uint32_t key = lv_event_get_key(e);
    lv_smartwatch_handle_key(key);
}

void lv_smartwatch_create(void)
{
    /* 初始化預設狀態 */
    memset(&g_state, 0, sizeof(g_state));
    g_state.lang            = SW_LANG_ZH;
    g_state.face            = SW_FACE_DIGITAL;
    g_state.theme           = SW_THEME_AMOLED;
    g_state.brightness      = 100;
    g_state.bt_on           = true;
    g_state.dnd_on          = false;
    g_state.raise_wake_on   = true;
    g_state.flashlight_on   = false;
    g_state.battery_pct     = 86;
    g_state.steps           = 7842;
    g_state.steps_goal      = 10000;
    g_state.calories        = 348;
    g_state.calories_goal   = 500;
    g_state.active_min      = 42;
    g_state.active_min_goal = 60;
    g_state.heart_rate      = 74;
    g_state.unread_notifs   = 4;

    /* 載入繁體中文字型 */
    load_cjk_fonts();

    const sw_palette_t * p = sw_palette_get();

    /* 設定底層螢幕為純黑，突顯圓角手錶螢幕外框 */
    lv_obj_t * scr = lv_screen_active();
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);

    /* 圓角方形錶面根容器（Redmi Watch 2 Lite 320×360 外型） */
    g_state.root = lv_obj_create(scr);
    lv_obj_set_size(g_state.root, SW_W, SW_H);
    lv_obj_center(g_state.root);
    lv_obj_remove_flag(g_state.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(g_state.root, 32, 0);
    lv_obj_set_style_clip_corner(g_state.root, true, 0);
    lv_obj_set_style_bg_color(g_state.root, p->bg, 0);
    lv_obj_set_style_bg_opa(g_state.root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(g_state.root, 2, 0);
    lv_obj_set_style_border_color(g_state.root, p->border, 0);
    lv_obj_set_style_pad_all(g_state.root, 0, 0);

    /* 註冊鍵盤快捷鍵監聽 */
    lv_group_t * def_group = lv_group_get_default();
    if(def_group != NULL) {
        lv_group_add_obj(def_group, g_state.root);
    }
    lv_obj_add_event_cb(g_state.root, root_key_cb, LV_EVENT_KEY, NULL);

    /* 建立十字＋橫向 Tileview 導覽容器 */
    g_state.tileview = lv_tileview_create(g_state.root);
    lv_obj_set_size(g_state.tileview, SW_W, SW_H);
    lv_obj_set_style_bg_color(g_state.tileview, p->bg, 0);
    lv_obj_set_style_bg_opa(g_state.tileview, LV_OPA_COVER, 0);
    lv_obj_set_scrollbar_mode(g_state.tileview, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(g_state.tileview, tileview_changed_cb, LV_EVENT_VALUE_CHANGED, NULL);

    g_state.tile_control       = lv_tileview_add_tile(g_state.tileview, 1, 0, LV_DIR_BOTTOM);
    g_state.tile_music         = lv_tileview_add_tile(g_state.tileview, 0, 1, LV_DIR_RIGHT);
    g_state.tile_watchface     = lv_tileview_add_tile(g_state.tileview, 1, 1, LV_DIR_ALL);
    g_state.tile_health        = lv_tileview_add_tile(g_state.tileview, 2, 1, (lv_dir_t)(LV_DIR_LEFT | LV_DIR_RIGHT));
    g_state.tile_weather       = lv_tileview_add_tile(g_state.tileview, 3, 1, (lv_dir_t)(LV_DIR_LEFT | LV_DIR_RIGHT));
    g_state.tile_stopwatch     = lv_tileview_add_tile(g_state.tileview, 4, 1, LV_DIR_LEFT);
    g_state.tile_notifications = lv_tileview_add_tile(g_state.tileview, 1, 2, LV_DIR_TOP);

    lv_obj_t * all_tiles[] = {
        g_state.tile_control, g_state.tile_music, g_state.tile_watchface,
        g_state.tile_health, g_state.tile_weather, g_state.tile_stopwatch,
        g_state.tile_notifications
    };
    for(size_t i = 0; i < sizeof(all_tiles) / sizeof(all_tiles[0]); i++) {
        lv_obj_remove_flag(all_tiles[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_pad_all(all_tiles[i], 0, 0);
        lv_obj_set_style_bg_color(all_tiles[i], p->bg, 0);
        lv_obj_set_style_bg_opa(all_tiles[i], LV_OPA_COVER, 0);
    }

    /* 依序建立 7 個頁面內容 */
    sw_page_watchface_create(g_state.tile_watchface);
    sw_page_control_create(g_state.tile_control);
    sw_page_health_create(g_state.tile_health);
    sw_page_weather_create(g_state.tile_weather);
    sw_page_music_create(g_state.tile_music);
    sw_page_stopwatch_create(g_state.tile_stopwatch);
    sw_page_notifications_create(g_state.tile_notifications);

    /* 建立底部水平頁點指示列（點擊可直接切換頁面） */
    g_state.dot_bar = lv_obj_create(g_state.root);
    sw_obj_clean_box(g_state.dot_bar);
    lv_obj_set_size(g_state.dot_bar, 120, 14);
    lv_obj_align(g_state.dot_bar, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_obj_set_flex_flow(g_state.dot_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(g_state.dot_bar, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(g_state.dot_bar, 6, 0);

    for(int i = 0; i < SW_HORIZ_PAGE_COUNT; i++) {
        g_state.dots[i] = lv_obj_create(g_state.dot_bar);
        sw_obj_clean_box(g_state.dots[i]);
        lv_obj_set_size(g_state.dots[i], 6, 6);
        lv_obj_set_style_radius(g_state.dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(g_state.dots[i], LV_OPA_50, 0);
        lv_obj_add_flag(g_state.dots[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_ext_click_area(g_state.dots[i], 6);
        lv_obj_add_event_cb(g_state.dots[i], dot_clicked_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }

    /* 亮度暗化遮罩（穿透點擊事件） */
    g_state.dim_overlay = lv_obj_create(g_state.root);
    sw_obj_clean_box(g_state.dim_overlay);
    lv_obj_set_size(g_state.dim_overlay, SW_W, SW_H);
    lv_obj_set_style_bg_color(g_state.dim_overlay, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(g_state.dim_overlay, LV_OPA_TRANSP, 0);
    lv_obj_set_style_radius(g_state.dim_overlay, 32, 0);
    lv_obj_remove_flag(g_state.dim_overlay, LV_OBJ_FLAG_CLICKABLE);

    /* 手電筒全白遮罩（點擊任意處關閉） */
    g_state.flashlight_overlay = lv_obj_create(g_state.root);
    sw_obj_clean_box(g_state.flashlight_overlay);
    lv_obj_set_size(g_state.flashlight_overlay, SW_W, SW_H);
    lv_obj_set_style_bg_color(g_state.flashlight_overlay, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(g_state.flashlight_overlay, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(g_state.flashlight_overlay, 32, 0);
    lv_obj_add_flag(g_state.flashlight_overlay, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(g_state.flashlight_overlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(g_state.flashlight_overlay, flashlight_clicked_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * fl_hint = lv_label_create(g_state.flashlight_overlay);
    lv_label_set_text(fl_hint, "Tap anywhere to close");
    lv_obj_set_style_text_font(fl_hint, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(fl_hint, lv_color_hex(0x555555), 0);
    lv_obj_align(fl_hint, LV_ALIGN_BOTTOM_MID, 0, -28);

    g_inited = true;

    /* 套用初始語系、主題、錶盤與頁面定位 */
    sw_apply_all_i18n();
    sw_apply_all_theme();
    sw_page_watchface_update_face();
    sw_page_control_sync_controls();
    sw_set_brightness(g_state.brightness);
    sw_goto_tile(1, 1, LV_ANIM_OFF);

    /* 啟動 1 秒系統定時器 */
    lv_timer_create(sys_timer_cb, 1000, NULL);
}
