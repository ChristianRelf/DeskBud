#pragma once

#include "core/Error.h"
#include "entities/CharacterDefinition.h"

#include <QStringList>

namespace deskbud {

// Finds installed characters and shares each loaded definition between its companions.
class CharacterLibrary {
public:
    explicit CharacterLibrary(QStringList searchDirectories);

    struct Entry {
        QString id;
        QString name;
        QString directory;
    };

    void rescan();
    [[nodiscard]] const std::vector<Entry>& entries() const { return m_entries; }
    [[nodiscard]] Result<CharacterPtr> load(const QString& id);
    // Forgets the loaded definition, so the next load() reads the files again.
    void refresh(const QString& id);

private:
    QStringList m_directories;
    std::vector<Entry> m_entries;
    QHash<QString, std::weak_ptr<const CharacterDefinition>> m_loaded;
};

} // namespace deskbud
