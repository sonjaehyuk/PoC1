---
name: poc1-game-dev
description: Use when working on experimental game implementations for this repository without touching platform internals. This skill is for creating a new game under games/<slug>, editing only the game-facing source file, building it through the shared game_platform pipeline, and validating that the output still works inside the platform host.
---

# PoC1 Game Development

This skill separates game experimentation from platform development.

Use it when the task is about:

* creating `games/<slug>/main.c`
* creating or editing `games/<slug>/manifest.toml`
* iterating on game behavior or visuals
* validating game output through the shared web build
* checking that a game still works inside the hosted iframe flow

Do not use it for:

* changing `platform/`
* changing shared runtime behavior in `game_platform/src/`
* changing `game_platform/include/welib.h`
* changing session, consent, or hosting semantics

## Boundaries

Treat these paths as platform-owned:

* `platform/`
* `game_platform/build_game.sh`
* `game_platform/new_game.sh`
* `game_platform/include/welib.h`
* `game_platform/src/platform_main.c`
* `game_platform/src/welib.c`
* `vendor/raylib/`

Treat these paths as game-owned:

* `games/<slug>/main.c`
* `games/<slug>/manifest.toml`

If a requested game change requires modifying platform-owned files, stop and say the task is no longer pure game development.

## Workflow

### New game

1. Create a new game with:
   `bash game_platform/new_game.sh <slug>`
2. Edit only:
   `games/<slug>/main.c`
   `games/<slug>/manifest.toml` when metadata or allowed origins change
3. Build with:
   `bash game_platform/build_game.sh <slug>`

### Existing game

1. Edit only:
   `games/<slug>/main.c`
   `games/<slug>/manifest.toml` when metadata or allowed origins change
2. Rebuild with:
   `bash game_platform/build_game.sh <slug>`

## Required checks

For every game task, perform these checks unless blocked:

1. Confirm only game-owned files changed.
2. Run:
   `bash game_platform/build_game.sh <slug>`
3. Verify build output exists under:
   `games/<slug>/dist/`
4. If the task depends on hosted behavior, verify the platform serves:
   `/static/games/<slug>/dist/index.html`

## Game-facing contract

Game code should include only:

* `welib.h`
* `raylib.h`

Game code should implement only:

* `game_config()`
* `game_init()`
* `game_update_draw()`

Game code should not define:

* `main()`
* `emscripten` includes
* browser bridge code

## Reporting

When finishing a game-dev task, report:

* which game slug was changed
* whether only game-owned files changed
* whether the shared build passed
* whether hosted validation was checked
