#include "WindowsInputRegion.h"

#include "core/Clock.h"
#include "core/Log.h"

#include <windowsx.h>

namespace deskbud {

namespace {

constexpr wchar_t kClassName[] = L"DeskBudInputRegion";
constexpr int kShapeTolerance = 2; // Pixels a point may drift before the region is rebuilt.

Vec2 screenPosition(HWND window, LPARAM lParam)
{
    POINT p{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    ClientToScreen(window, &p);
    return {static_cast<float>(p.x), static_cast<float>(p.y)};
}

} // namespace

WindowsInputRegion::WindowsInputRegion(HWND owner, PointerHandler& handler) : m_owner(owner), m_handler(handler)
{
    static const ATOM windowClass = [] {
        WNDCLASSEXW c{};
        c.cbSize = sizeof(c);
        c.style = CS_DBLCLKS;
        c.lpfnWndProc = &WindowsInputRegion::windowProcedure;
        c.hInstance = GetModuleHandleW(nullptr);
        c.hCursor = LoadCursorW(nullptr, IDC_HAND);
        c.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
        c.lpszClassName = kClassName;
        return RegisterClassExW(&c);
    }();
    const DWORD topmost = static_cast<DWORD>(GetWindowLongPtrW(owner, GWL_EXSTYLE)) & WS_EX_TOPMOST;
    m_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | topmost, MAKEINTATOM(windowClass), L"", WS_POPUP, 0, 0, 1, 1,
                               nullptr, nullptr, GetModuleHandleW(nullptr), this);
    if (!m_window) {
        qCCritical(lcPlatform) << "Could not create the input region, error" << GetLastError();
        return;
    }
    // Alpha 0 would let clicks fall through; 1/255 is hidden behind the opaque character.
    SetLayeredWindowAttributes(m_window, 0, 1, LWA_ALPHA);
}

WindowsInputRegion::~WindowsInputRegion()
{
    if (!m_window) return;
    SetWindowLongPtrW(m_window, GWLP_USERDATA, 0);
    DestroyWindow(m_window);
}

void WindowsInputRegion::update(const QRect& window, std::span<const Polygon> shape)
{
    if (!m_window) return;
    m_points.clear();
    m_counts.clear();
    for (const Polygon& polygon : shape) {
        for (const Vec2 p : polygon.points) m_points.push_back({std::lround(p.x), std::lround(p.y)});
        m_counts.push_back(static_cast<int>(polygon.points.size()));
    }

    const bool sameShape = m_points.size() == m_appliedPoints.size()
                           && std::ranges::equal(m_points, m_appliedPoints, [](const POINT& a, const POINT& b) {
                                  return std::abs(a.x - b.x) <= kShapeTolerance && std::abs(a.y - b.y) <= kShapeTolerance;
                              });
    if (!sameShape) {
        m_hasShape = !m_points.empty();
        HRGN region = m_hasShape ? CreatePolyPolygonRgn(m_points.data(), m_counts.data(), static_cast<int>(m_counts.size()), WINDING) : nullptr;
        if (region && !SetWindowRgn(m_window, region, FALSE)) DeleteObject(region); // On success the system owns it.
        m_appliedPoints = m_points;
    }
    if (window != m_geometry) {
        m_geometry = window;
        SetWindowPos(m_window, m_owner, window.x(), window.y(), window.width(), window.height(), SWP_NOACTIVATE | SWP_NOREDRAW);
    }
    applyVisibility();
}

void WindowsInputRegion::setEnabled(bool enabled)
{
    m_enabled = enabled;
    applyVisibility();
}

void WindowsInputRegion::applyVisibility()
{
    if (!m_window) return;
    const bool visible = m_enabled && m_hasShape;
    if (visible == static_cast<bool>(IsWindowVisible(m_window))) return;
    ShowWindow(m_window, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
    if (visible) SetWindowPos(m_window, m_owner, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
}

LRESULT CALLBACK WindowsInputRegion::windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        static_cast<WindowsInputRegion*>(create->lpCreateParams)->m_window = window;
    }
    auto* self = reinterpret_cast<WindowsInputRegion*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return self ? self->handle(message, wParam, lParam) : DefWindowProcW(window, message, wParam, lParam);
}

LRESULT WindowsInputRegion::handle(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; // Typing elsewhere must never be interrupted.
    case WM_LBUTTONDOWN:
        m_pressed = true;
        SetCapture(m_window);
        m_handler.pointerPressed(screenPosition(m_window, lParam), monotonicSeconds());
        return 0;
    case WM_MOUSEMOVE: m_handler.pointerMoved(screenPosition(m_window, lParam), monotonicSeconds()); return 0;
    case WM_LBUTTONUP:
        if (m_pressed) {
            m_pressed = false;
            m_handler.pointerReleased(screenPosition(m_window, lParam), monotonicSeconds());
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (m_pressed) {
            m_pressed = false;
            m_handler.pointerCancelled();
        }
        return 0;
    case WM_LBUTTONDBLCLK: m_handler.doubleClicked(screenPosition(m_window, lParam)); return 0;
    case WM_RBUTTONUP: m_handler.contextMenuRequested(screenPosition(m_window, lParam)); return 0;
    default: return DefWindowProcW(m_window, message, wParam, lParam);
    }
}

} // namespace deskbud
