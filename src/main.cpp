#include <cstdio>
#include <raylib.h>
#include "game.hpp"

inline constexpr int WINDOW_WIDTH = 1280;
inline constexpr int WINDOW_HEIGHT = 720;

static bool demo_window = true;

static void RenderGrid2D(vec2 origin, Color color, int unit_size);

int main(void)
{
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Variland");

    GameState s;
    s.screen_to_origin = {int(WINDOW_WIDTH / 3), int(WINDOW_HEIGHT / 2)};
    s.WindowWidth = WINDOW_WIDTH;
    s.WindowHeight = WINDOW_HEIGHT;

    Player p;
    p.position = {0, 1000};
    p.playerImg = LoadTexture("../resources/Hero.png");

    GameInit(s);

    while (!WindowShouldClose())
    {
        GameHandleInput(s);
        GameUpdate(s, p);

        BeginDrawing();
        ClearBackground(BLUE);

        // TODO: seperate all of these into seperate functions
        vec2 mouse_position = GetMousePosition();
        vec2 origin_mouse_position = Vector2Subtract(mouse_position, s.screen_to_origin);
        vec2 current_tile = GetTilePosition(origin_mouse_position);

        // RenderGrid2D(s.screen_to_origin, {255, 255, 255, 100}, TILE_SIZE);

        GameRender(s);

        RenderGrid2D(s.screen_to_origin, BLACK, TILE_SIZE * CHUNK_HEIGHT);

        DrawRectangle((current_tile.x * TILE_SIZE) + s.screen_to_origin.x, (current_tile.y * TILE_SIZE) + s.screen_to_origin.y, TILE_SIZE, TILE_SIZE, RED);

        DrawTexturePro(
            p.playerImg,
            {0, 0, f32(p.playerImg.height), f32(p.playerImg.width)},
            {f32(GetScreenWidth() / 2.0 - p.width / 2), p.position.y, p.width, p.height},
            {0, 0},
            0,
            WHITE);

        DrawRectangleLines(
            GetScreenWidth() / 2 - p.width / 2,
            GetScreenHeight() / 2 - p.height / 2,
            p.width,
            p.height,
            RED);

        // FPS
        char fps[20] = {0};
        snprintf(fps, 20, "FPS: %d", GetFPS());
        DrawText(fps, 50, 50, 20, BLACK);

        // Draw mouse pos
        char pos[20] = {0};
        snprintf(pos, 20, "Mouse: (%.0f, %.0f)", mouse_position.x, mouse_position.y);
        DrawText(pos, 50, 80, 20, BLACK);

        // Center of the screen relative to the origin
        char center[20] = {0};
        snprintf(center, 20, "Center: (%.0f, %.0f)", s.screen_center.x, s.screen_center.y);
        DrawText(center, 50, 110, 20, BLACK);

        // Coords of the chunk at the center of the screen (in chunk space)
        char ccenter[20] = {0};
        snprintf(ccenter, 20, "CCenter: (%.0f, %.0f)", s.chunk_screen_center.x, s.chunk_screen_center.y);
        DrawText(ccenter, 50, 140, 20, BLACK);

        // origin
        DrawCircle(s.screen_to_origin.x, s.screen_to_origin.y, 5, RED);
        EndDrawing();
    }

    GameExit(s);

    CloseWindow();

    return 0;
}
// @param origin[in] is the position of the origin relative to the camera
static void RenderGrid2D(vec2 origin, Color color, int unit_size)
{
    for (int i = int(origin.x) % unit_size; i <= (WINDOW_WIDTH + unit_size); i += unit_size)
    {
        DrawLine(i, 0, i, WINDOW_HEIGHT, color);
    }

    for (int i = int(origin.y) % unit_size; i <= (WINDOW_HEIGHT + unit_size); i += unit_size)
    {
        DrawLine(0, i, WINDOW_WIDTH, i, color);
    }
}
