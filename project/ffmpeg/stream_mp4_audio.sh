#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

TARGET_IP="${RTP_TARGET_IP:-10.1.78.27}"
TARGET_PORT="${RTP_TARGET_PORT:-1234}"
INPUT_FILE=""
LOOP_ARGS=()

print_usage() {
    cat <<'EOF'
用法: ./project/ffmpeg/stream_mp4_audio.sh [選項] [mp4檔案] [目標IP] [連接埠]

從 MP4 檔案抽取純音訊（-vn），透過 FFmpeg RTP 串流至 Windows VLC 播放（對應第二份簡報第 4 頁）。

選項:
  --loop            循環串流（在 -re 前加上 -stream_loop -1）
  --ip <IP>         指定 Windows 接收端 IP（預設: $RTP_TARGET_IP 或 10.1.78.27）
  --port <PORT>     指定 RTP/UDP 連接埠（預設: $RTP_TARGET_PORT 或 1234）
  -h, --help        顯示此說明

預設尋找順序:
  1. project/ffmpeg/TSMC.mp4
  2. project/ffmpeg/ai-robot.mp4
  3. lvgl/examples/libs/ffmpeg/ai-robot.mp4

範例:
  ./project/ffmpeg/stream_mp4_audio.sh
  ./project/ffmpeg/stream_mp4_audio.sh --loop --ip 10.1.78.27
  ./project/ffmpeg/stream_mp4_audio.sh lvgl/examples/libs/ffmpeg/ai-robot.mp4 10.1.120.222 1234
EOF
}

POSITIONAL=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --loop)
            LOOP_ARGS=(-stream_loop -1)
            shift
            ;;
        --ip)
            if [[ $# -lt 2 ]]; then
                echo "錯誤: --ip 需要指定 IP 位址" >&2
                exit 1
            fi
            TARGET_IP="$2"
            shift 2
            ;;
        --port)
            if [[ $# -lt 2 ]]; then
                echo "錯誤: --port 需要指定連接埠" >&2
                exit 1
            fi
            TARGET_PORT="$2"
            shift 2
            ;;
        -h|--help)
            print_usage
            exit 0
            ;;
        --)
            shift
            POSITIONAL+=("$@")
            break
            ;;
        -*)
            echo "錯誤: 未知參數 '$1'" >&2
            print_usage >&2
            exit 1
            ;;
        *)
            POSITIONAL+=("$1")
            shift
            ;;
    esac
done

if [[ ${#POSITIONAL[@]} -ge 1 ]]; then
    INPUT_FILE="${POSITIONAL[0]}"
fi
if [[ ${#POSITIONAL[@]} -ge 2 ]]; then
    TARGET_IP="${POSITIONAL[1]}"
fi
if [[ ${#POSITIONAL[@]} -ge 3 ]]; then
    TARGET_PORT="${POSITIONAL[2]}"
fi
if [[ ${#POSITIONAL[@]} -gt 3 ]]; then
    echo "錯誤: 過多位置參數" >&2
    print_usage >&2
    exit 1
fi

if ! command -v ffmpeg >/dev/null 2>&1; then
    echo "錯誤: 找不到 ffmpeg 指令，請先執行: sudo apt install -y ffmpeg" >&2
    exit 1
fi

if [[ -n "$INPUT_FILE" ]]; then
    if [[ ! -f "$INPUT_FILE" && -f "${REPO_ROOT}/${INPUT_FILE}" ]]; then
        cd "$REPO_ROOT"
    fi
else
    cd "$REPO_ROOT"
    for candidate in "project/ffmpeg/TSMC.mp4" "project/ffmpeg/ai-robot.mp4" "lvgl/examples/libs/ffmpeg/ai-robot.mp4"; do
        if [[ -f "$candidate" ]]; then
            INPUT_FILE="$candidate"
            break
        fi
    done
fi

if [[ -z "$INPUT_FILE" || ! -f "$INPUT_FILE" ]]; then
    echo "錯誤: 找不到 MP4 檔案（預設搜尋 project/ffmpeg/ai-robot.mp4 與 lvgl/examples/libs/ffmpeg/ai-robot.mp4）。" >&2
    echo "" >&2
    echo "請先上傳 ai-robot.mp4 至以下任一路徑：" >&2
    echo "  1. ~/LVGL/project/ffmpeg/ai-robot.mp4（建議，保持 lvgl 子模組乾淨）" >&2
    echo "  2. ~/LVGL/lvgl/examples/libs/ffmpeg/ai-robot.mp4" >&2
    echo "" >&2
    echo "例如在 Windows Git Bash 執行：" >&2
    echo "  scp -P220?? ai-robot.mp4 sshuser@es2.nttu.edu.tw:LVGL/project/ffmpeg/" >&2
    exit 1
fi

echo "正在串流 MP4 純音訊 (-vn) 至 rtp://${TARGET_IP}:${TARGET_PORT}"
echo "輸入檔案: ${INPUT_FILE}"
echo "Windows 端請先放行 UDP ${TARGET_PORT} 並開啟 VLC："
echo "  \"C:\\Program Files (x86)\\VideoLAN\\VLC\\VLC.exe\" udp://@:${TARGET_PORT} --sout-all --loop"

exec ffmpeg "${LOOP_ARGS[@]}" -re -i "$INPUT_FILE" -vn -acodec libmp3lame -ab 128k -f rtp "rtp://${TARGET_IP}:${TARGET_PORT}"
