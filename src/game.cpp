#include <cmath>
#include <raylib.h>
#include "game.hpp"
#include "worldgen/noise.hpp"
#include <imgui.h>
#include <rlImGui.h>

#define sign(x) ((x) < 0) ? -1 : 1

static i32 terrain[100*100] = {0};
static f32 dirt_noise[CHUNK_WIDTH] = {0};
static f32 stone_noise[CHUNK_WIDTH] = {0};
static f32 trench_noise[CHUNK_WIDTH] = {0};
static f32 small_cave_noise[CHUNK_WIDTH * CHUNK_HEIGHT] = {0};
static f32 big_cave_noise[CHUNK_WIDTH * CHUNK_HEIGHT] = {0};
static f32 spagetti_cave_noise[CHUNK_WIDTH * CHUNK_HEIGHT] = {0};
static f32 spagetti_cutter_noise[CHUNK_WIDTH * CHUNK_HEIGHT] = {0};

static void GenerateTerrain(Chunk *chunk);

bool IsRelChunkPosInBounds(vec2 pos);

void GameInit(GameState &s) {
    s.screen_center = { (s.WindowWidth / 2) - s.screen_to_origin.x, -(s.WindowHeight / 2) + s.screen_to_origin.y };
    s.chunk_screen_center = {floor(s.screen_center.x / (CHUNK_WIDTH * TILE_SIZE)), floor(s.screen_center.y / (CHUNK_HEIGHT * TILE_SIZE))};

    vec2 chunk_start = Vector2Subtract(s.chunk_screen_center, { HALF_WORLD_WIDTH, HALF_WORLD_HEIGHT });

    for (int i = 0; i < WORLD_HEIGHT; i++) {
        for (int j = 0; j < WORLD_WIDTH; j++) {
            float x = j + float(chunk_start.x), y = i + float(chunk_start.y);

            Chunk *new_chunk = new Chunk;
            new_chunk->ChunkPos = {x, y};
            new_chunk->ChunkTilePos = {x * CHUNK_WIDTH, y * CHUNK_HEIGHT};

            GenerateTerrain(new_chunk);

            s.chunks[i * WORLD_WIDTH + j] = new_chunk;
        }
    }
}

void GameUpdate(GameState &s) {
    ImGuiIO &io = ImGui::GetIO();
    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && !(io.WantCaptureMouse || io.WantCaptureKeyboard)) {
        vec2 mouse_delta = GetMouseDelta();
        s.screen_to_origin = Vector2Add(s.screen_to_origin, mouse_delta);
    }

    s.screen_center = { (s.WindowWidth / 2) - s.screen_to_origin.x, -(s.WindowHeight / 2) + s.screen_to_origin.y };

    vec2 center_chunk_position = {floor(s.screen_center.x / (CHUNK_WIDTH * TILE_SIZE)), floor(s.screen_center.y / (CHUNK_HEIGHT * TILE_SIZE))};

    if (!Vector2Equals(center_chunk_position, s.chunk_screen_center)) {
        vec2 new_first_chunk = Vector2Subtract(center_chunk_position, { HALF_WORLD_WIDTH, HALF_WORLD_HEIGHT });

        std::array<Chunk *, WORLD_WIDTH * WORLD_HEIGHT> old_chunks(s.chunks);
        s.chunks.fill(nullptr);

        for (int i = 0; i < old_chunks.size(); i++) {
            Chunk *chunk = old_chunks[i];

            vec2 rel_chunk_pos = Vector2Subtract(chunk->ChunkPos, new_first_chunk);
            if (!IsRelChunkPosInBounds(rel_chunk_pos)) {
                delete chunk;
                old_chunks[i] = nullptr;
                s.chunks_freed++;
                continue;
            }

            int x = int(rel_chunk_pos.x), y = int(rel_chunk_pos.y);

            s.chunks[y * WORLD_WIDTH + x] = chunk;
        }

        for (int y = 0; y < WORLD_HEIGHT; y++) {
            for (int x = 0; x < WORLD_WIDTH; x++) {
                Chunk *chunk = s.chunks[y * WORLD_WIDTH + x];
                if (chunk) continue;
                chunk = new Chunk;
                s.chunks_allocated++;

                chunk->ChunkPos = Vector2Add(new_first_chunk, {float(x), float(y)});
                chunk->ChunkTilePos = {chunk->ChunkPos.x * CHUNK_WIDTH, chunk->ChunkPos.y * CHUNK_HEIGHT};

                GenerateTerrain(chunk);

                s.chunks[y * WORLD_WIDTH + x] = chunk;
            }
        }
    }
    s.chunk_screen_center = center_chunk_position;
}

