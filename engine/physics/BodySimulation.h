#pragma once

#include "core/Math.h"
#include "physics/DesktopSpace.h"

#include <optional>
#include <vector>

namespace deskbud {

// Authored in rig units and seconds, so behaviour is identical at every scale and DPI.
struct PhysicsSettings {
    float gravity = 2600.0f;
    float airResistance = 0.25f;
    float friction = 9.0f;
    float bounciness = 0.42f;
    float maxSpeed = 3600.0f;
    float minBounceSpeed = 320.0f;
    float acceleration = 900.0f;     // Walking
    float uprightFrequency = 2.6f;   // Hz, how quickly the body stands back up.
    float uprightDamping = 0.55f;
    float swingDamping = 2.2f;       // While held.
    float jellyFrequency = 3.4f;     // Squash and stretch spring.
    float jellyDamping = 0.26f;
    float impactSquash = 0.0062f;    // Squash velocity per unit of impact speed.
    float fallStretch = 0.16f;       // Stretch at maximum fall speed.
    float lean = 0.00011f;           // Skew per unit of horizontal acceleration.
    float maxSquash = 0.42f;
    float halfWidth = 50.0f;
    float halfHeight = 45.0f;
};

// User-facing multipliers from settings.
struct PhysicsTuning {
    float gravity = 1.0f;
    float throwStrength = 1.0f;
    float bounce = 1.0f;
    float wobble = 1.0f;
    float airResistance = 1.0f;
    float grip = 1.0f;
    float tumble = 1.0f;
    float topSpeed = 1.0f;
    float limbSwing = 1.0f;
    bool secondaryMotion = true;
};

enum class BodyMode { Grounded, Airborne, Held };

struct BodyState {
    Vec2 position;        // Centre of mass, device pixels.
    Vec2 velocity;
    float angle = 0.0f;   // Radians
    float spin = 0.0f;
    float squash = 0.0f;  // Positive stretches, negative flattens.
    float squashSpeed = 0.0f;
    float lean = 0.0f;
    float leanSpeed = 0.0f;
    Vec2 pivot;           // Point deformation happens around: offset from the centre in units, not rotated.
};

struct Impact {
    enum class Surface { Floor, Wall, Ceiling };
    Surface surface = Surface::Floor;
    float speed = 0.0f;   // Units per second
    bool settled = false; // The body stayed on the floor.
};

// Simulates one companion's body with a fixed timestep and interpolated output.
class BodySimulation {
public:
    static constexpr float kStep = 1.0f / 120.0f;

    BodySimulation(const PhysicsSettings& settings, float pixelsPerUnit);

    void advance(float dt, const DesktopSpace& desktop, const PhysicsTuning& tuning);

    void placeFeet(Vec2 feet);      // Teleports, clearing all motion.
    void grab(Vec2 cursor);
    void dragTo(Vec2 cursor) { m_grabTarget = cursor; wake(); }
    void release(Vec2 velocity, const DesktopSpace& desktop, const PhysicsTuning& tuning);
    void jump(float speedUnits, float horizontalUnits);
    void walk(float speedUnits);    // 0 stops.
    void nudge(float squashSpeed);  // Squash impulse, e.g. from a poke.
    void setPixelsPerUnit(float value);
    void setSettings(const PhysicsSettings& settings);

    [[nodiscard]] BodyMode mode() const { return m_mode; }
    [[nodiscard]] bool asleep() const { return m_asleep; }
    [[nodiscard]] float pixelsPerUnit() const { return m_pixelsPerUnit; }
    [[nodiscard]] const BodyState& state() const { return m_current; }
    [[nodiscard]] BodyState interpolated() const;
    [[nodiscard]] Vec2 feet() const;             // Device pixels
    [[nodiscard]] Vec2 accelerationUnits() const { return m_frameAcceleration; } // Smoothed, units/s^2.
    [[nodiscard]] float groundY() const { return m_groundY; }
    [[nodiscard]] float airTime() const { return m_airTime; }
    [[nodiscard]] const std::vector<Impact>& impacts() const { return m_impacts; } // From the last advance().

    // Rig space (origin at the feet, units) to device pixels.
    [[nodiscard]] Affine rigToDevice(const BodyState& state) const;

private:
    void step(const DesktopSpace& desktop, const PhysicsTuning& tuning);
    void stepHeld();
    void stepAirborne(const DesktopSpace& desktop, const PhysicsTuning& tuning);
    void stepGrounded(const DesktopSpace& desktop, const PhysicsTuning& tuning);
    void collideWalls(const DesktopSpace& desktop, const PhysicsTuning& tuning);
    void stepJelly(Vec2 acceleration);
    void wake();
    [[nodiscard]] float verticalExtent() const; // Centre to lowest point, pixels.

    PhysicsSettings m_settings;
    float m_pixelsPerUnit;
    BodyMode m_mode = BodyMode::Airborne;
    BodyState m_previous;
    BodyState m_current;
    float m_accumulator = 0.0f;
    float m_walkSpeed = 0.0f;
    float m_groundY = 0.0f;
    float m_airTime = 0.0f;
    float m_stillTime = 0.0f;
    bool m_asleep = false;
    Vec2 m_acceleration;
    Vec2 m_frameAcceleration;
    float m_wobble = 1.0f;

    Vec2 m_grabTarget;
    Vec2 m_anchor;
    Vec2 m_anchorVelocity;
    Vec2 m_grabLocal; // Body space, units.

    std::vector<Impact> m_impacts;
};

} // namespace deskbud
