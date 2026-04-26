#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
GAME_SLUG="${1:?usage: game_platform/new_game.sh <game-slug>}"
GAME_DIR="$REPO_ROOT/games/$GAME_SLUG"

if [[ -e "$GAME_DIR" ]]; then
  echo "game already exists: $GAME_DIR" >&2
  exit 1
fi

mkdir -p "$GAME_DIR"
cp "$SCRIPT_DIR/templates/game_main.c" "$GAME_DIR/main.c"
sed "s/__GAME_SLUG__/$GAME_SLUG/g" \
  "$SCRIPT_DIR/templates/manifest.toml" > "$GAME_DIR/manifest.toml"

echo "created $GAME_DIR/main.c"
echo "created $GAME_DIR/manifest.toml"
echo "next: bash game_platform/build_game.sh $GAME_SLUG"
