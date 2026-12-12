#pragma once

#include "DesktopPlatform.h"

namespace deskbud {

// X11 and XWayland desktops are fully positioned. On a Wayland session without XWayland the
// compositor decides where windows go, which is reported through capabilities().
class LinuxPlatform final : public DesktopPlatform {
public:
    LinuxPlatform();

    [[nodiscard]] PlatformCapabilities capabilities() const override;
    [[nodiscard]] std::vector<Monitor> monitors() const override;
    [[nodiscard]] std::optional<Vec2> cursorPosition() const override;
    void prepareOverlay(QWindow& window, bool alwaysOnTop) override;
    void setExcludedFromCapture(QWindow& window, bool excluded) override;
    void setAlwaysOnTop(QWindow& window, bool alwaysOnTop) override;
    void moveOverlay(QWindow& window, const QRect& geometry) override;
    [[nodiscard]] std::unique_ptr<InputRegion> createInputRegion(QWindow& window, PointerHandler& handler) override;
    [[nodiscard]] QStringList fullscreenMonitors() const override { return {}; }
    [[nodiscard]] bool onBattery() const override;
    void activatePopup(QWindow& window) override;
    [[nodiscard]] bool launchesAtStartup() const override;
    bool setLaunchAtStartup(bool enabled) override;
    [[nodiscard]] ProcessUsage processUsage() const override;

private:
    bool m_x11 = false;
    bool m_waylandSession = false;
};

} // namespace deskbud
