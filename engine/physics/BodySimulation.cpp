#include "physics/BodySimulation.h"

namespace deskbud {

namespace {

constexpr float kMaxFrame = 0.1f;        // Longer stalls slow time down instead of exploding.
constexpr float kAnchorRate = 70.0f;     // How tightly a held body follows the cursor.
constexpr float kPivotRate = 14.0f;
constexpr float kHeldPivotRate = 45.0f;
constexpr float kWallCorrection = 900.0f; // Units per second used to resolve an overlap with a wall.
constexpr float kSleepDelay = 0.4f;

void springTowards(float& value, float& speed, float target, float frequency, float damping, float dt)
{
    const float omega = kTau * frequency;
    speed += (omega * omega * (target - value) - 2.0f * damping * omega * speed) * dt;
    value += speed * dt;
}

} // namespace

BodySimulation::BodySimulation(const PhysicsSettings& settings, float pixelsPerUnit)
    : m_settings(settings), m_pixelsPerUnit(pixelsPerUnit)
{
    m_current.pivot = {0.0f, settings.halfHeight};
    m_previous = m_current;
    m_impacts.reserve(8);
}

void BodySimulation::wake()
{
    m_asleep = false;
    m_stillTime = 0.0f;
}

float BodySimulation::verticalExtent() const
{
    const float h = m_settings.halfHeight * std::cos(m_current.angle);
    const float w = m_settings.halfWidth * std::sin(m_current.angle);
    return std::sqrt(h * h + w * w) * m_pixelsPerUnit;
}

Vec2 BodySimulation::feet() const { return {m_current.position.x, m_current.position.y + verticalExtent()}; }

void BodySimulation::placeFeet(Vec2 feet)
{
    m_current = {};
    m_current.pivot = {0.0f, m_settings.halfHeight};
    m_current.position = {feet.x, feet.y - m_settings.halfHeight * m_pixelsPerUnit};
    m_previous = m_current;
    m_mode = BodyMode::Airborne;
    m_airTime = 0.0f;
    m_walkSpeed = 0.0f;
    m_acceleration = m_frameAcceleration = {};
    wake();
}

void BodySimulation::setSettings(const PhysicsSettings& settings)
{
    const Vec2 stood = feet();
    m_settings = settings;
    if (m_mode == BodyMode::Grounded) m_previous.position.y = m_current.position.y = stood.y - verticalExtent();
    wake();
}

void BodySimulation::setPixelsPerUnit(float value)
{
    if (value == m_pixelsPerUnit) return;
    // Grow from the feet so a resized companion stays on the ground.
    const float shift = m_settings.halfHeight * (m_pixelsPerUnit - value);
    if (m_mode != BodyMode::Held) {
        m_current.position.y += shift;
        m_previous.position.y += shift;
    }
    m_pixelsPerUnit = value;
    wake();
}

void BodySimulation::grab(Vec2 cursor)
{
    const Vec2 offset = rotated(cursor - m_current.position, -m_current.angle) / m_pixelsPerUnit;
    m_grabLocal = {std::clamp(offset.x, -m_settings.halfWidth, m_settings.halfWidth),
                   std::clamp(offset.y, -m_settings.halfHeight, m_settings.halfHeight)};
    m_anchor = m_current.position + rotated(m_grabLocal, m_current.angle) * m_pixelsPerUnit;
    m_anchorVelocity = m_current.velocity;
    m_grabTarget = cursor;
    m_mode = BodyMode::Held;
    m_walkSpeed = 0.0f;
    wake();
}

void BodySimulation::release(Vec2 velocity, const DesktopSpace& desktop, const PhysicsTuning& tuning)
{
    if (m_mode != BodyMode::Held) return;
    Vec2 thrown = velocity * tuning.throwStrength;
    const float limit = m_settings.maxSpeed * tuning.topSpeed * m_pixelsPerUnit;
    if (const float speed = length(thrown); speed > limit) thrown *= limit / speed;
    m_current.velocity = thrown;
    // A moving hand adds a little tumble.
    m_current.spin = std::clamp(m_current.spin + thrown.x / (m_settings.halfHeight * m_pixelsPerUnit) * 0.18f * tuning.tumble, -14.0f, 14.0f);
    m_current.angle = wrapAngle(m_current.angle);
    if (!desktop.isEmpty()) m_current.position = desktop.clampInside(m_current.position, verticalExtent() + 1.0f);
    m_previous = m_current;
    m_mode = BodyMode::Airborne;
    m_airTime = 0.0f;
    wake();
}

void BodySimulation::jump(float speedUnits, float horizontalUnits)
{
    if (m_mode != BodyMode::Grounded) return;
    m_current.velocity = Vec2{horizontalUnits, -speedUnits} * m_pixelsPerUnit;
    m_current.squashSpeed += 3.0f;
    m_mode = BodyMode::Airborne;
    m_airTime = 0.0f;
    wake();
}

void BodySimulation::walk(float speedUnits)
{
    if (speedUnits == m_walkSpeed) return;
    m_walkSpeed = speedUnits;
    wake();
}

void BodySimulation::nudge(float squashSpeed)
{
    m_current.squashSpeed += squashSpeed;
    wake();
}

void BodySimulation::advance(float dt, const DesktopSpace& desktop, const PhysicsTuning& tuning)
{
    m_impacts.clear();
    if (desktop.isEmpty()) return;
    if (m_asleep) {
        // Only the floor can change underneath a resting body, e.g. when a taskbar or monitor moves.
        if (std::abs(desktop.floorBelow(m_current.position.x, feet().y) - feet().y) < 1.0f) return;
        wake();
    }
    m_accumulator += std::min(dt, kMaxFrame);
    const Vec2 velocityBefore = m_current.velocity;
    int steps = 0;
    while (m_accumulator >= kStep) {
        m_accumulator -= kStep;
        m_previous = m_current;
        step(desktop, tuning);
        ++steps;
    }
    // Averaged over the frame: a single step would alias with how often the cursor is reported.
    if (steps > 0) {
        const float elapsed = kStep * static_cast<float>(steps);
        const Vec2 average = (m_current.velocity - velocityBefore) / (elapsed * m_pixelsPerUnit);
        m_frameAcceleration = m_asleep ? Vec2{} : lerp(m_frameAcceleration, average, approachFactor(35.0f, elapsed));
    }
}

void BodySimulation::step(const DesktopSpace& desktop, const PhysicsTuning& tuning)
{
    m_wobble = tuning.wobble;
    const Vec2 velocityBefore = m_current.velocity;
    switch (m_mode) {
    case BodyMode::Held: stepHeld(); break;
    case BodyMode::Airborne: stepAirborne(desktop, tuning); break;
    case BodyMode::Grounded: stepGrounded(desktop, tuning); break;
    }
    const Vec2 raw = (m_current.velocity - velocityBefore) / (kStep * m_pixelsPerUnit);
    m_acceleration = lerp(m_acceleration, raw, approachFactor(40.0f, kStep));
    if (tuning.secondaryMotion) {
        stepJelly(m_acceleration);
    } else {
        m_current.squash = m_current.squashSpeed = m_current.lean = m_current.leanSpeed = 0.0f;
    }

    Vec2 pivot{};
    if (m_mode == BodyMode::Grounded) pivot = {0.0f, verticalExtent() / m_pixelsPerUnit};
    if (m_mode == BodyMode::Held) pivot = rotated(m_grabLocal, m_current.angle);
    m_current.pivot = lerp(m_current.pivot, pivot, approachFactor(m_mode == BodyMode::Held ? kHeldPivotRate : kPivotRate, kStep));

    const bool still = m_mode == BodyMode::Grounded && m_walkSpeed == 0.0f && length(m_current.velocity) < 1.0f
                       && std::abs(m_current.squash) + std::abs(m_current.lean) < 0.002f && std::abs(m_current.squashSpeed) < 0.02f
                       && std::abs(m_current.angle) < 0.003f && std::abs(m_current.spin) < 0.02f;
    m_stillTime = still ? m_stillTime + kStep : 0.0f;
    if (m_stillTime > kSleepDelay) {
        m_current.squash = m_current.squashSpeed = m_current.lean = m_current.leanSpeed = 0.0f;
        m_current.angle = m_current.spin = 0.0f;
        m_current.velocity = m_acceleration = {};
        m_current.position.y = m_groundY - verticalExtent();
        m_previous = m_current;
        m_accumulator = 0.0f;
        m_asleep = true;
    }
}

void BodySimulation::stepHeld()
{
    const Vec2 anchorAcceleration = (m_grabTarget - m_anchor) * (kAnchorRate * kAnchorRate) - m_anchorVelocity * (2.0f * kAnchorRate);
    m_anchorVelocity += anchorAcceleration * kStep;
    m_anchor += m_anchorVelocity * kStep;

    // The body is a damped pendulum hanging from the grab point. Grabs near the centre give it
    // little reason to turn, so the rest angle fades towards upright there.
    const float reach = length(m_grabLocal);
    const float grabAngle = std::atan2(m_grabLocal.x, -m_grabLocal.y);
    const float rest = -grabAngle * smoothstep(0.2f, 0.75f, reach / m_settings.halfHeight);
    const float arm = std::max(reach, m_settings.halfHeight * 0.6f);
    const Vec2 push = anchorAcceleration / m_pixelsPerUnit;
    const float limit = m_settings.gravity * 5.0f;
    const Vec2 driven{std::clamp(push.x, -limit, limit), std::clamp(push.y, -limit, limit * 0.2f)};
    const float offset = wrapAngle(m_current.angle - rest);
    const float torque = (driven.x * 0.55f * std::cos(offset) - (m_settings.gravity - driven.y * 0.3f) * std::sin(offset)) / arm;
    m_current.spin += (torque - m_settings.swingDamping * m_current.spin) * kStep;
    m_current.spin = std::clamp(m_current.spin, -18.0f, 18.0f);
    m_current.angle += m_current.spin * kStep;

    const Vec2 before = m_current.position;
    m_current.position = m_anchor - rotated(m_grabLocal, m_current.angle) * m_pixelsPerUnit;
    m_current.velocity = (m_current.position - before) / kStep;
}

void BodySimulation::collideWalls(const DesktopSpace& desktop, const PhysicsTuning& tuning)
{
    const DesktopSpace::Span span = desktop.openSpan(m_current.position.x, feet().y);
    const float half = m_settings.halfWidth * m_pixelsPerUnit * 0.92f;
    if (span.right - span.left < half * 2.0f) return;
    const auto resolve = [&](float overlap, float direction) {
        if (overlap <= 0.0f) return;
        const float approach = m_current.velocity.x * -direction;
        // Deep overlaps happen when a wall appears beside the body; slide out instead of teleporting.
        const float correction = approach > 0.0f ? overlap : std::min(overlap, kWallCorrection * m_pixelsPerUnit * kStep);
        m_current.position.x += std::min(correction, std::max(approach * kStep * 2.0f, kWallCorrection * m_pixelsPerUnit * kStep)) * direction;
        if (approach <= 0.0f) return;
        m_current.velocity.x *= m_mode == BodyMode::Airborne ? -std::min(0.9f, m_settings.bounciness * tuning.bounce * 1.15f) : 0.0f;
        if (m_mode == BodyMode::Airborne) {
            m_current.spin *= -0.5f;
            m_impacts.push_back({Impact::Surface::Wall, approach / m_pixelsPerUnit, false});
        }
    };
    resolve(m_current.position.x + half - span.right, -1.0f);
    resolve(span.left - (m_current.position.x - half), 1.0f);
}

void BodySimulation::stepAirborne(const DesktopSpace& desktop, const PhysicsTuning& tuning)
{
    m_airTime += kStep;
    const float k = m_pixelsPerUnit;
    Vec2& velocity = m_current.velocity;
    velocity.y += m_settings.gravity * tuning.gravity * k * kStep;
    velocity *= std::exp(-m_settings.airResistance * tuning.airResistance * kStep);
    const float limit = m_settings.maxSpeed * tuning.topSpeed * k;
    if (const float speed = length(velocity); speed > limit) velocity *= limit / speed;

    const float feetBefore = feet().y;
    m_current.position += velocity * kStep;
    m_current.angle += m_current.spin * kStep;
    m_current.spin *= std::exp(-1.1f * kStep);
    // Slow falls right themselves, so Buds usually land on their feet.
    const float settle = kTau * m_settings.uprightFrequency * 0.45f;
    m_current.spin -= settle * settle * std::sin(m_current.angle) * smoothstep(0.1f, 0.6f, m_airTime) * kStep;

    collideWalls(desktop, tuning);

    const float ceiling = desktop.ceilingAbove(m_current.position.x, feet().y);
    if (const float top = m_current.position.y - verticalExtent(); top < ceiling && velocity.y < 0.0f) {
        m_impacts.push_back({Impact::Surface::Ceiling, -velocity.y / k, false});
        velocity.y *= -0.35f;
        m_current.position.y = ceiling + verticalExtent();
    }

    // Query from the previous height so a fast body cannot tunnel through the floor.
    m_groundY = desktop.floorBelow(m_current.position.x, std::min(feetBefore, feet().y));
    if (feet().y < m_groundY || velocity.y <= 0.0f) return;

    const float speed = velocity.y / k;
    m_current.position.y = m_groundY - verticalExtent();
    const float bounce = std::min(0.85f, m_settings.bounciness * tuning.bounce);
    m_current.squashSpeed -= std::min(speed * m_settings.impactSquash * m_wobble, 13.0f);
    // Ground friction converts sideways speed into a roll.
    m_current.spin = lerp(m_current.spin, velocity.x / (m_settings.halfHeight * k) * tuning.tumble, 0.35f);
    velocity.x *= 0.78f;
    const bool settled = speed * bounce < m_settings.minBounceSpeed * 0.5f || speed < m_settings.minBounceSpeed;
    velocity.y = settled ? 0.0f : -velocity.y * bounce;
    if (settled) {
        m_mode = BodyMode::Grounded;
        m_current.angle = wrapAngle(m_current.angle);
    }
    m_impacts.push_back({Impact::Surface::Floor, speed, settled});
}

void BodySimulation::stepGrounded(const DesktopSpace& desktop, const PhysicsTuning& tuning)
{
    const float k = m_pixelsPerUnit;
    const float target = m_walkSpeed * k;
    float& speed = m_current.velocity.x;
    if (target != 0.0f) {
        const float change = m_settings.acceleration * k * kStep;
        speed += std::clamp(target - speed, -change, change);
    } else {
        speed *= std::exp(-m_settings.friction * tuning.grip * kStep);
    }
    m_current.velocity.y = 0.0f;
    m_current.position.x += speed * kStep;
    springTowards(m_current.angle, m_current.spin, 0.0f, m_settings.uprightFrequency, m_settings.uprightDamping, kStep);
    collideWalls(desktop, {});

    const float standing = m_groundY;
    m_groundY = desktop.floorBelow(m_current.position.x, standing);
    if (m_groundY > standing + 2.0f) {
        // Walked off an edge onto a lower monitor.
        m_mode = BodyMode::Airborne;
        m_airTime = 0.0f;
        return;
    }
    m_current.position.y = m_groundY - verticalExtent();
}

void BodySimulation::stepJelly(Vec2 acceleration)
{
    float target = 0.0f;
    if (m_mode == BodyMode::Airborne) {
        const float along = std::abs(std::cos(m_current.angle));
        target = m_settings.fallStretch * along * std::min(1.0f, std::abs(m_current.velocity.y) / (m_settings.maxSpeed * 0.5f * m_pixelsPerUnit));
    } else if (m_mode == BodyMode::Held) {
        const float reach = std::abs(m_grabLocal.y) / m_settings.halfHeight;
        const float tension = std::clamp(1.0f - acceleration.y / m_settings.gravity, 0.0f, 3.0f);
        target = 0.085f * reach * tension;
    }
    springTowards(m_current.squash, m_current.squashSpeed, target, m_settings.jellyFrequency, m_settings.jellyDamping, kStep);
    if (std::abs(m_current.squash) > m_settings.maxSquash) {
        m_current.squash = std::clamp(m_current.squash, -m_settings.maxSquash, m_settings.maxSquash);
        m_current.squashSpeed = 0.0f;
    }
    const float push = m_mode == BodyMode::Grounded ? std::clamp(acceleration.x * m_settings.lean * m_wobble, -0.2f, 0.2f) : 0.0f;
    springTowards(m_current.lean, m_current.leanSpeed, push, m_settings.jellyFrequency, m_settings.jellyDamping, kStep);
}

BodyState BodySimulation::interpolated() const
{
    const float t = m_asleep ? 1.0f : m_accumulator / kStep;
    BodyState s = m_current;
    s.position = lerp(m_previous.position, m_current.position, t);
    s.angle = m_previous.angle + wrapAngle(m_current.angle - m_previous.angle) * t;
    s.squash = lerp(m_previous.squash, m_current.squash, t);
    s.lean = lerp(m_previous.lean, m_current.lean, t);
    s.pivot = lerp(m_previous.pivot, m_current.pivot, t);
    return s;
}

Affine BodySimulation::rigToDevice(const BodyState& s) const
{
    const float stretch = 1.0f + s.squash;
    const float widen = std::pow(stretch, -0.72f); // Roughly preserves volume.
    // Deformation acts along gravity, so a tilted body still flattens against the floor.
    return Affine::translation(s.position) * Affine::scaling(m_pixelsPerUnit, m_pixelsPerUnit)
           * Affine::translation(s.pivot) * Affine::skewX(s.lean) * Affine::scaling(widen, stretch) * Affine::translation(-s.pivot)
           * Affine::rotation(s.angle) * Affine::translation({0.0f, m_settings.halfHeight});
}

} // namespace deskbud
