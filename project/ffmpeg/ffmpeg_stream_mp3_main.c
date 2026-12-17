/**
 * @file ffmpeg_stream_mp3_main.c
 * @brief 第二份簡報測試 1：將 02.mp3 透過 FFmpeg RTP 串流至 Windows VLC
 */

#include "ffmpeg_rtp_audio_ui.h"

int main(int argc, char ** argv)
{
    static const char * const candidates[] = {
        "project/ffmpeg/02.mp3",
        "02.mp3",
        "project/sudoku/02.mp3",
    };

    const ffmpeg_rtp_audio_app_cfg_t cfg = {
        .title = "RTP Audio Stream (02.mp3 -> VLC)",
        .default_candidates = candidates,
        .candidate_count = sizeof(candidates) / sizeof(candidates[0]),
        .strip_video = false,
    };

    return ffmpeg_rtp_audio_run(argc, argv, &cfg);
}
