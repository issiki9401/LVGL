#include "lvgl/lvgl.h"
#include "lv_example_freetype_cjk.h"
#include <unistd.h>

#if LV_USE_FREETYPE

/* 自動尋找 NotoSerifCJK 字型檔案路徑（共用 pc_monitor 內建字型） */
static const char * find_font_path(void)
{
    static const char * paths[] = {
        "./project/pc_monitor/NotoSerifCJK-Regular.ttc",
        "../project/pc_monitor/NotoSerifCJK-Regular.ttc",
        "/home/sshuser/LVGL/project/pc_monitor/NotoSerifCJK-Regular.ttc"
    };
    for(size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        if(access(paths[i], R_OK) == 0) {
            return paths[i];
        }
    }
    return paths[0];
}

/**
 * 使用 FreeType 載入 Noto CJK 字型並顯示多國語言文字
 */
void lv_example_freetype_cjk(void)
{
    /* 建立 FreeType 字型 */
    const char * font_path = find_font_path();
    lv_font_t * font = lv_freetype_font_create(font_path,
                                               LV_FREETYPE_FONT_RENDER_MODE_BITMAP,
                                               24,
                                               LV_FREETYPE_FONT_STYLE_NORMAL);

    if(!font) {
        LV_LOG_ERROR("freetype font create failed.");
        return;
    }

    /* 建立套用新字型的樣式 */
    static lv_style_t style;
    lv_style_init(&style);
    lv_style_set_text_font(&style, font);
    lv_style_set_text_align(&style, LV_TEXT_ALIGN_CENTER);

    /* 建立標籤並套用多國語系測試文字 */
    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_obj_add_style(label, &style, 0);
    lv_label_set_text(label, "Hello, 您好\nNoto 中文字型, 日文, 한국");
    lv_obj_center(label);
}

#else

void lv_example_freetype_cjk(void)
{
    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "FreeType is not installed");
    lv_obj_center(label);
}

#endif
