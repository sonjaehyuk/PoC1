#include "welib.h"

#include <raylib.h>
#include <stdio.h>

static const char *HTTP_API_URL = "http://127.0.0.1:9001/api/fortune?choice=7";
static const char *WS_API_URL = "ws://127.0.0.1:9001/ws";

static int permission_state = -1;
static int fetch_status = 0;
static int websocket_state = 0;
static int websocket_send_count = 0;
static char fetch_body[384] = "press F after allowing fetch";
static char websocket_message[256] = "press W to connect, then E to send";
static WelibPermissionGrant permission_grant = {0};

static const WelibOriginPermission fetch_permissions[] = {
    {
        .origin = "http://127.0.0.1:9001",
        .reason = "Call the local PoC API server for a small JSON fortune response.",
    },
};

static const WelibOriginPermission websocket_permissions[] = {
    {
        .origin = "ws://127.0.0.1:9001",
        .reason = "Open a local PoC websocket and exchange short text messages.",
    },
};

GameConfig game_config(void)
{
    return (GameConfig){
        .screen_width = 920,
        .screen_height = 520,
        .title = "game2 external api lab",
        .target_fps = 60,
    };
}

void game_init(void)
{
    permission_state = -1;
    fetch_status = 0;
    websocket_state = 0;
    websocket_send_count = 0;
    permission_grant = (WelibPermissionGrant){0};
}

void game_update_draw(void)
{
    if (IsKeyPressed(KEY_C))
    {
        WelibPermissionRequest request = {
            .title = "Game 2 wants external API access",
            .reason = "This sample demonstrates explicit user consent before calling a local HTTP API or opening a local websocket.",
            .request_actor_id = false,
            .request_local_storage = false,
            .local_storage_reason = NULL,
            .fetch_origins = fetch_permissions,
            .fetch_origin_count = 1,
            .websocket_origins = websocket_permissions,
            .websocket_origin_count = 1,
        };

        permission_state = welib_request_permissions(&request, &permission_grant) ? 1 : 0;
    }

    if (IsKeyPressed(KEY_F))
    {
        fetch_status = welib_fetch_text(
            HTTP_API_URL,
            "Fetch a sample fortune JSON payload from the local external API server.",
            fetch_body,
            (int)sizeof(fetch_body)
        );
    }

    if (IsKeyPressed(KEY_W))
    {
        websocket_state = welib_websocket_connect(
            WS_API_URL,
            "Connect to the local external websocket echo endpoint."
        ) ? 1 : -1;
    }

    if (IsKeyPressed(KEY_E))
    {
        char payload[96];
        websocket_send_count += 1;
        snprintf(payload, sizeof(payload), "game2 ping %d", websocket_send_count);
        websocket_state = welib_websocket_send_text(payload) ? 2 : -2;
    }

    int message_len = welib_websocket_poll_message(websocket_message, (int)sizeof(websocket_message));
    if (message_len > 0)
    {
        websocket_state = 3;
    }

    BeginDrawing();
    ClearBackground((Color){245, 249, 252, 255});

    DrawText("Game 2: External API Lab", 24, 24, 34, DARKBLUE);
    DrawText("Run: node external/server.js", 24, 66, 20, DARKGRAY);
    DrawText("C: request permissions  F: fetch HTTP  W: connect websocket  E: send websocket message", 24, 96, 20, GRAY);

    DrawRectangleRounded((Rectangle){24, 136, 872, 104}, 0.08f, 8, WHITE);
    DrawRectangleLines(24, 136, 872, 104, LIGHTGRAY);
    DrawText("Permission state", 44, 154, 22, DARKBLUE);
    if (permission_state < 0) DrawText("not requested", 44, 188, 24, DARKGRAY);
    else if (permission_state == 0) DrawText("no external permission granted", 44, 188, 24, RED);
    else DrawText("external permissions partially or fully granted", 44, 188, 24, GREEN);
    DrawText(
        TextFormat(
            "fetch origins: %d, websocket origins: %d, denied items: %d",
            permission_grant.fetch_origin_granted_count,
            permission_grant.websocket_origin_granted_count,
            permission_grant.denied_count
        ),
        44,
        216,
        18,
        DARKGRAY
    );

    DrawRectangleRounded((Rectangle){24, 260, 872, 96}, 0.08f, 8, WHITE);
    DrawRectangleLines(24, 260, 872, 96, LIGHTGRAY);
    DrawText("HTTP fetch result", 44, 278, 22, MAROON);
    DrawText(TextFormat("status: %d", fetch_status), 44, 312, 20, DARKGRAY);
    DrawText(fetch_body, 156, 312, 18, DARKGREEN);

    DrawRectangleRounded((Rectangle){24, 376, 872, 96}, 0.08f, 8, WHITE);
    DrawRectangleLines(24, 376, 872, 96, LIGHTGRAY);
    DrawText("WebSocket result", 44, 394, 22, MAROON);
    DrawText(TextFormat("state: %d, connected: %s", websocket_state, welib_websocket_connected() ? "yes" : "no"), 44, 428, 20, DARKGRAY);
    DrawText(websocket_message, 272, 428, 18, DARKGREEN);

    EndDrawing();
}
