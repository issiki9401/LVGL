/**
 * @file nttuai_av_main.c
 * @brief 1036x720 LVGL 播放 NTTUAI.mp4 影片進入點（支援 VS Code 一鍵同步音訊模式）
 */

#define _DEFAULT_SOURCE

#include <ctype.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "lvgl/lvgl.h"
#include "src/hal/hal.h"
#include "lv_example_nttuai_av.h"

#define DEFAULT_VIDEO_PATH "project/nttuai_av/NTTUAI.mp4"
#define WINDOW_WIDTH       1036
#define WINDOW_HEIGHT      720
#define TASKKILL_WSL_PATH  "/mnt/c/Windows/System32/taskkill.exe"

static volatile sig_atomic_t g_running = 1;
static pid_t g_audio_pid = -1;
static bool g_audio_is_windows = false;
static bool g_atexit_registered = false;

static void handle_exit_signal(int sig)
{
    (void)sig;
    g_running = 0;
}

static void on_video_finished(void * user_data)
{
    (void)user_data;
    printf("[nttuai_av] 影片播放完畢。\n");
    g_running = 0;
}

static void print_usage(const char * prog)
{
    printf(
        "用法: %s [選項] [mp4檔案路徑]\n"
        "\n"
        "選項:\n"
        "  -h, --help          顯示此說明\n"
        "  --loop              開啟循環播放（預設播完一次自動結束）\n"
        "  --with-audio        一併在背景啟動音訊播放（供 VS Code 一鍵啟動使用）\n"
        "  --audio-delay <秒>  搭配 --with-audio 的音訊啟動延遲秒數（預設 0.0）\n"
        "\n"
        "預設影片路徑: %s（工作目錄須為專案根目錄）\n",
        prog, DEFAULT_VIDEO_PATH);
}

static void redirect_stdio_to_devnull(void)
{
    int devnull = open("/dev/null", O_RDWR);
    if(devnull >= 0) {
        dup2(devnull, STDIN_FILENO);
        dup2(devnull, STDOUT_FILENO);
        dup2(devnull, STDERR_FILENO);
        if(devnull > STDERR_FILENO) {
            close(devnull);
        }
    }
}

static bool linux_path_to_windows(const char * linux_path, char * out, size_t out_size)
{
    if(linux_path == NULL || out == NULL || out_size < 4) {
        return false;
    }

    char resolved[PATH_MAX];
    if(realpath(linux_path, resolved) == NULL) {
        return false;
    }

    /* 僅轉換 WSL 掛載的 Windows 磁碟路徑（/mnt/<drive>/...） */
    if(strncmp(resolved, "/mnt/", 5) != 0 ||
       !isalpha((unsigned char)resolved[5]) ||
       resolved[6] != '/') {
        return false;
    }

    size_t tail_len = strlen(resolved + 6);
    if(2 + tail_len + 1 > out_size) {
        return false;
    }

    out[0] = (char)toupper((unsigned char)resolved[5]);
    out[1] = ':';
    for(size_t i = 0; i < tail_len; i++) {
        char c = resolved[6 + i];
        out[2 + i] = (c == '/') ? '\\' : c;
    }
    out[2 + tail_len] = '\0';
    return true;
}

static bool find_executable_in_path(const char * name, char * out, size_t out_size)
{
    if(name == NULL || name[0] == '\0' || out == NULL || out_size == 0) {
        return false;
    }

    /* 若已包含斜線，直接檢查該路徑 */
    if(strchr(name, '/') != NULL) {
        if(access(name, X_OK) == 0 && strlen(name) + 1 <= out_size) {
            strcpy(out, name);
            return true;
        }
        return false;
    }

    const char * path_env = getenv("PATH");
    if(path_env == NULL) {
        return false;
    }

    const char * p = path_env;
    while(*p != '\0') {
        const char * sep = strchr(p, ':');
        size_t dir_len = (sep != NULL) ? (size_t)(sep - p) : strlen(p);

        if(dir_len > 0) {
            char candidate[PATH_MAX];
            if(dir_len + 1 + strlen(name) + 1 <= sizeof(candidate)) {
                memcpy(candidate, p, dir_len);
                candidate[dir_len] = '/';
                strcpy(candidate + dir_len + 1, name);
                if(access(candidate, X_OK) == 0 && strlen(candidate) + 1 <= out_size) {
                    strcpy(out, candidate);
                    return true;
                }
            }
        }

        if(sep == NULL) {
            break;
        }
        p = sep + 1;
    }

    return false;
}

