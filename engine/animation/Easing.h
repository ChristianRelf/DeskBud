#pragma once

#include <QStringView>

#include <array>
#include <cstdint>
#include <optional>

namespace deskbud {

// Maps normalised time to normalised progress between two keyframes.
// Elastic, Bounce and Spring may leave the 0..1 range but always finish exactly at 1.
struct Easing {
    enum class Type : std::uint8_t { Linear, Step, EaseIn, EaseOut, EaseInOut, CubicBezier, Elastic, Bounce, Spring };

    Type type = Type::EaseInOut;
    // CubicBezier: x1, y1, x2, y2. Spring: damping ratio, oscillations.
    std::array<float, 4> parameters{};

    [[nodiscard]] float evaluate(float t) const;

    [[nodiscard]] static std::optional<Easing> fromName(QStringView name);
    [[nodiscard]] static Easing bezier(float x1, float y1, float x2, float y2);
    [[nodiscard]] static Easing spring(float damping, float oscillations);
};

} // namespace deskbud
