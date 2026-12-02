#pragma once

#include <cmath>

namespace MathUtils {

constexpr float PI = 3.14159265358979323846f;

inline float toRadians(float deg) { return deg * PI / 180.0f; }
inline float toDegrees(float rad) { return rad * 180.0f / PI; }

template <typename T>
inline T clamp(T v, T lo, T hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

inline float wrapAngle(float deg) {
    while (deg > 180.0f) deg -= 360.0f;
    while (deg <= -180.0f) deg += 360.0f;
    return deg;
}

inline float hash01(int a, int b, int c = 0) {
    unsigned int h = static_cast<unsigned int>(a) * 374761393u +
                     static_cast<unsigned int>(b) * 668265263u +
                     static_cast<unsigned int>(c) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xFFFFFFu) / static_cast<float>(0x1000000);
}

} // namespace MathUtils

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;

    Vec3() = default;
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }

    float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }
    float lengthSq() const { return x * x + y * y + z * z; }
    float length() const { return std::sqrt(lengthSq()); }
    float lengthXZ() const { return std::sqrt(x * x + z * z); }
    Vec3 normalized() const {
        const float len = length();
        return len > 1e-6f ? Vec3{x / len, y / len, z / len} : Vec3{0.0f, 0.0f, 0.0f};
    }
};

struct Color {
    float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;

    Color() = default;
    Color(float r_, float g_, float b_, float a_ = 1.0f) : r(r_), g(g_), b(b_), a(a_) {}

    Color scaled(float s) const { return {r * s, g * s, b * s, a}; }

    static Color lerp(const Color& c0, const Color& c1, float t) {
        return {MathUtils::lerp(c0.r, c1.r, t), MathUtils::lerp(c0.g, c1.g, t),
                MathUtils::lerp(c0.b, c1.b, t), MathUtils::lerp(c0.a, c1.a, t)};
    }
};

struct AABB {
    Vec3 min;
    Vec3 max;

    bool containsXZ(float x, float z, float pad = 0.0f) const {
        return x >= min.x - pad && x <= max.x + pad && z >= min.z - pad && z <= max.z + pad;
    }

    bool overlapsY(float y0, float y1) const {
        return y1 >= min.y && y0 <= max.y;
    }
};
