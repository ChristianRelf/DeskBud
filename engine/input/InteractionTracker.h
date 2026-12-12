#pragma once

#include "core/Math.h"

#include <deque>
#include <optional>

namespace deskbud {

// Interprets raw pointer input as pokes, grabs, throws and petting. Times are in seconds.
class InteractionTracker {
public:
    struct Settings {
        float dragThreshold = 6.0f;  // Pixels before a press becomes a drag.
        double holdDelay = 0.2;      // Seconds before a still press becomes a pick-up.
        double throwWindow = 0.09;   // Cursor history used for the release velocity.
        double petWindow = 1.1;
        float petTravel = 90.0f;     // Pixels of stroking needed within the window.
        int petReversals = 2;
    };

    InteractionTracker() = default;
    explicit InteractionTracker(Settings settings) : m_settings(settings) {}

    void configure(const Settings& settings) { m_settings = settings; } // Takes effect at once, even during a press.
    void press(Vec2 position, double time);
    // Returns the press position when this movement starts a drag.
    [[nodiscard]] std::optional<Vec2> move(Vec2 position, double time);
    // Returns the press position when the pointer has been held still long enough.
    [[nodiscard]] std::optional<Vec2> poll(double time);

    struct Release { bool wasDrag = false; Vec2 velocity; };
    [[nodiscard]] Release release(Vec2 position, double time);
    void cancel();

    // Feeds hovering movement; true when it looks like gentle stroking.
    [[nodiscard]] bool hover(Vec2 position, double time);

    [[nodiscard]] bool pressed() const { return m_pressed; }
    [[nodiscard]] bool dragging() const { return m_dragging; }

private:
    struct Sample { Vec2 position; double time = 0.0; };
    struct Stroke { float distance = 0.0f; bool reversal = false; double time = 0.0; };

    void record(Vec2 position, double time);

    Settings m_settings;
    bool m_pressed = false;
    bool m_dragging = false;
    Sample m_press;
    std::deque<Sample> m_samples;
    std::optional<Sample> m_lastHover;
    std::deque<Stroke> m_strokes;
    float m_strokeDirection = 0.0f;
};

} // namespace deskbud
