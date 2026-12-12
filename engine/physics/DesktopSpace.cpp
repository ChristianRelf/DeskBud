#include "physics/DesktopSpace.h"

#include <limits>

namespace deskbud {

namespace {

constexpr float kFloorTolerance = 4.0f;

// Space a companion can occupy on one monitor. Horizontal taskbars only raise the floor.
Rect region(const Monitor& m) { return {m.workArea.left, m.bounds.top, m.workArea.right, m.workArea.bottom}; }

float distanceSquared(const Rect& r, Vec2 p)
{
    const float dx = std::max({r.left - p.x, 0.0f, p.x - r.right});
    const float dy = std::max({r.top - p.y, 0.0f, p.y - r.bottom});
    return dx * dx + dy * dy;
}

bool spansColumn(const Rect& r, float x) { return x >= r.left && x < r.right; }

} // namespace

const Monitor& DesktopSpace::monitorNear(Vec2 point) const
{
    return *std::ranges::min_element(m_monitors, {}, [point](const Monitor& m) { return distanceSquared(m.bounds, point); });
}

const Monitor* DesktopSpace::monitorById(const QString& id) const
{
    const auto it = std::ranges::find(m_monitors, id, &Monitor::id);
    return it == m_monitors.end() ? nullptr : &*it;
}

const Monitor& DesktopSpace::primary() const
{
    const auto it = std::ranges::find(m_monitors, true, &Monitor::primary);
    return it == m_monitors.end() ? m_monitors.front() : *it;
}

const Monitor* DesktopSpace::columnMonitor(float x, float feetY) const
{
    const Monitor* best = nullptr;
    for (const Monitor& m : m_monitors) {
        const Rect r = region(m);
        if (spansColumn(r, x) && r.bottom >= feetY - kFloorTolerance && (!best || r.bottom < region(*best).bottom)) best = &m;
    }
    return best;
}

float DesktopSpace::floorBelow(float x, float feetY) const
{
    if (const Monitor* m = columnMonitor(x, feetY)) return region(*m).bottom;
    return region(monitorNear({x, feetY})).bottom;
}

float DesktopSpace::ceilingAbove(float x, float feetY) const
{
    // Stacked monitors share an open edge, so the ceiling is the top of the highest one in the column.
    float top = std::numeric_limits<float>::max();
    for (const Monitor& m : m_monitors)
        if (spansColumn(region(m), x)) top = std::min(top, m.bounds.top);
    return top == std::numeric_limits<float>::max() ? monitorNear({x, feetY}).bounds.top : top;
}

DesktopSpace::Span DesktopSpace::openSpan(float x, float feetY) const
{
    const Monitor* start = columnMonitor(x, feetY);
    const Rect home = region(start ? *start : monitorNear({x, feetY}));
    Span span{home.left, home.right};

    // Anything above the desktop still counts as belonging to the monitor below it.
    const auto openAt = [&](float column) -> const Monitor* { return columnMonitor(column, feetY); };
    for (std::size_t i = 0; i < m_monitors.size(); ++i) {
        const Monitor* next = openAt(span.right + 0.5f);
        if (!next || region(*next).right <= span.right) break;
        span.right = region(*next).right;
    }
    for (std::size_t i = 0; i < m_monitors.size(); ++i) {
        const Monitor* next = openAt(span.left - 0.5f);
        if (!next || region(*next).left >= span.left) break;
        span.left = region(*next).left;
    }
    return span;
}

Vec2 DesktopSpace::clampInside(Vec2 point, float margin) const
{
    const Rect r = region(monitorNear(point));
    const float marginX = std::min(margin, r.width() * 0.5f);
    const float marginY = std::min(margin, r.height() * 0.5f);
    return {std::clamp(point.x, r.left + marginX, r.right - marginX), std::clamp(point.y, r.top + marginY, r.bottom - marginY)};
}

} // namespace deskbud
