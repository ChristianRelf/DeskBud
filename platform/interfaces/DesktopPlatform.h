#pragma once

#include "core/Math.h"
#include "physics/DesktopSpace.h"

#include <QObject>
#include <QRect>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>
#include <span>
#include <vector>

class QWindow;

namespace deskbud {

// Receives pointer input that lands on a companion. Positions are in device pixels on the
// virtual desktop; times are monotonic seconds.
class PointerHandler {
public:
    virtual ~PointerHandler() = default;
    virtual void pointerPressed(Vec2 position, double time) = 0;
    virtual void pointerMoved(Vec2 position, double time) = 0;
    virtual void pointerReleased(Vec2 position, double time) = 0;
    virtual void pointerCancelled() = 0;
    virtual void doubleClicked(Vec2 position) = 0;
    virtual void contextMenuRequested(Vec2 position) = 0;
};

// The character-shaped part of a companion window that reacts to the pointer. Everything outside
// it belongs to whatever application is underneath.
class InputRegion {
public:
    virtual ~InputRegion() = default;

    struct Polygon { std::span<const Vec2> points; };
    // Moves the region with the window. Polygons are relative to the window's top-left corner.
    virtual void update(const QRect& window, std::span<const Polygon> shape) = 0;
    virtual void setEnabled(bool enabled) = 0;
};

// What this desktop can do. Anything unsupported is hidden or explained rather than failing quietly.
struct PlatformCapabilities {
    bool globalCursor = false;      // Cursor position is known outside our own windows.
    bool absolutePosition = false;  // Windows can be placed anywhere on the desktop.
    bool fullscreenDetection = false;
    bool launchAtStartup = false;
    bool captureExclusion = false;  // Windows can be left out of screenshots and shared screens.
    QStringList limitations;        // Explanations to show the user.
};

// Native desktop integration. Coordinates are always device pixels.
class DesktopPlatform : public QObject {
    Q_OBJECT
public:
    // Must run before the application object is created; picks windowing backends and scaling.
    static void prepareProcess();
    [[nodiscard]] static std::unique_ptr<DesktopPlatform> create();

    [[nodiscard]] virtual PlatformCapabilities capabilities() const = 0;
    [[nodiscard]] virtual std::vector<Monitor> monitors() const = 0;
    [[nodiscard]] virtual std::optional<Vec2> cursorPosition() const = 0;

    // Turns a window into a transparent overlay that never takes focus or appears in the taskbar.
    virtual void prepareOverlay(QWindow& window, bool alwaysOnTop) = 0;
    virtual void setAlwaysOnTop(QWindow& window, bool alwaysOnTop) = 0;
    virtual void setExcludedFromCapture(QWindow& window, bool excluded) = 0;
    virtual void moveOverlay(QWindow& window, const QRect& geometry) = 0;
    [[nodiscard]] virtual std::unique_ptr<InputRegion> createInputRegion(QWindow& window, PointerHandler& handler) = 0;

    // Monitors fully covered by another application, whether or not it has the focus.
    [[nodiscard]] virtual QStringList fullscreenMonitors() const = 0;
    [[nodiscard]] virtual bool onBattery() const = 0;
    // Lets a popup opened from a background process receive focus and close when clicking elsewhere.
    virtual void activatePopup(QWindow& window) = 0;

    [[nodiscard]] virtual bool launchesAtStartup() const = 0;
    virtual bool setLaunchAtStartup(bool enabled) = 0;

    struct ProcessUsage { double cpuSeconds = 0.0; double memoryMb = 0.0; };
    [[nodiscard]] virtual ProcessUsage processUsage() const = 0;

Q_SIGNALS:
    void monitorsChanged();   // Resolution, arrangement, scaling or taskbar changed.
    void foregroundChanged(); // Another application came to the front.
};

} // namespace deskbud
