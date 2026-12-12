#include "IconProvider.h"
#include "StudioApp.h"
#include "core/Log.h"
#include "ipc/SingleInstance.h"

#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>

using namespace deskbud;
using namespace Qt::StringLiterals;

namespace {

// Another launch can ask for a page, for example from a Bud's "Edit character" menu, or bring a file to add.
QString pageFrom(const QStringList& arguments)
{
    if (const QFileInfo file(arguments.value(1)); arguments.size() > 1 && file.isFile()) return u"import:"_s + file.absoluteFilePath();
    const qsizetype at = arguments.indexOf(u"--page"_s);
    return at >= 0 ? arguments.value(at + 1) : QString();
}

void bringForward(QQuickWindow* window)
{
    if (window->windowStates().testFlag(Qt::WindowMinimized)) window->setWindowStates(window->windowStates() & ~Qt::WindowMinimized);
    window->show();
    window->raise();
    window->requestActivate();
}

} // namespace

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(u"DeskBud"_s); // Shares its data directory with the runtime.
    QGuiApplication::setApplicationVersion(QStringLiteral(DESKBUD_VERSION));
    QGuiApplication::setApplicationDisplayName(u"DeskBud Studio"_s);
    QGuiApplication::setDesktopFileName(u"deskbud-studio"_s);
    QGuiApplication::setWindowIcon(QIcon(u":/icons/app.svg"_s));

    const DataDirectory data = DataDirectory::locate();
    const QString page = pageFrom(QGuiApplication::arguments());
    SingleInstance instance(data.socketName(u"studio"_s));
    if (!instance.claim({u"open "_s + page})) return 0;
    installFileLogging(data.path + u"/logs/studio"_s);

    if (const int inter = QFontDatabase::addApplicationFont(u":/fonts/Inter.ttf"_s); inter >= 0) {
        QFont font(QFontDatabase::applicationFontFamilies(inter).constFirst());
        font.setPixelSize(13);
        font.setHintingPreference(QFont::PreferNoHinting);
        QGuiApplication::setFont(font);
    }
    QQuickStyle::setStyle(u"Basic"_s);

    StudioApp studio(data);
    QQmlApplicationEngine engine;
    engine.addImageProvider(u"icon"_s, new IconProvider);
    qmlRegisterSingletonInstance("DeskBud.Backend", 1, 0, "Studio", &studio);
    engine.loadFromModule("DeskBud.Studio", "Main");
    if (engine.rootObjects().isEmpty()) return 1;

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    QObject::connect(&instance, &SingleInstance::commandReceived, &studio, [&studio, window](const QString& command) {
        bringForward(window);
        if (const QString requested = command.section(u' ', 1); !requested.isEmpty()) Q_EMIT studio.pageRequested(requested);
    });
    if (!page.isEmpty()) Q_EMIT studio.pageRequested(page);
    studio.runtime()->startRuntime();
    return QGuiApplication::exec();
}
