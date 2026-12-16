#pragma once

#include "blocks.hpp"
#include "worldgen.hpp"

inline constexpr int CHUNK_WIDTH = 16;
inline constexpr int CHUNK_HEIGHT = 16;
inline constexpr int MAX_TREES_PER_CHUNK = 4;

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

struct Structure {
    vec2 Size, Origin;
    BlockID *Blocks;
};

f32 UseSpline(f32 x, const SplineGraph &spline);

inline constexpr u32 basic_tree_blocks[] = {
    0, 3, 0,
    0, 3, 0,
    0, 3, 0,
    0, 3, 0,
    0, 3, 0,
    1, 1, 1,
    1, 1, 1,
    0, 1, 0,
};

inline const Structure basic_tree = {
    .Size = {3, 8},
    .Origin = {1, 0},
    .Blocks = (BlockID *)basic_tree_blocks
};
