#include "rendering/Tessellator.h"

#include <array>

namespace deskbud {

namespace {

constexpr float kMinimumArea = 0.4f; // Square pixels; thinner fills are carried by their stroke.
constexpr int kGradientRings = 7;
constexpr int kDiscSegments = 14;

Colour modulate(Colour c, const Colour& tint) { return {c.r * tint.r, c.g * tint.g, c.b * tint.b, c.a * tint.a}; }
Colour transparent(Colour c) { c.a = 0.0f; return c; }
Vec2 perpendicular(Vec2 v) { return {v.y, -v.x}; }

void quad(Mesh& mesh, Vec2 a, const Colour& ca, Vec2 b, const Colour& cb, Vec2 c, const Colour& cc, Vec2 d, const Colour& cd)
{
    mesh.add(a, ca); mesh.add(b, cb); mesh.add(c, cc);
    mesh.add(a, ca); mesh.add(c, cc); mesh.add(d, cd);
}

void disc(Mesh& mesh, Vec2 centre, float radius, const Colour& colour)
{
    const float inner = std::max(0.0f, radius - 0.5f);
    const float outer = radius + 0.5f;
    Vec2 previous{1.0f, 0.0f};
    for (int i = 1; i <= kDiscSegments; ++i) {
        const float a = kTau * static_cast<float>(i) / kDiscSegments;
        const Vec2 next{std::cos(a), std::sin(a)};
        mesh.add(centre, colour);
        mesh.add(centre + previous * inner, colour);
        mesh.add(centre + next * inner, colour);
        quad(mesh, centre + previous * inner, colour, centre + previous * outer, transparent(colour),
             centre + next * outer, transparent(colour), centre + next * inner, colour);
        previous = next;
    }
}

bool insideTriangle(Vec2 p, Vec2 a, Vec2 b, Vec2 c)
{
    return cross(b - a, p - a) >= 0.0f && cross(c - b, p - b) >= 0.0f && cross(a - c, p - c) >= 0.0f;
}

} // namespace

void Tessellator::flatten(const Shape& shape, std::span<const float> weights, float pixelsPerUnit, std::vector<Vec2>& local)
{
    local.clear();
    const std::size_t count = shape.points.size();
    const auto morphed = [&](std::size_t i) {
        PathPoint p = shape.points[i];
        for (std::size_t m = 0; m < shape.morphs.size(); ++m) {
            const float w = weights[m];
            if (w == 0.0f) continue;
            const PathPoint& d = shape.morphs[m].deltas[i];
            p.position += d.position * w;
            p.handleIn += d.handleIn * w;
            p.handleOut += d.handleOut * w;
        }
        return p;
    };
    PathPoint from = morphed(0);
    const PathPoint first = from;
    const std::size_t segments = shape.closed ? count : count - 1;
    for (std::size_t s = 0; s < segments; ++s) {
        const PathPoint to = s + 1 < count ? morphed(s + 1) : first;
        const Vec2 c1 = from.position + from.handleOut;
        const Vec2 c2 = to.position + to.handleIn;
        const float span = length(from.handleOut) + length(c2 - c1) + length(to.handleIn);
        const int steps = std::clamp(static_cast<int>(std::sqrt(span * pixelsPerUnit) * 1.1f), 3, 24);
        for (int i = 0; i < steps; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            const float u = 1.0f - t;
            local.push_back(from.position * (u * u * u) + c1 * (3 * u * u * t) + c2 * (3 * u * t * t) + to.position * (t * t * t));
        }
        from = to;
    }
    if (!shape.closed) local.push_back(from.position);
}

bool Tessellator::computeNormals()
{
    const std::size_t n = m_device.size();
    float area = 0.0f;
    for (std::size_t i = 0; i < n; ++i) area += cross(m_device[i], m_device[(i + 1) % n]);
    area *= 0.5f;
    if (n < 3 || std::abs(area) < kMinimumArea) return false;
    const float outward = area > 0.0f ? 1.0f : -1.0f;
    m_normals.resize(n);
    for (std::size_t i = 0; i < n; ++i) {
        const Vec2 before = normalised(m_device[i] - m_device[(i + n - 1) % n]);
        const Vec2 after = normalised(m_device[(i + 1) % n] - m_device[i]);
        m_normals[i] = normalised(perpendicular(before) + perpendicular(after)) * outward;
    }
    return true;
}

void Tessellator::draw(const Shape& shape, std::span<const float> weights, const Affine& transform, const Paint& paint, Mesh& mesh)
{
    const float scale = transform.meanScale();
    m_device.clear();
    if (shape.isEmpty() || paint.tint.a <= 0.002f || scale < 1e-4f) return;
    flatten(shape, weights, scale, m_local);
    for (const Vec2 p : m_local) m_device.push_back(transform.map(p));
    if (shape.closed && !shape.fills.empty() && computeNormals())
        for (const Fill& f : shape.fills) fill(f, transform, paint.tint, mesh);
    if (shape.stroke.width > 0.0f)
        stroke(m_device, shape.closed, shape.stroke.width * scale, modulate(shape.stroke.colour, paint.tint), mesh);
}

void Tessellator::fill(const Fill& fill, const Affine& transform, const Colour& tint, Mesh& mesh)
{
    const std::size_t n = m_device.size();
    const Vec2 axis = fill.to - fill.from;
    const float axisLength = std::max(dot(axis, axis), 1e-6f);
    const auto colourAt = [&](Vec2 local, float ring) {
        const float t = fill.type == Fill::Type::Radial ? ring : fill.type == Fill::Type::Linear ? dot(local - fill.from, axis) / axisLength : 0.0f;
        return modulate(fill.at(t), tint);
    };

    Vec2 centre{};
    if (fill.type == Fill::Type::Radial) {
        centre = fill.from;
    } else {
        for (const Vec2 p : m_local) centre += p;
        centre = centre / static_cast<float>(n);
    }
    const Vec2 deviceCentre = transform.map(centre);

    float orientation = 0.0f;
    bool starShaped = true;
    for (std::size_t i = 0; i < n && starShaped; ++i) {
        const float c = cross(m_device[i] - deviceCentre, m_device[(i + 1) % n] - deviceCentre);
        if (std::abs(c) < 1e-3f) continue;
        if (orientation == 0.0f) orientation = c;
        starShaped = c * orientation > 0.0f;
    }

    if (starShaped) {
        // Gradients need a ring every few pixels, so small parts get by with far fewer.
        float radius = 0.0f;
        for (const Vec2 p : m_device) radius = std::max(radius, length(p - deviceCentre));
        const int rings = fill.type == Fill::Type::Solid ? 1 : std::clamp(static_cast<int>(radius / 5.0f), 3, kGradientRings);
        for (std::size_t i = 0; i < n; ++i) {
            const std::size_t j = (i + 1) % n;
            const Vec2 edgeI = m_device[i] - m_normals[i] * 0.5f;
            const Vec2 edgeJ = m_device[j] - m_normals[j] * 0.5f;
            Vec2 innerI = deviceCentre, innerJ = deviceCentre;
            Colour colourI = colourAt(centre, 0.0f), colourJ = colourI;
            for (int ring = 1; ring <= rings; ++ring) {
                const float t = static_cast<float>(ring) / static_cast<float>(rings);
                const Vec2 outerI = lerp(deviceCentre, edgeI, t);
                const Vec2 outerJ = lerp(deviceCentre, edgeJ, t);
                const Colour nextI = colourAt(lerp(centre, m_local[i], t), t);
                const Colour nextJ = colourAt(lerp(centre, m_local[j], t), t);
                if (ring == 1) {
                    mesh.add(deviceCentre, colourI); mesh.add(outerI, nextI); mesh.add(outerJ, nextJ);
                } else {
                    quad(mesh, innerI, colourI, outerI, nextI, outerJ, nextJ, innerJ, colourJ);
                }
                innerI = outerI; innerJ = outerJ;
                colourI = nextI; colourJ = nextJ;
            }
        }
    } else {
        // Ear clipping handles any simple polygon; shapes are small enough for the quadratic cost.
        float area = 0.0f;
        for (std::size_t i = 0; i < n; ++i) area += cross(m_device[i], m_device[(i + 1) % n]);
        m_ears.resize(n);
        for (std::size_t i = 0; i < n; ++i) m_ears[i] = static_cast<int>(area > 0.0f ? i : n - 1 - i);
        const auto at = [&](int i) { return m_device[static_cast<std::size_t>(i)]; };
        const auto emit = [&](int i) { mesh.add(at(i), colourAt(m_local[static_cast<std::size_t>(i)], 1.0f)); };
        std::size_t stalled = 0;
        for (std::size_t i = 0; m_ears.size() > 2 && stalled <= m_ears.size();) {
            const std::size_t size = m_ears.size();
            i %= size;
            const int ia = m_ears[(i + size - 1) % size], ib = m_ears[i], ic = m_ears[(i + 1) % size];
            const Vec2 a = at(ia), b = at(ib), c = at(ic);
            bool ear = cross(b - a, c - b) >= 0.0f;
            for (std::size_t k = 0; ear && k < size; ++k) {
                const int other = m_ears[k];
                if (other != ia && other != ib && other != ic && insideTriangle(at(other), a, b, c)) ear = false;
            }
            if (ear) {
                emit(ia); emit(ib); emit(ic);
                m_ears.erase(m_ears.begin() + static_cast<std::ptrdiff_t>(i));
                stalled = 0;
            } else {
                ++i;
                ++stalled;
            }
        }
    }

    // Thin concave shapes cannot be inset without folding over, so their fringe starts on the edge.
    const float inset = starShaped ? 0.5f : 0.0f;
    const float outset = starShaped ? 0.5f : 0.8f;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t j = (i + 1) % n;
        const Colour ci = colourAt(m_local[i], 1.0f), cj = colourAt(m_local[j], 1.0f);
        quad(mesh, m_device[i] - m_normals[i] * inset, ci, m_device[i] + m_normals[i] * outset, transparent(ci),
             m_device[j] + m_normals[j] * outset, transparent(cj), m_device[j] - m_normals[j] * inset, cj);
    }
}

