#pragma once

#include "blocks.hpp"
#include "worldgen.hpp"

inline constexpr int CHUNK_WIDTH = 16;
inline constexpr int CHUNK_HEIGHT = 16;

// Holds the id for each individual blocks and biome id for each position in the x axis
struct Chunk {
    vec2 ChunkTilePos = {0};
    vec2 ChunkPos = {0};
    BlockID Data[CHUNK_WIDTH * CHUNK_HEIGHT] = {(BlockID)0};
    BiomeId BiomeMap[CHUNK_WIDTH] = {(BiomeId)0};
};

struct SplineGraph {
    vec2 Points[7];
};

f32 UseSpline(f32 x, const SplineGraph &spline);
