#include "Workshop.h"

#include "assets/CharacterLoader.h"
#include "core/Log.h"

#include <QDir>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

const QString kManifest = u"manifest.json"_s;
const QString kModel = u"deskbud.bub"_s; // Wears the animations in previews.

} // namespace

// --- Animation packs --------------------------------------------------------------------------------------

AnimationPacks::AnimationPacks(const CharacterCatalog& catalog, QObject* parent) : QAbstractListModel(parent), m_catalog(catalog) { refresh(); }

AnimationPacks::Item AnimationPacks::describe(const CharacterFiles& files) const
{
    Item item;
    item.files = files;
    item.id = item.text(u"id"_s);
    const CharacterHandle model = m_catalog.character(kModel);
    auto dressed = readCharacterFiles(m_catalog.directoryOf(kModel));
    if (!model.isValid() || !dressed) return item;

    QJsonObject shown;
    for (const auto& [path, document] : files.documents) {
        if (!path.startsWith(u"animations/")) continue;
        for (auto it = document.begin(); it != document.end(); ++it) {
            QJsonObject clip = it.value().toObject();
            QJsonObject tracks = clip.value("tracks"_L1).toObject();
            for (const QString& track : tracks.keys())
                if (model.character->rig.channelIndex(track) < 0) tracks.remove(track);
            clip["tracks"_L1] = tracks;
            const QString name = u"pack:%1"_s.arg(item.clips.size()); // Cannot clash with the model's own.
            shown[name] = clip;
            item.clips.append(QVariantMap{{u"clip"_s, name}, {u"label"_s, clip_edits::readableClip(it.key())}, {u"duration"_s, clip.value("duration"_L1).toDouble(1.0)}});
        }
    }
    dressed->documents[u"animations/pack.json"_s] = shown;
    if (auto loaded = loadCharacter(*dressed)) item.character.character = *loaded;
    else qCWarning(lcAssets).noquote() << "Cannot show animations:" << loaded.error().message;
    return item;
}

void AnimationPacks::refresh()
{
    std::vector<Item> items;
    const QString own = QDir(m_catalog.data().animations()).absolutePath();
    for (const QString& root : m_catalog.data().animationSearchPath()) {
        for (const QFileInfo& folder : QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time)) {
            const auto files = readAnimationPack(folder.absoluteFilePath());
            const Result<void> checked = files ? checkAnimationPack(*files) : std::unexpected(files.error());
            if (!checked) {
                qCWarning(lcAssets).noquote() << "Skipping animations:" << checked.error().message;
                continue;
            }
            Item item = describe(*files);
            if (std::ranges::any_of(items, [&](const Item& other) { return other.id == item.id; })) continue;
            item.directory = folder.absoluteFilePath();
            item.builtIn = !item.directory.startsWith(own + u'/');
            items.push_back(std::move(item));
        }
    }
    beginResetModel();
    m_items = std::move(items);
    endResetModel();
    Q_EMIT countChanged();
}

const AnimationPacks::Item* AnimationPacks::find(const QString& id) const
{
    const auto it = std::ranges::find(m_items, id, &Item::id);
    return it == m_items.end() ? nullptr : &*it;
}

QVariant AnimationPacks::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= count()) return {};
    const Item& item = m_items[static_cast<std::size_t>(index.row())];
    switch (role) {
    case IdRole: return item.id;
    case NameRole: return item.text(u"name"_s);
    case CreatorRole: return item.text(u"creator"_s);
    case DescriptionRole: return item.text(u"description"_s);
    case BuiltInRole: return item.builtIn;
    case ClipsRole: return item.clips;
    case CharacterRole: return QVariant::fromValue(item.character);
    default: return {};
    }
}

QHash<int, QByteArray> AnimationPacks::roleNames() const
{
    return {{IdRole, "packId"}, {NameRole, "name"}, {CreatorRole, "creator"}, {DescriptionRole, "description"},
            {BuiltInRole, "builtIn"}, {ClipsRole, "clips"}, {CharacterRole, "character"}};
}

// --- Bringing files in --------------------------------------------------------------------------------------

Workshop::Workshop(CharacterCatalog& catalog, AnimationEditor& animation, QObject* parent)
    : QObject(parent), m_catalog(catalog), m_animation(animation), m_packs(catalog)
{
}

void Workshop::open(const QList<QUrl>& files)
{
    m_queue += files;
    if (m_incoming.isEmpty()) next();
}

