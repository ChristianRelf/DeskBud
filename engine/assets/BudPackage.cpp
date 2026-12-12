#include "assets/BudPackage.h"

#include "assets/CharacterLoader.h"
#include "assets/ZipArchive.h"

#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

// Names Windows reserves for devices would not survive being saved.
bool isAnimationFile(const QString& path)
{
    static const QRegularExpression pattern(u"^animations/(?!(con|prn|aux|nul|com\\d|lpt\\d)\\.)[a-z0-9][a-z0-9 _-]{0,63}\\.json$"_s,
                                            QRegularExpression::CaseInsensitiveOption);
    return pattern.match(path).hasMatch();
}

bool belongsInPackage(const QString& path)
{
    static const QSet<QString> known{u"manifest.json"_s, u"rig.json"_s,         u"character.json"_s,
                                     u"physics.json"_s,  u"personality.json"_s, u"behaviours/default.json"_s};
    return known.contains(path) || isAnimationFile(path);
}

} // namespace

Result<BudPackage> parsePackage(const QByteArray& archive, const QString& label)
{
    const auto entries = readArchive(archive);
    if (!entries) return std::unexpected(entries.error().within(label));

    BudPackage package;
    package.files.label = label;
    for (const auto& [path, content] : *entries) {
        if (path == u"thumbnail.png") continue; // Studio draws its own pictures.
        if (!belongsInPackage(path)) return fail(u"%1: '%2' does not belong in a DeskBud package"_s.arg(label, path));
        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(content, &error);
        if (!document.isObject()) return fail(u"%1: %2 is not valid (%3)"_s.arg(label, path, error.errorString()));
        package.files.documents.emplace(path, document.object());
    }

    package.kind = package.files.documents.contains(u"rig.json"_s) ? BudPackage::Kind::Character : BudPackage::Kind::Animations;
    const Result<void> checked = package.kind == BudPackage::Kind::Character ? loadCharacter(package.files).transform([](const CharacterPtr&) {})
                                                                            : checkAnimationPack(package.files);
    if (!checked) return std::unexpected(checked.error());
    return package;
}

Result<BudPackage> readPackage(const QString& path)
{
    const QString label = QFileInfo(path).fileName();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return fail(u"%1: %2"_s.arg(label, file.errorString()));
    if (file.size() > kMaxArchiveBytes) return fail(u"%1: the file is too large"_s.arg(label));
    return parsePackage(file.readAll(), label);
}

Result<void> writePackage(const CharacterFiles& files, const QString& path)
{
    ArchiveEntries entries;
    for (const auto& [name, document] : files.documents) entries.emplace(name, QJsonDocument(document).toJson(QJsonDocument::Compact));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(writeArchive(entries)) < 0 || !file.commit())
        return fail(u"Could not write %1: %2"_s.arg(path, file.errorString()));
    return {};
}

} // namespace deskbud
