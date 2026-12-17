/**
 * @file ffmpeg_rtp_audio_ui.c
 * @brief 共用 FFmpeg RTP 音訊串流 LVGL 控制介面實作
 */

#define _DEFAULT_SOURCE

#include "ffmpeg_rtp_audio_ui.h"

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "lvgl/lvgl.h"
#include "src/hal/hal.h"

#define DEFAULT_RTP_IP   "10.1.78.27"
#define DEFAULT_RTP_PORT "1234"

typedef struct {
    const char * input_path;
    const char * target_ip;
    const char * target_port;
    bool loop;
    bool strip_video;
    bool file_exists;
    lv_obj_t * status_label;
} rtp_ui_state_t;

static pid_t g_pid = -1;
static volatile sig_atomic_t g_running = 1;
static rtp_ui_state_t g_state;

static void handle_exit_signal(int sig)
{
    (void)sig;
    g_running = 0;
}

static void stop_stream(void)
{
    if(g_pid <= 0) {
        return;
    }

    pid_t pid = g_pid;
    g_pid = -1;

    kill(pid, SIGTERM);

    for(int i = 0; i < 20; i++) {
        int status = 0;
        pid_t res = waitpid(pid, &status, WNOHANG);
        if(res == pid || (res < 0 && errno != EINTR)) {
            return;
        }
        usleep(50000);
    }

    kill(pid, SIGKILL);
    while(waitpid(pid, NULL, 0) < 0 && errno == EINTR) {
    }
}

static void set_status_text(const char * text, uint32_t hex_color)
{
    if(g_state.status_label == NULL) {
        return;
    }
    lv_label_set_text(g_state.status_label, text);
    lv_obj_set_style_text_color(g_state.status_label, lv_color_hex(hex_color), 0);
}

static bool start_stream(void)
{
    stop_stream();

    if(!g_state.file_exists) {
        set_status_text("Status: File not found!", 0xEF4444);
        return false;
    }

    char rtp_url[256];
    snprintf(rtp_url, sizeof(rtp_url), "rtp://%s:%s", g_state.target_ip, g_state.target_port);

    pid_t pid = fork();
    if(pid < 0) {
        perror("[ffmpeg_rtp] fork 失敗，無法啟動音訊串流");
        set_status_text("Status: Fork failed", 0xEF4444);
        return false;
    }

    if(pid == 0) {
        prctl(PR_SET_PDEATHSIG, SIGTERM);

        char * args[16];
        int idx = 0;
        args[idx++] = "ffmpeg";
        args[idx++] = "-loglevel";
        args[idx++] = "warning";
        if(g_state.loop) {
            args[idx++] = "-stream_loop";
            args[idx++] = "-1";
        }
        args[idx++] = "-re";
        args[idx++] = "-i";
        args[idx++] = (char *)g_state.input_path;
        if(g_state.strip_video) {
            args[idx++] = "-vn";
        }
        args[idx++] = "-acodec";
        args[idx++] = "libmp3lame";
        args[idx++] = "-ab";
        args[idx++] = "128k";
        args[idx++] = "-f";
        args[idx++] = "rtp";
        args[idx++] = rtp_url;
        args[idx] = NULL;

        execvp("ffmpeg", args);
        perror("[ffmpeg_rtp] execvp ffmpeg 失敗");
        _exit(127);
    }

    g_pid = pid;
    set_status_text("Status: Streaming...", 0x22C55E);
    return true;
}

static void on_restart_clicked(lv_event_t * e)
{
    (void)e;
    start_stream();
}

static void on_stop_clicked(lv_event_t * e)
{
    (void)e;
    stop_stream();
    if(g_state.file_exists) {
        set_status_text("Status: Stopped", 0xF59E0B);
    }
}

static void poll_child_timer_cb(lv_timer_t * timer)
{
    (void)timer;
    if(g_pid <= 0) {
        return;
    }

    int status = 0;
    pid_t res = waitpid(g_pid, &status, WNOHANG);
    if(res == g_pid) {
        g_pid = -1;
        if(WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            set_status_text("Status: Finished", 0x38BDF8);
        }
        else {
            set_status_text("Status: Stopped (exit error)", 0xEF4444);
        }
    }
}

static const char * resolve_default_input(const ffmpeg_rtp_audio_app_cfg_t * cfg)
{
    for(size_t i = 0; i < cfg->candidate_count; i++) {
        if(access(cfg->default_candidates[i], R_OK) == 0) {
            return cfg->default_candidates[i];
        }
    }
    return cfg->candidate_count > 0 ? cfg->default_candidates[0] : "";
}

static void print_usage(const char * prog)
{
    printf(
        "用法: %s [選項] [輸入檔案]\n"
        "\n"
        "選項:\n"
        "  --ip <IP>     指定 Windows VLC 接收端 IP（預設: $RTP_TARGET_IP 或 %s）\n"
        "  --port <PORT> 指定 RTP/UDP 連接埠（預設: $RTP_TARGET_PORT 或 %s）\n"
        "  --loop        循環串流（在 -re 前加上 -stream_loop -1）\n"
        "  -h, --help    顯示此說明\n",
        prog, DEFAULT_RTP_IP, DEFAULT_RTP_PORT);
}

