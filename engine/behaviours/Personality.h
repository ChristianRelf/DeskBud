#pragma once

#include <QStringView>

#include <array>
#include <optional>

namespace deskbud {

enum class Trait {
    Energy, Curiosity, Affection, Mischief, Laziness, Confidence,
    Sociability, Clinginess, Clumsiness, Playfulness, Irritability, Independence, Count
};

[[nodiscard]] std::optional<Trait> traitFromName(QStringView name);
[[nodiscard]] QStringView traitName(Trait trait);

// Trait values between 0 and 100; 50 is average and has no influence.
struct Personality {
    std::array<float, static_cast<std::size_t>(Trait::Count)> values;

    Personality() { values.fill(50.0f); }
    [[nodiscard]] float operator[](Trait t) const { return values[static_cast<std::size_t>(t)]; }
    float& operator[](Trait t) { return values[static_cast<std::size_t>(t)]; }

    // Multiplier around 1: `influence` of 1 doubles at 100 and almost disables at 0.
    [[nodiscard]] float factor(Trait t, float influence) const;
};

} // namespace deskbud