static void stop_audio(void)
{
    pid_t pid = g_audio_pid;
    bool is_windows = g_audio_is_windows;
    g_audio_pid = -1;
    g_audio_is_windows = false;

    if(pid > 0) {
        kill(pid, SIGTERM);
        int status = 0;
        bool exited = false;
        /* 最多等待約 150ms 讓音訊行程正常退出 */
        for(int i = 0; i < 15; i++) {
            pid_t r = waitpid(pid, &status, WNOHANG);
            if(r == pid || r < 0) {
                exited = true;
                break;
            }
            struct timespec ts = { 0, 10000000L }; /* 10ms */
            nanosleep(&ts, NULL);
        }
        if(!exited) {
            kill(pid, SIGKILL);
            waitpid(pid, &status, 0);
        }
    }

    /* 透過 WSL interop 啟動的 Windows ffplay.exe 需補一次 taskkill 確保立即靜音 */
    if(is_windows && access(TASKKILL_WSL_PATH, X_OK) == 0) {
        pid_t tk = fork();
        if(tk == 0) {
            redirect_stdio_to_devnull();
            execl(TASKKILL_WSL_PATH, "taskkill.exe", "/F", "/IM", "ffplay.exe", (char *)NULL);
            _exit(127);
        }
        else if(tk > 0) {
            int status = 0;
            waitpid(tk, &status, 0);
        }
    }
}

static void start_audio(const char * video_path, double delay_sec, bool loop_mode)
{
    const char * fs_path = video_path;
    if(fs_path != NULL && fs_path[0] == 'A' && fs_path[1] == ':') {
        fs_path += 2;
    }

    char ffplay_bin[PATH_MAX];
    char media_arg[PATH_MAX];
    bool use_windows = false;

    /* 優先尋找 Windows ffplay.exe（走 Windows 音訊輸出，與教材作法一致） */
    const char * env_ffplay = getenv("FFPLAY_BIN");
    bool found_win_bin = false;
    if(env_ffplay != NULL && env_ffplay[0] != '\0') {
        found_win_bin = find_executable_in_path(env_ffplay, ffplay_bin, sizeof(ffplay_bin));
    }
    if(!found_win_bin) {
        found_win_bin = find_executable_in_path("ffplay.exe", ffplay_bin, sizeof(ffplay_bin));
    }

    if(found_win_bin && linux_path_to_windows(fs_path, media_arg, sizeof(media_arg))) {
        use_windows = true;
    }
    else if(find_executable_in_path("ffplay", ffplay_bin, sizeof(ffplay_bin)) ||
            find_executable_in_path("/usr/bin/ffplay", ffplay_bin, sizeof(ffplay_bin))) {
        char resolved[PATH_MAX];
        if(realpath(fs_path, resolved) != NULL) {
            strncpy(media_arg, resolved, sizeof(media_arg) - 1);
            media_arg[sizeof(media_arg) - 1] = '\0';
        }
        else {
            strncpy(media_arg, fs_path, sizeof(media_arg) - 1);
            media_arg[sizeof(media_arg) - 1] = '\0';
        }
        use_windows = false;
    }
    else {
        fprintf(stderr, "[nttuai_av] 警告: 找不到 ffplay.exe 或 ffplay，將以無聲模式播放。\n");
        return;
    }

    if(!g_atexit_registered) {
        atexit(stop_audio);
        g_atexit_registered = true;
    }

    pid_t pid = fork();
    if(pid < 0) {
        perror("[nttuai_av] 無法建立音訊播放子行程");
        return;
    }

    if(pid == 0) {
        redirect_stdio_to_devnull();

        if(delay_sec > 0.0) {
            struct timespec ts;
            ts.tv_sec = (time_t)delay_sec;
            ts.tv_nsec = (long)((delay_sec - (double)ts.tv_sec) * 1000000000.0);
            if(ts.tv_nsec < 0) ts.tv_nsec = 0;
            if(ts.tv_nsec >= 1000000000L) ts.tv_nsec = 999999999L;
            nanosleep(&ts, NULL);
        }

        if(loop_mode) {
            execl(ffplay_bin, ffplay_bin,
                  "-nodisp", "-autoexit", "-loglevel", "error",
                  "-loop", "0", media_arg, (char *)NULL);
        }
        else {
            execl(ffplay_bin, ffplay_bin,
                  "-nodisp", "-autoexit", "-loglevel", "error",
                  media_arg, (char *)NULL);
        }
        _exit(127);
    }

    g_audio_pid = pid;
    g_audio_is_windows = use_windows;
    printf("[nttuai_av] 已啟動背景音訊（%s，延遲 %.2f 秒）\n",
           use_windows ? "Windows ffplay.exe" : "Linux ffplay",
           delay_sec);
}

