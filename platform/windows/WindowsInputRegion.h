#pragma once

#include "DesktopPlatform.h"

#include <qt_windows.h>

namespace deskbud {

// A nearly invisible native window placed directly beneath the rendered companion and clipped to its
// silhouette. The rendered window itself ignores the pointer, so clicks on transparent areas reach
// other applications without any cursor polling.
class WindowsInputRegion final : public InputRegion {
public:
    WindowsInputRegion(HWND owner, PointerHandler& handler);
    ~WindowsInputRegion() override;
    WindowsInputRegion(const WindowsInputRegion&) = delete;
    WindowsInputRegion& operator=(const WindowsInputRegion&) = delete;

    void update(const QRect& window, std::span<const Polygon> shape) override;
    void setEnabled(bool enabled) override;

private:
    static LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handle(UINT message, WPARAM wParam, LPARAM lParam);
    void applyVisibility();

    HWND m_owner = nullptr;
    HWND m_window = nullptr;
    PointerHandler& m_handler;
    std::vector<POINT> m_points;
    std::vector<int> m_counts;
    std::vector<POINT> m_appliedPoints;
    QRect m_geometry;
    bool m_enabled = true;
    bool m_hasShape = false;
    bool m_pressed = false;
};

} // namespace deskbud
