#include "input/InteractionTracker.h"

namespace deskbud {

void InteractionTracker::press(Vec2 position, double time)
{
    m_pressed = true;
    m_dragging = false;
    m_press = {position, time};
    m_samples.clear();
    m_strokes.clear();
    m_lastHover.reset();
    record(position, time);
}

void InteractionTracker::record(Vec2 position, double time)
{
    m_samples.push_back({position, time});
    while (m_samples.size() > 2 && time - m_samples.front().time > m_settings.throwWindow) m_samples.pop_front();
}

std::optional<Vec2> InteractionTracker::move(Vec2 position, double time)
{
    if (!m_pressed) return std::nullopt;
    record(position, time);
    if (m_dragging || length(position - m_press.position) < m_settings.dragThreshold) return std::nullopt;
    m_dragging = true;
    return m_press.position;
}

std::optional<Vec2> InteractionTracker::poll(double time)
{
    if (!m_pressed || m_dragging || time - m_press.time < m_settings.holdDelay) return std::nullopt;
    m_dragging = true;
    return m_press.position;
}

InteractionTracker::Release InteractionTracker::release(Vec2 position, double time)
{
    Release result;
    if (!m_pressed) return result;
    result.wasDrag = m_dragging;
    if (m_dragging) {
        record(position, time);
        // Samples are only sent while the cursor moves, so a gap before release means it was at rest.
        while (m_samples.size() > 1 && time - m_samples.front().time > m_settings.throwWindow) m_samples.pop_front();
        const double elapsed = time - m_samples.front().time;
        if (elapsed > 0.004) result.velocity = (position - m_samples.front().position) / static_cast<float>(elapsed);
    }
    cancel();
    return result;
}

void InteractionTracker::cancel()
{
    m_pressed = false;
    m_dragging = false;
    m_samples.clear();
}

bool InteractionTracker::hover(Vec2 position, double time)
{
    if (m_pressed) return false;
    if (!m_lastHover || time - m_lastHover->time > 0.5) {
        m_lastHover = Sample{position, time};
        m_strokes.clear();
        m_strokeDirection = 0.0f;
        return false;
    }
    const Vec2 delta = position - m_lastHover->position;
    if (std::abs(delta.x) < 1.0f) return false;
    const float direction = delta.x > 0.0f ? 1.0f : -1.0f;
    m_strokes.push_back({length(delta), m_strokeDirection != 0.0f && direction != m_strokeDirection, time});
    m_strokeDirection = direction;
    m_lastHover = Sample{position, time};
    while (!m_strokes.empty() && time - m_strokes.front().time > m_settings.petWindow) m_strokes.pop_front();

    float travel = 0.0f;
    int reversals = 0;
    for (const Stroke& s : m_strokes) {
        travel += s.distance;
        reversals += s.reversal ? 1 : 0;
    }
    return travel >= m_settings.petTravel && reversals >= m_settings.petReversals;
}

} // namespace deskbud
