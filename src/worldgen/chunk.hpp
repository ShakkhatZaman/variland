#pragma once

#include "blocks.hpp"

inline constexpr int CHUNK_WIDTH = 16;
inline constexpr int CHUNK_HEIGHT = 16;

struct Chunk {
    vec2 ChunkTilePos = {0};
    vec2 ChunkPos = {0};
    BlockID Data[CHUNK_WIDTH * CHUNK_HEIGHT] = {(BlockID)0};
};