void Tessellator::stroke(std::span<const Vec2> points, bool closed, float width, const Colour& base, Mesh& mesh) const
{
    const std::size_t n = points.size();
    if (n < 2) return;
    Colour colour = base;
    colour.a *= std::min(width, 1.0f); // Hairlines fade instead of aliasing.
    const float half = std::max(width, 1.0f) * 0.5f;
    const std::array<float, 4> offsets{-half - 0.5f, -half + 0.5f, half - 0.5f, half + 0.5f};

    const std::size_t segments = closed ? n : n - 1;
    const auto direction = [&](std::size_t s) { return normalised(points[(s + 1) % n] - points[s]); };
    // Normal at a joint, or nothing when the turn is too sharp to share vertices.
    const auto joint = [&](std::size_t before, std::size_t after, Vec2 own, Vec2& normal) {
        const Vec2 a = direction(before), b = direction(after);
        if (dot(a, b) < 0.5f) { normal = perpendicular(own); return false; }
        const Vec2 mid = normalised(perpendicular(a) + perpendicular(b));
        normal = mid / std::max(0.6f, dot(mid, perpendicular(a)));
        return true;
    };

    for (std::size_t s = 0; s < segments; ++s) {
        const Vec2 d = direction(s);
        if (d == Vec2{}) continue;
        const Vec2 p = points[s], q = points[(s + 1) % n];
        Vec2 normalP = perpendicular(d), normalQ = normalP;
        bool smoothStart = false;
        if (closed || s > 0) smoothStart = joint((s + n - 1) % n, s, d, normalP);
        if (closed || s + 1 < segments) joint(s, (s + 1) % n, d, normalQ);
        if (!smoothStart) disc(mesh, p, half, colour);
        for (int band = 0; band < 3; ++band) {
            const auto k = static_cast<std::size_t>(band);
            const Colour ca = band == 0 ? transparent(colour) : colour;
            const Colour cb = band == 2 ? transparent(colour) : colour;
            quad(mesh, p + normalP * offsets[k], ca, p + normalP * offsets[k + 1], cb,
                 q + normalQ * offsets[k + 1], cb, q + normalQ * offsets[k], ca);
        }
    }
    if (!closed) disc(mesh, points[n - 1], half, colour);
}

} // namespace deskbud
