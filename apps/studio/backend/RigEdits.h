#pragma once

#include "CharacterHandle.h"
#include "assets/CharacterFiles.h"

#include <QJsonArray>
#include <QSet>

// Helpers for changing rig.json while keeping everything the editor does not understand.
namespace deskbud::rig_edits {

[[nodiscard]] QString mirrorOf(const QString& id);              // "ear_left" <-> "ear_right", or nothing.
[[nodiscard]] QString numbered(const QString& id, int number);  // "ear_left" -> "ear2_left".
[[nodiscard]] QString readable(const QString& id);              // "ear_left" -> "Ear left".

[[nodiscard]] qsizetype indexOf(const QJsonArray& components, const QString& id);
[[nodiscard]] double entry(const QJsonObject& component, const QString& key, int index, double fallback);
[[nodiscard]] QJsonArray rounded(double x, double y);

// Swaps the base of every colour in a fill and keeps its shading: "$body*#ddd7ea" becomes "#3b82f6*#ddd7ea".
[[nodiscard]] QString rebased(const QString& expression, const QString& base);
[[nodiscard]] QJsonValue rebasedFill(const QJsonValue& fill, const QString& base);
[[nodiscard]] QString baseColour(const QJsonValue& fill); // "#rrggbb", "$name" or nothing.

// Parts that animations or drivers refer to. Removing one would break the character.
[[nodiscard]] QSet<QString> referencedParts(const CharacterFiles& files);

// A character made of nothing but the given components, for drawing a template's picture.
[[nodiscard]] CharacterHandle pictureOf(const QJsonArray& components);

} // namespace deskbud::rig_edits