void GameRender(GameState &s) {
    // Draw the terrain
    for (int k = 0; k < s.chunks.size(); k++) {
        Chunk *chunk = s.chunks[k];
        for (int i = 0; i < CHUNK_WIDTH; i++) {
            for (int j = 0; j < CHUNK_WIDTH; j++) {
                vec2 tile_pos = {float(j + chunk->ChunkTilePos.x) , float(i + chunk->ChunkTilePos.y)}; // flipped y axis

                int screen_x = (tile_pos.x * TILE_SIZE) + s.screen_to_origin.x;
                int screen_y = -(tile_pos.y * TILE_SIZE) + s.screen_to_origin.y - TILE_SIZE;

                if (chunk->Data[i * CHUNK_WIDTH + j] ==  1) {
                    DrawRectangle(screen_x, screen_y, TILE_SIZE, TILE_SIZE, GREEN);
                }
                else if (chunk->Data[i * CHUNK_WIDTH + j] ==  2) {
                    DrawRectangle(screen_x, screen_y, TILE_SIZE, TILE_SIZE, BROWN);
                }
                else if (chunk->Data[i * CHUNK_WIDTH + j] ==  3) {
                    DrawRectangle(screen_x, screen_y, TILE_SIZE, TILE_SIZE, GRAY);
                }

                /* unsigned char shade = chunk->Data[i * CHUNK_WIDTH + j];
                DrawRectangle(screen_x, screen_y, TILE_SIZE, TILE_SIZE, {shade, shade, shade, 255}); */
            }
        }

    }
}

void GameExit(GameState &s) {
    for (Chunk *chunk : s.chunks) {
        delete chunk;
    }
}

static void GenerateTerrain(Chunk *chunk) {
    int surface_seeds[3] = {374839, 4384, 43489};
    u32 cave_seeds[] = {548498, 845122, 209062, 73420};
    NoiseGenerator *gen = CreateNoiseGenerator(cave_seeds, 4);
    NoiseGenerator *gen2= CreateNoiseGenerator(&cave_seeds[2], 2);
    NoiseGenerator *gen3= CreateNoiseGenerator(&cave_seeds[1], 2);
    NoiseGenerator *gen4= CreateNoiseGenerator(&cave_seeds[3], 1);

    GenerateFractalPerlin(dirt_noise, chunk->ChunkTilePos.x, CHUNK_WIDTH, 50, 3, surface_seeds, 0.7);
    GenerateNoise(stone_noise, chunk->ChunkTilePos.x, CHUNK_WIDTH, 15, 329578, false);
    // GeneratePerlin2D(gen, cave_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 9, false);
    GenerateFractalPerlin2D(gen, small_cave_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 30, false, 0.6);
    GenerateFractalPerlin2D(gen2, big_cave_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 110, false, 0.4);
    GenerateFractalPerlin2D(gen3, spagetti_cave_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 90, false, 0.2);
    GenerateFractalPerlin2D(gen4, spagetti_cutter_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 90, false, 0.2);
    // GenerateNoise(trench_noise, chunk->ChunkTilePos.x, CHUNK_WIDTH, 90, 473897, true);

    for (int y = 0; y < CHUNK_HEIGHT; y++) {
        for (int x = 0; x < CHUNK_WIDTH; x++) {
            f32 noise = dirt_noise[x] * 100;
            f32 noise2 = trench_noise[x] * 100;
            // noise2 = sign(noise2) * noise2 * noise2;
            // noise = sign(noise) * noise * noise;

            int dirt_height = floor(noise);

            if (dirt_height < 0) {
                dirt_height += noise2;
            }

            int stone_height = floor(stone_noise[x] * 15 - 8);

            int world_x = x + chunk->ChunkTilePos.x;
            int world_y = y + chunk->ChunkTilePos.y;

            if (world_y == dirt_height) { // grass at the top
                chunk->Data[y * CHUNK_WIDTH + x] = 1;
/*
                if (world_y < stone_height) {
                    chunk->Data[y * CHUNK_WIDTH + x] = 3;
                } */
            }
            if (world_y < dirt_height) { // dirt below
                chunk->Data[y * CHUNK_WIDTH + x] = 2;

                if (world_y < stone_height) {
                    chunk->Data[y * CHUNK_WIDTH + x] = 3;

                    // small caves
                    f32 density = small_cave_noise[y * CHUNK_WIDTH + x];
                    density = density * 0.5 + 0.5;

                    // big caves
                    f32 density2 = big_cave_noise[y * CHUNK_WIDTH + x];
                    density2 = density2 * 0.5 + 0.5;

                    //spagetti caves
                    f32 density3 = spagetti_cave_noise[y * CHUNK_WIDTH + x];
                    // density3 *= 2;
                    density3 = abs(density3);
                    density3 = density3 * (4 + density3);
                    f32 cutter = spagetti_cutter_noise[y * CHUNK_WIDTH + x];
                    // cutter *= 2.5;
                    // cutter += 2.5;
                    cutter = cutter * 0.5 + 0.5;
                    cutter /= 6;
                    // cutter *= 1 / (5 + cutter);

                    if (world_y > -50) {
                        f32 density_weight = (f32(world_y) + 50) / 50;
                        density_weight = density_weight * density_weight + 1;
                        density *= density_weight;
                        density2 *= density_weight;
                        density3 *= density_weight;
                    }

                    if (density < 0.45 || density2 < 0.37 || density3 < cutter) {
                        chunk->Data[y * CHUNK_WIDTH + x] = 0;
                    }
                    /* else {
                    chunk->Data[y * CHUNK_WIDTH + x] = 255;
                } */
                }
            }
        }
    }
}

// @param pos[in] will be postion relative to the origin
// @return  will be position in tiles
vec2 GetTilePosition(vec2 pos) {
    return { floor(pos.x / TILE_SIZE), floor(pos.y / TILE_SIZE) };
}

bool IsRelChunkPosInBounds(vec2 pos) {
    return (pos.x >= 0 && pos.x < WORLD_WIDTH &&
            pos.y >= 0 && pos.y < WORLD_HEIGHT);
}

