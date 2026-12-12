#include "WindowsPlatform.h"

#include "WindowsInputRegion.h"
#include "core/Log.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QWindow>

#include <array>

#include <dwmapi.h>
#include <psapi.h>
#include <shellscalingapi.h>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

constexpr wchar_t kListenerClass[] = L"DeskBudDesktopListener";

HWND handleOf(QWindow& window) { return reinterpret_cast<HWND>(window.winId()); }

Rect toRect(const RECT& r)
{
    return {static_cast<float>(r.left), static_cast<float>(r.top), static_cast<float>(r.right), static_cast<float>(r.bottom)};
}

// The hardware path survives rearranging monitors, unlike \\.\DISPLAY1.
QString monitorId(const wchar_t* device)
{
    DISPLAY_DEVICEW info{};
    info.cb = sizeof(info);
    if (EnumDisplayDevicesW(device, 0, &info, EDD_GET_DEVICE_INTERFACE_NAME) && info.DeviceID[0]) return QString::fromWCharArray(info.DeviceID);
    return QString::fromWCharArray(device);
}

BOOL CALLBACK collectMonitor(HMONITOR monitor, HDC, LPRECT, LPARAM data)
{
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, &info)) return TRUE;
    UINT dpiX = USER_DEFAULT_SCREEN_DPI, dpiY = USER_DEFAULT_SCREEN_DPI;
    GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &dpiX, &dpiY);
    DEVMODEW mode{};
    mode.dmSize = sizeof(mode);
    const bool known = EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) && mode.dmDisplayFrequency > 1;
    reinterpret_cast<std::vector<Monitor>*>(data)->push_back({.id = monitorId(info.szDevice),
                                                              .bounds = toRect(info.rcMonitor),
                                                              .workArea = toRect(info.rcWork),
                                                              .scale = static_cast<float>(dpiX) / USER_DEFAULT_SCREEN_DPI,
                                                              .refreshRate = known ? static_cast<float>(mode.dmDisplayFrequency) : 60.0f,
                                                              .primary = (info.dwFlags & MONITORINFOF_PRIMARY) != 0});
    return TRUE;
}

bool isShellWindow(HWND window)
{
    std::array<wchar_t, 64> name{};
    GetClassNameW(window, name.data(), static_cast<int>(name.size()));
    const QStringView text(name.data());
    return text == u"Progman" || text == u"WorkerW" || text == u"Shell_TrayWnd" || text == u"XamlExplorerHostIslandWindow";
}

bool covers(const RECT& a, const RECT& b) { return a.left <= b.left && a.top <= b.top && a.right >= b.right && a.bottom >= b.bottom; }

// Excludes our own windows, the desktop, hidden windows and the click-through overlays some drivers stretch over the screen.
bool isApplicationWindow(HWND window)
{
    if (!IsWindowVisible(window) || IsIconic(window) || isShellWindow(window)) return false;
    if (GetWindowLongPtrW(window, GWL_EXSTYLE) & (WS_EX_TRANSPARENT | WS_EX_NOACTIVATE)) return false;
    DWORD process = 0;
    GetWindowThreadProcessId(window, &process);
    if (process == GetCurrentProcessId()) return false;
    DWORD cloaked = 0; // Suspended store apps and windows on other virtual desktops.
    return FAILED(DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) || !cloaked;
}

QSettings startupKey() { return QSettings(u"HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"_s, QSettings::NativeFormat); }
QString startupCommand() { return u'"' + QDir::toNativeSeparators(QCoreApplication::applicationFilePath()) + u"\" --startup"_s; }

} // namespace

WindowsPlatform* WindowsPlatform::s_instance = nullptr;

void DesktopPlatform::prepareProcess()
{
    // Physics and window placement work in device pixels across monitors with different scaling, so
    // Qt must not translate coordinates. Companions and menus apply each monitor's scale themselves.
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    // Direct3D 11 uses a quarter of the memory of Direct3D 12 for surfaces this small.
    if (!qEnvironmentVariableIsSet("QSG_RHI_BACKEND")) qputenv("QSG_RHI_BACKEND", "d3d11");
}

std::unique_ptr<DesktopPlatform> DesktopPlatform::create() { return std::make_unique<WindowsPlatform>(); }

WindowsPlatform::WindowsPlatform()
{
    s_instance = this;
    WNDCLASSEXW c{};
    c.cbSize = sizeof(c);
    c.lpfnWndProc = &WindowsPlatform::listenerProcedure;
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpszClassName = kListenerClass;
    RegisterClassExW(&c);
    // Broadcasts only reach top-level windows, so this cannot be a message-only window.
    m_listener = CreateWindowExW(WS_EX_TOOLWINDOW, kListenerClass, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, c.hInstance, nullptr);
    m_hook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, &WindowsPlatform::foregroundHook, 0, 0,
                             WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    if (!m_listener || !m_hook) qCWarning(lcPlatform) << "Some desktop change notifications are unavailable";
}

WindowsPlatform::~WindowsPlatform()
{
    if (m_hook) UnhookWinEvent(m_hook);
    s_instance = nullptr;
    if (m_listener) DestroyWindow(m_listener);
    UnregisterClassW(kListenerClass, GetModuleHandleW(nullptr));
}

