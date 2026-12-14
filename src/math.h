#pragma once
#include <cmath>
#include <algorithm>

struct Vec2 { float x, y; };
struct Vec3 { float x, y, z; };

inline Vec2 operator-(Vec2 a, Vec2 b){ return {a.x-b.x, a.y-b.y}; }
inline Vec3 operator-(Vec3 a, Vec3 b){ return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline float length(Vec2 v){ return std::sqrt(v.x*v.x + v.y*v.y); }
inline float length(Vec3 v){ return std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z); }

// World → Screen con view matrix 4x4
inline Vec2 worldToScreen(const Vec3& w, const float vm[16], float sw, float sh) {
    float clipX = w.x*vm[0] + w.y*vm[4] + w.z*vm[8]  + vm[12];
    float clipY = w.x*vm[1] + w.y*vm[5] + w.z*vm[9]  + vm[13];
    float clipW = w.x*vm[3] + w.y*vm[7] + w.z*vm[11] + vm[15];
    if (clipW < 0.01f) return { -1, -1 };
    float ndcX = clipX / clipW;
    float ndcY = clipY / clipW;
    return {
        (sw * 0.5f) * (1.0f + ndcX),
        (sh * 0.5f) * (1.0f - ndcY)
    };
}

// Ruido aleatorio uniforme [0,1)
inline float rand01() {
    static uint32_t s = 0x12345678u;
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return (s & 0xFFFFFF) / float(0x1000000);
}

// IA Humanizada: Fitts's Law + ease-out + jitter
struct HumanAim {
    static float fittsTime(float distance, float radius) {
        const float a = 0.10f, b = 0.15f;
        return a + b * std::log2(distance / radius + 1.0f);
    }

    static Vec2 step(Vec2 delta, float progress, float noiseAmp) {
        float t = 1.0f - std::pow(1.0f - progress, 3.0f); // ease-out
        float nx = (rand01() - 0.5f) * noiseAmp;
        float ny = (rand01() - 0.5f) * noiseAmp;
        return { delta.x * t + nx, delta.y * t + ny };
    }

    static bool shouldOvershoot() { return rand01() < 0.08f; }

    static float dynamicSmooth(float distance, float base) {
        if (distance > 2000) return base * 1.5f;
        if (distance < 500)  return base * 0.6f;
        return base;
    }
};
