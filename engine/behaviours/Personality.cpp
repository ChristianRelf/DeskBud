#include "behaviours/Personality.h"

#include <algorithm>

namespace deskbud {

namespace {
constexpr std::array<const char16_t*, static_cast<std::size_t>(Trait::Count)> kNames{
    u"energy", u"curiosity", u"affection", u"mischief", u"laziness", u"confidence",
    u"sociability", u"clinginess", u"clumsiness", u"playfulness", u"irritability", u"independence"};
}

std::optional<Trait> traitFromName(QStringView name)
{
    for (std::size_t i = 0; i < kNames.size(); ++i)
        if (name == kNames[i]) return static_cast<Trait>(i);
    return std::nullopt;
}

QStringView traitName(Trait trait) { return kNames[static_cast<std::size_t>(trait)]; }

float Personality::factor(Trait t, float influence) const
{
    return std::max(0.05f, 1.0f + influence * ((*this)[t] - 50.0f) / 50.0f);
}

} // namespace deskbud
