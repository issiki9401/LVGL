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
用法: ./project/ffmpeg/stream_mp3.sh [選項] [mp3檔案] [目標IP] [連接埠]

將 MP3 音訊透過 FFmpeg RTP 串流至 Windows VLC 播放（對應第二份簡報第 3 頁）。

選項:
  --loop            循環串流（在 -re 前加上 -stream_loop -1）
  --ip <IP>         指定 Windows 接收端 IP（預設: $RTP_TARGET_IP 或 10.1.78.27）
  --port <PORT>     指定 RTP/UDP 連接埠（預設: $RTP_TARGET_PORT 或 1234）
  -h, --help        顯示此說明

預設尋找順序:
  1. project/ffmpeg/02.mp3
  2. 02.mp3
  3. project/sudoku/02.mp3

範例:
  ./project/ffmpeg/stream_mp3.sh
  ./project/ffmpeg/stream_mp3.sh --loop --ip 10.1.78.27
  ./project/ffmpeg/stream_mp3.sh 02.mp3 10.1.120.222 1234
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
    for candidate in "project/ffmpeg/02.mp3" "02.mp3" "project/sudoku/02.mp3"; do
        if [[ -f "$candidate" ]]; then
            INPUT_FILE="$candidate"
            break
        fi
    done
fi

if [[ -z "$INPUT_FILE" || ! -f "$INPUT_FILE" ]]; then
    echo "錯誤: 找不到 MP3 檔案（預設搜尋 02.mp3 與 project/ffmpeg/02.mp3）。" >&2
    echo "" >&2
    echo "請先從 Windows 使用 Git Bash 上傳 02.mp3 至伺服器的 ~/LVGL/：" >&2
    echo "  scp -P220?? 02.mp3 sshuser@es2.nttu.edu.tw:LVGL/" >&2
    echo "" >&2
    echo "或指定其他 MP3 檔案路徑：" >&2
    echo "  $0 /path/to/your.mp3 --ip ${TARGET_IP}" >&2
    exit 1
fi

echo "正在串流 MP3 音訊至 rtp://${TARGET_IP}:${TARGET_PORT}"
echo "輸入檔案: ${INPUT_FILE}"
echo "Windows 端請先放行 UDP ${TARGET_PORT} 並開啟 VLC："
echo "  \"C:\\Program Files (x86)\\VideoLAN\\VLC\\VLC.exe\" udp://@:${TARGET_PORT} --sout-all --loop"

exec ffmpeg "${LOOP_ARGS[@]}" -re -i "$INPUT_FILE" -acodec libmp3lame -ab 128k -f rtp "rtp://${TARGET_IP}:${TARGET_PORT}"
