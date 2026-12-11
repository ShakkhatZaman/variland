#include <cmath>
#include "noise.hpp"

static int Mod(int a, int b);
static u32 pcg_hash(u32 input);
static float NoiseGrad(f32 y1, f32 y2, f32 t);

// @param position[in] position in noise map (WIP)
// @param sample_distance[in] distance between each pseudo random value
void GeneratePerlin(float *noise, float position, int size, float scale, int seed, bool use_grad) {
    float frequency = 1 / scale;
    int sample_count = ceil(float(size) * frequency) + 2;
    float *samples = new float[sample_count];

    // generate random numbers for the sample points
    for (int i = 0; i < sample_count; i++) {
        u32 unum = pcg_hash(seed + floor(position * frequency) + i);
        float num = (float(unum % 100) / 99) - 0.5;
        num *= 2;
        samples[i] = num;
    }

    float sp = floor(position * frequency) * scale;

    // interpolate between the points
    for (int i = 0; i < size; i++) {
        int bi = floor((float(position + i) - sp) * frequency);
        float bp = floor(float(position + i) * frequency) * scale;
        float t = (float(position + i) - bp) * frequency;

        float dot1 = samples[bi] * t;
        float dot2 = samples[bi + 1] * (t - 1);

        noise[i] = Lerp(dot1, dot2, SmoothStep(t)); // lerp between the two points
        if (use_grad) {
            f32 sharpness = 1.0f / (1.0f + abs(NoiseGrad(dot1, dot2, t)));
            noise[i] *= sharpness * sharpness * sharpness;
        }
    }

    delete[] samples;
}

void GenerateFractalPerlin(f32 *noise, f32 position, int size, f32 initial_scale, int octaves, int *seeds, f32 persistance, bool use_grad) {
    f32 scale = initial_scale;
    f32 frequency = 1 / initial_scale;
    f32 amplitude = 1;
    f32 total_amplitude = 0;

    for (int o = 0; o < octaves; o++) {
        int sample_count = ceil(f32(size) * frequency) + 2;
        f32 *samples = new f32[sample_count];

        // generate random numbers for the sample points
        for (int i = 0; i < sample_count; i++) {
            u32 unum = pcg_hash(seeds[o] + floor(position * frequency) + i);
            f32 num = (f32(unum % 100) / 99) - 0.5;
            num *= 2;
            samples[i] = num;
        }

        f32 sp = floor(position * frequency) * scale;

        // interpolate between the points
        for (int i = 0; i < size; i++) {
            int bi = floor((f32(position + i) - sp) * frequency);
            f32 bp = floor(f32(position + i) * frequency) * scale;
            f32 t = (f32(position + i) - bp) / f32(scale);
            f32 delta = (position + f32(i) - bp) * frequency;

            f32 dot1 = samples[bi] * delta;
            f32 dot2 = samples[bi + 1] * (delta - 1);

            f32 current = Lerp(dot1, dot2, SmoothStep(t)); // lerp between the two points
            if (use_grad) {
                f32 sharpness = 1.0f / (1.0f + abs(NoiseGrad(dot1, dot2, t))); // divide by the grdient field of the noise for sharper peaks
                current *= sharpness;
            }
            noise[i] = ((o) ? noise[i] : 0) + current * amplitude; // amplitude is the contribution multiplier for each successive octave
        }

        delete[] samples;

        total_amplitude += amplitude;
        frequency *= 2;
        scale *= 0.5;
        amplitude *= persistance;
    }

    for (int i = 0; i < size; i++) {
        noise[i] /= total_amplitude;
    }
}

void GeneratePerlin2D(NoiseGenerator *g, f32 *noise, vec2 position, int size, f32 scale, bool use_grad) {
    const f32 frequency = 1 / scale;
    const vec2 *floats = &g->Floats[0];

    for (int j = 0; j < size; j++) {
        for (int i = 0; i < size; i++) {
            i32 rx = floor(f32(position.x + i) * frequency);
            i32 ry = floor(f32(position.y + j) * frequency);

            f32 tx = f32(position.x + i) * frequency - rx;
            f32 ty = f32(position.y + j) * frequency - ry;

            f32 u = SmoothStep(tx);
            f32 v = SmoothStep(ty);

            u32 xi0 = Mod(rx,     HASH_TABLE_SIZE);
            u32 xi1 = Mod(rx + 1, HASH_TABLE_SIZE);
            u32 yi0 = Mod(ry,     HASH_TABLE_SIZE);
            u32 yi1 = Mod(ry + 1, HASH_TABLE_SIZE);

            vec2 g00 = floats[ptbl(ptbl(xi0) + yi0)];
            vec2 g01 = floats[ptbl(ptbl(xi0) + yi1)];
            vec2 g10 = floats[ptbl(ptbl(xi1) + yi0)];
            vec2 g11 = floats[ptbl(ptbl(xi1) + yi1)];

            f32 d00 = Vector2DotProduct(g00, {tx, ty});
            f32 d01 = Vector2DotProduct(g01, {tx, ty - 1});
            f32 d10 = Vector2DotProduct(g10, {tx - 1, ty});
            f32 d11 = Vector2DotProduct(g11, {tx - 1, ty - 1});

            f32 a = Lerp(d00, d10, u);
            f32 b = Lerp(d01, d11, u);

            f32 n = Lerp(a, b, v);

            if (use_grad) {
                f32 gx1 = NoiseGrad(d00, d10, tx);
                f32 gx2 = NoiseGrad(d01, d11, tx);
                f32 gx = Lerp(gx1, gx2, v);
                f32 gy = NoiseGrad(a, b, ty);

                f32 sharpness = 1.0f / (1.0f + Vector2Length({gx, gy}));
                n *= sharpness;
            }

            noise[j * size + i] = n;
        }
    }
}

