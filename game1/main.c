// main.c
#include "raylib.h"
#include "welib.h"

#ifdef __EMSCRIPTEN__
    #include <emscripten/emscripten.h>
#endif

static int ballX = 100;
static int ballY = 120;
static int speedX = 3;
static int screenWidth = 800;
static int screenHeight = 450;

static void UpdateDrawFrame(void)
{
    ballX += speedX;

    if (ballX > screenWidth - 20 || ballX < 20) speedX *= -1;

    BeginDrawing();
    ClearBackground(RAYWHITE);

    DrawText("raylib + WebAssembly", 20, 20, 30, DARKBLUE);
    DrawText("running in your browser", 20, 60, 20, GRAY);

    DrawCircle(ballX, ballY, 20, SKYBLUE);
    DrawRectangleLines(10, 10, screenWidth - 20, screenHeight - 20, LIGHTGRAY);
    EndDrawing();
}

int main(void)
{
    welib_console_hello();

    InitWindow(screenWidth, screenHeight, "raylib wasm example");
    SetTargetFPS(60);

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    while (!WindowShouldClose())
    {
        UpdateDrawFrame();
    }
#endif

    CloseWindow();
    return 0;
}
