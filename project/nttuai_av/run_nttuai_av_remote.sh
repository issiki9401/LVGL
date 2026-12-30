#!/usr/bin/env bash
set -euo pipefail

# 遠端 Linux（SSH + XLaunch）專用批次腳本
# 依教材《LVGL播放mp4 有影音》架構撰寫：
#   畫面：透過 SSH X11 Forwarding（DISPLAY=localhost:0.0）輸出至本機 XLaunch（VcXsrv）
#   聲音：由 Windows 本機 ffplay -nodisp 延遲同步播放

export DISPLAY="${DISPLAY:-localhost:0.0}"
SSH_TARGET="${SSH_TARGET:-}"
SSH_PORT="${SSH_PORT:-}"
REMOTE_DIR="${REMOTE_DIR:-LVGL}"
REMOTE_LVGL_BIN="${REMOTE_LVGL_BIN:-}"
REMOTE_VIDEO_PATH="${REMOTE_VIDEO_PATH:-}"
# 聲音啟動延遲（秒）：若聲音比畫面早請調大，若聲音比畫面晚請調小
AUDIO_START_DELAY="${AUDIO_START_DELAY:-1.5}"
SSH_KEEP_SHELL="${SSH_KEEP_SHELL:-0}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DRY_RUN=0
VIDEO_ARG=""
AUDIO_PID=""
CLEANED=0

print_usage() {
  cat <<'EOF'
用法:
  bash run_nttuai_av_remote.sh [選項] [mp4檔案路徑]

選項:
  --ssh <user@host>        遠端 Linux SSH 目標（同環境變數 SSH_TARGET）
  --ssh-port <port>        SSH 連接埠（選填）
  --display <addr>         X11 顯示位址（預設 localhost:0.0）
  --remote-dir <dir>       遠端 Linux 專案目錄（預設 LVGL）
  --remote-bin <path>      遠端 LVGL 執行檔（預設依序嘗試 ./bin/nttuai_av、./bin/main）
  --remote-video <path>    傳給遠端 ./bin/nttuai_av 的影片路徑參數（選填）
  --delay <秒>             聲音啟動延遲秒數（預設 1.5）
  --keep-shell             遠端播放器結束後保留登入 shell（對應教材 exec $SHELL -l）
  --dry-run                僅驗證影片與音軌並印出執行命令，不實際啟動播放
  -h, --help               顯示此說明

環境變數:
  SSH_TARGET, SSH_PORT, DISPLAY, REMOTE_DIR, REMOTE_LVGL_BIN,
  REMOTE_VIDEO_PATH, AUDIO_START_DELAY, SSH_KEEP_SHELL

範例:
  # 1. 連線遠端 Linux 並透過本機 XLaunch 顯示畫面
  bash project/nttuai_av/run_nttuai_av_remote.sh --ssh sshuser@192.168.1.100

  # 2. 指定遠端執行檔與延遲秒數
  bash project/nttuai_av/run_nttuai_av_remote.sh --ssh myhost --remote-dir LVGL --remote-bin ./bin/main --delay 1.5

  # 3. 離線檢查執行命令
  bash project/nttuai_av/run_nttuai_av_remote.sh --ssh sshuser@example.local --dry-run
EOF
}

require_option_value() {
  local opt="$1"
  if [[ $# -lt 2 || -z "${2:-}" ]]; then
    echo "錯誤: 選項 ${opt} 需要提供參數值" >&2
    exit 1
  fi
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    -h|--help)
      print_usage
      exit 0
      ;;
    --ssh)
      require_option_value "$1" "${2:-}"
      SSH_TARGET="$2"
      shift 2
      ;;
    --ssh-port)
      require_option_value "$1" "${2:-}"
      SSH_PORT="$2"
      shift 2
      ;;
    --display)
      require_option_value "$1" "${2:-}"
      DISPLAY="$2"
      export DISPLAY
      shift 2
      ;;
    --remote-dir)
      require_option_value "$1" "${2:-}"
      REMOTE_DIR="$2"
      shift 2
      ;;
    --remote-bin)
      require_option_value "$1" "${2:-}"
      REMOTE_LVGL_BIN="$2"
      shift 2
      ;;
    --remote-video)
      require_option_value "$1" "${2:-}"
      REMOTE_VIDEO_PATH="$2"
      shift 2
      ;;
    --delay)
      require_option_value "$1" "${2:-}"
      AUDIO_START_DELAY="$2"
      shift 2
      ;;
    --keep-shell)
      SSH_KEEP_SHELL=1
      shift
      ;;
    --dry-run)
      DRY_RUN=1
      shift
      ;;
    --)
      shift
      while [[ $# -gt 0 ]]; do
        if [[ -z "$VIDEO_ARG" ]]; then
          VIDEO_ARG="$1"
        else
          echo "錯誤: 過多位置參數 '$1'" >&2
          exit 1
        fi
        shift
      done
      ;;
    -*)
      echo "錯誤: 未知選項 '$1'" >&2
      print_usage >&2
      exit 1
      ;;
    *)
      if [[ -z "$VIDEO_ARG" ]]; then
        VIDEO_ARG="$1"
      else
        echo "錯誤: 過多位置參數 '$1'" >&2
        exit 1
      fi
      shift
      ;;
  esac
