/**
 * @file ffmpeg_ai_robot_main.c
 * @brief 結合兩份簡報：640x480 LVGL 播放 ai-robot.mp4 畫面，並同步透過 FFmpeg RTP 串流音訊至 Windows VLC
 */

#define _DEFAULT_SOURCE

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
#include "lv_example_ffmpeg_ai_robot.h"

#define DEFAULT_RTP_IP   "10.1.78.27"
#define DEFAULT_RTP_PORT "1234"

static pid_t g_audio_pid = -1;
static volatile sig_atomic_t g_running = 1;

static void handle_exit_signal(int sig)
{
    (void)sig;
    g_running = 0;
}

static void stop_audio_stream(void)
{
    if(g_audio_pid <= 0) {
        return;
    }

    pid_t pid = g_audio_pid;
    g_audio_pid = -1;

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

static pid_t start_audio_stream(const char * video_path, const char * ip, const char * port)
{
    char rtp_url[256];
    snprintf(rtp_url, sizeof(rtp_url), "rtp://%s:%s", ip, port);

    pid_t pid = fork();
    if(pid < 0) {
        perror("[ffmpeg_ai_robot] fork 失敗，無法啟動音訊串流");
        return -1;
    }

    if(pid == 0) {
        /* 當父行程結束或異常終止時，由核心自動向子行程發送 SIGTERM */
        prctl(PR_SET_PDEATHSIG, SIGTERM);

        execlp("ffmpeg",
               "ffmpeg",
               "-loglevel", "warning",
               "-stream_loop", "-1",
               "-re",
               "-i", video_path,
               "-vn",
               "-acodec", "libmp3lame",
               "-ab", "128k",
               "-f", "rtp",
               rtp_url,
               (char *)NULL);

        perror("[ffmpeg_ai_robot] execlp ffmpeg 失敗");
        _exit(127);
    }

    return pid;
}

static const char * resolve_default_video_path(void)
{
    static const char * const candidates[] = {
        "project/ffmpeg/TSMC.mp4",
        "project/ffmpeg/ai-robot.mp4",
        "lvgl/examples/libs/ffmpeg/ai-robot.mp4",
    };

    for(size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        if(access(candidates[i], R_OK) == 0) {
            return candidates[i];
        }
    }
    return candidates[0];
}

static void print_usage(const char * prog)
{
    printf(
        "用法: %s [選項] [mp4檔案路徑]\n"
        "\n"
        "選項:\n"
        "  --ip <IP>     指定 Windows VLC 接收端 IP（預設: $RTP_TARGET_IP 或 %s）\n"
        "  --port <PORT> 指定 RTP/UDP 連接埠（預設: $RTP_TARGET_PORT 或 %s）\n"
        "  --no-audio    只播放 LVGL 畫面，不啟動 FFmpeg RTP 音訊串流（亦可用 RTP_AUDIO=0）\n"
        "  -h, --help    顯示此說明\n",
        prog, DEFAULT_RTP_IP, DEFAULT_RTP_PORT);
}

int main(int argc, char ** argv)
{
    const char * target_ip = getenv("RTP_TARGET_IP");
    if(target_ip == NULL || target_ip[0] == '\0') {
        target_ip = DEFAULT_RTP_IP;
    }

    const char * target_port = getenv("RTP_TARGET_PORT");
    if(target_port == NULL || target_port[0] == '\0') {
        target_port = DEFAULT_RTP_PORT;
    }

    bool enable_audio = true;
    const char * env_audio = getenv("RTP_AUDIO");
    if(env_audio != NULL && strcmp(env_audio, "0") == 0) {
        enable_audio = false;
    }

    const char * video_path = NULL;

    for(int i = 1; i < argc; i++) {
        if(strcmp(argv[i], "--ip") == 0) {
            if(i + 1 >= argc) {
                fprintf(stderr, "錯誤: --ip 需要指定 IP 位址\n");
                return 1;
            }
            target_ip = argv[++i];
        }
        else if(strcmp(argv[i], "--port") == 0) {
            if(i + 1 >= argc) {
                fprintf(stderr, "錯誤: --port 需要指定連接埠\n");
                return 1;
            }
            target_port = argv[++i];
        }
        else if(strcmp(argv[i], "--no-audio") == 0) {
            enable_audio = false;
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
            video_path = argv[i];
        }
    }

    if(video_path == NULL) {
        video_path = resolve_default_video_path();
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_exit_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    atexit(stop_audio_stream);

    /* 初始化 LVGL 與 640x480 SDL 視窗（對應第一份簡報第 15、17 頁） */
    lv_init();
    sdl_hal_init(640, 480);

    bool video_ready = lv_example_ffmpeg_ai_robot(video_path);
    if(video_ready && enable_audio) {
        printf("[ffmpeg_ai_robot] 影片來源: %s\n", video_path);
        printf("[ffmpeg_ai_robot] 音訊串流目標: rtp://%s:%s\n", target_ip, target_port);
        printf("[ffmpeg_ai_robot] Windows VLC 接收指令:\n"
               "  \"C:\\Program Files (x86)\\VideoLAN\\VLC\\VLC.exe\" udp://@:%s --sout-all --loop\n",
               target_port);
        fflush(stdout);

        g_audio_pid = start_audio_stream(video_path, target_ip, target_port);
    }
    else if(video_ready) {
        printf("[ffmpeg_ai_robot] 影片來源: %s（已停用音訊串流）\n", video_path);
    }

    while(g_running) {
        uint32_t t = lv_timer_handler();
        if(t > 10) t = 10;
        lv_delay_ms(t);
    }

    stop_audio_stream();
    return 0;
}
