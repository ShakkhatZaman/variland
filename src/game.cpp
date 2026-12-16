#include <cmath>
#include <raylib.h>
#include "game.hpp"
#include "worldgen/noise.hpp"
#include "worldgen/blocks.hpp"

#define sign(x) ((x) < 0) ? -1 : 1

static void GenerateTerrain(Chunk *chunk);
BiomeId GetBiome(f32 temperature, f32 humidity);
static u32 pcg_hash(u32 input);
void PlaceStructure(Chunk *chunk, vec2 pos);

Vector2 screenToWorld(Vector2 screenPos, GameState &s)
{
    return {
        screenPos.x - s.screen_to_origin.x,
        s.screen_to_origin.y - screenPos.y
    };
}

// for modulus of negative numbers
static int Mod(int a, int b)
{
    return ((a % b) + b) % b;
}

static int Max(int a, int b) {
    return a > b ? a : b;
}

static f32 Max(f32 a, f32 b) {
    return a > b ? a : b;
}

static int Min(int a, int b) {
    return a < b ? a : b;
}

static f32 Min(f32 a, f32 b) {
    return a < b ? a : b;
}

bool IsRelChunkPosInBounds(vec2 pos);

static SplineGraph *surface_spline = nullptr;

void GameInit(GameState &s)
{
    s.screen_center = { (s.WindowWidth / 2) - s.screen_to_origin.x, -(s.WindowHeight / 2) + s.screen_to_origin.y };
    // screen center in chunk coords
    s.chunk_screen_center = {floor(s.screen_center.x / (CHUNK_WIDTH * TILE_SIZE)), floor(s.screen_center.y / (CHUNK_HEIGHT * TILE_SIZE))};

    // Basic spline graph for the surface
    // TODO: move this to a separate space
    s.SurfaceSpline = {{
        {0.125, 5},
        {0.250, 10},
        {0.349, 17},
        {0.5, 70},
        {0.577, 100},
        {0.624, 150},
        {0.811, 190}
    }};

    surface_spline = &s.SurfaceSpline;

    s.screen_to_origin.y += 300.0;

    s.BlockTextures[BLOCK_DIRT] = LoadTexture("../resources/soil.png");
    s.BlockTextures[BLOCK_STONE] = LoadTexture("../resources/stone.png");

    vec2 chunk_start = Vector2Subtract(s.chunk_screen_center, {HALF_WORLD_WIDTH, HALF_WORLD_HEIGHT});

    CreateWorld(s);

    Image image = LoadImage("./textures/soil_v2.png");
    ImageResize(&image, TILE_SIZE, TILE_SIZE);
    BlockData[BLOCK_DIRT].Textures[0] = LoadTextureFromImage(image);
    UnloadImage(image);

    image = LoadImage("./textures/soil_v1.png");
    ImageResize(&image, TILE_SIZE, TILE_SIZE);
    BlockData[BLOCK_DIRT].Textures[1] = LoadTextureFromImage(image);
    UnloadImage(image);

    image = LoadImage("./textures/base_stone.png");
    ImageResize(&image, TILE_SIZE, TILE_SIZE);
    BlockData[BLOCK_STONE].Textures[0] = LoadTextureFromImage(image);
    UnloadImage(image);

    image = LoadImage("./textures/wood-trunk_sp.png");
    ImageResize(&image, TILE_SIZE, TILE_SIZE);
    BlockData[BLOCK_WOOD].Textures[0] = LoadTextureFromImage(image);
    UnloadImage(image);
}

void GameHandleInput(GameState &s) {
    vec2 mouse_position = GetMousePosition();
    vec2 origin_mouse_position = Vector2Subtract(mouse_position, s.screen_to_origin);
    origin_mouse_position.y = -origin_mouse_position.y;
    vec2 current_tile = GetTilePosition(origin_mouse_position);

    // Space + mouse drag to pan through the world
    if (IsKeyDown(KEY_SPACE) && IsMouseButtonDown(MOUSE_LEFT_BUTTON))
    {
        vec2 mouse_delta = GetMouseDelta();
        s.screen_to_origin = Vector2Add(s.screen_to_origin, mouse_delta);
    }

    else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON))
    {
        BreakWorldBlock(s, current_tile);
    }

    if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON))
    {
        BlockID b = GetWorldBlock(s, current_tile);
        if (!(b == BLOCK_DIRT))
        {
            SetWorldBlock(s, current_tile, BLOCK_DIRT);
        }
    }
}

