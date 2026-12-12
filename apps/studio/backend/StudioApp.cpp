#include "StudioApp.h"

#include <QCoreApplication>

namespace deskbud {

using namespace Qt::StringLiterals;

StudioApp::StudioApp(const DataDirectory& data, QObject* parent)
    : QObject(parent), m_runtime(data.socketName(u"studio-link"_s)), m_catalog(data), m_editor(m_catalog), m_preferences(data.path)
{
    connect(&m_editor, &CharacterEditor::saved, this, [this](const QString& id) {
        m_catalog.refresh(id);
        m_runtime.command(u"reloadCharacter"_s, {{u"character"_s, id}}); // Buds on the desktop change at once.
    });
}

QString StudioApp::version() const { return QCoreApplication::applicationVersion(); }

} // namespace deskbud
