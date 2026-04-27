#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
GAME_SLUG="${1:?usage: game_platform/build_game.sh <game-slug>}"
GAME_DIR="$REPO_ROOT/games/$GAME_SLUG"
OUT_DIR="$GAME_DIR/dist"

rm -rf "$OUT_DIR"
mkdir -p "$OUT_DIR"

emcc \
  "$GAME_DIR/main.c" \
  "$SCRIPT_DIR/src/platform_main.c" \
  "$SCRIPT_DIR/src/welib.c" \
  -o "$OUT_DIR/index.html" \
  -I"$SCRIPT_DIR/include" \
  -I"$REPO_ROOT/vendor/raylib/src" \
  -L"$REPO_ROOT/vendor/raylib/src" \
  -l:libraylib.web.a \
  --shell-file "$SCRIPT_DIR/shell.html" \
  -sUSE_GLFW=3 \
  -sASYNCIFY \
  -sFORCE_FILESYSTEM=1 \
  -sEXPORTED_RUNTIME_METHODS=ccall \
  -sSINGLE_FILE=1 \
  -sMINIFY_HTML=0
