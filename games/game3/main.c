#include "welib.h"

#include <raylib.h>

#include "assets/sounds.inc"
#include "assets/sprites.inc"

typedef struct FallingObject {
    Vector2 position;
    float speed;
    bool active;
} FallingObject;

static Texture2D player_texture;
static Texture2D star_texture;
static Texture2D drone_texture;
static Texture2D cloud_texture;
static Sound collect_sound;
static Sound hit_sound;
static bool assets_ready = false;

static Vector2 player;
static FallingObject stars[6];
static FallingObject drones[4];
static int score = 0;
static int health = 3;
static int best_score = 0;
static float spawn_timer = 0.0f;
static float game_time = 0.0f;
static int game_state = 0;

static Texture2D make_texture_from_bitmap(const char *rows[], int width, int height, Color *scratch)
{
    for (int y = 0; y < height; y += 1)
    {
        for (int x = 0; x < width; x += 1)
        {
            char pixel = rows[y][x];
            Color color = BLANK;
            if (pixel == 'B') color = (Color){41, 97, 255, 255};
            else if (pixel == 'C') color = (Color){42, 200, 255, 255};
            else if (pixel == 'W') color = (Color){241, 250, 255, 255};
            else if (pixel == 'Y') color = (Color){255, 214, 67, 255};
            else if (pixel == 'O') color = (Color){255, 139, 43, 255};
            else if (pixel == 'R') color = (Color){230, 67, 78, 255};
            else if (pixel == 'G') color = (Color){76, 83, 99, 255};
            else if (pixel == 'D') color = (Color){30, 35, 47, 255};
            else if (pixel == 'P') color = (Color){178, 124, 255, 255};
            scratch[y * width + x] = color;
        }
    }

    Image image = {
        .data = scratch,
        .width = width,
        .height = height,
        .mipmaps = 1,
        .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,
    };
    return LoadTextureFromImage(image);
}

static void load_assets(void)
{
    static Color player_pixels[SPRITE_SIZE * SPRITE_SIZE];
    static Color star_pixels[SPRITE_SIZE * SPRITE_SIZE];
    static Color drone_pixels[SPRITE_SIZE * SPRITE_SIZE];
    static Color cloud_pixels[SPRITE_SIZE * SPRITE_SIZE];

    player_texture = make_texture_from_bitmap(player_sprite, SPRITE_SIZE, SPRITE_SIZE, player_pixels);
    star_texture = make_texture_from_bitmap(star_sprite, SPRITE_SIZE, SPRITE_SIZE, star_pixels);
    drone_texture = make_texture_from_bitmap(drone_sprite, SPRITE_SIZE, SPRITE_SIZE, drone_pixels);
    cloud_texture = make_texture_from_bitmap(cloud_sprite, SPRITE_SIZE, SPRITE_SIZE, cloud_pixels);

    InitAudioDevice();
    Wave collect_wave = {
        .frameCount = GAME3_SOUND_FRAME_COUNT,
        .sampleRate = GAME3_SOUND_SAMPLE_RATE,
        .sampleSize = 16,
        .channels = 1,
        .data = (void *)collect_sound_frames,
    };
    Wave hit_wave = {
        .frameCount = GAME3_SOUND_FRAME_COUNT,
        .sampleRate = GAME3_SOUND_SAMPLE_RATE,
        .sampleSize = 16,
        .channels = 1,
        .data = (void *)hit_sound_frames,
    };
    collect_sound = LoadSoundFromWave(collect_wave);
    hit_sound = LoadSoundFromWave(hit_wave);
    assets_ready = true;
}

static void reset_object(FallingObject *object, float min_speed, float max_speed)
{
    object->position.x = (float)GetRandomValue(48, 872);
    object->position.y = (float)GetRandomValue(-520, -32);
    object->speed = (float)GetRandomValue((int)min_speed, (int)max_speed);
    object->active = true;
}

static void reset_game(void)
{
    player = (Vector2){460.0f, 440.0f};
    score = 0;
    health = 3;
    spawn_timer = 0.0f;
    game_time = 0.0f;
    for (int i = 0; i < 6; i += 1) reset_object(&stars[i], 80.0f, 180.0f);
    for (int i = 0; i < 4; i += 1) reset_object(&drones[i], 110.0f, 230.0f);
}

GameConfig game_config(void)
{
    return (GameConfig){
        .screen_width = 920,
        .screen_height = 520,
        .title = "game3 sky courier",
        .target_fps = 60,
    };
}

void game_init(void)
{
    load_assets();
    reset_game();
}

static void update_player(float dt)
{
    float speed = IsKeyDown(KEY_LEFT_SHIFT) ? 460.0f : 320.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) player.x -= speed * dt;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) player.x += speed * dt;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) player.y -= speed * dt;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) player.y += speed * dt;

    Vector2 mouse = GetMousePosition();
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        player.x += (mouse.x - player.x) * 5.0f * dt;
        player.y += (mouse.y - player.y) * 5.0f * dt;
    }

    if (player.x < 32.0f) player.x = 32.0f;
    if (player.x > 888.0f) player.x = 888.0f;
    if (player.y < 124.0f) player.y = 124.0f;
    if (player.y > 470.0f) player.y = 470.0f;
}

