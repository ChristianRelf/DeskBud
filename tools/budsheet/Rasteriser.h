#pragma once

#include "core/Math.h"
#include "rendering/Mesh.h"

#include <QImage>

namespace deskbud {

// Minimal software rasteriser for the engine's triangle meshes.
inline void rasterise(const Mesh& mesh, QImage& image, QPoint offset)
{
    const auto edge = [](Vec2 a, Vec2 b, Vec2 p) { return cross(b - a, p - a); };
    const auto ownsEdge = [](Vec2 a, Vec2 b) { return (a.y == b.y && b.x > a.x) || b.y < a.y; }; // Top-left rule
    for (std::size_t i = 0; i + 2 < mesh.vertices.size(); i += 3) {
        const Vertex* v[3] = {&mesh.vertices[i], &mesh.vertices[i + 1], &mesh.vertices[i + 2]};
        Vec2 p[3];
        for (int k = 0; k < 3; ++k) p[k] = {v[k]->x + static_cast<float>(offset.x()), v[k]->y + static_cast<float>(offset.y())};
        float area = edge(p[0], p[1], p[2]);
        if (std::abs(area) < 1e-6f) continue;
        if (area < 0.0f) { std::swap(p[1], p[2]); std::swap(v[1], v[2]); area = -area; }
        const int x0 = std::max(0, static_cast<int>(std::floor(std::min({p[0].x, p[1].x, p[2].x}))));
        const int x1 = std::min(image.width() - 1, static_cast<int>(std::ceil(std::max({p[0].x, p[1].x, p[2].x}))));
        const int y0 = std::max(0, static_cast<int>(std::floor(std::min({p[0].y, p[1].y, p[2].y}))));
        const int y1 = std::min(image.height() - 1, static_cast<int>(std::ceil(std::max({p[0].y, p[1].y, p[2].y}))));
        for (int y = y0; y <= y1; ++y) {
            auto* line = reinterpret_cast<QRgb*>(image.scanLine(y));
            for (int x = x0; x <= x1; ++x) {
                const Vec2 c{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f};
                const float w0 = edge(p[1], p[2], c), w1 = edge(p[2], p[0], c), w2 = edge(p[0], p[1], c);
                if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                if ((w0 == 0 && !ownsEdge(p[1], p[2])) || (w1 == 0 && !ownsEdge(p[2], p[0])) || (w2 == 0 && !ownsEdge(p[0], p[1]))) continue;
                const auto mix = [&](auto channel) { return (w0 * channel(*v[0]) + w1 * channel(*v[1]) + w2 * channel(*v[2])) / area; };
                const float a = mix([](const Vertex& q) { return static_cast<float>(q.a); });
                const float keep = 1.0f - a / 255.0f;
                const auto blend = [&](int under, auto channel) { return std::min(255, static_cast<int>(static_cast<float>(under) * keep + mix(channel) + 0.5f)); };
                const QRgb d = line[x];
                line[x] = qRgb(blend(qRed(d), [](const Vertex& q) { return static_cast<float>(q.r); }),
                               blend(qGreen(d), [](const Vertex& q) { return static_cast<float>(q.g); }),
                               blend(qBlue(d), [](const Vertex& q) { return static_cast<float>(q.b); }));
            }
        }
    }
}

} // namespace deskbud
