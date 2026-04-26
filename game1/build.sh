#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
WELIB_TARGET_DIR="$REPO_ROOT/target/wasm32-unknown-emscripten/release"

cargo build \
  --manifest-path "$REPO_ROOT/Cargo.toml" \
  -p welib \
  --target wasm32-unknown-emscripten \
  --release

emcc "$SCRIPT_DIR/main.c" -o "$SCRIPT_DIR/index.html" \
  -I"$SCRIPT_DIR/include" \
  -I"$SCRIPT_DIR/raylib/src" \
  -L"$SCRIPT_DIR/raylib/src" \
  -L"$WELIB_TARGET_DIR" \
  -l:libraylib.web.a \
  -l:libwelib.a \
  --shell-file "$SCRIPT_DIR/shell.html" \
  -sUSE_GLFW=3 \
  -sASYNCIFY \
  -sFORCE_FILESYSTEM=1 \
  -sEXPORTED_RUNTIME_METHODS=ccall \
  -sMINIFY_HTML=0
