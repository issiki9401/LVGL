#!/usr/bin/env bash
set -euo pipefail

# 本機 WSL2（WSLg）播放腳本
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
WSL_DISTRO="${WSL_DISTRO:-Ubuntu}"
LVGL_BIN="./bin/nttuai_av"
# 聲音啟動延遲（秒）：聲音太早請調大，太晚請調小
AUDIO_START_DELAY="${AUDIO_START_DELAY:-0.5}"
VIDEO_WIN="${1:-${VIDEO_WIN:-}}"

AUDIO_PID=""
VIDEO_PID=""
CLEANED=0

is_git_bash() { [[ "$(uname -s)" =~ ^(MINGW|MSYS|CYGWIN) ]]; }

to_wsl() {
  local p="${1//\\//}"
  if [[ "$p" =~ ^([A-Za-z]):/(.*)$ || "$p" =~ ^/([A-Za-z])/(.*)$ ]]; then
    echo "/mnt/${BASH_REMATCH[1],,}/${BASH_REMATCH[2]}"
  else
    echo "$p"
  fi
}

cleanup() {
  trap '' INT TERM
  [[ "$CLEANED" -eq 1 ]] && return 0
  CLEANED=1
  printf '\e[?1004l' 2>/dev/null || true
  [[ -n "$AUDIO_PID" ]] && kill "$AUDIO_PID" 2>/dev/null || true
  if is_git_bash; then
    taskkill //F //IM ffplay.exe >/dev/null 2>&1 || true
  else
    /mnt/c/Windows/System32/taskkill.exe /F /IM ffplay.exe >/dev/null 2>&1 || true
    pkill -f "ffplay.*-nodisp" >/dev/null 2>&1 || true
  fi
  if [[ -n "$VIDEO_PID" ]] && kill -0 "$VIDEO_PID" 2>/dev/null; then
    is_git_bash && MSYS_NO_PATHCONV=1 wsl.exe -d "$WSL_DISTRO" -- pkill -INT -x nttuai_av >/dev/null 2>&1 || true
    kill -INT "$VIDEO_PID" 2>/dev/null || true
  fi
  [[ -n "$AUDIO_PID" ]] && wait "$AUDIO_PID" 2>/dev/null || true
}
trap 'cleanup; exit 130' INT
trap 'cleanup; exit 143' TERM
trap cleanup EXIT

printf '\e[?1004l' 2>/dev/null || true

if [[ -z "$VIDEO_WIN" ]]; then
  for c in "${SCRIPT_DIR}/NTTUAI.mp4" "${REPO_ROOT}/project/nttuai_av/NTTUAI.mp4" "./NTTUAI.mp4"; do
    [[ -f "$c" ]] && { VIDEO_WIN="$c"; break; }
  done
  VIDEO_WIN="${VIDEO_WIN:-${SCRIPT_DIR}/NTTUAI.mp4}"
fi
[[ -f "$VIDEO_WIN" ]] || { echo "Video file not found: $VIDEO_WIN" >&2; exit 1; }

PROBE_OUT="$(ffprobe -v error -select_streams a -show_entries stream=codec_type -of csv=p=0 "$VIDEO_WIN")"
echo "$PROBE_OUT"
grep -qi "audio" <<<"$PROBE_OUT" || { echo "No audio stream in: $VIDEO_WIN" >&2; exit 1; }

if is_git_bash; then
  WSL_ROOT="$(to_wsl "$REPO_ROOT")"
  WSL_VIDEO="$(to_wsl "$VIDEO_WIN")"
  if ! MSYS_NO_PATHCONV=1 wsl.exe -d "$WSL_DISTRO" -- test -x "${WSL_ROOT}/bin/nttuai_av"; then
    echo "Building bin/nttuai_av in WSL..."
    MSYS_NO_PATHCONV=1 wsl.exe -d "$WSL_DISTRO" -- bash -c "set -e; grep -q '^LV_USE_FFMPEG:BOOL=ON$' \"\$HOME/lvgl-build/CMakeCache.txt\" 2>/dev/null || cmake -S '${WSL_ROOT}' -B \"\$HOME/lvgl-build\" -DLV_USE_FFMPEG=ON; cmake --build \"\$HOME/lvgl-build\" --target nttuai_av -j\$(nproc)"
  fi
  ( sleep "$AUDIO_START_DELAY"; exec ffplay -nodisp -autoexit -loglevel error "$VIDEO_WIN" ) </dev/null >/dev/null 2>&1 &
  AUDIO_PID=$!
  MSYS_NO_PATHCONV=1 wsl.exe -d "$WSL_DISTRO" --cd "$WSL_ROOT" -- "$LVGL_BIN" "$WSL_VIDEO" &
  VIDEO_PID=$!
else
  if [[ ! -x "${REPO_ROOT}/bin/nttuai_av" ]]; then
    echo "Building bin/nttuai_av..."
    grep -q '^LV_USE_FFMPEG:BOOL=ON$' "$HOME/lvgl-build/CMakeCache.txt" 2>/dev/null || cmake -S "$REPO_ROOT" -B "$HOME/lvgl-build" -DLV_USE_FFMPEG=ON
    cmake --build "$HOME/lvgl-build" --target nttuai_av -j"$(nproc)"
  fi
  if command -v ffplay.exe >/dev/null 2>&1 && command -v wslpath >/dev/null 2>&1; then
    ( sleep "$AUDIO_START_DELAY"; exec ffplay.exe -nodisp -autoexit -loglevel error "$(wslpath -w "$VIDEO_WIN")" ) </dev/null >/dev/null 2>&1 &
  else
    ( sleep "$AUDIO_START_DELAY"; exec ffplay -nodisp -autoexit -loglevel error "$VIDEO_WIN" ) </dev/null >/dev/null 2>&1 &
  fi
  AUDIO_PID=$!
  ( cd "$REPO_ROOT" && exec "$LVGL_BIN" "$VIDEO_WIN" ) &
  VIDEO_PID=$!
fi
wait "$VIDEO_PID"
