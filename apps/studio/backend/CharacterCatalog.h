#pragma once

#include "CharacterHandle.h"
#include "assets/CharacterLibrary.h"
#include "persistence/DataDirectory.h"

#include <QAbstractListModel>

namespace deskbud {

// Every installed character, both shipped with DeskBud and made by the user.
class CharacterCatalog : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    enum Role { IdRole = Qt::UserRole, NameRole, CreatorRole, DescriptionRole, CharacterRole, BuiltInRole, ProblemRole };

    explicit CharacterCatalog(const DataDirectory& data, QObject* parent = nullptr);

    [[nodiscard]] int count() const { return static_cast<int>(m_items.size()); }
    [[nodiscard]] QString directoryOf(const QString& id) const;
    [[nodiscard]] bool isBuiltIn(const QString& id) const;

    Q_INVOKABLE void refresh(const QString& changedId = {});
    Q_INVOKABLE [[nodiscard]] deskbud::CharacterHandle character(const QString& id) const;
    // What the Interact menu offers, as a list of { slot, label }.
    Q_INVOKABLE [[nodiscard]] QVariantList actions(const QString& id) const;
    Q_INVOKABLE QString duplicate(const QString& id); // Returns the new id, or nothing on failure.
    Q_INVOKABLE bool remove(const QString& id);       // Moves a user's character to the recycle bin.

    // Gives `files` a new identity and returns the folder it belongs in.
    [[nodiscard]] QString claimIdentity(CharacterFiles& files, const QString& name) const;
    [[nodiscard]] const DataDirectory& data() const { return m_data; }

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : count(); }
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();
    void problem(const QString& title, const QString& message);

private:
    struct Item {
        CharacterLibrary::Entry entry;
        CharacterHandle character;
        QString problem;
        bool builtIn = false;
        bool operator==(const Item& o) const { return entry.id == o.entry.id && entry.name == o.entry.name && character == o.character && problem == o.problem; }
    };
    [[nodiscard]] const Item* find(const QString& id) const;

    DataDirectory m_data;
    CharacterLibrary m_library;
    std::vector<Item> m_items;
};

} // namespace deskbud
