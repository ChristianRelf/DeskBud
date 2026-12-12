#include "RuntimeController.h"
#include "RuntimeMenus.h"

#include "core/Log.h"
#include "ipc/SingleInstance.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QMessageBox>
#include <QSessionManager>
#include <QStandardPaths>

using namespace deskbud;
using namespace Qt::StringLiterals;

namespace {

// DESKBUD_DATA_DIR keeps development and test runs away from the user's own Buds.
QString dataDirectory()
{
    const QString custom = qEnvironmentVariable("DESKBUD_DATA_DIR");
    return custom.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) : QDir(custom).absolutePath();
}

QString instanceName(const QString& directory)
{
    return u"deskbud-"_s + QString::fromLatin1(QCryptographicHash::hash(directory.toUtf8(), QCryptographicHash::Sha1).toHex().left(12));
}

void runCommand(const QString& command, RuntimeController& controller)
{
    const QString name = command.section(u' ', 0, 0);
    const QString argument = command.section(u' ', 1).trimmed();
    if (name == u"quit") QCoreApplication::quit();
    else if (name == u"hide") controller.setHidden(true);
    else if (name == u"show") controller.setHidden(false);
    else if (name == u"spawn") controller.spawn(argument.isEmpty() ? u"deskbud.bub"_s : argument);
    else if (name == u"recover") controller.recover(); // Starting DeskBud again is how people look for a lost Bud.
}

// Translates "--spawn id" style arguments into the commands understood above.
QStringList commandsFrom(const QStringList& arguments)
{
    QStringList commands;
    for (qsizetype i = 1; i < arguments.size(); ++i) {
        const QString& a = arguments[i];
        if (a == u"--quit" || a == u"--hide" || a == u"--show") {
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

    const QString data = dataDirectory();
    const QStringList arguments = QApplication::arguments();
    const QStringList commands = commandsFrom(arguments);
    SingleInstance instance(instanceName(data));
    if (!instance.claim(commands.isEmpty() ? QStringList{u"recover"_s} : commands)) return 0;
    if (commands.contains(u"quit"_s)) return 0; // Nothing was running.

    installFileLogging(data + u"/logs"_s);
    qCInfo(lcRuntime).noquote() << "DeskBud" << DESKBUD_VERSION << "starting";

    auto database = Database::open(data + u"/deskbud.db"_s);
    if (!database) {
        qCCritical(lcStorage).noquote() << database.error().message;
        QMessageBox::critical(nullptr, u"DeskBud"_s, QApplication::tr("DeskBud could not open its saved data.\n\n%1").arg(database.error().message));
        return 1;
    }
    // Read before the first window exists, because the graphics device is chosen then.
    if (!(*database)->loadSettings().hardwareAcceleration) qputenv("QSG_RHI_PREFER_SOFTWARE_RENDERER", "1");

    const QString program = QApplication::applicationDirPath();
    RuntimeController controller(DesktopPlatform::create(), std::move(*database),
                                 {data + u"/characters"_s, program + u"/resources/characters"_s, program + u"/../share/deskbud/characters"_s});
    RuntimeMenus menus(controller);

    QObject::connect(&menus, &RuntimeMenus::quitRequested, &app, &QCoreApplication::quit);
    QObject::connect(&instance, &SingleInstance::commandReceived, &controller, [&](const QString& command) { runCommand(command, controller); });
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &controller, &RuntimeController::save);
    QObject::connect(&app, &QGuiApplication::commitDataRequest, &controller, [&](QSessionManager&) { controller.save(); }, Qt::DirectConnection);

    if (arguments.contains(u"--stats"_s)) controller.enableStatistics();
    controller.start();
    for (const QString& command : commands) runCommand(command, controller);
    return QApplication::exec();
}
