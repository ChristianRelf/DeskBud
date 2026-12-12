#include "LinuxPlatform.h"

#include "WindowInputRegion.h"

#include <QCoreApplication>
#include <QCursor>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QScreen>
#include <QStandardPaths>
#include <QWindow>

#include <sys/resource.h>
#include <unistd.h>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

Rect toRect(const QRect& r)
{
    return {static_cast<float>(r.left()), static_cast<float>(r.top()), static_cast<float>(r.left() + r.width()), static_cast<float>(r.top() + r.height())};
}

QString autostartFile() { return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + u"/autostart/deskbud.desktop"_s; }

} // namespace

void DesktopPlatform::prepareProcess()
{
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    // Wayland does not let applications position windows. XWayland does, so prefer it when present.
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM") && qEnvironmentVariableIsSet("WAYLAND_DISPLAY") && qEnvironmentVariableIsSet("DISPLAY"))
        qputenv("QT_QPA_PLATFORM", "xcb");
}

std::unique_ptr<DesktopPlatform> DesktopPlatform::create() { return std::make_unique<LinuxPlatform>(); }

LinuxPlatform::LinuxPlatform()
    : m_x11(QGuiApplication::platformName() == u"xcb"), m_waylandSession(qEnvironmentVariableIsSet("WAYLAND_DISPLAY"))
{
    const auto watch = [this](QScreen* screen) {
        connect(screen, &QScreen::geometryChanged, this, &DesktopPlatform::monitorsChanged);
        connect(screen, &QScreen::availableGeometryChanged, this, &DesktopPlatform::monitorsChanged);
    };
    for (QScreen* screen : QGuiApplication::screens()) watch(screen);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, [this, watch](QScreen* screen) {
        watch(screen);
        Q_EMIT monitorsChanged();
    });
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &DesktopPlatform::monitorsChanged, Qt::QueuedConnection);
}

PlatformCapabilities LinuxPlatform::capabilities() const
{
    PlatformCapabilities c;
    c.absolutePosition = m_x11;
    c.globalCursor = m_x11 && !m_waylandSession;
    c.launchAtStartup = true;
    if (!m_x11) c.limitations << u"This Wayland session decides where windows appear, so Buds cannot walk or be thrown. Install XWayland to enable movement."_s;
    if (m_waylandSession) c.limitations << u"Wayland hides the cursor from background applications, so Buds only notice it when it is over them."_s;
    c.limitations << u"Hiding during fullscreen applications is not available on Linux yet."_s;
    return c;
}

std::vector<Monitor> LinuxPlatform::monitors() const
{
    std::vector<Monitor> result;
    for (const QScreen* screen : QGuiApplication::screens()) {
        result.push_back({.id = screen->name(),
                          .bounds = toRect(screen->geometry()),
                          .workArea = toRect(screen->availableGeometry()),
                          .scale = std::clamp(static_cast<float>(screen->logicalDotsPerInch()) / 96.0f, 1.0f, 4.0f),
                          .refreshRate = std::max(30.0f, static_cast<float>(screen->refreshRate())),
                          .primary = screen == QGuiApplication::primaryScreen()});
    }
    return result;
}

std::optional<Vec2> LinuxPlatform::cursorPosition() const
{
    if (!m_x11) return std::nullopt;
    const QPoint p = QCursor::pos();
    return Vec2{static_cast<float>(p.x()), static_cast<float>(p.y())};
}

void LinuxPlatform::prepareOverlay(QWindow& window, bool alwaysOnTop)
{
    Qt::WindowFlags flags = Qt::FramelessWindowHint | Qt::Tool | Qt::WindowDoesNotAcceptFocus | Qt::NoDropShadowWindowHint;
    if (alwaysOnTop) flags |= Qt::WindowStaysOnTopHint;
    // Window managers otherwise constrain a window to the work area and animate its movement.
    if (m_x11) flags |= Qt::BypassWindowManagerHint;
    window.setFlags(flags);
}

void LinuxPlatform::setExcludedFromCapture(QWindow&, bool) { } // Neither X11 nor Wayland lets a window ask for this.

void LinuxPlatform::setAlwaysOnTop(QWindow& window, bool alwaysOnTop)
{
    window.setFlag(Qt::WindowStaysOnTopHint, alwaysOnTop);
    if (alwaysOnTop) window.raise();
}

void LinuxPlatform::moveOverlay(QWindow& window, const QRect& geometry) { window.setGeometry(geometry); }

std::unique_ptr<InputRegion> LinuxPlatform::createInputRegion(QWindow& window, PointerHandler& handler)
{
    return std::make_unique<WindowInputRegion>(window, handler, m_x11);
}

bool LinuxPlatform::onBattery() const
{
    const QDir supplies(u"/sys/class/power_supply"_s);
    bool adapterFound = false;
    for (const QString& name : supplies.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QFile online(supplies.filePath(name + u"/online"_s));
        if (!online.open(QIODevice::ReadOnly)) continue;
        adapterFound = true;
        if (online.readAll().trimmed() == "1") return false;
    }
    return adapterFound;
}

void LinuxPlatform::activatePopup(QWindow& window) { window.requestActivate(); }

bool LinuxPlatform::launchesAtStartup() const { return QFile::exists(autostartFile()); }

bool LinuxPlatform::setLaunchAtStartup(bool enabled)
{
    const QString path = autostartFile();
    if (!enabled) return !QFile::exists(path) || QFile::remove(path);
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    const QString content = u"[Desktop Entry]\nType=Application\nName=DeskBud\nExec=\"%1\" --startup\nTerminal=false\n"_s.arg(QCoreApplication::applicationFilePath());
    return file.write(content.toUtf8()) > 0;
}

DesktopPlatform::ProcessUsage LinuxPlatform::processUsage() const
{
    ProcessUsage usage;
    rusage r{};
    if (getrusage(RUSAGE_SELF, &r) == 0) {
        const auto seconds = [](const timeval& t) { return static_cast<double>(t.tv_sec) + static_cast<double>(t.tv_usec) * 1e-6; };
        usage.cpuSeconds = seconds(r.ru_utime) + seconds(r.ru_stime);
    }
    QFile statm(u"/proc/self/statm"_s);
    if (statm.open(QIODevice::ReadOnly)) {
        const QList<QByteArray> fields = statm.readAll().split(' ');
        if (fields.size() > 2) usage.memoryMb = (fields[1].toDouble() - fields[2].toDouble()) * static_cast<double>(sysconf(_SC_PAGESIZE)) / (1024.0 * 1024.0);
    }
    return usage;
}

} // namespace deskbud