done

is_git_bash() {
  case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) return 0 ;;
    *) return 1 ;;
  esac
}

cleanup() {
  # 清理期間忽略重複的 INT / TERM，避免重入訊號提前中斷清理流程
  trap '' INT TERM

  if [[ "$CLEANED" -eq 1 ]]; then
    return 0
  fi
  CLEANED=1

  # 還原終端焦點報告設定，避免出現 ^[I / ^[O 控制碼
  printf '\e[?1004l' 2>/dev/null || true

  if [[ -n "$AUDIO_PID" ]] && kill -0 "$AUDIO_PID" 2>/dev/null; then
    kill "$AUDIO_PID" 2>/dev/null || true
  fi

  if is_git_bash && command -v taskkill >/dev/null 2>&1; then
    taskkill //F //IM ffplay.exe >/dev/null 2>&1 || true
  else
    pkill -f "ffplay.*-nodisp" >/dev/null 2>&1 || true
  fi

  if [[ -n "$AUDIO_PID" ]]; then
    wait "$AUDIO_PID" 2>/dev/null || true
  fi
}
trap 'cleanup; exit 130' INT
trap 'cleanup; exit 143' TERM
trap cleanup EXIT

# 關閉終端焦點回報，避免切換視窗時印出 ^[O 與 ^[I
printf '\e[?1004l' 2>/dev/null || true

