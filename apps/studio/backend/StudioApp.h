#pragma once

#include "CharacterEditor.h"
#include "Preferences.h"
#include "RuntimeLink.h"
#include "Workshop.h"

#include <QUrl>

namespace deskbud {

// What QML sees as the `Studio` singleton: the backend objects, and navigation requested from outside.
class StudioApp : public QObject {
    Q_OBJECT
    Q_PROPERTY(deskbud::RuntimeLink* runtime READ runtime CONSTANT)
    Q_PROPERTY(deskbud::CharacterCatalog* catalog READ catalog CONSTANT)
    Q_PROPERTY(deskbud::CharacterEditor* editor READ editor CONSTANT)
    Q_PROPERTY(deskbud::AnimationEditor* animation READ animation CONSTANT)
    Q_PROPERTY(deskbud::Workshop* workshop READ workshop CONSTANT)
    Q_PROPERTY(deskbud::Preferences* preferences READ preferences CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
public:
    explicit StudioApp(const DataDirectory& data, QObject* parent = nullptr);

    [[nodiscard]] RuntimeLink* runtime() { return &m_runtime; }
    [[nodiscard]] CharacterCatalog* catalog() { return &m_catalog; }
    [[nodiscard]] CharacterEditor* editor() { return &m_editor; }
    [[nodiscard]] AnimationEditor* animation() { return &m_animation; }
    [[nodiscard]] Workshop* workshop() { return &m_workshop; }
    [[nodiscard]] Preferences* preferences() { return &m_preferences; }
    [[nodiscard]] QString version() const;
    [[nodiscard]] QString qtVersion() const { return QString::fromLatin1(qVersion()); }

    Q_INVOKABLE void openFile(const QString& path) { m_workshop.open({QUrl::fromLocalFile(path)}); } // Asks before adding it.
    Q_INVOKABLE void reportPicture(bool saved, const QUrl& file) { Q_EMIT pictureSaved(saved, file.toLocalFile()); }

Q_SIGNALS:
    void pictureSaved(bool saved, const QString& path);
    void pageRequested(const QString& page); // From another launch, e.g. "settings", "edit:<character id>" or "import:<file>".

private:
    RuntimeLink m_runtime;
    CharacterCatalog m_catalog;
    CharacterEditor m_editor;
    AnimationEditor m_animation;
    Workshop m_workshop;
    Preferences m_preferences;
};

} // namespace deskbud
