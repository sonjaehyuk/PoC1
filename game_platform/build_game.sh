#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
GAME_SLUG="${1:?usage: game_platform/build_game.sh <game-slug>}"
GAME_DIR="$REPO_ROOT/games/$GAME_SLUG"
OUT_DIR="$GAME_DIR/dist"
GAME_SOURCE="$GAME_DIR/main.c"

# The game source is compiled before Emscripten linking so developer-owned C
# cannot directly contribute JavaScript glue to the final shell.
EMCC_BIN="${EMCC:-emcc}"
EMCC_PATH="$(command -v "$EMCC_BIN")"
EMSCRIPTEN_ROOT="$(cd "$(dirname "$EMCC_PATH")" && pwd)"
EMSCRIPTEN_SYSROOT="${EMSCRIPTEN_SYSROOT:-$EMSCRIPTEN_ROOT/cache/sysroot}"
CLANG_BIN="${CLANG:-$EMSCRIPTEN_ROOT/../bin/clang}"
LLVM_READOBJ_BIN="${LLVM_READOBJ:-$EMSCRIPTEN_ROOT/../bin/llvm-readobj}"

if [[ ! -x "$CLANG_BIN" ]]; then
  CLANG_BIN="$(command -v clang)"
fi

if [[ ! -x "$LLVM_READOBJ_BIN" ]]; then
  LLVM_READOBJ_BIN="$(command -v llvm-readobj)"
fi

TMP_ROOT="$(mktemp -d "${TMPDIR:-/tmp}/poc1-${GAME_SLUG}.XXXXXX")"
BUILD_DIR="$TMP_ROOT/dist/.build"
TMP_OUT_DIR="$TMP_ROOT/dist"
GAME_OBJECT="$BUILD_DIR/game.o"
trap 'rm -rf "$TMP_ROOT"' EXIT

validate_game_object() {
  local object="$1"
  local failed=0
  local readobj_output

  # Emscripten JS injection survives preprocessing as wasm object metadata.
  # Checking the object avoids source-level false positives from comments or
  # strings while still catching macro indirection that emits EM_JS/EM_ASM data.
  local patterns=(
    'Name: em_js$'
    'Name: em_asm$'
    'Name: __em_js'
    'Name: __em_asm'
    'Name: emscripten_asm_const'
    'Name: emscripten_run_script'
    'ImportName: __asyncjs__'
    'ImportName: emscripten_asm_const'
    'ImportName: emscripten_run_script'
  )

  readobj_output="$("$LLVM_READOBJ_BIN" --sections --symbols "$object")"

  for pattern in "${patterns[@]}"; do
    if grep -nE "$pattern" <<<"$readobj_output"; then
      failed=1
    fi
  done

  if [[ "$failed" -ne 0 ]]; then
    cat >&2 <<'EOF'
error: game object contains a forbidden browser/Emscripten escape hatch.
Game code must stay in the raylib + welib C surface. JavaScript glue,
direct browser APIs, and Emscripten JS injection are platform-owned.
EOF
    return 1
  fi
}

mkdir -p "$BUILD_DIR"

# Keep this compile step separate from emcc: game code should produce plain
# wasm object code before the platform-owned runtime links it into the shell.
"$CLANG_BIN" \
  --target=wasm32-unknown-unknown \
  --sysroot="$EMSCRIPTEN_SYSROOT" \
  -c "$GAME_SOURCE" \
  -o "$GAME_OBJECT" \
  -I"$SCRIPT_DIR/include" \
  -I"$REPO_ROOT/vendor/raylib/src" \
  -Wall \
  -Wextra \
  -Werror=implicit-function-declaration

validate_game_object "$GAME_OBJECT"

"$EMCC_BIN" \
  "$GAME_OBJECT" \
  "$SCRIPT_DIR/src/platform_main.c" \
  "$SCRIPT_DIR/src/welib.c" \
  -o "$TMP_OUT_DIR/index.html" \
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

# Only replace the public dist directory after every validation and link step
# has succeeded, so a failed hardening check does not delete the last build.
rm -rf "$OUT_DIR"
mv "$TMP_OUT_DIR" "$OUT_DIR"
