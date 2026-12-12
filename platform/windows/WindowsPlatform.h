#pragma once

#include "DesktopPlatform.h"

#include <qt_windows.h>

namespace deskbud {

class WindowsPlatform final : public DesktopPlatform {
public:
    WindowsPlatform();
    ~WindowsPlatform() override;

    [[nodiscard]] PlatformCapabilities capabilities() const override;
    [[nodiscard]] std::vector<Monitor> monitors() const override;
    [[nodiscard]] std::optional<Vec2> cursorPosition() const override;
    void prepareOverlay(QWindow& window, bool alwaysOnTop) override;
    void setExcludedFromCapture(QWindow& window, bool excluded) override;
    void setAlwaysOnTop(QWindow& window, bool alwaysOnTop) override;
    void moveOverlay(QWindow& window, const QRect& geometry) override;
    [[nodiscard]] std::unique_ptr<InputRegion> createInputRegion(QWindow& window, PointerHandler& handler) override;
    [[nodiscard]] QStringList fullscreenMonitors() const override;
    [[nodiscard]] bool onBattery() const override;
    void activatePopup(QWindow& window) override;
    [[nodiscard]] bool launchesAtStartup() const override;
    bool setLaunchAtStartup(bool enabled) override;
    [[nodiscard]] ProcessUsage processUsage() const override;

private:
    static LRESULT CALLBACK listenerProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    static void CALLBACK foregroundHook(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD);

    // WinEvent callbacks carry no user data, so the single platform instance is reachable here.
    static WindowsPlatform* s_instance;

    HWND m_listener = nullptr;
    HWINEVENTHOOK m_hook = nullptr;
};

} // namespace deskbud