static void update_falling_objects(float dt)
{
    float difficulty = 1.0f + game_time * 0.018f;
    Rectangle player_box = {player.x - 22.0f, player.y - 18.0f, 44.0f, 36.0f};

    for (int i = 0; i < 6; i += 1)
    {
        stars[i].position.y += stars[i].speed * difficulty * dt;
        if (stars[i].position.y > 550.0f) reset_object(&stars[i], 80.0f, 180.0f);

        Rectangle box = {stars[i].position.x - 16.0f, stars[i].position.y - 16.0f, 32.0f, 32.0f};
        if (CheckCollisionRecs(player_box, box))
        {
            score += 10;
            if (assets_ready) PlaySound(collect_sound);
            reset_object(&stars[i], 90.0f, 210.0f);
        }
    }

    for (int i = 0; i < 4; i += 1)
    {
        drones[i].position.y += drones[i].speed * difficulty * dt;
        drones[i].position.x += (float)((i % 2 == 0) ? 1 : -1) * 34.0f * dt;
        if (drones[i].position.y > 560.0f) reset_object(&drones[i], 110.0f, 230.0f);

        Rectangle box = {drones[i].position.x - 20.0f, drones[i].position.y - 18.0f, 40.0f, 36.0f};
        if (CheckCollisionRecs(player_box, box))
        {
            health -= 1;
            if (assets_ready) PlaySound(hit_sound);
            reset_object(&drones[i], 120.0f, 260.0f);
            if (health <= 0)
            {
                if (score > best_score) best_score = score;
                game_state = 2;
            }
        }
    }
}

static void draw_sprite(Texture2D texture, Vector2 center, float size, Color tint)
{
    DrawTexturePro(
        texture,
        (Rectangle){0.0f, 0.0f, 16.0f, 16.0f},
        (Rectangle){center.x - size * 0.5f, center.y - size * 0.5f, size, size},
        (Vector2){0.0f, 0.0f},
        0.0f,
        tint
    );
}

static void draw_scene(void)
{
    ClearBackground((Color){222, 242, 255, 255});
    DrawRectangleGradientV(0, 0, 920, 520, (Color){143, 207, 255, 255}, (Color){246, 250, 255, 255});
    draw_sprite(cloud_texture, (Vector2){120.0f, 110.0f}, 96.0f, WHITE);
    draw_sprite(cloud_texture, (Vector2){730.0f, 86.0f}, 112.0f, WHITE);
    DrawRectangle(0, 476, 920, 44, (Color){99, 177, 122, 255});

    for (int i = 0; i < 6; i += 1) draw_sprite(star_texture, stars[i].position, 34.0f, WHITE);
    for (int i = 0; i < 4; i += 1) draw_sprite(drone_texture, drones[i].position, 44.0f, WHITE);
    draw_sprite(player_texture, player, 58.0f, WHITE);

    DrawRectangle(0, 0, 920, 72, (Color){20, 38, 68, 230});
    DrawText("Sky Courier", 24, 18, 30, RAYWHITE);
    DrawText(TextFormat("score %04d", score), 260, 22, 24, GOLD);
    DrawText(TextFormat("health %d", health), 430, 22, 24, (Color){255, 160, 170, 255});
    DrawText(TextFormat("best %04d", best_score), 560, 22, 24, SKYBLUE);
}

void game_update_draw(void)
{
    float dt = GetFrameTime();

    if (IsKeyPressed(KEY_M))
    {
        float next_volume = welib_audio_volume() > 0.05f ? 0.0f : 0.8f;
        welib_request_audio_volume(next_volume);
    }
    if (IsKeyPressed(KEY_ENTER))
    {
        welib_request_fullscreen();
    }
    if (IsKeyPressed(KEY_ONE)) welib_request_display_size(640, 360);
    if (IsKeyPressed(KEY_TWO)) welib_request_display_size(960, 540);
    if (IsKeyPressed(KEY_THREE)) welib_request_display_size(1280, 720);

    if (game_state == 0 && (IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))
    {
        game_state = 1;
        reset_game();
    }
    else if (game_state == 1)
    {
        game_time += dt;
        spawn_timer += dt;
        update_player(dt);
        update_falling_objects(dt);
    }
    else if (game_state == 2 && IsKeyPressed(KEY_SPACE))
    {
        game_state = 1;
        reset_game();
    }

    BeginDrawing();
    draw_scene();

    if (game_state == 0)
    {
        DrawRectangle(150, 132, 620, 230, (Color){255, 255, 255, 232});
        DrawRectangleLines(150, 132, 620, 230, (Color){20, 38, 68, 255});
        DrawText("Collect falling stars. Avoid red drones.", 190, 176, 28, DARKBLUE);
        DrawText("Move with WASD/arrows or hold left mouse.", 190, 224, 22, DARKGRAY);
        DrawText("M mute, ENTER fullscreen, 1/2/3 request display size.", 190, 258, 20, GRAY);
        DrawText("Audio and sprites are loaded from game3 static assets.", 190, 288, 20, GRAY);
        DrawText("Press SPACE or click to launch.", 190, 306, 24, MAROON);
    }
    else if (game_state == 2)
    {
        DrawRectangle(180, 150, 560, 210, (Color){255, 255, 255, 236});
        DrawRectangleLines(180, 150, 560, 210, RED);
        DrawText("Courier down", 332, 190, 36, RED);
        DrawText(TextFormat("final score: %d", score), 350, 246, 26, DARKBLUE);
        DrawText("Press SPACE to retry.", 348, 296, 24, DARKGRAY);
    }

    EndDrawing();
}
