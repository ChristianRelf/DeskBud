#pragma once

#include "DesktopPlatform.h"

#include <QRegion>

namespace deskbud {

// Limits a window's pointer input to the character's silhouette, through the X11 shape extension or
// the Wayland surface input region, and forwards its mouse events.
class WindowInputRegion final : public QObject, public InputRegion {
public:
    WindowInputRegion(QWindow& window, PointerHandler& handler, bool x11);

    void update(const QRect& window, std::span<const Polygon> shape) override;
    void setEnabled(bool enabled) override;

protected:
    bool eventFilter(QObject* object, QEvent* event) override;

private:
    void apply();

    QWindow& m_window;
    PointerHandler& m_handler;
    bool m_x11;
    bool m_enabled = true;
    QRegion m_region;
    QRegion m_applied;
};

} // namespace deskbud
