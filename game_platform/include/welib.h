#ifndef WELIB_H
#define WELIB_H

#include <stdbool.h>
#include <stddef.h>

typedef struct GameConfig {
    int screen_width;
    int screen_height;
    const char *title;
    int target_fps;
} GameConfig;

typedef struct WelibOriginPermission {
    const char *origin;
    const char *reason;
} WelibOriginPermission;

typedef struct WelibPermissionRequest {
    const char *title;
    const char *reason;
    bool request_actor_id;
    bool request_local_storage;
    const char *local_storage_reason;
    const WelibOriginPermission *fetch_origins;
    int fetch_origin_count;
    const WelibOriginPermission *websocket_origins;
    int websocket_origin_count;
} WelibPermissionRequest;

typedef struct WelibPermissionGrant {
    bool actor_id_granted;
    bool local_storage_granted;
    int fetch_origin_granted_count;
    int websocket_origin_granted_count;
    int denied_count;
} WelibPermissionGrant;

/*
 * Game-owned callbacks. Developers implement these functions in
 * games/<slug>/main.c; the platform-owned web entrypoint calls them.
 */
GameConfig game_config(void);
void game_init(void);
void game_update_draw(void);

/*
 * Platform-owned API surface. Browser features must flow through these calls so
 * the parent runtime can apply manifest policy and user consent.
 */
void welib_console_hello(void);
void welib_sync_session(void);
bool welib_is_logged_in(void);
const char *welib_current_actor_id(void);
bool welib_actor_id_allowed(void);
bool welib_local_storage_allowed(void);
bool welib_request_permissions(const WelibPermissionRequest *request, WelibPermissionGrant *grant);
bool welib_request_consent(const char *scope, const char *reason);
bool welib_storage_set_text(const char *key, const char *value, const char *reason);
int welib_storage_get_text(const char *key, const char *reason, char *buffer, int buffer_len);
bool welib_storage_delete(const char *key, const char *reason);
float welib_audio_volume(void);
void welib_request_audio_volume(float volume);
void welib_request_fullscreen(void);
void welib_request_display_size(int width, int height);
int welib_fetch_text(const char *url, const char *reason, char *buffer, int buffer_len);
bool welib_websocket_connect(const char *url, const char *reason);
bool welib_websocket_connected(void);
bool welib_websocket_send_text(const char *message);
int welib_websocket_poll_message(char *buffer, int buffer_len);
void welib_websocket_close(void);

#endif
