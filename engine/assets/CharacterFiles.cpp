#include "assets/CharacterFiles.h"

#include "assets/JsonReader.h"

#include <QDir>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUuid>

namespace deskbud {

using namespace Qt::StringLiterals;

Result<CharacterFiles> readCharacterFiles(const QString& directory)
{
    const QDir root(directory);
    CharacterFiles files{root.dirName(), {}};
    QStringList paths{u"manifest.json"_s, u"rig.json"_s, u"character.json"_s};
    for (const QString& optional : {u"physics.json"_s, u"personality.json"_s, u"behaviours/default.json"_s})
        if (root.exists(optional)) paths << optional;
    for (const QString& name : QDir(root.filePath(u"animations"_s)).entryList({u"*.json"_s}, QDir::Files, QDir::Name)) paths << u"animations/"_s + name;

    for (const QString& path : paths) {
        auto document = JsonReader::readFile(root.filePath(path));
        if (!document) return std::unexpected(document.error());
        files.documents.emplace(path, std::move(*document));
    }
    return files;
}

Result<void> writeCharacterFiles(const CharacterFiles& files, const QString& directory, const QString& stagingDirectory)
{
    const QString unique = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString staging = QDir(stagingDirectory).filePath(unique);
    const QString previous = staging + u"-old"_s;
    const auto abandon = [&](const QString& problem) {
        QDir(staging).removeRecursively();
        return fail(problem);
    };

    for (const auto& [path, document] : files.documents) {
        const QString target = QDir(staging).filePath(path);
        if (!QDir().mkpath(QFileInfo(target).absolutePath())) return abandon(u"Could not create %1"_s.arg(QFileInfo(target).absolutePath()));
        QSaveFile file(target);
        if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(document).toJson()) < 0 || !file.commit())
            return abandon(u"Could not write %1: %2"_s.arg(target, file.errorString()));
    }

    QDir().mkpath(QFileInfo(directory).absolutePath());
    const bool replacing = QFileInfo::exists(directory);
    if (replacing && !QDir().rename(directory, previous)) return abandon(u"%1 is in use by another program"_s.arg(directory));
    if (!QDir().rename(staging, directory)) {
        if (replacing) QDir().rename(previous, directory);
        return abandon(u"Could not save to %1"_s.arg(directory));
    }
    if (replacing) QDir(previous).removeRecursively();
    return {};
}

} // namespace deskbud
