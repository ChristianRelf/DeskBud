#pragma once

#include "entities/CharacterDefinition.h"

#include <QImage>

namespace deskbud {

// Acts out a scripted scene with the real simulation and writes one looping pass as frame_0000.png onwards, 30 per second.
[[nodiscard]] bool renderFilm(const CharacterPtr& character, const QString& scene, const QString& folder);

// One still of the character for every mood it can show.
[[nodiscard]] QImage moodStrip(const CharacterDefinition& character);

} // namespace deskbud
