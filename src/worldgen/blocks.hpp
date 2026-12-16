#pragma once

#include <raylib.h>
#include "../types.hpp"

inline constexpr int MAX_TEXTURES = 4;

enum BlockID : u32 {
    BLOCK_NONE = 0,
    BLOCK_DIRT,
    BLOCK_STONE,
    BLOCK_WOOD,
    BLOCK_GRANITE,
    BLOCK_LAST
};

struct Block {
    const char *Name;
    const BlockID ID;
    Color Color;
    int TotalTextures;
    Texture Textures[MAX_TEXTURES];
};

inline Block BlockData[] = {
    { "NONE", BLOCK_NONE, BLACK },
    { "Dirt", BLOCK_DIRT, BROWN, 2 },
    { "Stone", BLOCK_STONE, GRAY, 1 },
    { "WOOD", BLOCK_WOOD, YELLOW, 1 },
    { "GRANITE", BLOCK_GRANITE, ORANGE },
};
