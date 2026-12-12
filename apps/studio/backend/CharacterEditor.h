#pragma once

#include "CharacterCatalog.h"
#include "assets/CharacterFiles.h"

#include <QColor>
#include <QJsonArray>

#include <functional>

namespace deskbud {

// The character being edited. Every change goes through edit(), which validates it, records it for
// undo and refreshes the preview, so the document can never reach a state that would not load.
class CharacterEditor : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen NOTIFY documentChanged)
    Q_PROPERTY(QString characterId READ characterId NOTIFY documentChanged)
    Q_PROPERTY(bool needsName READ needsName NOTIFY documentChanged) // Saving creates a new character.
    Q_PROPERTY(bool unsaved READ isUnsaved NOTIFY changed)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY changed)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY changed)
    Q_PROPERTY(QString undoText READ undoText NOTIFY changed)
    Q_PROPERTY(QString redoText READ redoText NOTIFY changed)
    Q_PROPERTY(deskbud::CharacterHandle character READ character NOTIFY changed)

    Q_PROPERTY(QVariantMap details READ details NOTIFY changed)
    Q_PROPERTY(QVariantList palette READ palette NOTIFY paletteChanged)
    Q_PROPERTY(QVariantMap paletteColours READ paletteColours NOTIFY changed)
    Q_PROPERTY(QVariantMap traits READ traits NOTIFY changed)
    Q_PROPERTY(QVariantMap physics READ physics NOTIFY changed)
    Q_PROPERTY(QVariantMap interaction READ interaction NOTIFY changed)
    Q_PROPERTY(QVariantList actions READ actions NOTIFY documentChanged)

    Q_PROPERTY(QVariantList parts READ parts NOTIFY partsChanged)
    Q_PROPERTY(QString selected READ selected WRITE select NOTIFY selectionChanged)
    Q_PROPERTY(QString partner READ partner NOTIFY selectionChanged)
    Q_PROPERTY(bool symmetric READ isSymmetric WRITE setSymmetric NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap part READ part NOTIFY selectedPartChanged)
    Q_PROPERTY(QVariantList partTemplates READ partTemplates CONSTANT)
public:
    explicit CharacterEditor(CharacterCatalog& catalog, QObject* parent = nullptr);

    Q_INVOKABLE bool openCharacter(const QString& id);
    Q_INVOKABLE void createNew(); // Starts from Bub.
    Q_INVOKABLE void closeCharacter();
    Q_INVOKABLE bool save(const QString& name = {}); // A name is required when needsName.
    Q_INVOKABLE void undo() { travel(-1); }
    Q_INVOKABLE void redo() { travel(1); }
    Q_INVOKABLE void endGesture() { m_gesture.clear(); } // The next change becomes its own undo step.

    Q_INVOKABLE void setDetail(const QString& key, const QString& text);
    Q_INVOKABLE void setPaletteColour(const QString& name, const QColor& colour);
    Q_INVOKABLE void applyPalette(const QVariantMap& colours);
    Q_INVOKABLE void setTrait(const QString& trait, qreal value);
    Q_INVOKABLE void applyTraits(const QVariantMap& traits);
    Q_INVOKABLE void setPhysics(const QString& key, qreal value);
    Q_INVOKABLE void setInteraction(const QString& key, const QVariant& value);

    Q_INVOKABLE void setPartValue(const QString& key, qreal value);
    Q_INVOKABLE void movePart(qreal dx, qreal dy);
    Q_INVOKABLE void setPartHidden(const QString& part, bool hidden);
    Q_INVOKABLE void setPartColour(const QString& target, const QString& colour); // "fill" or "stroke"; "#rrggbb" or "$name".
    Q_INVOKABLE void addPart(const QString& templateId);
    Q_INVOKABLE void removePart();
    Q_INVOKABLE void reorderPart(int steps);

    // For the other editors that work on the same character. The character must be open for files().
    [[nodiscard]] const CharacterFiles& files() const { return m_history[static_cast<std::size_t>(m_position)].files; }
    // Changes with the same gesture name become one undo step until endGesture().
    bool edit(const QString& label, const QString& gesture, const std::function<void(CharacterFiles&)>& change);

    [[nodiscard]] bool isOpen() const { return m_position >= 0; }
    [[nodiscard]] QString characterId() const { return m_id; }
    [[nodiscard]] bool isUnsaved() const { return isOpen() && !(files() == m_saved); }
    [[nodiscard]] bool needsName() const { return m_directory.isEmpty(); }
    [[nodiscard]] bool canUndo() const { return m_position > 0; }
    [[nodiscard]] bool canRedo() const { return isOpen() && m_position + 1 < static_cast<int>(m_history.size()); }
    [[nodiscard]] QString undoText() const { return canUndo() ? m_history[static_cast<std::size_t>(m_position)].label : QString(); }
    [[nodiscard]] QString redoText() const { return canRedo() ? m_history[static_cast<std::size_t>(m_position) + 1].label : QString(); }
    [[nodiscard]] CharacterHandle character() const { return m_character; }
    [[nodiscard]] QVariantMap details() const;
    [[nodiscard]] QVariantList palette() const { return m_palette; }
    [[nodiscard]] QVariantMap paletteColours() const;
    [[nodiscard]] QVariantMap traits() const;
    [[nodiscard]] QVariantMap physics() const;
    [[nodiscard]] QVariantMap interaction() const;
    [[nodiscard]] QVariantList actions() const;
    [[nodiscard]] QVariantList parts() const { return m_parts; }
    [[nodiscard]] QString selected() const { return m_selected; }
    void select(const QString& part);
    [[nodiscard]] QString partner() const;
    [[nodiscard]] bool isSymmetric() const { return m_symmetric; }
    void setSymmetric(bool symmetric);
    [[nodiscard]] QVariantMap part() const;
    [[nodiscard]] QVariantList partTemplates() const { return m_templateList; }

Q_SIGNALS:
    void documentChanged(); // Another character, or a new identity.
    void changed();         // Any content.
    void paletteChanged();  // Colours added or removed.
    void partsChanged();
    void selectionChanged();
    void selectedPartChanged();
    void saved(const QString& id, const QString& name, bool isNew);
    void problem(const QString& title, const QString& message);

private:
    struct Step {
        CharacterFiles files;
        QString label;
        QString selection;
    };

    static constexpr std::size_t kMaxHistory = 300;

    void start(CharacterFiles files, const QString& id, const QString& directory, bool unsaved);
    bool editDocument(const QString& label, const QString& gesture, const QString& path, const std::function<void(QJsonObject&)>& change);
    void editParts(const QString& label, const QString& gesture, const std::function<void(QJsonObject& part, bool mirrored)>& change);
    void travel(int steps);
    void show(CharacterPtr character);
    void refreshLists();
    void loadTemplates();
    [[nodiscard]] QJsonObject component(const QString& id) const;

    CharacterCatalog& m_catalog;
    std::vector<Step> m_history;
    int m_position = -1;
    CharacterFiles m_saved;
    QString m_id;
    QString m_directory; // Empty until the character has a place of its own.
    CharacterHandle m_character;

    QString m_gesture;

    QVariantList m_palette;
    QVariantList m_parts;
    QString m_selected;
    bool m_symmetric = true;

    QJsonArray m_templates;
    QVariantList m_templateList;
};

} // namespace deskbud
