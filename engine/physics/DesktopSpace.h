#pragma once

#include "core/Math.h"

#include <QString>

#include <vector>

namespace deskbud {

struct Monitor {
    QString id;       // Stable name used to restore positions.
    Rect bounds;      // Device pixels in virtual desktop space.
    Rect workArea;    // Bounds minus taskbars and docks.
    float scale = 1.0f;
    float refreshRate = 60.0f;
    bool primary = false;

    bool operator==(const Monitor&) const = default;
};

// The walkable geometry of the desktop: each monitor contributes a floor along the bottom of its work
// area, and neighbouring monitors are open to each other wherever their edges overlap.
class DesktopSpace {
public:
    DesktopSpace() = default;
    explicit DesktopSpace(std::vector<Monitor> monitors) : m_monitors(std::move(monitors)) {}

    [[nodiscard]] const std::vector<Monitor>& monitors() const { return m_monitors; }
    [[nodiscard]] bool isEmpty() const { return m_monitors.empty(); }

    // Monitor containing the point, or the nearest one.
    [[nodiscard]] const Monitor& monitorNear(Vec2 point) const;
    [[nodiscard]] const Monitor* monitorById(const QString& id) const;
    [[nodiscard]] const Monitor& primary() const;

    // Height of the first floor at or below `feetY` in this column.
    [[nodiscard]] float floorBelow(float x, float feetY) const;
    [[nodiscard]] float ceilingAbove(float x, float feetY) const;

    struct Span { float left = 0.0f; float right = 0.0f; };
    // Horizontal extent reachable from `x` while the feet stay at `feetY`.
    [[nodiscard]] Span openSpan(float x, float feetY) const;

    // Moves a point that is off every monitor back onto the nearest one.
    [[nodiscard]] Vec2 clampInside(Vec2 point, float margin) const;

private:
    [[nodiscard]] const Monitor* columnMonitor(float x, float feetY) const;

    std::vector<Monitor> m_monitors;
};

} // namespace deskbud
