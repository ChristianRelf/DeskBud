#pragma once

#include <cstdint>
#include <random>

namespace deskbud {

// Seedable source of randomness, owned by each companion so behaviour is reproducible in tests.
class Random {
public:
    explicit Random(std::uint32_t seed = std::random_device{}()) : m_engine(seed) {}

    [[nodiscard]] float range(float lo, float hi)
    {
        return lo + (hi - lo) * static_cast<float>(m_engine() / 4294967296.0);
    }
    [[nodiscard]] bool chance(float probability) { return range(0.0f, 1.0f) < probability; }
    [[nodiscard]] int index(int count) { return count <= 1 ? 0 : static_cast<int>(m_engine() % static_cast<std::uint32_t>(count)); }

private:
    std::mt19937 m_engine;
};

} // namespace deskbud
