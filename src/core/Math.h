#pragma once
#include <cmath>
#include <cstdint>

namespace c18 {

struct Vec2 { float x = 0, y = 0; };
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3() = default;
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    Vec3 operator+(const Vec3& o) const { return { x + o.x, y + o.y, z + o.z }; }
    Vec3 operator-(const Vec3& o) const { return { x - o.x, y - o.y, z - o.z }; }
    Vec3 operator*(float s) const { return { x * s, y * s, z * s }; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};
inline float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 Cross(const Vec3& a, const Vec3& b) {
    return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}
inline Vec3 Norm(const Vec3& v) {
    float l = std::sqrt(Dot(v, v));
    return l > 1e-6f ? Vec3(v.x / l, v.y / l, v.z / l) : Vec3(0, 0, 0);
}
inline float LenXZ(const Vec3& v) { return std::sqrt(v.x * v.x + v.z * v.z); }
inline float DistXZ(const Vec3& a, const Vec3& b) {
    float dx = a.x - b.x, dz = a.z - b.z;
    return std::sqrt(dx * dx + dz * dz);
}
inline Vec3 Lerp(const Vec3& a, const Vec3& b, float t) {
    return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t };
}
inline float Clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float SmoothStep(float a, float b, float x) {
    float t = Clampf((x - a) / (b - a), 0, 1);
    return t * t * (3 - 2 * t);
}

// Матрица 4x4, column-major, как в OpenGL.
struct Mat4 {
    float m[16];
    Mat4() { Identity(); }
    void Identity() {
        for (int i = 0; i < 16; ++i) m[i] = (i % 5 == 0) ? 1.f : 0.f;
    }
    static Mat4 Perspective(float fovyRad, float aspect, float zn, float zf) {
        Mat4 r;
        float f = 1.0f / std::tan(fovyRad / 2);
        for (int i = 0; i < 16; ++i) r.m[i] = 0;
        r.m[0] = f / aspect;
        r.m[5] = f;
        r.m[10] = (zf + zn) / (zn - zf);
        r.m[11] = -1.f;
        r.m[14] = (2.f * zf * zn) / (zn - zf);
        return r;
    }
    static Mat4 LookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
        Vec3 f = Norm(center - eye);
        Vec3 s = Norm(Cross(f, up));
        Vec3 u = Cross(s, f);
        Mat4 r;
        r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;  r.m[12] = -Dot(s, eye);
        r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;  r.m[13] = -Dot(u, eye);
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[14] = Dot(f, eye);
        r.m[3] = 0; r.m[7] = 0; r.m[11] = 0; r.m[15] = 1;
        return r;
    }
    static Mat4 Ortho(float l, float r, float b, float t, float zn, float zf) {
        Mat4 o;
        o.m[0] = 2.f / (r - l);
        o.m[5] = 2.f / (t - b);
        o.m[10] = -2.f / (zf - zn);
        o.m[12] = -(r + l) / (r - l);
        o.m[13] = -(t + b) / (t - b);
        o.m[14] = -(zf + zn) / (zf - zn);
        return o;
    }
    static Mat4 Mul(const Mat4& a, const Mat4& b) {
        Mat4 r;
        for (int c = 0; c < 4; ++c)
            for (int rr = 0; rr < 4; ++rr) {
                float s = 0;
                for (int k = 0; k < 4; ++k) s += a.m[k * 4 + rr] * b.m[c * 4 + k];
                r.m[c * 4 + rr] = s;
            }
        return r;
    }
};

struct AABB {
    float minx, minz, maxx, maxz;
    bool Contains(float x, float z) const { return x >= minx && x <= maxx && z >= minz && z <= maxz; }
    bool OverlapsCircle(float x, float z, float r) const {
        float cx = Clampf(x, minx, maxx), cz = Clampf(z, minz, maxz);
        float dx = x - cx, dz = z - cz;
        return dx * dx + dz * dz < r * r;
    }
};

inline uint32_t Hash32(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
inline float Hash01(uint32_t a, uint32_t b, uint32_t c) {
    uint32_t h = Hash32(a * 73856093u ^ b * 19349663u ^ c * 83492791u);
    return (h & 0xFFFFFFu) / float(0x1000000u);
}

} // namespace c18
