#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

namespace deskbud {

inline constexpr float kPi = std::numbers::pi_v<float>;
inline constexpr float kTau = 2.0f * kPi;

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    constexpr Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    constexpr Vec2 operator*(float s) const { return {x * s, y * s}; }
    constexpr Vec2 operator/(float s) const { return {x / s, y / s}; }
    constexpr Vec2 operator-() const { return {-x, -y}; }
    constexpr Vec2& operator+=(Vec2 o) { x += o.x; y += o.y; return *this; }
    constexpr Vec2& operator-=(Vec2 o) { x -= o.x; y -= o.y; return *this; }
    constexpr Vec2& operator*=(float s) { x *= s; y *= s; return *this; }
    constexpr bool operator==(const Vec2&) const = default;
};

[[nodiscard]] constexpr float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
[[nodiscard]] constexpr float cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }
[[nodiscard]] inline float length(Vec2 v) { return std::sqrt(dot(v, v)); }
[[nodiscard]] inline Vec2 normalised(Vec2 v)
{
    const float len = length(v);
    return len > 1e-6f ? v / len : Vec2{};
}
// Positive angles turn clockwise on screen because y points down.
[[nodiscard]] inline Vec2 rotated(Vec2 v, float radians)
{
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    return {c * v.x - s * v.y, s * v.x + c * v.y};
}

[[nodiscard]] constexpr float lerp(float a, float b, float t) { return a + (b - a) * t; }
[[nodiscard]] constexpr Vec2 lerp(Vec2 a, Vec2 b, float t) { return {lerp(a.x, b.x, t), lerp(a.y, b.y, t)}; }
[[nodiscard]] constexpr float clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }
[[nodiscard]] constexpr float radians(float degrees) { return degrees * (kPi / 180.0f); }
[[nodiscard]] constexpr float degrees(float radians) { return radians * (180.0f / kPi); }
[[nodiscard]] constexpr float smoothstep(float edge0, float edge1, float v)
{
    const float t = clamp01((v - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
}
[[nodiscard]] inline float wrapAngle(float a) { return std::remainder(a, kTau); }
// Framerate-independent exponential approach: fraction to move after `dt` at the given rate.
[[nodiscard]] inline float approachFactor(float rate, float dt) { return 1.0f - std::exp(-rate * dt); }

struct Rect {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;

    [[nodiscard]] constexpr float width() const { return right - left; }
    [[nodiscard]] constexpr float height() const { return bottom - top; }
    [[nodiscard]] constexpr Vec2 centre() const { return {(left + right) * 0.5f, (top + bottom) * 0.5f}; }
    [[nodiscard]] constexpr bool contains(Vec2 p) const { return p.x >= left && p.x < right && p.y >= top && p.y < bottom; }
    constexpr bool operator==(const Rect&) const = default;
};

// 2D affine transform mapping (x, y) to (a*x + c*y + tx, b*x + d*y + ty).
struct Affine {
    float a = 1.0f, b = 0.0f, c = 0.0f, d = 1.0f, tx = 0.0f, ty = 0.0f;

    [[nodiscard]] static constexpr Affine translation(Vec2 t) { return {1, 0, 0, 1, t.x, t.y}; }
    [[nodiscard]] static constexpr Affine scaling(float sx, float sy) { return {sx, 0, 0, sy, 0, 0}; }
    [[nodiscard]] static Affine rotation(float r)
    {
        const float cs = std::cos(r);
        const float sn = std::sin(r);
        return {cs, sn, -sn, cs, 0, 0};
    }
    // Shifts x in proportion to y.
    [[nodiscard]] static constexpr Affine skewX(float amount) { return {1, 0, amount, 1, 0, 0}; }

    [[nodiscard]] constexpr Vec2 map(Vec2 p) const { return {a * p.x + c * p.y + tx, b * p.x + d * p.y + ty}; }
    [[nodiscard]] constexpr Vec2 mapVector(Vec2 v) const { return {a * v.x + c * v.y, b * v.x + d * v.y}; }
    [[nodiscard]] constexpr float determinant() const { return a * d - b * c; }
    [[nodiscard]] float meanScale() const { return std::sqrt(std::abs(determinant())); }

    // (*this) * o applies `o` first.
    [[nodiscard]] constexpr Affine operator*(const Affine& o) const
    {
        return {a * o.a + c * o.b,       b * o.a + d * o.b,
                a * o.c + c * o.d,       b * o.c + d * o.d,
                a * o.tx + c * o.ty + tx, b * o.tx + d * o.ty + ty};
    }
    [[nodiscard]] constexpr Affine inverted() const
    {
        const float det = determinant();
        if (det > -1e-9f && det < 1e-9f) return {};
        const float inv = 1.0f / det;
        Affine r{d * inv, -b * inv, -c * inv, a * inv, 0, 0};
        r.tx = -(r.a * tx + r.c * ty);
        r.ty = -(r.b * tx + r.d * ty);
        return r;
    }
};

// Straight-alpha colour with components in 0..1.
struct Colour {
    float r = 0.0f, g = 0.0f, b = 0.0f, a = 1.0f;
    constexpr bool operator==(const Colour&) const = default;
};

[[nodiscard]] constexpr Colour lerp(Colour x, Colour y, float t)
{
    return {lerp(x.r, y.r, t), lerp(x.g, y.g, t), lerp(x.b, y.b, t), lerp(x.a, y.a, t)};
}

} // namespace deskbud
