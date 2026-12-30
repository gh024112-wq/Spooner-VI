// Small maths for placing things. Angles are radians unless a name says Deg.
#pragma once
#include <algorithm>
#include <cmath>

namespace sv {

constexpr float kPi = 3.14159265358979f;
inline float toRad(float deg) { return deg * kPi / 180.f; }
inline float toDeg(float rad) { return rad * 180.f / kPi; }

struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float k) const { return {x * k, y * k, z * k}; }
    bool operator==(const Vec3& o) const { return x == o.x && y == o.y && z == o.z; }
    float length() const { return std::sqrt(x * x + y * y + z * z); }
    bool finite() const { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }
};
inline Vec3 toRad(const Vec3& d) { return {toRad(d.x), toRad(d.y), toRad(d.z)}; }
inline Vec3 toDeg(const Vec3& r) { return {toDeg(r.x), toDeg(r.y), toDeg(r.z)}; }

// Wraps degrees into (-180, 180].
inline float wrapDeg(float d) {
    d = std::fmod(d, 360.f);
    if (d <= -180.f) d += 360.f;
    if (d > 180.f) d -= 360.f;
    return d;
}

// Rotation matrix, column vectors. fromEuler follows the game's rotation order 2: roll (Y) first, then pitch (X),
// then yaw (Z).
struct Mat3 {
    float m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

    static Mat3 fromEuler(const Vec3& rad) {
        const float sx = std::sin(rad.x), cx = std::cos(rad.x);
        const float sy = std::sin(rad.y), cy = std::cos(rad.y);
        const float sz = std::sin(rad.z), cz = std::cos(rad.z);
        Mat3 r;  // Rz * Rx * Ry
        r.m[0][0] = cz * cy - sz * sx * sy;
        r.m[0][1] = -sz * cx;
        r.m[0][2] = cz * sy + sz * sx * cy;
        r.m[1][0] = sz * cy + cz * sx * sy;
        r.m[1][1] = cz * cx;
        r.m[1][2] = sz * sy - cz * sx * cy;
        r.m[2][0] = -cx * sy;
        r.m[2][1] = sx;
        r.m[2][2] = cx * cy;
        return r;
    }
    Vec3 toEuler() const {
        const float sx = std::clamp(m[2][1], -1.f, 1.f);
        if (std::fabs(sx) > 0.99999f)  // looking straight up or down: yaw and roll are one turn, call it yaw
            return {std::asin(sx), 0.f, std::atan2(m[1][0], m[0][0])};
        return {std::asin(sx), std::atan2(-m[2][0], m[2][2]), std::atan2(-m[0][1], m[1][1])};
    }
    Mat3 operator*(const Mat3& o) const {
        Mat3 r;
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++) r.m[i][j] = m[i][0] * o.m[0][j] + m[i][1] * o.m[1][j] + m[i][2] * o.m[2][j];
        return r;
    }
    Vec3 operator*(const Vec3& v) const {
        return {m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z, m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
                m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z};
    }
    Mat3 transposed() const {
        Mat3 r;
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++) r.m[i][j] = m[j][i];
        return r;
    }
};

struct Transform {
    Vec3 pos;
    Vec3 rot;  // radians
};
// CHILD, given in PARENT's space, in the world; and the way back.
inline Transform toWorld(const Transform& parent, const Transform& child) {
    const Mat3 p = Mat3::fromEuler(parent.rot);
    return {parent.pos + p * child.pos, (p * Mat3::fromEuler(child.rot)).toEuler()};
}
inline Transform toLocal(const Transform& parent, const Transform& world) {
    const Mat3 inv = Mat3::fromEuler(parent.rot).transposed();
    return {inv * (world.pos - parent.pos), (inv * Mat3::fromEuler(world.rot)).toEuler()};
}
// The angle between two rotations, in radians.
inline float angleBetween(const Vec3& a, const Vec3& b) {
    const Mat3 d = Mat3::fromEuler(a).transposed() * Mat3::fromEuler(b);
    return std::acos(std::clamp((d.m[0][0] + d.m[1][1] + d.m[2][2] - 1.f) / 2.f, -1.f, 1.f));
}
// The way a camera with rotation ROT (radians) looks.
inline Vec3 lookDirection(const Vec3& rot) {
    return {-std::sin(rot.z) * std::cos(rot.x), std::cos(rot.z) * std::cos(rot.x), std::sin(rot.x)};
}

}  // namespace sv
