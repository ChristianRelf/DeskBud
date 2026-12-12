#include "assets/CharacterLibrary.h"

#include "assets/CharacterLoader.h"
#include "assets/JsonReader.h"
#include "core/Log.h"

#include <QDir>

namespace deskbud {

using namespace Qt::StringLiterals;

CharacterLibrary::CharacterLibrary(QStringList searchDirectories) : m_directories(std::move(searchDirectories)) { rescan(); }

void CharacterLibrary::rescan()
{
    m_entries.clear();
    for (const QString& path : m_directories) {
        const QDir directory(path);
        for (const QString& name : directory.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
            const QString folder = directory.filePath(name);
            const auto manifest = JsonReader::readFile(folder + u"/manifest.json"_s);
            if (!manifest) {
                qCWarning(lcAssets).noquote() << "Skipping character:" << manifest.error().message;
                continue;
            }
            const QString id = manifest->value("id"_L1).toString();
            if (id.isEmpty() || std::ranges::find(m_entries, id, &Entry::id) != m_entries.end()) continue;
            m_entries.push_back({id, manifest->value("name"_L1).toString(), folder});
        }
    }
}

void CharacterLibrary::refresh(const QString& id)
{
    m_loaded.remove(id);
    rescan();
}

Result<CharacterPtr> CharacterLibrary::load(const QString& id)
{
    if (CharacterPtr existing = m_loaded.value(id).lock()) return existing;
    const auto entry = std::ranges::find(m_entries, id, &Entry::id);
    if (entry == m_entries.end()) return fail(u"The character '%1' is not installed."_s.arg(id));
    auto character = loadCharacter(entry->directory);
    if (character) m_loaded.insert(id, *character);
    return character;
}

} // namespace deskbud
