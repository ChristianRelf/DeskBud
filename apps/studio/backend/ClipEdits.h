#pragma once

#include <QJsonObject>
#include <QSet>

#include <vector>

// Changes to one animation in its JSON form, keeping every field that is not understood here.
namespace deskbud::clip_edits {

struct Key {
    double time = 0.0;
    double value = 0.0;
    QJsonValue easing; // Undefined for the usual one.
};
using Keys = std::vector<Key>;

inline constexpr double kSameTime = 1e-3; // Keys closer than this are one key.

[[nodiscard]] Keys keysOf(const QJsonValue& track);
[[nodiscard]] QJsonValue toJson(const Keys& keys);
// Puts a key in its place, over any key that is already there.
void insertKey(Keys& keys, const Key& key);

[[nodiscard]] double neutralOf(const QString& track);       // The value that leaves the part as it was drawn.
[[nodiscard]] bool flipsWhenMirrored(const QString& track); // Across and turning change direction.
[[nodiscard]] QString mirrorOfTrack(const QString& track);  // The same track if its part has no counterpart.

[[nodiscard]] QJsonObject reversed(QJsonObject clip);
[[nodiscard]] QJsonObject mirrored(QJsonObject clip);
[[nodiscard]] QJsonObject retimed(QJsonObject clip, double factor); // 2 takes twice as long.
[[nodiscard]] QJsonObject seamless(QJsonObject clip); // Ends exactly as it begins.

[[nodiscard]] QString readableClip(const QString& id);  // "lookAround" -> "Look around".
[[nodiscard]] QString readableProperty(const QString& track);
[[nodiscard]] QString uniqueName(const QString& wanted, const QSet<QString>& taken);

} // namespace deskbud::clip_edits
