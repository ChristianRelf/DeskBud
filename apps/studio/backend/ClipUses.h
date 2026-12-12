#pragma once

#include "assets/CharacterFiles.h"

#include <QStringList>

// When a character plays an animation: the action slots, the Interact menu and what it does by itself.
namespace deskbud::clip_uses {

[[nodiscard]] QStringList standardSlots();               // The moments DeskBud has an animation for.
[[nodiscard]] QString slotLabel(const QString& slot);    // "fallAsleep" -> "Falling asleep".
[[nodiscard]] QStringList clipsOf(const CharacterFiles& files, const QString& slot);
[[nodiscard]] QStringList slotsOf(const CharacterFiles& files, const QString& clip); // Without slots made for the menu.

void assign(CharacterFiles& files, const QString& clip, const QString& slot, bool exclusive);
void unassign(CharacterFiles& files, const QString& clip, const QString& slot);

[[nodiscard]] bool isInMenu(const CharacterFiles& files, const QString& clip);
void setInMenu(CharacterFiles& files, const QString& clip, const QString& label, bool on);
[[nodiscard]] bool isSpontaneous(const CharacterFiles& files, const QString& clip);
void setSpontaneous(CharacterFiles& files, const QString& clip, bool on);

void rename(CharacterFiles& files, const QString& from, const QString& to);
void forget(CharacterFiles& files, const QString& clip); // Before the animation itself is removed.

} // namespace deskbud::clip_uses
