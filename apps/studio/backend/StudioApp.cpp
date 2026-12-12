#include "StudioApp.h"

#include <QCoreApplication>

namespace deskbud {

using namespace Qt::StringLiterals;

StudioApp::StudioApp(const DataDirectory& data, QObject* parent)
    : QObject(parent), m_runtime(data.socketName(u"studio-link"_s)), m_catalog(data), m_editor(m_catalog), m_animation(m_editor), m_workshop(m_catalog, m_animation),
      m_preferences(data.path)
{
    connect(&m_editor, &CharacterEditor::saved, this, [this](const QString& id) {
        m_catalog.refresh(id);
        m_runtime.command(u"reloadCharacter"_s, {{u"character"_s, id}}); // Buds on the desktop change at once.
    });
    connect(&m_workshop, &Workshop::budInstalled, this, [this](const QString& id, const QString&, bool replaced) {
        if (!replaced) return;
        m_runtime.command(u"reloadCharacter"_s, {{u"character"_s, id}});
        if (m_editor.characterId() == id && !m_editor.isUnsaved()) m_editor.openCharacter(id);
    });
}

QString StudioApp::version() const { return QCoreApplication::applicationVersion(); }

} // namespace deskbud
