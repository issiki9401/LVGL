/**
 * @file smartwatch_main.c
 * @brief 智慧手錶專案獨立進入點（320×360 SDL2 模擬器）
 *
 * 支援命令列參數：
 *   --page=<watchface|control|health|weather|music|stopwatch|notifications>
 *   --lang=<zh|en>
 *   --face=<digital|analog>
 *   --theme=<amoled|midnight>
 *   --screenshot=<output.bmp>   （渲染數幀後儲存 BMP 並結束，供自動驗證使用）
 */

#ifndef _DEFAULT_SOURCE
  #define _DEFAULT_SOURCE
#endif

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#ifdef _MSC_VER
  #include <Windows.h>
#else
  #include <unistd.h>
#endif

#include <SDL.h>
#include "lvgl/lvgl.h"
#include "src/hal/hal.h"
#include "project/smartwatch/smartwatch.h"

/* 將目前 SDL 視窗渲染畫面儲存為 BMP 檔案 */
static void save_sdl_screenshot(lv_display_t * disp, const char * filename)
{
    SDL_Renderer * renderer = (SDL_Renderer *)lv_sdl_window_get_renderer(disp);
    if(renderer == NULL) {
        fprintf(stderr, "smartwatch: 無法取得 SDL renderer\n");
        return;
    }

    int w = 320;
    int h = 360;
    SDL_GetRendererOutputSize(renderer, &w, &h);

    SDL_Surface * surface = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if(surface == NULL) return;

    if(SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ARGB8888, surface->pixels, surface->pitch) == 0) {
        if(SDL_SaveBMP(surface, filename) == 0) {
            printf("smartwatch: 已儲存截圖 %s (%dx%d)\n", filename, w, h);
        }
    }
    SDL_FreeSurface(surface);
}

#if LV_USE_OS != LV_OS_FREERTOS

int main(int argc, char ** argv)
{
    const char * arg_page  = NULL;
    const char * arg_lang  = NULL;
    const char * arg_face  = NULL;
    const char * arg_theme = NULL;
    const char * arg_shot  = getenv("LVGL_AUTO_SCREENSHOT");

    for(int i = 1; i < argc; i++) {
        if(strncmp(argv[i], "--page=", 7) == 0)            arg_page  = argv[i] + 7;
        else if(strncmp(argv[i], "--lang=", 7) == 0)       arg_lang  = argv[i] + 7;
        else if(strncmp(argv[i], "--face=", 7) == 0)       arg_face  = argv[i] + 7;
        else if(strncmp(argv[i], "--theme=", 8) == 0)      arg_theme = argv[i] + 8;
        else if(strncmp(argv[i], "--screenshot=", 13) == 0) arg_shot = argv[i] + 13;
    }

    /* 初始化 LVGL 與 320×360 SDL 視窗 */
    lv_init();
    lv_display_t * disp = sdl_hal_init(320, 360);
    lv_sdl_window_set_title(disp, "LVGL Smartwatch (320x360)");

    /* 建立智慧手錶 UI */
    lv_smartwatch_create();

    /* 套用啟動參數 */
    if(arg_lang)  lv_smartwatch_set_lang_by_name(arg_lang);
    if(arg_face)  lv_smartwatch_set_face_by_name(arg_face);
    if(arg_theme) lv_smartwatch_set_theme_by_name(arg_theme);
    if(arg_page)  lv_smartwatch_goto_page(arg_page);

    int frame_count = 0;

    while(1) {
        uint32_t sleep_time_ms = lv_timer_handler();
        if(sleep_time_ms == LV_NO_TIMER_READY) {
            sleep_time_ms = LV_DEF_REFR_PERIOD;
        }

        if(arg_shot != NULL && arg_shot[0] != '\0') {
            frame_count++;
            if(frame_count == 12) {
                lv_refr_now(disp);
                save_sdl_screenshot(disp, arg_shot);
                break;
            }
        }

#ifdef _MSC_VER
        Sleep(sleep_time_ms);
#else
        usleep(sleep_time_ms * 1000);
#endif
    }

    return 0;
}

#endif
