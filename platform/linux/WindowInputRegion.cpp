#include "WindowInputRegion.h"

#include "core/Clock.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QPolygon>
#include <QWindow>

#include <xcb/shape.h>

namespace deskbud {

WindowInputRegion::WindowInputRegion(QWindow& window, PointerHandler& handler, bool x11) : m_window(window), m_handler(handler), m_x11(x11)
{
    m_window.installEventFilter(this);
}

void WindowInputRegion::update(const QRect&, std::span<const Polygon> shape)
{
    QRegion region;
    for (const Polygon& polygon : shape) {
        QPolygon points;
        for (const Vec2 p : polygon.points) points.append({static_cast<int>(std::lround(p.x)), static_cast<int>(std::lround(p.y))});
        region += QRegion(points, Qt::WindingFill);
    }
    m_region = region;
    apply();
}

void WindowInputRegion::setEnabled(bool enabled)
{
    m_enabled = enabled;
    apply();
}

void WindowInputRegion::apply()
{
    // A window without input is expressed as one empty rectangle; no rectangles means "everything".
    const QRegion wanted = m_enabled && !m_region.isEmpty() ? m_region : QRegion(0, 0, 1, 1);
    if (wanted == m_applied) return;
    m_applied = wanted;
    if (!m_x11) {
        m_window.setMask(wanted);
        return;
    }
    const auto* x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11) return;
    std::vector<xcb_rectangle_t> rectangles;
    for (const QRect& r : wanted)
        rectangles.push_back({static_cast<int16_t>(r.x()), static_cast<int16_t>(r.y()), static_cast<uint16_t>(r.width()), static_cast<uint16_t>(r.height())});
    xcb_shape_rectangles(x11->connection(), XCB_SHAPE_SO_SET, XCB_SHAPE_SK_INPUT, XCB_CLIP_ORDERING_UNSORTED,
                         static_cast<xcb_window_t>(m_window.winId()), 0, 0, static_cast<uint32_t>(rectangles.size()), rectangles.data());
    xcb_flush(x11->connection());
}

bool WindowInputRegion::eventFilter(QObject* object, QEvent* event)
{
    const auto type = event->type();
    if (type != QEvent::MouseButtonPress && type != QEvent::MouseMove && type != QEvent::MouseButtonRelease && type != QEvent::MouseButtonDblClick)
        return QObject::eventFilter(object, event);
    const auto* mouse = static_cast<QMouseEvent*>(event);
    const QPointF global = mouse->globalPosition();
    const Vec2 position{static_cast<float>(global.x()), static_cast<float>(global.y())};
    const bool left = mouse->button() == Qt::LeftButton;
    if (type == QEvent::MouseMove) m_handler.pointerMoved(position, monotonicSeconds());
    else if (type == QEvent::MouseButtonPress && left) m_handler.pointerPressed(position, monotonicSeconds());
    else if (type == QEvent::MouseButtonRelease && left) m_handler.pointerReleased(position, monotonicSeconds());
    else if (type == QEvent::MouseButtonRelease && mouse->button() == Qt::RightButton) m_handler.contextMenuRequested(position);
    else if (type == QEvent::MouseButtonDblClick && left) m_handler.doubleClicked(position);
    return true;
}

} // namespace deskbud
