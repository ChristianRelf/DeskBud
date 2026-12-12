#pragma once

#include "AnimationEditor.h"
#include "CharacterCatalog.h"
#include "assets/BudPackage.h"

#include <QUrl>

namespace deskbud {

// Sets of animations that can be given to any Bud, both shipped with DeskBud and added by the user.
class AnimationPacks : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    enum Role { IdRole = Qt::UserRole, NameRole, CreatorRole, DescriptionRole, BuiltInRole, ClipsRole, CharacterRole };

    struct Item {
        QString id;
        QString directory;
        CharacterFiles files;
        QVariantList clips; // { clip, label, duration }, with names that `character` knows.
        CharacterHandle character;
        bool builtIn = false;

        [[nodiscard]] QString text(const QString& key) const { return files.document(QStringLiteral("manifest.json")).value(key).toString(); }
    };

    AnimationPacks(const CharacterCatalog& catalog, QObject* parent = nullptr);

    void refresh();
    [[nodiscard]] const Item* find(const QString& id) const;
    [[nodiscard]] int count() const { return static_cast<int>(m_items.size()); }
    // Dresses up Bub with the animations of a pack, so that they can be shown.
    [[nodiscard]] Item describe(const CharacterFiles& files) const;

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : count(); }
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();

private:
    const CharacterCatalog& m_catalog;
    std::vector<Item> m_items;
};

// Brings Buds and animations in from files and writes them out again. Nothing is installed before
// the user has seen what a file contains.
class Workshop : public QObject {
    Q_OBJECT
    Q_PROPERTY(deskbud::AnimationPacks* packs READ packs CONSTANT)
    // The file waiting for an answer: { kind, name, creator, description, character, clips, replaces }, or nothing.
    Q_PROPERTY(QVariantMap incoming READ incoming NOTIFY incomingChanged)
public:
    Workshop(CharacterCatalog& catalog, AnimationEditor& animation, QObject* parent = nullptr);

    Q_INVOKABLE void open(const QList<QUrl>& files);
    Q_INVOKABLE void install(bool replace);
    Q_INVOKABLE void dismiss();

    Q_INVOKABLE void saveBud(const QString& characterId, const QUrl& file);
    Q_INVOKABLE void savePack(const QString& packId, const QUrl& file);
    Q_INVOKABLE void keepAnimation();                  // Adds the animation being edited as a pack.
    Q_INVOKABLE int addToOpenBud(const QString& packId); // Returns how many animations were added.
    Q_INVOKABLE bool removePack(const QString& packId);

    [[nodiscard]] AnimationPacks* packs() { return &m_packs; }
    [[nodiscard]] QVariantMap incoming() const { return m_incoming; }

Q_SIGNALS:
    void incomingChanged();
    void budInstalled(const QString& id, const QString& name, bool replaced);
    void packInstalled(const QString& name);
    void fileSaved(const QString& path);
    void problem(const QString& title, const QString& message);

private:
    void next();
    void save(const Result<CharacterFiles>& files, const QUrl& file);

    CharacterCatalog& m_catalog;
    AnimationEditor& m_animation;
    AnimationPacks m_packs;
    QList<QUrl> m_queue;
    BudPackage m_package; // Described by m_incoming.
    QVariantMap m_incoming;
};

} // namespace deskbud
