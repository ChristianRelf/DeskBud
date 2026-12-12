#include "RuntimeController.h"
#include "RuntimeMenus.h"
#include "StudioService.h"

#include "core/Log.h"
#include "ipc/SingleInstance.h"
#include "persistence/DataDirectory.h"

#include <QApplication>
#include <QMessageBox>
#include <QSessionManager>

using namespace deskbud;
using namespace Qt::StringLiterals;

namespace {

void runCommand(const QString& command, RuntimeController& controller)
{
    const QString name = command.section(u' ', 0, 0);
    const QString argument = command.section(u' ', 1).trimmed();
    if (name == u"quit") QCoreApplication::quit();
    else if (name == u"hide") controller.setHidden(true);
    else if (name == u"show") controller.setHidden(false);
    else if (name == u"spawn") controller.spawn(argument.isEmpty() ? u"deskbud.bub"_s : argument);
    else if (name == u"recover") controller.recover(); // Starting DeskBud again is how people look for a lost Bud.
    // "startup" asks for nothing: launching at login or from Studio must not disturb a running instance.
}

// Translates "--spawn id" style arguments into the commands understood above.
QStringList commandsFrom(const QStringList& arguments)
{
    QStringList commands;
    for (qsizetype i = 1; i < arguments.size(); ++i) {
        const QString& a = arguments[i];
        if (a == u"--quit" || a == u"--hide" || a == u"--show" || a == u"--startup") {
            commands << a.mid(2);
        } else if (a == u"--spawn") {
            const bool named = i + 1 < arguments.size() && !arguments[i + 1].startsWith(u'-');
            commands << u"spawn "_s + (named ? arguments[++i] : QString());
        }
    }
    return commands;
}

} // namespace

int main(int argc, char** argv)
{
    DesktopPlatform::prepareProcess();
    QQuickWindow::setDefaultAlphaBuffer(true);
    QApplication app(argc, argv);
    QApplication::setApplicationName(u"DeskBud"_s);
    QApplication::setApplicationVersion(QStringLiteral(DESKBUD_VERSION));
    QApplication::setWindowIcon(QIcon(u":/icons/app.svg"_s));
    QApplication::setQuitOnLastWindowClosed(false);

    const DataDirectory data = DataDirectory::locate();
    const QStringList arguments = QApplication::arguments();
    const QStringList commands = commandsFrom(arguments);
    SingleInstance instance(data.socketName(u"runtime"_s));
    if (!instance.claim(commands.isEmpty() ? QStringList{u"recover"_s} : commands)) return 0;
    if (commands.contains(u"quit"_s)) return 0; // Nothing was running.

    installFileLogging(data.path + u"/logs"_s);
    qCInfo(lcRuntime).noquote() << "DeskBud" << DESKBUD_VERSION << "starting";

    auto database = Database::open(data.path + u"/deskbud.db"_s);
    if (!database) {
        qCCritical(lcStorage).noquote() << database.error().message;
        QMessageBox::critical(nullptr, u"DeskBud"_s, QApplication::tr("DeskBud could not open its saved data.\n\n%1").arg(database.error().message));
        return 1;
    }
    // Read before the first window exists, because the graphics device is chosen then.
    if (!(*database)->loadSettings().hardwareAcceleration) qputenv("QSG_RHI_PREFER_SOFTWARE_RENDERER", "1");

    RuntimeController controller(DesktopPlatform::create(), std::move(*database), data.characterSearchPath());
    StudioService studio(controller, data.socketName(u"studio-link"_s));
    RuntimeMenus menus(controller, studio);

    QObject::connect(&menus, &RuntimeMenus::quitRequested, &app, &QCoreApplication::quit);
    QObject::connect(&instance, &SingleInstance::commandReceived, &controller, [&](const QString& command) { runCommand(command, controller); });
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &controller, [&] {
        controller.save();
        studio.announceExit();
    });
    QObject::connect(&app, &QGuiApplication::commitDataRequest, &controller, [&](QSessionManager&) { controller.save(); }, Qt::DirectConnection);

    if (arguments.contains(u"--stats"_s)) controller.enableStatistics();
    controller.start();
    for (const QString& command : commands) runCommand(command, controller);
    return QApplication::exec();
}
