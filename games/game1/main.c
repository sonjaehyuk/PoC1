#include "welib.h"

#include <raylib.h>

static int ball_x = 100;
static int ball_y = 120;
static int speed_x = 3;
static int consent_state = -1;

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
    consent_state = -1;
}

void game_update_draw(void)
{
    ball_x += speed_x;

    if (ball_x > game_config().screen_width - 20 || ball_x < 20) speed_x *= -1;
    if (IsKeyPressed(KEY_C))
    {
        consent_state = welib_request_consent(
            "external-data-export",
            "Allow this game to export your user data to an external API for this PoC."
        ) ? 1 : 0;
    }

    BeginDrawing();
    ClearBackground(RAYWHITE);

    DrawText("raylib + welib", 20, 20, 30, DARKBLUE);
    DrawText("welib is now a platform-owned C library", 20, 58, 20, GRAY);
    DrawText("Press C to request consent", 20, 84, 20, GRAY);
    DrawText(TextFormat("logged in: %s", welib_is_logged_in() ? "yes" : "no"), 20, 130, 24, MAROON);
    DrawText(TextFormat("actor id: %s", welib_current_actor_id()), 20, 164, 24, DARKGREEN);

    if (consent_state < 0) DrawText("consent: not requested", 20, 198, 24, DARKGRAY);
    else if (consent_state == 0) DrawText("consent: denied", 20, 198, 24, RED);
    else DrawText("consent: granted", 20, 198, 24, GREEN);

    DrawCircle(ball_x, ball_y, 20, SKYBLUE);
    DrawRectangleLines(10, 10, game_config().screen_width - 20, game_config().screen_height - 20, LIGHTGRAY);
    EndDrawing();
}
