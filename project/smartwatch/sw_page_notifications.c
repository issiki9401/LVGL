/**
 * @file sw_page_notifications.c
 * @brief 通知中心頁面：可捲動訊息卡片清單、單則刪除、全部清除與模擬新通知
 */

#include "smartwatch_internal.h"
#include <stdio.h>
#include <string.h>

#define MAX_NOTIFS 8

typedef struct {
    const char * app_zh;
    const char * app_en;
    const char * time_str;
    const char * msg_zh;
    const char * msg_en;
    uint32_t     color_hex;
} notif_item_t;

static const notif_item_t g_pool[] = {
    {"LINE",     "LINE",     "09:18", "小美：中午要一起吃飯嗎？",       "Mei: Lunch together at noon?",   0x06C755},
    {"行事曆",   "Calendar", "09:05", "10:00 嵌入式系統期末報告",       "10:00 Embedded Systems Demo",    0x4EC8FF},
    {"Gmail",    "Gmail",    "08:42", "GitHub：PR #12 已完成審查",      "GitHub: PR #12 approved",        0xFF5C7A},
    {"健康提醒", "Health",   "08:30", "已久坐 60 分鐘，起身活動一下",   "Stand up and stretch for 1 min", 0xFF9F1C},
    {"天氣警示", "Weather",  "Now",   "傍晚氣溫轉涼，記得攜帶外套",     "Cooler evening ahead, grab coat",0xA078FF},
    {"系統",     "System",   "Now",   "智慧手錶韌體已是最新版本",       "Firmware is up to date",         0x2EE59D}
};

static notif_item_t g_items[MAX_NOTIFS];
static int          g_item_count = 0;
static int          g_pool_idx   = 4;

static lv_obj_t * g_title_lbl;
static lv_obj_t * g_count_badge;
static lv_obj_t * g_count_lbl;
static lv_obj_t * g_add_btn;
static lv_obj_t * g_clear_btn;
static lv_obj_t * g_clear_lbl;
static lv_obj_t * g_list;

static void sync_unread(void)
{
    sw_state_t * s = sw_state_get();
    s->unread_notifs = g_item_count;
    sw_refresh_status_bar();
    if(g_count_lbl) {
        lv_label_set_text_fmt(g_count_lbl, "%d", g_item_count);
    }
}

static void rebuild_notifs(void);

static void del_notif_cb(lv_event_t * e)
{
    intptr_t idx = (intptr_t)lv_event_get_user_data(e);
    if(idx < 0 || idx >= g_item_count) return;

    for(int i = (int)idx; i < g_item_count - 1; i++) {
        g_items[i] = g_items[i + 1];
    }
    g_item_count--;
    sync_unread();
    rebuild_notifs();
}

static void add_notif_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    if(g_item_count >= MAX_NOTIFS) return;

    /* 插入最上方 */
    for(int i = g_item_count; i > 0; i--) {
        g_items[i] = g_items[i - 1];
    }
    g_items[0] = g_pool[g_pool_idx % (int)(sizeof(g_pool) / sizeof(g_pool[0]))];
    g_pool_idx++;
    g_item_count++;
    sync_unread();
    rebuild_notifs();
}

static void clear_all_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    g_item_count = 0;
    sync_unread();
    rebuild_notifs();
}

