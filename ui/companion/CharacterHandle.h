#pragma once

#include "entities/CharacterDefinition.h"

#include <QMetaType>

namespace deskbud {

// Lets QML pass a loaded character between models, the editor and previews.
struct CharacterHandle {
    Q_GADGET
    Q_PROPERTY(bool valid READ isValid)
    Q_PROPERTY(QString id READ id)
public:
    CharacterPtr character;

    [[nodiscard]] bool isValid() const { return character != nullptr; }
    [[nodiscard]] QString id() const { return character ? character->id : QString(); }
    bool operator==(const CharacterHandle&) const = default;
};

} // namespace deskbud
