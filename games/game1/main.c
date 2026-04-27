#include "welib.h"

#include <raylib.h>

static int ball_x = 100;
static int ball_y = 120;
static int speed_x = 3;
static int permission_state = -1;
static WelibPermissionGrant permission_grant = {0};

static const WelibOriginPermission fetch_permissions[] = {
    {
        .origin = "https://postman-echo.com",
        .reason = "Fetch a PoC echo response after the player explicitly allows this origin.",
    },
};

static const WelibOriginPermission websocket_permissions[] = {
    {
        .origin = "wss://echo.websocket.events",
        .reason = "Open a PoC echo socket only if the player allows this websocket origin.",
    },
};

GameConfig game_config(void)
{
    return (GameConfig){
        .screen_width = 800,
        .screen_height = 450,
        .title = "raylib welib example",
        .target_fps = 60,
    };
}

void game_init(void)
{
    permission_state = -1;
    permission_grant = (WelibPermissionGrant){0};
}

void game_update_draw(void)
{
    ball_x += speed_x;

    if (ball_x > game_config().screen_width - 20 || ball_x < 20) speed_x *= -1;
    if (IsKeyPressed(KEY_C))
    {
        WelibPermissionRequest request = {
            .title = "Game 1 wants optional platform permissions",
            .reason = "Game 1 can personalize the player label and test explicit external network access. You can allow only the items you want.",
            .request_actor_id = true,
            .fetch_origins = fetch_permissions,
            .fetch_origin_count = 1,
            .websocket_origins = websocket_permissions,
            .websocket_origin_count = 1,
        };

        permission_state = welib_request_permissions(&request, &permission_grant) ? 1 : 0;
    }

    BeginDrawing();
    ClearBackground(RAYWHITE);

    DrawText("raylib + welib", 20, 20, 30, DARKBLUE);
    DrawText("fine-grained welib permission request", 20, 58, 20, GRAY);
    DrawText("Press C to request optional permissions", 20, 84, 20, GRAY);
    DrawText(TextFormat("logged in: %s", welib_is_logged_in() ? "yes" : "no"), 20, 130, 24, MAROON);
    DrawText(TextFormat("actor id allowed: %s", welib_actor_id_allowed() ? "yes" : "no"), 20, 164, 24, DARKGREEN);
    DrawText(TextFormat("actor id visible to game: %s", welib_current_actor_id()), 20, 198, 24, DARKGREEN);

    if (permission_state < 0) DrawText("permissions: not requested", 20, 238, 24, DARKGRAY);
    else if (permission_state == 0) DrawText("permissions: no item granted", 20, 238, 24, RED);
    else DrawText("permissions: partially or fully granted", 20, 238, 24, GREEN);

    DrawText(
        TextFormat(
            "granted fetch origins: %d, websocket origins: %d, denied items: %d",
            permission_grant.fetch_origin_granted_count,
            permission_grant.websocket_origin_granted_count,
            permission_grant.denied_count
        ),
        20,
        272,
        20,
        DARKBLUE
    );

    DrawCircle(ball_x, ball_y, 20, SKYBLUE);
    DrawRectangleLines(10, 10, game_config().screen_width - 20, game_config().screen_height - 20, LIGHTGRAY);
    EndDrawing();
}