static void rebuild_notifs(void)
{
    const sw_palette_t * p = sw_palette_get();
    const lv_font_t * f12 = sw_font_text(12);
    const lv_font_t * f14 = sw_font_text(14);

    lv_obj_clean(g_list);

    if(g_item_count == 0) {
        lv_obj_t * empty_box = lv_obj_create(g_list);
        sw_obj_clean_box(empty_box);
        lv_obj_set_size(empty_box, LV_PCT(100), 200);

        lv_obj_t * bell = lv_label_create(empty_box);
        lv_obj_set_style_text_font(bell, &lv_font_montserrat_32, 0);
        lv_obj_set_style_text_color(bell, p->text_secondary, 0);
        lv_label_set_text(bell, LV_SYMBOL_BELL);
        lv_obj_align(bell, LV_ALIGN_CENTER, 0, -18);

        lv_obj_t * txt = lv_label_create(empty_box);
        lv_obj_set_style_text_font(txt, f14, 0);
        lv_obj_set_style_text_color(txt, p->text_secondary, 0);
        lv_label_set_text(txt, sw_tr("目前沒有新通知", "No new notifications"));
        lv_obj_align(txt, LV_ALIGN_CENTER, 0, 22);
        return;
    }

    for(int i = 0; i < g_item_count; i++) {
        const notif_item_t * it = &g_items[i];

        lv_obj_t * card = lv_obj_create(g_list);
        sw_obj_clean_box(card);
        lv_obj_set_size(card, LV_PCT(100), 66);
        lv_obj_set_style_radius(card, 14, 0);
        lv_obj_set_style_border_width(card, 1, 0);
        lv_obj_set_style_border_color(card, p->border, 0);
        lv_obj_set_style_bg_color(card, p->card, 0);
        lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
        lv_obj_set_style_pad_hor(card, 12, 0);

        /* 來源彩色圓點 */
        lv_obj_t * dot = lv_obj_create(card);
        sw_obj_clean_box(dot);
        lv_obj_set_size(dot, 8, 8);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dot, lv_color_hex(it->color_hex), 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_pos(dot, 0, 15);

        /* 來源名稱 */
        lv_obj_t * app = lv_label_create(card);
        lv_obj_set_style_text_font(app, f12, 0);
        lv_obj_set_style_text_color(app, lv_color_hex(it->color_hex), 0);
        lv_label_set_text(app, sw_tr(it->app_zh, it->app_en));
        lv_obj_set_pos(app, 14, 10);

        /* 時間 */
        lv_obj_t * tm = lv_label_create(card);
        lv_obj_set_style_text_font(tm, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(tm, p->text_secondary, 0);
        lv_label_set_text(tm, it->time_str);
        lv_obj_align(tm, LV_ALIGN_TOP_RIGHT, -26, 10);

        /* 單則刪除按鈕 */
        lv_obj_t * del = lv_button_create(card);
        lv_obj_set_size(del, 20, 20);
        lv_obj_set_style_radius(del, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_shadow_width(del, 0, 0);
        lv_obj_set_style_bg_color(del, p->card_alt, 0);
        lv_obj_set_style_pad_all(del, 0, 0);
        lv_obj_align(del, LV_ALIGN_TOP_RIGHT, 0, 8);
        lv_obj_add_event_cb(del, del_notif_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

        lv_obj_t * del_icon = lv_label_create(del);
        lv_obj_set_style_text_font(del_icon, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(del_icon, p->text_secondary, 0);
        lv_label_set_text(del_icon, LV_SYMBOL_CLOSE);
        lv_obj_center(del_icon);

        /* 內容文字 */
        lv_obj_t * msg = lv_label_create(card);
        lv_obj_set_width(msg, 256);
        lv_label_set_long_mode(msg, LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_font(msg, f14, 0);
        lv_obj_set_style_text_color(msg, p->text_primary, 0);
        lv_label_set_text(msg, sw_tr(it->msg_zh, it->msg_en));
        lv_obj_set_pos(msg, 0, 34);
    }
}

void sw_page_notifications_create(lv_obj_t * parent)
{
    /* 載入預設 4 則通知 */
    g_item_count = 4;
    for(int i = 0; i < g_item_count; i++) {
        g_items[i] = g_pool[i];
    }

    /* 頂部標題與操作鈕 */
    g_title_lbl = lv_label_create(parent);
    lv_obj_align(g_title_lbl, LV_ALIGN_TOP_LEFT, 22, 16);

    g_count_badge = lv_obj_create(parent);
    sw_obj_clean_box(g_count_badge);
    lv_obj_set_size(g_count_badge, 24, 18);
    lv_obj_set_style_radius(g_count_badge, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(g_count_badge, LV_OPA_COVER, 0);
    lv_obj_align(g_count_badge, LV_ALIGN_TOP_LEFT, 108, 17);

    g_count_lbl = lv_label_create(g_count_badge);
    lv_obj_set_style_text_font(g_count_lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(g_count_lbl, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(g_count_lbl);

    g_add_btn = lv_button_create(parent);
    lv_obj_set_size(g_add_btn, 28, 26);
    lv_obj_set_style_radius(g_add_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_add_btn, 0, 0);
    lv_obj_set_style_border_width(g_add_btn, 1, 0);
    lv_obj_set_style_pad_all(g_add_btn, 0, 0);
    lv_obj_align(g_add_btn, LV_ALIGN_TOP_RIGHT, -84, 13);
    lv_obj_add_event_cb(g_add_btn, add_notif_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * add_icon = lv_label_create(g_add_btn);
    lv_obj_set_style_text_font(add_icon, &lv_font_montserrat_12, 0);
    lv_label_set_text(add_icon, LV_SYMBOL_PLUS);
    lv_obj_center(add_icon);

    g_clear_btn = lv_button_create(parent);
    lv_obj_set_size(g_clear_btn, 60, 26);
    lv_obj_set_style_radius(g_clear_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(g_clear_btn, 0, 0);
    lv_obj_set_style_border_width(g_clear_btn, 1, 0);
    lv_obj_set_style_pad_all(g_clear_btn, 0, 0);
    lv_obj_align(g_clear_btn, LV_ALIGN_TOP_RIGHT, -18, 13);
    lv_obj_add_event_cb(g_clear_btn, clear_all_cb, LV_EVENT_CLICKED, NULL);

    g_clear_lbl = lv_label_create(g_clear_btn);
    lv_obj_center(g_clear_lbl);

    /* 可捲動通知清單 */
    g_list = lv_obj_create(parent);
    sw_obj_clean_box(g_list);
    lv_obj_add_flag(g_list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(g_list, 286, 292);
    lv_obj_align(g_list, LV_ALIGN_TOP_MID, 0, 48);
    lv_obj_set_flex_flow(g_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(g_list, 8, 0);
    lv_obj_set_scrollbar_mode(g_list, LV_SCROLLBAR_MODE_AUTO);

    sync_unread();
}

void sw_page_notifications_update_i18n(void)
{
    lv_obj_set_style_text_font(g_title_lbl, sw_font_text(16), 0);
    lv_label_set_text(g_title_lbl, sw_tr("通知中心", "Alerts"));

    lv_obj_set_style_text_font(g_clear_lbl, sw_font_text(12), 0);
    lv_label_set_text(g_clear_lbl, sw_tr("清除", "Clear"));

    /* 英文標籤略寬，調整未讀徽章位置避免重疊 */
    lv_obj_align_to(g_count_badge, g_title_lbl, LV_ALIGN_OUT_RIGHT_MID, 8, 0);

    rebuild_notifs();
}

void sw_page_notifications_update_theme(void)
{
    const sw_palette_t * p = sw_palette_get();

    lv_obj_set_style_text_color(g_title_lbl, p->text_primary, 0);
    lv_obj_set_style_bg_color(g_count_badge, p->danger, 0);

    lv_obj_set_style_bg_color(g_add_btn, p->card, 0);
    lv_obj_set_style_border_color(g_add_btn, p->border, 0);
    lv_obj_set_style_text_color(g_add_btn, p->accent, 0);

    lv_obj_set_style_bg_color(g_clear_btn, p->card, 0);
    lv_obj_set_style_border_color(g_clear_btn, p->border, 0);
    lv_obj_set_style_text_color(g_clear_lbl, p->text_secondary, 0);

    rebuild_notifs();
}
