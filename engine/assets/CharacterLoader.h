#pragma once

#include "assets/CharacterFiles.h"
#include "core/Error.h"
#include "entities/CharacterDefinition.h"

namespace deskbud {

inline constexpr int kCharacterFormatVersion = 1;

// Reads and validates a character folder. See CHARACTER_FORMAT.md for the layout.
[[nodiscard]] Result<CharacterPtr> loadCharacter(const QString& directory);
[[nodiscard]] Result<CharacterPtr> loadCharacter(const CharacterFiles& files);
// Checks animations that are not tied to a character. Parts they name may be missing from some Buds.
[[nodiscard]] Result<void> checkAnimationPack(const CharacterFiles& files);

} // namespace deskbud
