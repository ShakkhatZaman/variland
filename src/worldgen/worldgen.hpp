#pragma once

#include "../types.hpp"

inline constexpr int WORLD_WIDTH = 7;
inline constexpr int WORLD_HEIGHT = 5;

inline constexpr int HALF_WORLD_WIDTH = WORLD_WIDTH / 2;
inline constexpr int HALF_WORLD_HEIGHT = WORLD_HEIGHT / 2;

inline constexpr int TOTAL_BIOMES = 16;


enum BiomeId : u8 {
    BIOME_NONE = 0,
    BIOME_FROZEN_LANDS,
    BIOME_GRASSY_PLAINS,
    BIOME_DESERT,
    BIOME_VOLCANIC_WASTES,
    BIOME_TUNDRA,
    BIOME_PLAINS,
    BIOME_EMPTY_PLAINS,
    BIOME_MESA,
    BIOME_COLD_GROVE,
    BIOME_JUNGLE,
    BIOME_GROVE,
    BIOME_WARM_WOODS,
    BIOME_DENSE_PINES,
    BIOME_RAINFOREST,
    BIOME_WARM_RAINFOREST,
    BIOME_WETLANDS,
    BIOME_LAST
};

struct Biome {
    vec2 TemperatureRange;
    vec2 HumidityRange; // higher humidity means more dense vegetation
    BiomeId Id;
};

inline Biome BiomeData[] = {
    { {0, 0.48},    {0, 0.48},      BIOME_FROZEN_LANDS },
    { {0.48, 0.53}, {0, 0.48},      BIOME_GRASSY_PLAINS },
    { {0.53, 0.7},  {0, 0.48},      BIOME_DESERT },
    { {0.7, 1},     {0, 0.48},      BIOME_VOLCANIC_WASTES },
    { {0, 0.48},    {0.48, 0.53},   BIOME_TUNDRA },
    { {0.48, 0.53}, {0.48, 0.55},   BIOME_PLAINS },
    { {0.53, 0.7},  {0.48, 0.55},   BIOME_EMPTY_PLAINS },
    { {0.7, 1},     {0.48, 0.53},   BIOME_MESA },
    { {0, 0.48},    {0.53, 0.7},    BIOME_COLD_GROVE },
    { {0.48, 0.53}, {0.55, 0.7},    BIOME_JUNGLE },
    { {0.53, 0.7},  {0.55, 0.7},    BIOME_GROVE },
    { {0.7, 1},     {0.53, 0.7},    BIOME_WARM_WOODS },
    { {0, 0.48},    {0.7, 1},       BIOME_DENSE_PINES },
    { {0.48, 0.53}, {0.7, 1},       BIOME_RAINFOREST },
    { {0.53, 0.7},  {0.7, 1},       BIOME_WARM_RAINFOREST },
    { {0.7, 1},     {0.7, 1},       BIOME_WETLANDS },
};
