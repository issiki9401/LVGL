#!/usr/bin/env bash
set -euo pipefail

# 依教材《LVGL播放mp4 有影音》架構撰寫，並適配 WSL2 + WSLg 顯示環境
# 支援於 Windows Git Bash（主要）與 WSL Ubuntu Bash 直接執行

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

VIDEO_ARG="${1:-project/nttuai_av/NTTUAI.mp4}"
# 聲音啟動延遲（秒）：若聲音比畫面早請調大，若聲音比畫面晚請調小
AUDIO_START_DELAY="${AUDIO_START_DELAY:-0.5}"
WSL_DISTRO="${WSL_DISTRO:-Ubuntu}"
LVGL_BIN="./bin/nttuai_av"

AUDIO_PID=""
VIDEO_PID=""
CLEANED=0

is_git_bash() {
  case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) return 0 ;;
    *) return 1 ;;
  esac
}

is_wsl() {
  [[ -r /proc/version ]] && grep -qiE "microsoft|wsl" /proc/version
}

# 將 /c/Users/...、C:/Users/... 或 C:\Users\... 轉為 WSL /mnt/c/Users/... 路徑
to_wsl_path() {
  local p="$1"
  p="${p//\\//}"
  if [[ "$p" =~ ^([A-Za-z]):/(.*)$ ]]; then
    local drv="${BASH_REMATCH[1],,}"
    echo "/mnt/${drv}/${BASH_REMATCH[2]}"
  elif [[ "$p" =~ ^/([A-Za-z])/(.*)$ ]]; then
    local drv="${BASH_REMATCH[1],,}"
    echo "/mnt/${drv}/${BASH_REMATCH[2]}"
  else
    echo "$p"
  fi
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

  # 1. 先終止背景延遲子行程並立即停止 ffplay，避免繼續出聲
  if [[ -n "$AUDIO_PID" ]] && kill -0 "$AUDIO_PID" 2>/dev/null; then
    kill "$AUDIO_PID" 2>/dev/null || true
  fi

  if is_git_bash; then
    if command -v taskkill >/dev/null 2>&1; then
      taskkill //F //IM ffplay.exe >/dev/null 2>&1 || true
    fi
  elif is_wsl; then
    if [[ -x /mnt/c/Windows/System32/taskkill.exe ]]; then
      /mnt/c/Windows/System32/taskkill.exe /F /IM ffplay.exe >/dev/null 2>&1 || true
    fi
    pkill -f "ffplay.*-nodisp" >/dev/null 2>&1 || true
  else
    pkill -f "ffplay.*-nodisp" >/dev/null 2>&1 || true
  fi

  # 2. 若影片播放器仍在執行（例如按 Ctrl+C 或收到 SIGTERM），一併優雅終止
  if [[ -n "$VIDEO_PID" ]] && kill -0 "$VIDEO_PID" 2>/dev/null; then
    if is_git_bash; then
      MSYS_NO_PATHCONV=1 wsl.exe -d "$WSL_DISTRO" -- pkill -INT -x nttuai_av >/dev/null 2>&1 || true
    fi
    kill -INT "$VIDEO_PID" 2>/dev/null || kill "$VIDEO_PID" 2>/dev/null || true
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
  if [[ "$arg" = /* || "$arg" =~ ^[A-Za-z]:[\\/] ]]; then
    echo "$arg"
  elif [[ -f "${REPO_ROOT}/${arg}" ]]; then
    echo "${REPO_ROOT}/${arg}"
  elif [[ -f "${SCRIPT_DIR}/${arg}" ]]; then
    echo "${SCRIPT_DIR}/${arg}"
  else
    echo "${REPO_ROOT}/${arg}"
  fi
}

check_audio_track() {
  local ffprobe_cmd="$1"
  local media="$2"
  local probe_out
  probe_out="$("$ffprobe_cmd" -v error -select_streams a -show_entries stream=codec_type -of csv=p=0 "$media")"
  echo "$probe_out"
  if ! grep -qi "audio" <<<"$probe_out"; then
    echo "錯誤: 影片未偵測到音訊軌: $media" >&2
    exit 1
  fi
}

if is_git_bash; then
  VIDEO_WIN="$(resolve_video_path "$VIDEO_ARG")"
  if [[ ! -f "$VIDEO_WIN" ]]; then
    echo "錯誤: 找不到影片檔案: $VIDEO_WIN" >&2
    exit 1
  fi

  # 驗證 FFmpeg 工具與影片音軌（與教材步驟相同）
  check_audio_track ffprobe "$VIDEO_WIN"

  WSL_REPO_ROOT="$(to_wsl_path "$REPO_ROOT")"
  WSL_VIDEO_PATH="$(to_wsl_path "$VIDEO_WIN")"

  # 若 WSL 端執行檔尚未編譯，自動觸發 CMake 建置
  if ! MSYS_NO_PATHCONV=1 wsl.exe -d "$WSL_DISTRO" -- test -x "${WSL_REPO_ROOT}/bin/nttuai_av"; then
    echo "[run_nttuai_av] 偵測到 bin/nttuai_av 尚未編譯，正在透過 WSL2 自動編譯..."
    MSYS_NO_PATHCONV=1 wsl.exe -d "$WSL_DISTRO" -- bash -c "set -e; if ! grep -q '^LV_USE_FFMPEG:BOOL=ON$' \"\$HOME/lvgl-build/CMakeCache.txt\" 2>/dev/null; then cmake -S '${WSL_REPO_ROOT}' -B \"\$HOME/lvgl-build\" -DLV_USE_FFMPEG=ON; fi; cmake --build \"\$HOME/lvgl-build\" --target nttuai_av -j\$(nproc)"
  fi

  # 1. 背景延遲啟動 Windows 端 ffplay 播放聲音（重導 stdio 避免管道阻塞）
  (
    sleep "$AUDIO_START_DELAY"
    exec ffplay -nodisp -autoexit -loglevel error "$VIDEO_WIN"
  ) </dev/null >/dev/null 2>&1 &
  AUDIO_PID=$!

  # 2. 啟動 WSL2 + WSLg 的 LVGL 播放器顯示影像，並透過 wait 等待以便即時回應 SIGINT/SIGTERM
  MSYS_NO_PATHCONV=1 wsl.exe -d "$WSL_DISTRO" --cd "$WSL_REPO_ROOT" -- "$LVGL_BIN" "$WSL_VIDEO_PATH" &
  VIDEO_PID=$!
  wait "$VIDEO_PID"
else
  VIDEO_PATH="$(resolve_video_path "$VIDEO_ARG")"
  if [[ ! -f "$VIDEO_PATH" ]]; then
    echo "錯誤: 找不到影片檔案: $VIDEO_PATH" >&2
    exit 1
  fi

  check_audio_track ffprobe "$VIDEO_PATH"

  if [[ ! -x "${REPO_ROOT}/bin/nttuai_av" ]]; then
    echo "[run_nttuai_av] 偵測到 bin/nttuai_av 尚未編譯，正在自動編譯..."
    if ! grep -q '^LV_USE_FFMPEG:BOOL=ON$' "$HOME/lvgl-build/CMakeCache.txt" 2>/dev/null; then
      cmake -S "$REPO_ROOT" -B "$HOME/lvgl-build" -DLV_USE_FFMPEG=ON
    fi
    cmake --build "$HOME/lvgl-build" --target nttuai_av -j"$(nproc)"
  fi

  # WSL 優先使用 Windows ffplay.exe 播音，否則改用 Linux ffplay
  if is_wsl && command -v ffplay.exe >/dev/null 2>&1 && command -v wslpath >/dev/null 2>&1; then
    VIDEO_WIN_ARG="$(wslpath -w "$VIDEO_PATH")"
    (
      sleep "$AUDIO_START_DELAY"
      exec ffplay.exe -nodisp -autoexit -loglevel error "$VIDEO_WIN_ARG"
    ) </dev/null >/dev/null 2>&1 &
    AUDIO_PID=$!
  else
    (
      sleep "$AUDIO_START_DELAY"
      exec ffplay -nodisp -autoexit -loglevel error "$VIDEO_PATH"
    ) </dev/null >/dev/null 2>&1 &
    AUDIO_PID=$!
  fi

  cd "$REPO_ROOT"
  "$LVGL_BIN" "$VIDEO_PATH" &
  VIDEO_PID=$!
  wait "$VIDEO_PID"
fi
