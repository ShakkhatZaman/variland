#pragma once

#include <raylib.h>
#include "../types.hpp"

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
    Texture Texture;
};

inline Block BlockData[] = {
    { "NONE", BLOCK_NONE, BLACK },
    { "Dirt", BLOCK_DIRT, BROWN },
    { "Stone", BLOCK_STONE, GRAY },
    { "WOOD", BLOCK_WOOD, YELLOW },
    { "GRANITE", BLOCK_GRANITE, ORANGE },
};
