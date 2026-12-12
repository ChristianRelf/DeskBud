#pragma once

#include "assets/CharacterFiles.h"
#include "core/Error.h"
#include "entities/CharacterDefinition.h"

namespace deskbud {

inline constexpr int kCharacterFormatVersion = 1;

// Reads and validates a character folder. See CHARACTER_FORMAT.md for the layout.
[[nodiscard]] Result<CharacterPtr> loadCharacter(const QString& directory);
[[nodiscard]] Result<CharacterPtr> loadCharacter(const CharacterFiles& files);

} // namespace deskbud