static void create_ui(const ffmpeg_rtp_audio_app_cfg_t * cfg)
{
    lv_obj_t * scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0F172A), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    lv_obj_t * card = lv_obj_create(scr);
    lv_obj_set_size(card, 444, 224);
    lv_obj_center(card);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x1E293B), 0);
    lv_obj_set_style_border_color(card, lv_color_hex(0x334155), 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, 12, 0);
    lv_obj_set_style_pad_all(card, 16, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);

    lv_obj_t * title_lbl = lv_label_create(card);
    lv_label_set_text(title_lbl, cfg->title);
    lv_obj_set_style_text_color(title_lbl, lv_color_hex(0xF8FAFC), 0);
    lv_obj_set_style_text_font(title_lbl, &lv_font_montserrat_16, 0);

    lv_obj_t * info_box = lv_obj_create(card);
    lv_obj_remove_style_all(info_box);
    lv_obj_set_width(info_box, LV_PCT(100));
    lv_obj_set_height(info_box, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(info_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(info_box, 6, 0);

    lv_obj_t * file_lbl = lv_label_create(info_box);
    lv_obj_set_width(file_lbl, LV_PCT(100));
    lv_label_set_long_mode(file_lbl, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text_fmt(file_lbl, "File: %s", g_state.input_path);
    lv_obj_set_style_text_color(file_lbl, lv_color_hex(0xCBD5E1), 0);

    lv_obj_t * target_lbl = lv_label_create(info_box);
    lv_obj_set_width(target_lbl, LV_PCT(100));
    lv_label_set_text_fmt(target_lbl, "Target: rtp://%s:%s%s",
                          g_state.target_ip,
                          g_state.target_port,
                          g_state.loop ? " (loop)" : "");
    lv_obj_set_style_text_color(target_lbl, lv_color_hex(0x94A3B8), 0);

    g_state.status_label = lv_label_create(info_box);
    lv_obj_set_width(g_state.status_label, LV_PCT(100));
    set_status_text("Status: Initializing...", 0x94A3B8);

    lv_obj_t * btn_row = lv_obj_create(card);
    lv_obj_remove_style_all(btn_row);
    lv_obj_set_width(btn_row, LV_PCT(100));
    lv_obj_set_height(btn_row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(btn_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(btn_row, 12, 0);

    lv_obj_t * restart_btn = lv_button_create(btn_row);
    lv_obj_set_size(restart_btn, 120, 38);
    lv_obj_set_style_bg_color(restart_btn, lv_color_hex(0x2563EB), 0);
    lv_obj_add_event_cb(restart_btn, on_restart_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_t * restart_lbl = lv_label_create(restart_btn);
    lv_label_set_text(restart_lbl, "Restart");
    lv_obj_center(restart_lbl);

    lv_obj_t * stop_btn = lv_button_create(btn_row);
    lv_obj_set_size(stop_btn, 120, 38);
    lv_obj_set_style_bg_color(stop_btn, lv_color_hex(0xDC2626), 0);
    lv_obj_add_event_cb(stop_btn, on_stop_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_t * stop_lbl = lv_label_create(stop_btn);
    lv_label_set_text(stop_lbl, "Stop");
    lv_obj_center(stop_lbl);
}

int ffmpeg_rtp_audio_run(int argc, char ** argv, const ffmpeg_rtp_audio_app_cfg_t * cfg)
{
    memset(&g_state, 0, sizeof(g_state));
    g_state.strip_video = cfg->strip_video;

    g_state.target_ip = getenv("RTP_TARGET_IP");
    if(g_state.target_ip == NULL || g_state.target_ip[0] == '\0') {
        g_state.target_ip = DEFAULT_RTP_IP;
    }

    g_state.target_port = getenv("RTP_TARGET_PORT");
    if(g_state.target_port == NULL || g_state.target_port[0] == '\0') {
        g_state.target_port = DEFAULT_RTP_PORT;
    }

    const char * input_arg = NULL;

    for(int i = 1; i < argc; i++) {
        if(strcmp(argv[i], "--ip") == 0) {
            if(i + 1 >= argc) {
                fprintf(stderr, "錯誤: --ip 需要指定 IP 位址\n");
                return 1;
            }
            g_state.target_ip = argv[++i];
        }
        else if(strcmp(argv[i], "--port") == 0) {
            if(i + 1 >= argc) {
                fprintf(stderr, "錯誤: --port 需要指定連接埠\n");
                return 1;
            }
            g_state.target_port = argv[++i];
        }
        else if(strcmp(argv[i], "--loop") == 0) {
            g_state.loop = true;
        }
        else if(strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        else if(argv[i][0] == '-') {
            fprintf(stderr, "錯誤: 未知參數 '%s'\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
        else {
            input_arg = argv[i];
        }
    }

    g_state.input_path = (input_arg != NULL) ? input_arg : resolve_default_input(cfg);
    g_state.file_exists = (g_state.input_path[0] != '\0' && access(g_state.input_path, R_OK) == 0);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_exit_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    atexit(stop_stream);

    lv_init();
    sdl_hal_init(480, 260);

    create_ui(cfg);
    lv_timer_create(poll_child_timer_cb, 250, NULL);

    if(g_state.file_exists) {
        printf("[%s] 輸入檔案: %s\n", cfg->title, g_state.input_path);
        printf("[%s] 串流模式: %s\n", cfg->title,
               g_state.strip_video ? "MP4 純音訊 (-vn)" : "MP3 音訊");
        printf("[%s] 目標位址: rtp://%s:%s\n", cfg->title, g_state.target_ip, g_state.target_port);
        printf("[%s] Windows VLC 接收指令:\n"
               "  \"C:\\Program Files (x86)\\VideoLAN\\VLC\\VLC.exe\" udp://@:%s --sout-all --loop\n",
               cfg->title, g_state.target_port);
        fflush(stdout);
        start_stream();
    }
    else {
        fprintf(stderr, "[%s] 找不到檔案: %s\n", cfg->title, g_state.input_path);
        set_status_text("Status: File not found!", 0xEF4444);
    }

    while(g_running) {
        uint32_t t = lv_timer_handler();
        if(t > 10) t = 10;
        lv_delay_ms(t);
    }

    stop_stream();
    return 0;
}
