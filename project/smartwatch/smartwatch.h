/**
 * @file smartwatch.h
 * @brief 智慧手錶專案公開介面（320×360 圓角方形，對齊 Redmi Watch 2 Lite 風格）
 */

#ifndef SMARTWATCH_H
#define SMARTWATCH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 建立智慧手錶完整介面與各功能頁面
 */
void lv_smartwatch_create(void);

/**
 * 切換至指定頁面
 * @param page_name "watchface" | "control" | "health" | "weather" |
 *                  "music" | "stopwatch" | "notifications"
 */
void lv_smartwatch_goto_page(const char * page_name);

/**
 * 以名稱設定介面語言（"zh" 繁體中文 / "en" English）
 */
void lv_smartwatch_set_lang_by_name(const char * lang);

/**
 * 以名稱設定主錶盤樣式（"digital" 數位 / "analog" 指針）
 */
void lv_smartwatch_set_face_by_name(const char * face);

/**
 * 以名稱設定配色主題（"amoled" 純黑 / "midnight" 午夜藍）
 */
void lv_smartwatch_set_theme_by_name(const char * theme);

/**
 * 處理鍵盤快捷鍵（方向鍵切頁、ESC/HOME 回主錶盤或關閉手電筒）
 */
void lv_smartwatch_handle_key(uint32_t key);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* SMARTWATCH_H */