void GenerateFractalPerlin2D(NoiseGenerator *g, f32 *noise, vec2 position, int size, f32 scale, bool use_grad, f32 persistance) {
    f32 frequency = 1 / scale;
    f32 amplitude = 1;
    f32 total_amplitude = 0;

    for (int o = 0; o < g->Octaves; o++) {
        const vec2 *floats = &g->Floats[o * HASH_TABLE_SIZE];

        for (int j = 0; j < size; j++) {
            for (int i = 0; i < size; i++) {
                i32 rx = floor(f32(position.x + i) * frequency);
                i32 ry = floor(f32(position.y + j) * frequency);

                f32 tx = f32(position.x + i) * frequency - rx;
                f32 ty = f32(position.y + j) * frequency - ry;

                f32 u = SmoothStep(tx);
                f32 v = SmoothStep(ty);

                u32 xi0 = Mod(rx,     HASH_TABLE_SIZE);
                u32 xi1 = Mod(rx + 1, HASH_TABLE_SIZE);
                u32 yi0 = Mod(ry,     HASH_TABLE_SIZE);
                u32 yi1 = Mod(ry + 1, HASH_TABLE_SIZE);

                vec2 g00 = floats[ptbl(ptbl(xi0) + yi0)];
                vec2 g01 = floats[ptbl(ptbl(xi0) + yi1)];
                vec2 g10 = floats[ptbl(ptbl(xi1) + yi0)];
                vec2 g11 = floats[ptbl(ptbl(xi1) + yi1)];

                f32 d00 = Vector2DotProduct(g00, {tx, ty});
                f32 d01 = Vector2DotProduct(g01, {tx, ty - 1});
                f32 d10 = Vector2DotProduct(g10, {tx - 1, ty});
                f32 d11 = Vector2DotProduct(g11, {tx - 1, ty - 1});

                f32 a = Lerp(d00, d10, u);
                f32 b = Lerp(d01, d11, u);

                f32 n = Lerp(a, b, v);

                if (use_grad) {
                    f32 gx1 = NoiseGrad(d00, d10, tx);
                    f32 gx2 = NoiseGrad(d01, d11, tx);
                    f32 gx = Lerp(gx1, gx2, v);
                    f32 gy = NoiseGrad(a, b, ty);

                    f32 sharpness = 1.0f / (1.0f + Vector2Length({gx, gy}));
                    n *= sharpness;
                }

                f32 n1 = (o) ? noise[j * size + i] : 0;
                n1 += n * amplitude;
                noise[j * size + i] = n1;
            }
        }

        frequency *= 2;
        total_amplitude += amplitude;
        amplitude *= persistance;
    }

    for (int i = 0; i < size * size; i++) {
        noise[i] /= total_amplitude;
    }
}

static u32 pcg_hash(u32 input)
{
    u32 state = input * 747796405u + 2891336453u;
    u32 word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

float SmoothStep(float f) {
    float f3 = f * f * f;
    return 6 * (f3 * f * f) - 15 * (f3 * f) + 10 * f3;
}

// uses the derivative of smoothstep
static float NoiseGrad(f32 y1, f32 y2, f32 t) {
    f32 t2 = t * t;
    return (y2 - y1) * (30 * (t2 * t * t) - 60 * (t2 * t) + 30 * t2);
}

NoiseGenerator *CreateNoiseGenerator(u32 *seeds, u32 octaves) {
    NoiseGenerator *g = new NoiseGenerator;
    g->Seeds.reserve(octaves);
    g->Floats.reserve(octaves * HASH_TABLE_SIZE);
    g->Octaves = octaves;

    for (int o = 0; o < octaves; o++) {
        u32 hash = seeds[o];
        g->Seeds.push_back(hash);

        for (int i = 0; i < HASH_TABLE_SIZE; i++) {
            hash = pcg_hash(hash);
            f32 rnum1 = f32(hash % HASH_TABLE_SIZE) * (2.0f / f32(HASH_TABLE_SIZE));
            rnum1 -= 1;
            hash = pcg_hash(hash);
            f32 rnum2 = f32(hash % HASH_TABLE_SIZE) * (2.0f / f32(HASH_TABLE_SIZE));
            rnum2 -= 1;
            g->Floats.push_back(Vector2Normalize({rnum1, rnum2}));
        }

    }
    return g;
}

static int Mod(int a, int b) {
    return ((a % b) + b) % b;
}
