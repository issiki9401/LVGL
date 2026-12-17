/**
 * @file ffmpeg_stream_mp4_audio_main.c
 * @brief 第二份簡報測試 2：從 TSMC.mp4 抽取純音訊（-vn）透過 FFmpeg RTP 串流至 Windows VLC
 */

#include "ffmpeg_rtp_audio_ui.h"

int main(int argc, char ** argv)
{
    static const char * const candidates[] = {
        "project/ffmpeg/TSMC.mp4",
        "project/ffmpeg/ai-robot.mp4",
        "lvgl/examples/libs/ffmpeg/ai-robot.mp4",
    };

    const ffmpeg_rtp_audio_app_cfg_t cfg = {
        .title = "RTP Audio Stream (TSMC.mp4 -vn -> VLC)",
        .default_candidates = candidates,
        .candidate_count = sizeof(candidates) / sizeof(candidates[0]),
        .strip_video = true,
    };

    return ffmpeg_rtp_audio_run(argc, argv, &cfg);
}