resolve_video_path() {
  local arg="$1"
  if [[ -n "$arg" ]]; then
    if [[ "$arg" = /* || "$arg" =~ ^[A-Za-z]:[\\/] ]]; then
      echo "$arg"
    elif [[ -f "$arg" ]]; then
      echo "$arg"
    elif [[ -f "${SCRIPT_DIR}/${arg}" ]]; then
      echo "${SCRIPT_DIR}/${arg}"
    else
      echo "$arg"
    fi
    return 0
  fi

  local candidates=(
    "${SCRIPT_DIR}/NTTUAI.mp4"
    "./NTTUAI.mp4"
    "/c/Users/admin/NTTUAI.mp4"
    "${HOME}/NTTUAI.mp4"
  )
  local c
  for c in "${candidates[@]}"; do
    if [[ -f "$c" ]]; then
      echo "$c"
      return 0
    fi
  done

  echo "${SCRIPT_DIR}/NTTUAI.mp4"
}

if [[ -z "$SSH_TARGET" ]]; then
  echo "錯誤: 請指定遠端 Linux SSH 主機（使用 --ssh user@host 或設定環境變數 SSH_TARGET）" >&2
  print_usage >&2
  exit 1
fi

if ! command -v ssh >/dev/null 2>&1; then
  echo "錯誤: 找不到 ssh 指令，請確認已安裝 OpenSSH Client" >&2
  exit 1
fi

VIDEO_WIN="$(resolve_video_path "$VIDEO_ARG")"
if [[ ! -f "$VIDEO_WIN" ]]; then
  echo "錯誤: 找不到影片檔案: $VIDEO_WIN" >&2
  exit 1
fi

# 驗證影片音軌（與教材步驟相同）
PROBE_OUT="$(ffprobe -v error -select_streams a -show_entries stream=codec_type -of csv=p=0 "$VIDEO_WIN")"
echo "$PROBE_OUT"
if ! grep -qi "audio" <<<"$PROBE_OUT"; then
  echo "錯誤: 影片未偵測到音訊軌: $VIDEO_WIN" >&2
  exit 1
fi

# 友善提醒確認本機 XLaunch（VcXsrv）是否已在執行（不阻擋後續流程）
if is_git_bash && command -v tasklist >/dev/null 2>&1; then
  if ! tasklist //FI "IMAGENAME eq vcxsrv.exe" 2>/dev/null | grep -qi "vcxsrv.exe"; then
    echo "[提示] 未偵測到 VcXsrv (XLaunch) 執行中，請確認本機 X Server 已開啟並允許連線（DISPLAY=${DISPLAY}）。" >&2
  fi
fi

# 組合遠端 SSH 執行指令（對齊教材 cd 目錄與 SDL_VIDEODRIVER=x11 作法）
printf -v Q_REMOTE_DIR '%q' "$REMOTE_DIR"
REMOTE_CMD="cd \"\$HOME/\"${Q_REMOTE_DIR} 2>/dev/null || cd \"/\"${Q_REMOTE_DIR} 2>/dev/null || true; "

if [[ -n "$REMOTE_LVGL_BIN" ]]; then
  printf -v Q_REMOTE_BIN '%q' "$REMOTE_LVGL_BIN"
  if [[ -n "$REMOTE_VIDEO_PATH" ]]; then
    printf -v Q_REMOTE_VIDEO '%q' "$REMOTE_VIDEO_PATH"
    REMOTE_CMD+="if [[ -x ${Q_REMOTE_BIN} ]]; then SDL_VIDEODRIVER=x11 ${Q_REMOTE_BIN} ${Q_REMOTE_VIDEO}; else echo \"Binary not executable: ${REMOTE_LVGL_BIN}\" >&2; exit 1; fi"
  else
    REMOTE_CMD+="if [[ -x ${Q_REMOTE_BIN} ]]; then SDL_VIDEODRIVER=x11 ${Q_REMOTE_BIN}; else echo \"Binary not executable: ${REMOTE_LVGL_BIN}\" >&2; exit 1; fi"
  fi
else
  if [[ -n "$REMOTE_VIDEO_PATH" ]]; then
    printf -v Q_REMOTE_VIDEO '%q' "$REMOTE_VIDEO_PATH"
    REMOTE_CMD+="if [[ -x ./bin/nttuai_av ]]; then SDL_VIDEODRIVER=x11 ./bin/nttuai_av ${Q_REMOTE_VIDEO}; elif [[ -x ./bin/main ]]; then SDL_VIDEODRIVER=x11 ./bin/main; else echo \"Binary not executable: ./bin/nttuai_av or ./bin/main\" >&2; exit 1; fi"
  else
    REMOTE_CMD+="if [[ -x ./bin/nttuai_av ]]; then SDL_VIDEODRIVER=x11 ./bin/nttuai_av; elif [[ -x ./bin/main ]]; then SDL_VIDEODRIVER=x11 ./bin/main; else echo \"Binary not executable: ./bin/nttuai_av or ./bin/main\" >&2; exit 1; fi"
  fi
fi

if [[ "$SSH_KEEP_SHELL" == "1" ]]; then
  REMOTE_CMD+="; exec \"\${SHELL:-bash}\" -l"
fi

SSH_ARGS=(-Y)
if [[ -t 0 && -t 1 ]] || [[ "$SSH_KEEP_SHELL" == "1" ]]; then
  SSH_ARGS+=(-t)
fi
if [[ -n "$SSH_PORT" ]]; then
  SSH_ARGS+=(-p "$SSH_PORT")
fi

if [[ "$DRY_RUN" -eq 1 ]]; then
  echo "[DRY-RUN] VIDEO_PATH=${VIDEO_WIN}"
  echo "[DRY-RUN] DISPLAY=${DISPLAY}"
  echo "[DRY-RUN] AUDIO_START_DELAY=${AUDIO_START_DELAY}"
  echo "[DRY-RUN] AUDIO_CMD=sleep ${AUDIO_START_DELAY} && ffplay -nodisp -autoexit -loglevel error ${VIDEO_WIN}"
  echo "[DRY-RUN] SSH_CMD=ssh ${SSH_ARGS[*]} ${SSH_TARGET} ${REMOTE_CMD}"
  exit 0
fi

# 1. 背景延遲啟動本機 ffplay 播放聲音（重導 stdio 避免管道阻塞）
(
  sleep "$AUDIO_START_DELAY"
  exec ffplay -nodisp -autoexit -loglevel error "$VIDEO_WIN"
) </dev/null >/dev/null 2>&1 &
AUDIO_PID=$!

# 2. 立即透過 SSH 連線並啟動遠端 LVGL（畫面輸出至本機 XLaunch）
ssh "${SSH_ARGS[@]}" "$SSH_TARGET" "$REMOTE_CMD"
exit $?
