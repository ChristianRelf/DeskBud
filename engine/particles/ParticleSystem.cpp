#include "particles/ParticleSystem.h"

#include <array>

namespace deskbud {

namespace {

Fill solid(Colour c) { return {Fill::Type::Solid, {{0.0f, c}}, {}, {}}; }

// Shapes are about 10 units across, centred on the origin.
Shape makeHeart()
{
    Shape s;
    s.points = {{{0, -2.4f}, {-0.6f, -2.6f}, {0.6f, -2.6f}}, {{5, -2.2f}, {0, -3}, {0, 3.2f}},
                {{0, 5}, {1.6f, -1.2f}, {-1.6f, -1.2f}},      {{-5, -2.2f}, {0, 3.2f}, {0, -3}}};
    s.fills = {solid({1.0f, 0.52f, 0.63f, 1.0f})};
    s.stroke = {0.9f, {1.0f, 0.42f, 0.55f, 1.0f}};
    return s;
}

Shape makeSnooze()
{
    Shape s;
    s.closed = false;
    s.points = {{{-3, -3.4f}, {}, {}}, {{3, -3.4f}, {}, {}}, {{-3, 3.4f}, {}, {}}, {{3, 3.4f}, {}, {}}};
    s.stroke = {1.9f, {0.58f, 0.56f, 0.82f, 1.0f}};
    return s;
}

Shape makeDust()
{
    constexpr float r = 4.0f, k = 2.2f;
    Shape s;
    s.points = {{{r, 0}, {0, -k}, {0, k}}, {{0, r}, {k, 0}, {-k, 0}}, {{-r, 0}, {0, k}, {0, -k}}, {{0, -r}, {-k, 0}, {k, 0}}};
    s.fills = {{Fill::Type::Radial, {{0.0f, {0.86f, 0.85f, 0.91f, 0.75f}}, {1.0f, {0.80f, 0.79f, 0.87f, 0.45f}}}, {}, {}}};
    return s;
}

Shape makeStar()
{
    Shape s;
    for (int i = 0; i < 10; ++i) {
        const float a = kTau * static_cast<float>(i) / 10.0f - kPi * 0.5f;
        const float r = i % 2 ? 2.3f : 5.0f;
        s.points.push_back({{std::cos(a) * r, std::sin(a) * r}, {}, {}});
    }
    s.fills = {solid({1.0f, 0.82f, 0.40f, 1.0f})};
    s.stroke = {1.2f, {1.0f, 0.82f, 0.40f, 1.0f}};
    return s;
}

const Shape& shapeFor(ParticleKind kind)
{
    static const std::array shapes{makeHeart(), makeSnooze(), makeDust(), makeStar()};
    return shapes[static_cast<std::size_t>(kind)];
}

} // namespace

void ParticleSystem::emit(ParticleKind kind, Vec2 position, float k, int count, Random& random, float scale)
{
    for (int i = 0; i < count && m_particles.size() < kCapacity; ++i) {
        Particle p{};
        p.kind = kind;
        p.position = position;
        p.phase = random.range(0.0f, kTau);
        switch (kind) {
        case ParticleKind::Heart:
            p.position.x += random.range(-22.0f, 22.0f) * k;
            p.velocity = Vec2{random.range(-8, 8), random.range(-42, -30)} * k;
            p.life = random.range(1.1f, 1.6f);
            p.size = random.range(0.8f, 1.25f) * k;
            p.rotation = random.range(-0.3f, 0.3f);
            break;
        case ParticleKind::Snooze:
            p.velocity = Vec2{random.range(7, 12), random.range(-19, -15)} * k;
            p.life = 2.4f;
            p.size = random.range(0.8f, 1.15f) * k;
            p.rotation = random.range(-0.25f, 0.1f);
            break;
        case ParticleKind::Dust: {
            const float side = i % 2 ? 1.0f : -1.0f;
            p.position.x += side * random.range(18, 36) * k;
            p.velocity = Vec2{side * random.range(30, 85), random.range(-26, -6)} * k;
            p.life = random.range(0.35f, 0.6f);
            p.size = random.range(0.7f, 1.3f) * k;
            break;
        }
        case ParticleKind::Star: {
            const float a = random.range(-kPi * 0.9f, -kPi * 0.1f);
            p.velocity = Vec2{std::cos(a), std::sin(a)} * (random.range(50, 90) * k);
            p.life = random.range(0.5f, 0.9f);
            p.size = random.range(0.6f, 1.0f) * k;
            p.spin = random.range(-5, 5);
            break;
        }
        }
        p.size *= scale;
        m_particles.push_back(p);
    }
}

void ParticleSystem::advance(float dt)
{
    for (Particle& p : m_particles) {
        p.age += dt;
        p.position += p.velocity * dt;
        p.rotation += p.spin * dt;
        if (p.kind == ParticleKind::Dust || p.kind == ParticleKind::Star) p.velocity *= std::exp(-4.0f * dt);
    }
    std::erase_if(m_particles, [](const Particle& p) { return p.age >= p.life; });
}

void ParticleSystem::render(Vec2 origin, float side, Mesh& mesh)
{
    for (const Particle& p : m_particles) {
        const float t = p.age / p.life;
        const bool floating = p.kind == ParticleKind::Heart || p.kind == ParticleKind::Snooze;
        const float sway = floating ? std::sin(p.phase + p.age * 3.2f) * 3.0f * p.size : 0.0f;
        const float pop = smoothstep(0.0f, 0.16f, t);
        const float grow = p.kind == ParticleKind::Snooze ? 0.6f + 0.6f * t : p.kind == ParticleKind::Dust ? 0.7f + 0.8f * t : 1.0f;
        const float fade = 1.0f - smoothstep(0.55f, 1.0f, t);
        const float size = p.size * pop * grow;
        const Vec2 local = p.position - origin + Vec2{sway, 0};
        const float edge = std::min({local.x, local.y, side - local.x, side - local.y}) - size * 7.0f;
        const float visible = smoothstep(0.0f, side * 0.08f, edge);
        const Affine transform = Affine::translation(local) * Affine::rotation(p.rotation) * Affine::scaling(size, size);
        m_tessellator.draw(shapeFor(p.kind), {}, transform, {{1, 1, 1, fade * visible}}, mesh);
    }
}

} // namespace deskbud
