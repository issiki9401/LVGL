#!/usr/bin/env bash
set -euo pipefail

# 遠端 Linux（SSH + XLaunch）播放腳本
export DISPLAY="${DISPLAY:-localhost:0.0}"
[[ "${1:-}" == "--ssh" ]] && shift
SSH_TARGET="${1:-${SSH_TARGET:-}}"
VIDEO_WIN="${2:-${VIDEO_WIN:-}}"
REMOTE_DIR="${REMOTE_DIR:-LVGL}"
LVGL_BIN="${LVGL_BIN:-./bin/nttuai_av}"
# 聲音啟動延遲（秒）：聲音太早請調大，太晚請調小
AUDIO_START_DELAY="${AUDIO_START_DELAY:-1.5}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
AUDIO_PID=""
CLEANED=0

cleanup() {
  trap '' INT TERM
  [[ "$CLEANED" -eq 1 ]] && return 0
  CLEANED=1
  printf '\e[?1004l' 2>/dev/null || true
  if [[ -n "$AUDIO_PID" ]] && kill -0 "$AUDIO_PID" 2>/dev/null; then
    kill "$AUDIO_PID" 2>/dev/null || true
  fi
  if command -v taskkill >/dev/null 2>&1; then
    taskkill //F //IM ffplay.exe >/dev/null 2>&1 || true
  else
    pkill -f "ffplay.*-nodisp" >/dev/null 2>&1 || true
  fi
  [[ -n "$AUDIO_PID" ]] && wait "$AUDIO_PID" 2>/dev/null || true
}
trap 'cleanup; exit 130' INT
trap 'cleanup; exit 143' TERM
trap cleanup EXIT

printf '\e[?1004l' 2>/dev/null || true

if [[ -z "$SSH_TARGET" ]]; then
  echo "Usage: bash $0 <user@host> [video_path]" >&2
  exit 1
fi

if [[ -z "$VIDEO_WIN" ]]; then
  for c in "${SCRIPT_DIR}/NTTUAI.mp4" "./NTTUAI.mp4" "/c/Users/admin/NTTUAI.mp4"; do
    [[ -f "$c" ]] && { VIDEO_WIN="$c"; break; }
  done
  VIDEO_WIN="${VIDEO_WIN:-/c/Users/admin/NTTUAI.mp4}"
fi

if [[ ! -f "$VIDEO_WIN" ]]; then
  echo "Video file not found: $VIDEO_WIN" >&2
  exit 1
fi

PROBE_OUT="$(ffprobe -v error -select_streams a -show_entries stream=codec_type -of csv=p=0 "$VIDEO_WIN")"
echo "$PROBE_OUT"
grep -qi "audio" <<<"$PROBE_OUT" || { echo "No audio stream in: $VIDEO_WIN" >&2; exit 1; }

# 1. 背景延遲啟動本機 ffplay 播放聲音
(
  sleep "$AUDIO_START_DELAY"
  exec ffplay -nodisp -autoexit -loglevel error "$VIDEO_WIN"
) </dev/null >/dev/null 2>&1 &
AUDIO_PID=$!

# 2. 透過 SSH 啟動遠端 LVGL 顯示畫面（輸出至 XLaunch）
REMOTE_CMD="cd \"\$HOME/${REMOTE_DIR}\" 2>/dev/null || cd \"/${REMOTE_DIR}\" 2>/dev/null || true; "
REMOTE_CMD+="if [[ -x \"${LVGL_BIN}\" ]]; then SDL_VIDEODRIVER=x11 \"${LVGL_BIN}\"; elif [[ -x ./bin/main ]]; then SDL_VIDEODRIVER=x11 ./bin/main; else echo \"Binary not executable: ${LVGL_BIN}\" >&2; exit 1; fi"

SSH_ARGS=(-Y)
[[ -t 0 && -t 1 ]] && SSH_ARGS+=(-t)
ssh "${SSH_ARGS[@]}" "$SSH_TARGET" "$REMOTE_CMD"
