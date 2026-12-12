#pragma once

#include "core/Random.h"
#include "rendering/Tessellator.h"

#include <vector>

namespace deskbud {

enum class ParticleKind { Heart, Snooze, Dust, Star };

// A handful of short-lived vector particles. Capacity is fixed, so effects can never pile up.
class ParticleSystem {
public:
    static constexpr std::size_t kCapacity = 32;

    ParticleSystem() { m_particles.reserve(kCapacity); }

    // `position` is in device pixels; sizes and speeds scale with `pixelsPerUnit`.
    void emit(ParticleKind kind, Vec2 position, float pixelsPerUnit, int count, Random& random, float scale = 1.0f);
    void advance(float dt);
    // Particles fade out towards the edges of a window of the given side, so none is ever cut off.
    void render(Vec2 origin, float side, Mesh& mesh);
    void clear() { m_particles.clear(); }
    [[nodiscard]] bool isEmpty() const { return m_particles.empty(); }

private:
    struct Particle {
        ParticleKind kind;
        Vec2 position;
        Vec2 velocity;
        float age = 0.0f;
        float life = 1.0f;
        float size = 1.0f;
        float rotation = 0.0f;
        float spin = 0.0f;
        float phase = 0.0f;
    };
    std::vector<Particle> m_particles;
    Tessellator m_tessellator;
};

} // namespace deskbud
