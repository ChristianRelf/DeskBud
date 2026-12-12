#pragma once

#include "assets/CharacterFiles.h"

namespace deskbud {

// A single file for sharing: `.deskbud` holds a character and `.budanim` a set of animations.
// Both are ZIP archives of the same JSON documents that make up the installed folder.
struct BudPackage {
    enum class Kind { Character, Animations };

    Kind kind = Kind::Character;
    CharacterFiles files;

    [[nodiscard]] QJsonObject manifest() const { return files.document(QStringLiteral("manifest.json")); }
};

// Everything in the package is validated, so whatever comes back can be installed.
[[nodiscard]] Result<BudPackage> readPackage(const QString& path);
[[nodiscard]] Result<BudPackage> parsePackage(const QByteArray& archive, const QString& label);
[[nodiscard]] Result<void> writePackage(const CharacterFiles& files, const QString& path);

} // namespace deskbud
