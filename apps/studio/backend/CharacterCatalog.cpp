#include "CharacterCatalog.h"

#include "assets/CharacterLoader.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QUuid>

namespace deskbud {

using namespace Qt::StringLiterals;

CharacterCatalog::CharacterCatalog(const DataDirectory& data, QObject* parent)
    : QAbstractListModel(parent), m_data(data), m_library(data.characterSearchPath())
{
    refresh();
}

void CharacterCatalog::refresh(const QString& changedId)
{
    m_library.refresh(changedId);
    const QString own = QDir(m_data.characters()).absolutePath();
    std::vector<Item> items;
    for (const CharacterLibrary::Entry& entry : m_library.entries()) {
        Item item{entry, {}, {}, !QDir(entry.directory).absolutePath().startsWith(own + u'/')};
        if (auto loaded = m_library.load(entry.id)) item.character.character = *loaded;
        else item.problem = loaded.error().message;
        items.push_back(std::move(item));
    }

    // Keep unchanged rows alive so their previews are not restarted.
    const int before = count();
    for (int i = count() - 1; i >= 0; --i) {
        const QString& id = m_items[static_cast<std::size_t>(i)].entry.id;
        if (std::ranges::any_of(items, [&](const Item& n) { return n.entry.id == id; })) continue;
        beginRemoveRows({}, i, i);
        m_items.erase(m_items.begin() + i);
        endRemoveRows();
    }
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const auto at = static_cast<std::size_t>(i);
        if (at >= m_items.size() || m_items[at].entry.id != items[at].entry.id) {
            const auto existing = std::ranges::find_if(m_items, [&](const Item& o) { return o.entry.id == items[at].entry.id; });
            if (existing != m_items.end()) {
                const int from = static_cast<int>(existing - m_items.begin());
                beginMoveRows({}, from, from, {}, i);
                std::rotate(m_items.begin() + i, existing, existing + 1);
                endMoveRows();
            } else {
                beginInsertRows({}, i, i);
                m_items.insert(m_items.begin() + i, items[at]);
                endInsertRows();
                continue;
            }
        }
        if (!(m_items[at] == items[at])) {
            m_items[at] = items[at];
            Q_EMIT dataChanged(index(i), index(i));
        }
    }
    if (count() != before) Q_EMIT countChanged();
}

const CharacterCatalog::Item* CharacterCatalog::find(const QString& id) const
{
    const auto it = std::ranges::find_if(m_items, [&](const Item& i) { return i.entry.id == id; });
    return it == m_items.end() ? nullptr : &*it;
}

QString CharacterCatalog::directoryOf(const QString& id) const { const Item* item = find(id); return item ? item->entry.directory : QString(); }
QString CharacterCatalog::nameOf(const QString& id) const { const Item* item = find(id); return item ? item->entry.name : QString(); }
bool CharacterCatalog::isBuiltIn(const QString& id) const { const Item* item = find(id); return item && item->builtIn; }
CharacterHandle CharacterCatalog::character(const QString& id) const { const Item* item = find(id); return item ? item->character : CharacterHandle(); }

QVariantMap CharacterCatalog::entry(int row) const
{
    if (row < 0 || row >= count()) return {};
    const Item& item = m_items[static_cast<std::size_t>(row)];
    return {{u"id"_s, item.entry.id}, {u"name"_s, item.entry.name}, {u"valid"_s, item.character.isValid()}};
}

QVariantList CharacterCatalog::actions(const QString& id) const
{
    QVariantList result;
    if (const Item* item = find(id); item && item->character.isValid())
        for (const MenuAction& action : item->character.character->menuActions) result.append(QVariantMap{{u"slot"_s, action.slot}, {u"label"_s, action.label}});
    return result;
}

QString CharacterCatalog::claimIdentity(CharacterFiles& files, const QString& name) const
{
    static const QRegularExpression unsafe(u"[^a-z0-9]+"_s);
    const QString code = QUuid::createUuid().toString(QUuid::Id128).left(8);
    QString slug = name.toLower().replace(unsafe, u"-"_s).left(32);
    QJsonObject manifest = files.document(u"manifest.json"_s);
    manifest["id"_L1] = u"user."_s + code;
    manifest["name"_L1] = name;
    files.documents[u"manifest.json"_s] = manifest;
    files.label = name;
    return m_data.characters() + u'/' + (slug.isEmpty() || slug == u"-" ? u"bud"_s : slug) + u'-' + code;
}

QString CharacterCatalog::duplicate(const QString& id)
{
    const Item* source = find(id);
    if (!source) return {};
    auto files = readCharacterFiles(source->entry.directory);
    if (files) {
        const QString directory = claimIdentity(*files, tr("%1 copy").arg(source->entry.name));
        if (const auto written = writeCharacterFiles(*files, directory, m_data.staging()); !written) files = std::unexpected(written.error());
    }
    if (!files) {
        Q_EMIT problem(tr("The copy was not made"), files.error().message);
        return {};
    }
    refresh();
    return files->document(u"manifest.json"_s).value("id"_L1).toString();
}

bool CharacterCatalog::remove(const QString& id)
{
    const Item* item = find(id);
    if (!item || item->builtIn) return false;
    if (!QFile::moveToTrash(item->entry.directory)) {
        Q_EMIT problem(tr("Nothing was deleted"), tr("%1 could not be moved to the recycle bin.").arg(item->entry.name));
        return false;
    }
    refresh();
    return true;
}

QVariant CharacterCatalog::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= count()) return {};
    const Item& item = m_items[static_cast<std::size_t>(index.row())];
    switch (role) {
    case IdRole: return item.entry.id;
    case NameRole: return item.entry.name;
    case CreatorRole: return item.character.isValid() ? item.character.character->creator : QString();
    case DescriptionRole: return item.character.isValid() ? item.character.character->description : QString();
    case CharacterRole: return QVariant::fromValue(item.character);
    case BuiltInRole: return item.builtIn;
    case ProblemRole: return item.problem;
    default: return {};
    }
}

QHash<int, QByteArray> CharacterCatalog::roleNames() const
{
    return {{IdRole, "characterId"}, {NameRole, "name"}, {CreatorRole, "creator"}, {DescriptionRole, "description"},
            {CharacterRole, "character"}, {BuiltInRole, "builtIn"}, {ProblemRole, "problem"}};
}

// --- Search ---------------------------------------------------------------------------------------

CharacterFilter::CharacterFilter(QObject* parent) : QSortFilterProxyModel(parent)
{
    connect(this, &QAbstractItemModel::rowsInserted, this, &CharacterFilter::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &CharacterFilter::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &CharacterFilter::countChanged);
}

void CharacterFilter::setText(const QString& text)
{
    if (text == m_text) return;
    m_text = text;
    invalidate();
    Q_EMIT textChanged();
}

void CharacterFilter::setOwnOnly(bool ownOnly)
{
    if (ownOnly == m_ownOnly) return;
    m_ownOnly = ownOnly;
    invalidate();
    Q_EMIT textChanged();
}

bool CharacterFilter::filterAcceptsRow(int row, const QModelIndex& parent) const
{
    const QModelIndex index = sourceModel()->index(row, 0, parent);
    if (m_ownOnly && index.data(CharacterCatalog::BuiltInRole).toBool()) return false;
    const QString wanted = m_text.trimmed();
    return wanted.isEmpty() || index.data(CharacterCatalog::NameRole).toString().contains(wanted, Qt::CaseInsensitive)
           || index.data(CharacterCatalog::CreatorRole).toString().contains(wanted, Qt::CaseInsensitive);
}

} // namespace deskbud
