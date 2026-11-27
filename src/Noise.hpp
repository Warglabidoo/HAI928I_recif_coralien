#pragma once
// Bruit procédural minimal (header-only) : Perlin 2D + fBm + génération de heightmap.
// Point de départ : remplacez/étendez selon vos besoins (simplex, ridged, domain warping...).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace noise {

inline uint32_t hash2(int x, int y, uint32_t seed) {
    uint32_t h = seed ^ (uint32_t(x) * 0x8da6b343u) ^ (uint32_t(y) * 0xd8163841u);
    h ^= h >> 16; h *= 0x7feb352du;
    h ^= h >> 15; h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}

inline float fade(float t) { return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }

inline float grad(uint32_t h, float x, float y) {
    switch (h & 7u) {
    case 0: return x + y;
    case 1: return -x + y;
    case 2: return x - y;
    case 3: return -x - y;
    case 4: return x;
    case 5: return -x;
    case 6: return y;
    default: return -y;
    }
}

// Perlin 2D, valeurs ≈ [-1, 1].
inline float perlin(float x, float y, uint32_t seed = 0) {
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float xf = x - xi, yf = y - yi;
    float u = fade(xf), v = fade(yf);
    float n00 = grad(hash2(xi, yi, seed), xf, yf);
    float n10 = grad(hash2(xi + 1, yi, seed), xf - 1.0f, yf);
    float n01 = grad(hash2(xi, yi + 1, seed), xf, yf - 1.0f);
    float n11 = grad(hash2(xi + 1, yi + 1, seed), xf - 1.0f, yf - 1.0f);
    return mix(mix(n00, n10, u), mix(n01, n11, u), v);
}

// fBm normalisé, valeurs ≈ [-1, 1].
inline float fbm(float x, float y, uint32_t seed, int octaves, float lacunarity = 2.0f, float gain = 0.5f) {
    float sum = 0.0f, amp = 1.0f, norm = 0.0f, freq = 1.0f;
    for (int o = 0; o < octaves; ++o) {
        sum += amp * perlin(x * freq, y * freq, seed + 1013u * o);
        norm += amp;
        amp *= gain;
        freq *= lacunarity;
    }
    return norm > 0.0f ? sum / norm : 0.0f;
}

// Heightmap w x d (row-major), valeurs dans [0, 1].
// frequency = nombre de "cellules" de bruit de base sur toute la largeur.
inline std::vector<float> heightmap(int w, int d, uint32_t seed, float frequency = 4.0f, int octaves = 5,
                                    float lacunarity = 2.0f, float gain = 0.5f) {
    std::vector<float> h(size_t(w) * d);
    for (int j = 0; j < d; ++j)
        for (int i = 0; i < w; ++i) {
            float x = float(i) / float(w - 1) * frequency;
            float y = float(j) / float(d - 1) * frequency;
            float v = fbm(x, y, seed, octaves, lacunarity, gain) * 0.5f + 0.5f;
            h[size_t(j) * w + i] = std::clamp(v, 0.0f, 1.0f);
        }
    return h;
}

} // namespace noise
