#include "welib.h"

#include <emscripten/emscripten.h>
#include <raylib.h>

/* Platform-owned web main loop. Game code supplies only the callbacks declared in welib.h. */
static void PlatformUpdateDrawFrame(void)
{
    welib_sync_session();
    if (IsAudioDeviceReady())
    {
        SetMasterVolume(welib_audio_volume());
    }
    game_update_draw();
}

int main(void)
{
    GameConfig config = game_config();

    welib_console_hello();
    InitWindow(config.screen_width, config.screen_height, config.title);
    SetTargetFPS(config.target_fps);

    welib_sync_session();
    game_init();
    emscripten_set_main_loop(PlatformUpdateDrawFrame, 0, 1);

    CloseWindow();
    return 0;
}