int main(int argc, char ** argv)
{
    const char * video_path = NULL;
    bool loop_mode = false;
    bool with_audio = false;
    double audio_delay = 0.0;

    for(int i = 1; i < argc; i++) {
        if(strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        else if(strcmp(argv[i], "--loop") == 0) {
            loop_mode = true;
        }
        else if(strcmp(argv[i], "--with-audio") == 0) {
            with_audio = true;
        }
        else if(strcmp(argv[i], "--audio-delay") == 0) {
            if(i + 1 >= argc) {
                fprintf(stderr, "錯誤: --audio-delay 需要提供秒數\n");
                print_usage(argv[0]);
                return 1;
            }
            char * endptr = NULL;
            double val = strtod(argv[++i], &endptr);
            if(endptr == argv[i] || *endptr != '\0' || val < 0.0 || val > 60.0) {
                fprintf(stderr, "錯誤: 無效的音訊延遲秒數 '%s'（請輸入 0 ~ 60）\n", argv[i]);
                return 1;
            }
            audio_delay = val;
        }
        else if(argv[i][0] == '-') {
            fprintf(stderr, "錯誤: 未知參數 '%s'\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
        else if(video_path == NULL) {
            video_path = argv[i];
        }
        else {
            fprintf(stderr, "錯誤: 過多位置參數 '%s'\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if(video_path == NULL) {
        video_path = DEFAULT_VIDEO_PATH;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_exit_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    /* 初始化 LVGL 與 1036x720 SDL 視窗（需於專案根目錄執行） */
    lv_init();
    lv_display_t * disp = sdl_hal_init(WINDOW_WIDTH, WINDOW_HEIGHT);
    if(disp != NULL) {
        lv_sdl_window_set_title(disp, "NTTUAI.mp4 - LVGL AV Player");
    }

    bool loaded = lv_example_nttuai_av(video_path, loop_mode,
                                       loop_mode ? NULL : on_video_finished,
                                       NULL);
    if(loaded) {
        printf("[nttuai_av] 影片來源: %s\n", video_path);
        fflush(stdout);
        if(with_audio) {
            start_audio(video_path, audio_delay, loop_mode);
        }
    }

    while(g_running) {
        uint32_t t = lv_timer_handler();
        if(t > 10) t = 10;
        lv_delay_ms(t);
    }

    stop_audio();
    return 0;
}
