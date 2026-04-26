#ifndef WELIB_H
#define WELIB_H

#include <stdbool.h>

typedef struct GameConfig {
    int screen_width;
    int screen_height;
    const char *title;
    int target_fps;
} GameConfig;

GameConfig game_config(void);
void game_init(void);
void game_update_draw(void);

void welib_console_hello(void);
void welib_sync_session(void);
bool welib_is_logged_in(void);
const char *welib_current_actor_id(void);
bool welib_request_consent(const char *scope, const char *reason);

#endif
