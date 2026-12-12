#pragma once
#include <array>
#include "worldgen/chunk.hpp"
#include "types.hpp"

inline constexpr int TILE_SIZE = 16;

struct GameState {
    float WindowWidth, WindowHeight;
    vec2 screen_to_origin = {0, 0};
    std::array<Chunk *, WORLD_WIDTH * WORLD_HEIGHT> chunks;
    vec2 screen_center = {};
    vec2 chunk_screen_center = {};
    int chunks_freed = 0, chunks_allocated = 0;
    SplineGraph SurfaceSpline;
    Texture2D BlockTextures[8];
};

struct Player {

    Vector2 position = {0};
    float height = 64.0;
    float width = 32.0;
    Texture2D playerImg;
    Vector2 velocity = {200, 0};
};

void GameInit(GameState &s);

void GameUpdate(GameState &s, Player &p);

void GameRender(GameState &s);

void GameExit(GameState &s);

void GameHandleInput(GameState &s);

int checkPlayerColl(GameState &s, Player &p, float dtm);

vec2 GetTilePosition(vec2 pos);

vec2 TilePosToRelChunkPosition(GameState &s, vec2 tile_pos);

void BreakWorldBlock(GameState &s, vec2 tile_pos);

void SetWorldBlock(GameState &s, vec2 tile_pos, BlockID block);

BlockID GetWorldBlock(GameState &s, vec2 tile_pos);

void CreateWorld(GameState &s);