void GameUpdate(GameState &s, Player &p)
{
    s.screen_center = { (s.WindowWidth / 2) - s.screen_to_origin.x, -(s.WindowHeight / 2) + s.screen_to_origin.y };
    vec2 center_chunk_position = {floor(s.screen_center.x / (CHUNK_WIDTH * TILE_SIZE)), floor(s.screen_center.y / (CHUNK_HEIGHT * TILE_SIZE))};

    float dtm = GetFrameTime();
    const float gravity = 1300.0;

    // p.position.y += p.velocity.y * dtm;

    //TODO: remove this hack to toggle gravity
    static bool apply_gravity = true;
    if (IsKeyPressed(KEY_G))
        apply_gravity = !apply_gravity;

    if(apply_gravity)
        p.velocity.y += gravity * dtm;

    s.screen_to_origin.y -= p.velocity.y * dtm;
    p.position.y = GetScreenHeight() / 2 - p.height / 2;

    if (IsKeyDown(KEY_RIGHT))
    {
        s.screen_to_origin.x -= p.velocity.x * dtm;
    }

    if (IsKeyDown(KEY_LEFT))
    {
        s.screen_to_origin.x += p.velocity.x * dtm;
    }

    checkPlayerColl(s, p, dtm);

    // checkPlayerCollision(s, p);

    //TODO: move world streaming to a separate function
    if (!Vector2Equals(center_chunk_position, s.chunk_screen_center))
    {
        vec2 new_first_chunk = Vector2Subtract(center_chunk_position, { HALF_WORLD_WIDTH, HALF_WORLD_HEIGHT });

        std::array<Chunk *, WORLD_WIDTH * WORLD_HEIGHT> old_chunks(s.chunks);
        s.chunks.fill(nullptr);

        for (int i = 0; i < old_chunks.size(); i++)
        {
            Chunk *chunk = old_chunks[i];

            vec2 rel_chunk_pos = Vector2Subtract(chunk->ChunkPos, new_first_chunk);
            if (!IsRelChunkPosInBounds(rel_chunk_pos))
            {
                delete chunk;
                old_chunks[i] = nullptr;
                s.chunks_freed++;
                continue;
            }

            int x = int(rel_chunk_pos.x), y = int(rel_chunk_pos.y);

            s.chunks[y * WORLD_WIDTH + x] = chunk;
        }

        for (int y = 0; y < WORLD_HEIGHT; y++)
        {
            for (int x = 0; x < WORLD_WIDTH; x++)
            {
                Chunk *chunk = s.chunks[y * WORLD_WIDTH + x];
                if (chunk)
                    continue;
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

void GameRender(GameState &s)
{
    // Draw the terrain
    for (int k = 0; k < s.chunks.size(); k++)
    {
        Chunk *chunk = s.chunks[k];
        for (int i = 0; i < CHUNK_WIDTH; i++)
        {
            for (int j = 0; j < CHUNK_WIDTH; j++)
            {
                vec2 tile_pos = {float(j + chunk->ChunkTilePos.x), float(i + chunk->ChunkTilePos.y)}; // flipped y axis

                int screen_x = (tile_pos.x * TILE_SIZE) + s.screen_to_origin.x;
                int screen_y = -(tile_pos.y * TILE_SIZE) + s.screen_to_origin.y - TILE_SIZE;

                BlockID b = chunk->Data[i * CHUNK_WIDTH + j];

                if (!(b < BLOCK_LAST))
                {
                    TraceLog(LOG_ERROR, "Invalid BlockId found");
                    continue;
                }
                if (b == BLOCK_NONE)
                    continue;

                // DrawRectangle(screen_x, screen_y, TILE_SIZE, TILE_SIZE, BlockData[b].Color);

                // Texture2D texture = s.BlockTextures[b];
                int texture_index = int(abs(chunk->ChunkTilePos.x + i) * abs(chunk->ChunkTilePos.y + j)) % BlockData[b].TotalTextures;
                Texture texture = BlockData[b].Textures[texture_index];

                //TODO: remove this temporay biome visualization
                int biome = chunk->BiomeMap[j] - 1;
                u8 bc = (biome & 0x3) * 85;
                u8 rc = (biome >> 2) * 85;

                DrawTexturePro(
                    texture,
                    {0, 0, (float)texture.width, (float)texture.height},
                    {(float)screen_x, (float)screen_y,
                     (float)TILE_SIZE, (float)TILE_SIZE},
                    {0, 0},
                    0,
                    {rc, 255, bc, 255}
                );

                // DrawTexture(BlockData[b].Texture, screen_x, screen_y, {rc, 255, bc, 255});
            }
        }
    }
}

void GameExit(GameState &s)
{
    for (Chunk *chunk : s.chunks)
    {
        delete chunk;
    }

    //TODO: make a proper way of unloading objects
    UnloadTexture(BlockData[BLOCK_DIRT].Textures[0]);
    UnloadTexture(BlockData[BLOCK_DIRT].Textures[1]);
    UnloadTexture(BlockData[BLOCK_STONE].Textures[0]);
    UnloadTexture(BlockData[BLOCK_WOOD].Textures[0]);
}

static void GenerateTerrain(Chunk *chunk)
{
    // TODO: remove harcoded seeds
    int base_height_seeds[3] = {374839, 4384, 43489};
    int peaks_and_valleys_seeds[3] = {9483, 879284};
    u32 cave_seeds[] = {548498, 845122, 209062, 73420};
    f32 temperature[CHUNK_WIDTH] = {0};
    f32 humidity[CHUNK_WIDTH] = {0};

    // Temporary storage for all noise data
    static f32 base_height_noise[CHUNK_WIDTH * 3] = {0};
    static f32 peaks_and_valleys[CHUNK_WIDTH * 3] = {0};
    static f32 inverse_stone_noise[CHUNK_WIDTH * 3] = {0};
    static f32 trench_noise[CHUNK_WIDTH] = {0};
    static f32 small_cave_noise[CHUNK_WIDTH * CHUNK_HEIGHT] = {0};
    static f32 big_cave_noise[CHUNK_WIDTH * CHUNK_HEIGHT] = {0};
    static f32 spagetti_cave_noise[CHUNK_WIDTH * CHUNK_HEIGHT] = {0};
    static f32 spagetti_cutter_noise[CHUNK_WIDTH * CHUNK_HEIGHT] = {0};

    static f32 height_cache[CHUNK_WIDTH * 3] = {0};
    static f32 inverse_stone_height_cache[CHUNK_WIDTH * 3] = {0};

    NoiseGenerator *sc_gen = CreateNoiseGenerator(cave_seeds, 4); // TODO fix memory leaks
    NoiseGenerator *bc_gen = CreateNoiseGenerator(&cave_seeds[2], 2);
    NoiseGenerator *spc_gen = CreateNoiseGenerator(&cave_seeds[1], 2);
    NoiseGenerator *spcc_gen = CreateNoiseGenerator(&cave_seeds[3], 1);

    // noise for surface
    GenerateFractalPerlin(base_height_noise, chunk->ChunkTilePos.x - CHUNK_WIDTH, CHUNK_WIDTH * 3, 300, 3, base_height_seeds, 0.6, false);
    GenerateFractalPerlin(peaks_and_valleys, chunk->ChunkTilePos.x - CHUNK_WIDTH, CHUNK_WIDTH * 3, 30, 2, peaks_and_valleys_seeds, 0.4, true);

    // noise for biome generation
    GeneratePerlin(temperature, chunk->ChunkTilePos.x, CHUNK_WIDTH, 300, 64899, false);
    GeneratePerlin(humidity, chunk->ChunkTilePos.x, CHUNK_WIDTH, 300, 56439, false);

    GeneratePerlin(inverse_stone_noise, chunk->ChunkTilePos.x - CHUNK_WIDTH, CHUNK_WIDTH * 3, 70, 329578, false);
    // GeneratePerlin2D(gen, cave_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 9, false);
    GenerateFractalPerlin2D(sc_gen, small_cave_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 50, false, 0.6);
    GenerateFractalPerlin2D(bc_gen, big_cave_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 110, false, 0.4);
    GenerateFractalPerlin2D(spc_gen, spagetti_cave_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 120, false, 0.8);
    GenerateFractalPerlin2D(spcc_gen, spagetti_cutter_noise, chunk->ChunkTilePos, CHUNK_WIDTH, 90, false, 0.8);
    // GeneratePerlin(trench_noise, chunk->ChunkTilePos.x, CHUNK_WIDTH, 90, 473897, true);

    // fill in the height and inverse stone height values
    for (int x = 0; x < CHUNK_WIDTH * 3; x++) {
        // for height
        f32 bhn = base_height_noise[x] * 0.5 + 0.5;
        f32 pnv = peaks_and_valleys[x];
        f32 isn = (inverse_stone_noise[x] + 0.4f)/*  / (1.0f + bhn) */;

        int base_height = UseSpline(bhn, *surface_spline);
        int peaks_and_valleys_height = (pnv) * abs(50 - base_height) * 1.5;
        int height = base_height + peaks_and_valleys_height;
        int inverse_stone_height = Max(floor(isn * 8), 0.0f);

        height_cache[x] = height;
        inverse_stone_height_cache[x] = inverse_stone_height;
    }

    for (int i = 0; i < CHUNK_WIDTH; i++) {
        chunk->BiomeMap[i] = GetBiome(temperature[i] * 0.5 + 0.5, humidity[i] * 0.5 + 0.5);
    }

    for (int y = 0; y < CHUNK_HEIGHT; y++)
    {
        for (int x = 0; x < CHUNK_WIDTH; x++)
        {

            int world_x = x + chunk->ChunkTilePos.x;
            int world_y = y + chunk->ChunkTilePos.y;
/*
            if (world_y == height) // TODO: add grass later
            {
                chunk->Data[y * CHUNK_WIDTH + x] = BLOCK_DIRT;
            } */

            int height = height_cache[x + CHUNK_WIDTH];
            int inverse_stone_height = inverse_stone_height_cache[x + CHUNK_WIDTH];

            if (world_y <= height) // dirt below
            {
                chunk->Data[y * CHUNK_WIDTH + x] = BLOCK_DIRT;

                // stone below dirt
                if (world_y <= height - inverse_stone_height)
                {
                    chunk->Data[y * CHUNK_WIDTH + x] = BLOCK_STONE;

                    if (world_y > 10) continue;

                    // small caves
                    f32 density = small_cave_noise[y * CHUNK_WIDTH + x];
                    density = density * 0.5 + 0.5;

                    // big caves
                    f32 density2 = big_cave_noise[y * CHUNK_WIDTH + x];
                    density2 = density2 * 0.5 + 0.5;

                    // spagetti caves
                    f32 density3 = spagetti_cave_noise[y * CHUNK_WIDTH + x];
                    density3 = abs(density3);
                    density3 = density3 * (4 + density3);
                    f32 cutter = spagetti_cutter_noise[y * CHUNK_WIDTH + x];
                    cutter = cutter * 0.5 + 0.5;
                    cutter /= 6;

                    if (world_y > -50)
                    {
                        f32 density_weight = (f32(world_y) + 50) / 50;
                        density_weight = density_weight * density_weight + 1;
                        density *= density_weight;
                        density2 *= density_weight;
                        density3 *= density_weight;
                    }

                    if (world_y < -200)
                    {
                        f32 density_weight = (200 + f32(world_y)) / 200.0f;
                        density_weight = (density_weight < -0.1) ? -0.1 : density_weight;
                        density_weight = 1 + density_weight;
                        density *= density_weight;
                        density2 *= density_weight;
                        density3 *= density_weight;
                    }

                    if (density < 0.45 || density2 < 0.37 || (density3 < cutter && density3 < 0.05))
                    {
                        chunk->Data[y * CHUNK_WIDTH + x] = BLOCK_NONE;
                    }
                }
            }
        }
    }

    // structure placing
    for (int i = -1; i < MAX_TREES_PER_CHUNK + 1; i++) { //determine the postion of trees for 1 tile before and after the main chunk
        u32 seed = chunk->ChunkTilePos.x + i * MAX_TREES_PER_CHUNK;
        u32 offset = pcg_hash(seed) % 3;

        int x = i * MAX_TREES_PER_CHUNK + offset + CHUNK_WIDTH;

        if (inverse_stone_height_cache[x] == 0) continue;

        int y = height_cache[x] - chunk->ChunkTilePos.y + 1;

        PlaceStructure(chunk, { float(x - CHUNK_WIDTH), float(y) });
    }
}

// @param pos[in] will be postion relative to the origin
// @return  will be position in tiles
vec2 GetTilePosition(vec2 pos)
{
    return {floor(pos.x / TILE_SIZE), floor(pos.y / TILE_SIZE)};
}

bool IsRelChunkPosInBounds(vec2 pos)
{
    return (pos.x >= 0 && pos.x < WORLD_WIDTH &&
            pos.y >= 0 && pos.y < WORLD_HEIGHT);
}

void BreakWorldBlock(GameState &s, vec2 tile_pos)
{
    vec2 rel_chunk_pos = TilePosToRelChunkPosition(s, tile_pos);
    Chunk *chunk = s.chunks[int(rel_chunk_pos.y) * WORLD_WIDTH + int(rel_chunk_pos.x)];
    int x = Mod(int(tile_pos.x), CHUNK_WIDTH), y = Mod(int(tile_pos.y), CHUNK_HEIGHT);
    chunk->Data[y * CHUNK_WIDTH + x] = BLOCK_NONE;
}

void SetWorldBlock(GameState &s, vec2 tile_pos, BlockID block)
{
    vec2 rel_chunk_pos = TilePosToRelChunkPosition(s, tile_pos);
    Chunk *chunk = s.chunks[int(rel_chunk_pos.y) * WORLD_WIDTH + int(rel_chunk_pos.x)];
    int x = Mod(int(tile_pos.x), CHUNK_WIDTH), y = Mod(int(tile_pos.y), CHUNK_HEIGHT);
    chunk->Data[y * CHUNK_WIDTH + x] = block;
}

BlockID GetWorldBlock(GameState &s, vec2 tile_pos)
{
    vec2 rel_chunk_pos = TilePosToRelChunkPosition(s, tile_pos);
    Chunk *chunk = s.chunks[int(rel_chunk_pos.y) * WORLD_WIDTH + int(rel_chunk_pos.x)];
    int x = Mod(int(tile_pos.x), CHUNK_WIDTH), y = Mod(int(tile_pos.y), CHUNK_HEIGHT);
    return chunk->Data[y * CHUNK_WIDTH + x];
}

vec2 TilePosToRelChunkPosition(GameState &s, vec2 tile_pos)
{
    vec2 chunk_pos = {floor(tile_pos.x / CHUNK_WIDTH), floor(tile_pos.y / CHUNK_HEIGHT)};
    vec2 first_chunk = Vector2Subtract(s.chunk_screen_center, {HALF_WORLD_WIDTH, HALF_WORLD_HEIGHT});
    vec2 rel_chunk_pos = Vector2Subtract(chunk_pos, first_chunk);
    return rel_chunk_pos;
}

void CreateWorld(GameState &s) {
    vec2 chunk_start = Vector2Subtract(s.chunk_screen_center, { HALF_WORLD_WIDTH, HALF_WORLD_HEIGHT });

    // generating the whole world chunk by chunk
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

BiomeId GetBiome(f32 temperature, f32 humidity) {
    // cache the last biome
    static int last_biome_i = 0;
    const Biome &b = BiomeData[last_biome_i];

    if (temperature >= b.TemperatureRange.x && temperature < b.TemperatureRange.y
        && humidity >= b.HumidityRange.x && humidity < b.HumidityRange.y) {
        return b.Id;
    }

    for (int i = 0; i < TOTAL_BIOMES; i++) {
        const Biome &b = BiomeData[i];
        if (temperature >= b.TemperatureRange.x && temperature < b.TemperatureRange.y
            && humidity >= b.HumidityRange.x && humidity < b.HumidityRange.y) {
            last_biome_i = i;
            return b.Id;
        }
    }

    return BIOME_PLAINS;
}

int checkPlayerColl(GameState &s, Player &p, float dtm)
{

    int idBottom = 0, idTop = 0, idLeft = 0, idRight = 0;
    int rightCollided = 0, leftCollided = 0, topCollided = 0, bottomCollided = 0;

    if (IsKeyDown(KEY_RIGHT))
    {
        for (float i = 4; i <= + p.height - 4; i += 2)
        {
            Vector2 right = {GetScreenWidth() / 2 + p.width / 2, p.position.y + i};
            Vector2 rightRelWorlCor = screenToWorld(right, s);
            Vector2 collidedTilePosInTileCorRight = GetTilePosition(rightRelWorlCor);

            idRight = GetWorldBlock(s, collidedTilePosInTileCorRight);
            if (idRight)
            {
                rightCollided = 1;
            }
        }
    }

    if (IsKeyDown(KEY_LEFT))
    {
        for (float i = 4; i <= p.height - 4; i += 2)
        {
            Vector2 left = {GetScreenWidth() / 2 - p.width / 2, p.position.y + i};
            Vector2 leftRelWorlCor = screenToWorld(left, s);
            Vector2 collidedTilePosInTileCorLeft = GetTilePosition(leftRelWorlCor);

            idLeft = GetWorldBlock(s, collidedTilePosInTileCorLeft);
            if (idLeft)
            {
                leftCollided = 1;
            }
        }
    }

    for (float i = 4; i <= p.width - 4; i += 2)
    {
        Vector2 bottom = {GetScreenWidth() / 2 - p.width / 2 + i, p.position.y + p.height};
        Vector2 bottomRelWorlCor = screenToWorld(bottom, s);
        Vector2 collidedTilePosInTileCorBottom = GetTilePosition(bottomRelWorlCor);

        idBottom = GetWorldBlock(s, collidedTilePosInTileCorBottom);
        if (idBottom)
        {
            bottomCollided = 1;
        }
    }

    for (float i = 4; i <= p.width - 4; i += 2)
    {
        Vector2 top = {GetScreenWidth() / 2 - p.width / 2 + i, p.position.y};
        Vector2 topRelWorlCor = screenToWorld(top, s);
        Vector2 collidedTilePosInTileCorTop = GetTilePosition(topRelWorlCor);

        idTop = GetWorldBlock(s, collidedTilePosInTileCorTop);
        if (idTop)
        {
            topCollided = 1;
        }
    }

    if (bottomCollided)
    {
        s.screen_to_origin.y += p.velocity.y * dtm;
        p.velocity.y = 0;

        if (IsKeyPressed(KEY_UP))
        {
            p.velocity.y = -400.0;
        }
    }
    if (leftCollided && IsKeyDown(KEY_LEFT))
    {
        s.screen_to_origin.x -= p.velocity.x * dtm;
    }
    if (rightCollided && IsKeyDown(KEY_RIGHT))   
    {
        s.screen_to_origin.x += p.velocity.x * dtm;
    }
    if (topCollided && (p.velocity.y < 0))
    {
        s.screen_to_origin.y -= p.velocity.y * dtm;
        p.velocity.y = 0;
    }

    return 0;
}

static u32 pcg_hash(u32 input)
{
    u32 state = input * 747796405u + 2891336453u;
    u32 word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

// @param [in] pos must a tile position relative to the first block of the chunk
void PlaceStructure(Chunk *chunk, vec2 pos) { // all calculations are relative to the tile posiltion of the first block of the chunk
    vec2 bb_pos = Vector2Subtract(pos, basic_tree.Origin);
    vec2 tree_min = bb_pos;
    vec2 tree_max = Vector2Add(bb_pos, basic_tree.Size);

    vec2 intersect_min = { Max(tree_min.x, 0u), Max(tree_min.y, 0u) };
    vec2 intersect_max = { Min(tree_max.x, f32(CHUNK_WIDTH)), Min(tree_max.y, f32(CHUNK_HEIGHT)) };

    if (intersect_min.x >= intersect_max.x || intersect_min.y >= intersect_max.y) return;

    vec2 structure_rel_min = Vector2Subtract(intersect_min, bb_pos);
    vec2 structure_rel_max = Vector2Subtract(intersect_max, bb_pos);

    for (int y = structure_rel_min.y; y < structure_rel_max.y; y++) {
        for (int x = structure_rel_min.x; x < structure_rel_max.x; x++) {
            BlockID structure_block = basic_tree.Blocks[y * int(basic_tree.Size.x) + x];
            if (!structure_block) continue;

            chunk->Data[int(intersect_min.y + y - structure_rel_min.y) * CHUNK_WIDTH + int(intersect_min.x + x - structure_rel_min.x)] = structure_block;
        }
    }
}