void Workshop::next()
{
    m_incoming.clear();
    while (!m_queue.isEmpty() && m_incoming.isEmpty()) {
        const QString path = m_queue.takeFirst().toLocalFile();
        auto package = path.isEmpty() ? Result<BudPackage>(fail(tr("Only files on this computer can be added."))) : readPackage(path);
        if (!package) {
            Q_EMIT problem(tr("This file cannot be added"), package.error().message);
            continue;
        }
        m_package = std::move(*package);
        const QJsonObject manifest = m_package.manifest();
        const QString id = manifest.value("id"_L1).toString();
        m_incoming = {{u"name"_s, manifest.value("name"_L1).toString()},
                      {u"creator"_s, manifest.value("creator"_L1).toString()},
                      {u"description"_s, manifest.value("description"_L1).toString()}};
        if (m_package.kind == BudPackage::Kind::Character) {
            const auto loaded = loadCharacter(m_package.files);
            m_incoming[u"kind"_s] = u"bud"_s;
            m_incoming[u"character"_s] = QVariant::fromValue(loaded ? CharacterHandle{*loaded} : CharacterHandle());
            if (!m_catalog.isBuiltIn(id)) m_incoming[u"replaces"_s] = m_catalog.nameOf(id);
        } else {
            const AnimationPacks::Item shown = m_packs.describe(m_package.files);
            const AnimationPacks::Item* existing = m_packs.find(id);
            m_incoming[u"kind"_s] = u"animations"_s;
            m_incoming[u"character"_s] = QVariant::fromValue(shown.character);
            m_incoming[u"clips"_s] = shown.clips;
            if (existing && !existing->builtIn) m_incoming[u"replaces"_s] = existing->text(u"name"_s);
        }
    }
    Q_EMIT incomingChanged();
}

void Workshop::dismiss() { next(); }

void Workshop::install(bool replace)
{
    if (m_incoming.isEmpty()) return;
    const bool isBud = m_package.kind == BudPackage::Kind::Character;
    QString name = m_package.manifest().value("name"_L1).toString();
    const QString id = m_package.manifest().value("id"_L1).toString();
    const AnimationPacks::Item* pack = isBud ? nullptr : m_packs.find(id);
    const bool known = isBud ? !m_catalog.directoryOf(id).isEmpty() : pack != nullptr;
    const bool builtIn = isBud ? m_catalog.isBuiltIn(id) : pack && pack->builtIn;
    replace = replace && known && !builtIn;

    QString directory;
    if (!replace) { // Two of the same name could not be told apart.
        QSet<QString> names;
        for (int row = 0, count = isBud ? m_catalog.count() : m_packs.count(); row < count; ++row)
            names.insert(isBud ? m_catalog.entry(row).value(u"name"_s).toString() : m_packs.index(row).data(AnimationPacks::NameRole).toString());
        name = clip_edits::uniqueName(name, names);
    }
    if (replace) directory = isBud ? m_catalog.directoryOf(id) : pack->directory;
    else directory = claimIdentity(m_package.files, name, isBud ? m_catalog.data().characters() : m_catalog.data().animations(), !known);

    if (const auto written = writeCharacterFiles(m_package.files, directory, m_catalog.data().staging()); !written) {
        Q_EMIT problem(tr("%1 was not added").arg(name), written.error().message);
    } else if (isBud) {
        const QString installed = m_package.manifest().value("id"_L1).toString();
        m_catalog.refresh(installed);
        Q_EMIT budInstalled(installed, name, replace);
    } else {
        m_packs.refresh();
        Q_EMIT packInstalled(name);
    }
    next();
}

// --- Writing files out --------------------------------------------------------------------------------------

void Workshop::save(const Result<CharacterFiles>& files, const QUrl& file)
{
    const QString path = file.toLocalFile();
    const Result<void> written = files ? writePackage(*files, path) : std::unexpected(files.error());
    if (written) Q_EMIT fileSaved(QDir::toNativeSeparators(path));
    else Q_EMIT problem(tr("The file was not saved"), written.error().message);
}

void Workshop::saveBud(const QString& characterId, const QUrl& file) { save(readCharacterFiles(m_catalog.directoryOf(characterId)), file); }

void Workshop::savePack(const QString& packId, const QUrl& file)
{
    if (const AnimationPacks::Item* pack = m_packs.find(packId)) save(pack->files, file);
}

void Workshop::keepAnimation()
{
    CharacterFiles pack = m_animation.packed();
    const QString name = pack.label;
    const QString directory = claimIdentity(pack, name, m_catalog.data().animations(), false);
    if (const auto written = writeCharacterFiles(pack, directory, m_catalog.data().staging()); !written) {
        Q_EMIT problem(tr("%1 was not added").arg(name), written.error().message);
        return;
    }
    m_packs.refresh();
    Q_EMIT packInstalled(name);
}

int Workshop::addToOpenBud(const QString& packId)
{
    const AnimationPacks::Item* pack = m_packs.find(packId);
    return pack ? m_animation.add(pack->files) : 0;
}

bool Workshop::removePack(const QString& packId)
{
    const AnimationPacks::Item* pack = m_packs.find(packId);
    if (!pack || pack->builtIn) return false;
    if (!QFile::moveToTrash(pack->directory)) {
        Q_EMIT problem(tr("Nothing was deleted"), tr("%1 could not be moved to the recycle bin.").arg(pack->text(u"name"_s)));
        return false;
    }
    m_packs.refresh();
    return true;
}

} // namespace deskbud
