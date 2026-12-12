#pragma once

#include "core/Error.h"

#include <QJsonObject>

#include <map>

namespace deskbud {

// The parsed JSON documents of one character or animation pack, keyed by path relative to its folder. Copies are cheap
// because the documents are implicitly shared, which makes this the unit of editing and undo.
struct CharacterFiles {
    QString label; // Names the character in error messages.
    std::map<QString, QJsonObject> documents;

    bool operator==(const CharacterFiles& o) const { return documents == o.documents; }

    [[nodiscard]] QJsonObject document(const QString& path) const
    {
        const auto it = documents.find(path);
        return it == documents.end() ? QJsonObject() : it->second;
    }
};

[[nodiscard]] Result<CharacterFiles> readCharacterFiles(const QString& directory);
[[nodiscard]] Result<CharacterFiles> readAnimationPack(const QString& directory); // Only a manifest and animations.
// Replaces the folder in one step, so an interrupted save never leaves half a character.
[[nodiscard]] Result<void> writeCharacterFiles(const CharacterFiles& files, const QString& directory, const QString& stagingDirectory);
// Names the files and returns the folder inside `parent` they belong in. They keep the id they have
// when asked to and possible, and get a new one otherwise.
[[nodiscard]] QString claimIdentity(CharacterFiles& files, const QString& name, const QString& parent, bool keepId);

} // namespace deskbud