LRESULT CALLBACK WindowsPlatform::listenerProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    const bool layout = message == WM_DISPLAYCHANGE || message == WM_DPICHANGED || (message == WM_SETTINGCHANGE && wParam == SPI_SETWORKAREA);
    if (layout && s_instance) QMetaObject::invokeMethod(s_instance, [p = s_instance] { Q_EMIT p->monitorsChanged(); }, Qt::QueuedConnection);
    return DefWindowProcW(window, message, wParam, lParam);
}

void CALLBACK WindowsPlatform::foregroundHook(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD)
{
    if (s_instance) Q_EMIT s_instance->foregroundChanged();
}

PlatformCapabilities WindowsPlatform::capabilities() const
{
    return {.globalCursor = true, .absolutePosition = true, .fullscreenDetection = true, .launchAtStartup = true, .captureExclusion = true, .limitations = {}};
}

std::vector<Monitor> WindowsPlatform::monitors() const
{
    std::vector<Monitor> result;
    EnumDisplayMonitors(nullptr, nullptr, &collectMonitor, reinterpret_cast<LPARAM>(&result));
    return result;
}

std::optional<Vec2> WindowsPlatform::cursorPosition() const
{
    POINT p;
    if (!GetCursorPos(&p)) return std::nullopt; // Happens on the lock screen.
    return Vec2{static_cast<float>(p.x), static_cast<float>(p.y)};
}

void WindowsPlatform::prepareOverlay(QWindow& window, bool alwaysOnTop)
{
    window.setFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowDoesNotAcceptFocus | Qt::WindowTransparentForInput | Qt::NoDropShadowWindowHint
                    | (alwaysOnTop ? Qt::WindowStaysOnTopHint : Qt::WindowType{}));
    const HWND handle = handleOf(window);
    const BOOL on = TRUE;
    DwmSetWindowAttribute(handle, DWMWA_TRANSITIONS_FORCEDISABLED, &on, sizeof(on));
    DwmSetWindowAttribute(handle, DWMWA_EXCLUDED_FROM_PEEK, &on, sizeof(on));
}

void WindowsPlatform::setExcludedFromCapture(QWindow& window, bool excluded)
{
    SetWindowDisplayAffinity(handleOf(window), excluded ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE);
}

void WindowsPlatform::setAlwaysOnTop(QWindow& window, bool alwaysOnTop)
{
    SetWindowPos(handleOf(window), alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void WindowsPlatform::moveOverlay(QWindow& window, const QRect& g)
{
    SetWindowPos(handleOf(window), nullptr, g.x(), g.y(), g.width(), g.height(), SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER);
}

std::unique_ptr<InputRegion> WindowsPlatform::createInputRegion(QWindow& window, PointerHandler& handler)
{
    return std::make_unique<WindowsInputRegion>(handleOf(window), handler);
}

QStringList WindowsPlatform::fullscreenMonitors() const
{
    QStringList covered;
    std::vector<HMONITOR> decided; // The frontmost window filling a monitor settles the question for it.
    for (HWND window = GetTopWindow(nullptr); window; window = GetWindow(window, GW_HWNDNEXT)) {
        if (!isApplicationWindow(window)) continue;
        const HMONITOR monitor = MonitorFromWindow(window, MONITOR_DEFAULTTONULL);
        if (!monitor || std::ranges::find(decided, monitor) != decided.end()) continue;
        MONITORINFOEXW info{};
        info.cbSize = sizeof(info);
        RECT r;
        if (!GetWindowRect(window, &r) || !GetMonitorInfoW(monitor, &info)) continue;
        // A maximised window covers the monitor too when the taskbar hides itself.
        const bool maximised = IsZoomed(window) && (GetWindowLongPtrW(window, GWL_STYLE) & WS_CAPTION) == WS_CAPTION;
        const bool fills = covers(r, info.rcMonitor) && !maximised;
        if (!fills && !maximised) continue;
        decided.push_back(monitor);
        if (fills) covered << monitorId(info.szDevice);
    }
    return covered;
}

bool WindowsPlatform::onBattery() const
{
    SYSTEM_POWER_STATUS status;
    return GetSystemPowerStatus(&status) && status.ACLineStatus == 0;
}

void WindowsPlatform::activatePopup(QWindow& window) { SetForegroundWindow(handleOf(window)); }

bool WindowsPlatform::launchesAtStartup() const { QSettings key = startupKey(); return key.value(u"DeskBud"_s).toString() == startupCommand(); }

bool WindowsPlatform::setLaunchAtStartup(bool enabled)
{
    QSettings key = startupKey();
    if (enabled) key.setValue(u"DeskBud"_s, startupCommand());
    else key.remove(u"DeskBud"_s);
    key.sync();
    return key.status() == QSettings::NoError;
}

DesktopPlatform::ProcessUsage WindowsPlatform::processUsage() const
{
    ProcessUsage usage;
    FILETIME created, exited, kernel, user;
    const auto seconds = [](FILETIME t) { return static_cast<double>((static_cast<quint64>(t.dwHighDateTime) << 32) | t.dwLowDateTime) * 1e-7; };
    if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) usage.cpuSeconds = seconds(kernel) + seconds(user);
    PROCESS_MEMORY_COUNTERS_EX memory{};
    memory.cb = sizeof(memory);
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory)))
        usage.memoryMb = static_cast<double>(memory.PrivateUsage) / (1024.0 * 1024.0);
    return usage;
}

} // namespace deskbud
