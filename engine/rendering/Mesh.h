#pragma once

#include "core/Math.h"

#include <cstdint>
#include <vector>

namespace deskbud {

// Matches the scene graph's coloured 2D vertex layout. Colours are premultiplied.
struct Vertex {
    float x, y;
    std::uint8_t r, g, b, a;
};

// Triangle list in device pixels, rebuilt each frame into storage that is kept between frames.
struct Mesh {
    std::vector<Vertex> vertices;

    void clear() { vertices.clear(); }
    void add(Vec2 p, const Colour& c)
    {
        const float a = clamp01(c.a);
        const auto channel = [a](float v) { return static_cast<std::uint8_t>(clamp01(v) * a * 255.0f + 0.5f); };
        vertices.push_back({p.x, p.y, channel(c.r), channel(c.g), channel(c.b), static_cast<std::uint8_t>(a * 255.0f + 0.5f)});
    }
};

} // namespace deskbud
