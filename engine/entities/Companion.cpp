#include "entities/Companion.h"

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

constexpr float kRunSpeed = 135.0f;         // Units per second at which walking becomes running.
constexpr float kNightEnergy = 0.35f;
constexpr float kSoftLanding = 420.0f;
constexpr float kHardLanding = 1900.0f;
constexpr float kLoopedAction = 3.0f;       // Seconds an action made of a looping animation goes on for.

} // namespace

Companion::Companion(CharacterPtr character, CompanionState state, std::uint32_t seed)
    : m_character(std::move(character))
    , m_state(std::move(state))
    , m_random(seed)
    , m_personality(m_character->personality)
    , m_brain(m_character->behaviours)
    , m_body(m_character->physics, m_state.scale)
    , m_springs(m_character->rig)
    , m_mixer(m_character->rig.channels, LayerCount)
{
    m_mood.restore(m_state.energy, m_state.affection);
    m_pose.reset(m_character->rig.channels);
    m_blinkTimer = m_random.range(1.0f, m_character->blink.maxInterval);
}

float Companion::extent() const
{
    const Rig& rig = m_character->rig;
    // Room for stretching and effects, plus anything tall such as ears swinging outwards.
    return std::ceil(std::max(std::hypot(rig.width, rig.height) * 1.9f, rig.reach * 2.0f * 1.35f) * m_body.pixelsPerUnit());
}

void Companion::placeOnFloor(const DesktopSpace& desktop)
{
    const Monitor* saved = desktop.monitorById(m_state.monitorId);
    const Monitor& monitor = saved ? *saved : desktop.primary();
    m_monitorScale = monitor.scale;
    m_body.setPixelsPerUnit(m_state.scale * m_monitorScale);
    const float half = m_character->physics.halfWidth * m_body.pixelsPerUnit();
    const Rect& area = monitor.workArea;
    const float x = std::clamp(lerp(area.left, area.right, m_state.relativeX), area.left + half, std::max(area.left + half, area.right - half));
    m_body.placeFeet({x, area.bottom - 1.0f});
}

void Companion::dropFrom(Vec2 feet, const DesktopSpace& desktop)
{
    m_monitorScale = desktop.monitorNear(feet).scale;
    m_body.setPixelsPerUnit(m_state.scale * m_monitorScale);
    m_body.placeFeet(feet);
}

CompanionState Companion::snapshot(const DesktopSpace& desktop) const
{
    CompanionState s = m_state;
    s.energy = m_mood.energy();
    s.affection = m_mood.affection();
    if (!desktop.isEmpty()) {
        const Monitor& monitor = desktop.monitorNear(m_body.state().position);
        s.monitorId = monitor.id;
        s.relativeX = clamp01((m_body.state().position.x - monitor.workArea.left) / std::max(1.0f, monitor.workArea.width()));
    }
    return s;
}

void Companion::setScale(float scale)
{
    m_state.scale = scale;
    m_body.setPixelsPerUnit(scale * m_monitorScale);
}

void Companion::adopt(CharacterPtr character)
{
    const CharacterDefinition& next = *character;
    m_personality = next.personality;
    m_brain = Brain(next.behaviours);
    m_task.rule = nullptr;
    if (m_posture != Posture::Sleeping) interruptTask(1.5f);
    m_body.setSettings(next.physics);
    m_springs = SpringBones(next.rig);
    m_mixer.rebind(next.rig.channels, [&next](const QString& id) -> const AnimationClip* {
        const auto clip = next.clips.find(id);
        return clip == next.clips.end() ? nullptr : &clip->second;
    });
    m_pose.reset(next.rig.channels);
    m_character = std::move(character); // Last: everything above may still refer to the old version.
}

Vec2 Companion::toBodySpace(Vec2 position) const
{
    const BodyState& s = m_body.state();
    return rotated(position - s.position, -s.angle) / m_body.pixelsPerUnit();
}

// --- Interaction ------------------------------------------------------------------------------

void Companion::pointerPressed(Vec2 position, const World& world)
{
    m_interaction.press(position, world.time);
    if (world.touch.poke && m_character->interaction.pokeable) m_body.nudge(-1.6f); // Immediate feedback, before we know what this press is.
}

void Companion::pointerMoved(Vec2 position, const World& world)
{
    if (m_interaction.pressed()) {
        if (const auto start = m_interaction.move(position, world.time)) startDrag(*start, world);
        if (m_body.mode() == BodyMode::Held) m_body.dragTo(position);
        return;
    }
    const InteractionSettings& settings = m_character->interaction;
    const float halfHeight = m_character->physics.halfHeight;
    const float fromTop = (toBodySpace(position).y + halfHeight) / (2.0f * halfHeight);
    if (!world.touch.pet || !settings.pettable || fromTop > settings.petRegion) return;
    if (m_interaction.hover(position, world.time)) m_petTime = 0.7f;
}

void Companion::startDrag(Vec2 position, const World& world)
{
    if (!world.touch.pickUp || !m_character->interaction.draggable) return;
    if (m_posture != Posture::Standing) m_posture = Posture::Standing;
    interruptTask(2.5f);
    m_mixer.stop(ActionLayer, 0.08f);
    m_body.grab(position);
    m_heldTime = 0.0f;
    m_mood.feel(Emotion::Surprised, 0.9f);
}

void Companion::pointerReleased(Vec2 position, const World& world)
{
    const InteractionTracker::Release release = m_interaction.release(position, world.time);
    if (m_body.mode() == BodyMode::Held) m_body.release(release.velocity, world.desktop, world.physics);
    else if (!release.wasDrag) poke(world);
}

void Companion::pointerCancelled(const World& world)
{
    m_interaction.cancel();
    if (m_body.mode() == BodyMode::Held) m_body.release({}, world.desktop, world.physics);
}

void Companion::doubleClicked(const World& world)
{
    const QString& action = m_character->interaction.doubleClickAction;
    if (action.isEmpty() || !world.touch.doubleClick) return;
    wakeUp();
    interruptTask(1.5f);
    perform(action);
}

void Companion::poke(const World& world)
{
    if (!world.touch.poke || !m_character->interaction.pokeable) return;
    m_body.nudge(-2.2f);
    m_mood.poked(m_personality, world.touch.patience);
    if (m_posture == Posture::Sleeping) {
        m_mood.feel(Emotion::Surprised, 0.8f);
        wakeUp();
        return;
    }
    const bool annoyed = m_mood.annoyance() > 0.45f;
    if (!annoyed) m_mood.feel(Emotion::Surprised, 0.45f);
    if (m_posture == Posture::Sitting && annoyed) m_posture = Posture::Standing;
    interruptTask(annoyed ? 1.0f : 2.0f);
    perform(annoyed ? u"pokeAnnoyed"_s : u"poke"_s);

    if (m_mood.annoyance() > 0.8f && world.autonomy && world.habits.wander) {
        // Enough is enough: walk off, away from the cursor.
        static const BehaviourRule leave{.id = u"leave"_s, .kind = BehaviourRule::Kind::Wander, .speed = 95.0f};
        const Vec2 position = m_body.state().position;
        const float away = world.cursor && world.cursor->x > position.x ? -1.0f : 1.0f;
        const DesktopSpace::Span span = world.desktop.openSpan(position.x, m_body.feet().y);
        const float half = m_character->physics.halfWidth * m_body.pixelsPerUnit();
        const float x = position.x + away * m_random.range(220, 380) * m_body.pixelsPerUnit();
        m_task = {&leave, 6.0f, std::clamp(x, span.left + half, std::max(span.left + half, span.right - half)), 0.0f};
    }
}

void Companion::updateInteraction(const World& world)
{
    InteractionTracker::Settings settings;
    settings.holdDelay = world.touch.holdDelay;
    settings.dragThreshold = world.touch.dragDistance;
    settings.petTravel *= world.touch.petEffort;
    m_interaction.configure(settings);
    if (const auto start = m_interaction.poll(world.time)) {
        startDrag(*start, world);
        if (world.cursor && m_body.mode() == BodyMode::Held) m_body.dragTo(*world.cursor);
    }
}

bool Companion::perform(const QString& slot)
{
    return startAction(pickClip(slot), false);
}

bool Companion::performClip(const QString& clipId)
{
    const auto clip = m_character->clips.find(clipId);
    return clip != m_character->clips.end() && startAction(&clip->second, true);
}

bool Companion::startAction(const AnimationClip* clip, bool force)
{
    if (!clip || !m_mixer.play(ActionLayer, clip, {.restart = true, .force = force})) return false;
    // Whole rounds, but enough of them to be seen.
    m_actionTime = clip->duration * std::ceil(kLoopedAction / clip->duration);
    return true;
}

void Companion::sleep()
{
    if (m_posture == Posture::Sleeping || m_body.mode() != BodyMode::Grounded) return;
    interruptTask(0.0f);
    perform(u"fallAsleep"_s);
    m_posture = Posture::Sleeping;
    m_effectTimer = 3.0f;
    m_task.remaining = 1.0e9f;
}

void Companion::wakeUp()
{
    if (m_posture == Posture::Sleeping) {
        m_posture = Posture::Standing;
        interruptTask(3.0f);
        perform(u"wake"_s);
    } else if (m_posture == Posture::Sitting) {
        m_posture = Posture::Standing;
    }
}

const AnimationClip* Companion::pickClip(const QString& slot)
{
    const auto* clips = m_character->clipsFor(slot);
    return clips ? (*clips)[static_cast<std::size_t>(m_random.index(static_cast<int>(clips->size())))] : nullptr;
}

// --- Behaviour --------------------------------------------------------------------------------

void Companion::interruptTask(float pause)
{
    m_body.walk(0.0f);
    m_task = {nullptr, pause, 0.0f, 0.0f};
}

void Companion::walkTowards(float x, float speed, float dt)
{
    const float k = m_body.pixelsPerUnit();
    const float distance = x - m_body.state().position.x;
    if (std::abs(distance) < 6.0f * k) {
        m_body.walk(0.0f);
        m_task.remaining = std::min(m_task.remaining, 0.1f);
        return;
    }
    m_direction = distance > 0.0f ? 1.0f : -1.0f;
    // Turn first, then set off.
    if (m_facing * m_direction < 0.2f) return;
    m_body.walk(m_direction * speed);
    m_task.stuck = std::abs(m_body.state().velocity.x) < speed * k * 0.15f ? m_task.stuck + dt : 0.0f;
    if (m_task.stuck > 0.8f) interruptTask(0.5f);
}

void Companion::beginTask(const Brain::Decision& decision, const World& world)
{
    using Kind = BehaviourRule::Kind;
    m_task = {decision.rule, decision.duration, 0.0f, 0.0f};
    if (!decision.rule) return;

    const float x = m_body.state().position.x;
    const float k = m_body.pixelsPerUnit();
    switch (decision.rule->kind) {
    case Kind::Idle: break;
    case Kind::Wander: {
        const DesktopSpace::Span span = world.desktop.openSpan(x, m_body.feet().y);
        const float half = m_character->physics.halfWidth * k;
        const float lo = span.left + half;
        const float hi = std::max(lo, span.right - half);
        const float distance = m_random.range(90.0f, 420.0f) * world.habits.wanderDistance * k;
        // Prefer the direction with more room so characters do not linger in corners.
        const float direction = m_random.chance((hi - x) / std::max(1.0f, hi - lo)) ? 1.0f : -1.0f;
        m_task.targetX = std::clamp(x + direction * distance, lo, hi);
        m_task.remaining = 30.0f * std::max(1.0f, world.habits.wanderDistance); // Ends on arrival.
        break;
    }
    case Kind::FollowCursor: break;
    case Kind::Action: {
        const auto& actions = decision.rule->actions;
        perform(actions[static_cast<std::size_t>(m_random.index(static_cast<int>(actions.size())))]);
        if (const AnimationClip* clip = m_mixer.current(ActionLayer)) m_task.remaining += clip->loop ? m_actionTime : clip->duration;
        break;
    }
    case Kind::Sit: m_posture = Posture::Sitting; break;
    case Kind::Sleep: {
        const float duration = decision.duration * world.habits.napLength;
        sleep();
        m_task = {decision.rule, duration, 0.0f, 0.0f};
        break;
    }
    }
}

void Companion::updateTask(float dt, const World& world)
{
    if (m_body.mode() != BodyMode::Grounded) return;
    if (!world.autonomy) {
        if (m_task.rule) interruptTask(1.0f);
        return;
    }
    const bool waiting = !m_task.rule || m_task.rule->kind == BehaviourRule::Kind::Idle;
    m_task.remaining -= waiting ? dt * world.habits.liveliness : dt;
    if (m_task.rule && m_posture == Posture::Standing) {
        const float speed = m_task.rule->speed * world.habits.walkSpeed;
        if (m_task.rule->kind == BehaviourRule::Kind::Wander) {
            walkTowards(m_task.targetX, speed, dt);
        } else if (m_task.rule->kind == BehaviourRule::Kind::FollowCursor && world.cursor) {
            const float x = m_body.state().position.x;
            const float gap = m_character->rig.width * 0.8f * m_body.pixelsPerUnit();
            walkTowards(world.cursor->x + (world.cursor->x > x ? -gap : gap), speed, dt);
        }
    }
    if (m_task.remaining > 0.0f || m_mixer.isPlaying(ActionLayer)) return;

    m_body.walk(0.0f);
    if (m_posture == Posture::Sleeping) {
        wakeUp();
        return;
    }
    m_posture = Posture::Standing;
    const Brain::Situation situation{
        .energy = m_mood.energy() * (world.habits.night ? kNightEnergy : 1.0f),
        .cursorAvailable = world.cursor.has_value() && world.cursorAwareness && world.habits.followCursor,
        .movementAllowed = world.habits.wander,
        .sleepAllowed = world.habits.naps,
        .actionsAllowed = world.habits.tricks};
    beginTask(m_brain.choose(situation, m_personality, m_random), world);
}

// --- Gaze, blinking and animation ---------------------------------------------------------------

void Companion::updateGaze(float dt, const World& world)
{
    const float k = m_body.pixelsPerUnit();
    if (world.cursor) {
        m_cursorStill = m_lastCursor && length(*world.cursor - *m_lastCursor) < 2.0f ? m_cursorStill + dt : 0.0f;
        m_lastCursor = world.cursor;
    }

    float rate = 9.0f;
    if (m_posture == Posture::Sleeping) {
        m_lookTarget = {0.0f, 0.25f};
        rate = 2.0f;
    } else if (m_body.mode() != BodyMode::Grounded) {
        const Vec2 v = rotated(m_body.state().velocity, -m_body.state().angle) / (k * 900.0f);
        m_lookTarget = {std::clamp(v.x, -0.8f, 0.8f), std::clamp(v.y, -0.7f, 0.7f)};
    } else {
        Vec2 target{};
        const float range = m_character->interaction.gazeRange * world.habits.noticeDistance * k;
        const Vec2 head = m_body.state().position - Vec2{0.0f, m_character->physics.halfHeight * 0.3f * k};
        const Vec2 offset = world.cursor ? *world.cursor - head : Vec2{};
        const bool interested = world.cursorAwareness && world.cursor && m_cursorStill < world.habits.attention && length(offset) < range * 2.2f;
        if (interested) {
            target = offset / range * 1.6f;
            if (const float len = length(target); len > 1.0f) target = target / len;
        } else {
            m_gazeTimer -= dt;
            if (m_gazeTimer <= 0.0f) {
                m_gazeTimer = m_random.range(1.2f, 4.5f);
                m_idleGaze = m_random.chance(0.45f) ? Vec2{} : Vec2{m_random.range(-0.85f, 0.85f), m_random.range(-0.5f, 0.35f)};
            }
            target = m_idleGaze;
        }
        if (m_baseSlot == u"walk" || m_baseSlot == u"run") target = {std::clamp(target.x * 0.35f + m_direction * 0.75f, -1.0f, 1.0f), target.y * 0.5f};
        m_lookTarget = target;
    }
    m_look = lerp(m_look, m_lookTarget, approachFactor(rate, dt));
    m_facing = lerp(m_facing, m_direction, approachFactor(11.0f, dt));
    if (std::abs(m_facing - m_direction) < 0.01f) m_facing = m_direction;
}

void Companion::updateBlink(float dt, const World& world)
{
    m_blinkTimer -= dt * world.habits.blinking;
    if (m_blinkTimer > 0.0f) return;
    const BlinkSettings& blink = m_character->blink;
    m_blinkTimer = m_random.chance(blink.doubleChance) ? 0.28f : m_random.range(blink.minInterval, blink.maxInterval);
    if (m_posture == Posture::Sleeping) return;
    for (const int layer : {BaseLayer, FaceLayer, ActionLayer})
        if (const AnimationClip* clip = m_mixer.current(layer); clip && clip->suppressBlink) return;
    if (const AnimationClip* clip = pickClip(u"blink"_s)) m_mixer.play(BlinkLayer, clip, {.restart = true});
}

QString Companion::baseSlot() const
{
    switch (m_body.mode()) {
    case BodyMode::Held: return u"held"_s;
    case BodyMode::Airborne:
        if (m_body.airTime() < 0.06f && !m_baseSlot.isEmpty()) return m_baseSlot;
        if (std::abs(m_body.state().spin) > 5.0f) return u"tumble"_s;
        return m_body.state().velocity.y < 0.0f ? u"rise"_s : u"fall"_s;
    case BodyMode::Grounded: break;
    }
    if (m_posture == Posture::Sleeping) return u"sleep"_s;
    if (m_posture == Posture::Sitting) return u"sit"_s;
    const float speed = std::abs(m_body.state().velocity.x) / m_body.pixelsPerUnit();
    if (speed > kRunSpeed) return u"run"_s;
    if (speed > 14.0f) return u"walk"_s;
    return u"idle"_s;
}

void Companion::updateAnimation(float dt, const World& world)
{
    if (const QString slot = baseSlot(); slot != m_baseSlot) {
        m_baseSlot = slot;
        m_mixer.play(BaseLayer, pickClip(slot), {.force = true});
    }
    if (const AnimationClip* clip = m_mixer.current(BaseLayer); clip && clip->strideLength > 0.0f) {
        // Match footsteps to ground speed so feet do not slide.
        const float speed = std::abs(m_body.state().velocity.x) / m_body.pixelsPerUnit();
        m_mixer.setSpeed(BaseLayer, std::clamp(speed * clip->duration / clip->strideLength, 0.4f, 2.5f));
    }

    const Emotion emotion = m_petTime > 0.0f ? Emotion::Happy : m_mood.emotion(m_posture == Posture::Sleeping);
    const auto* expression = emotion == Emotion::Neutral ? nullptr : m_character->clipsFor(u"emotion."_s + emotionName(emotion));
    if (expression) m_mixer.play(FaceLayer, expression->front(), {.force = true});
    else m_mixer.stop(FaceLayer);

    updateBlink(dt, world);
    if (const AnimationClip* action = m_mixer.current(ActionLayer); action && action->loop) {
        m_actionTime -= dt;
        if (m_actionTime <= 0.0f) m_mixer.stop(ActionLayer);
    }
    m_mixer.advance(dt);
    for (const QString& event : m_mixer.events()) handleAnimationEvent(event, world);
}

void Companion::emit(ParticleKind kind, Vec2 position, int count, const World& world)
{
    const Effects& effects = world.effects;
    const bool wanted = kind == ParticleKind::Heart  ? effects.hearts
                        : kind == ParticleKind::Dust ? effects.dust
                        : kind == ParticleKind::Star ? effects.stars
                                                     : effects.snoozes;
    if (!world.particles || !wanted) return;
    // Fractions become a chance of one more, so a single heart can still be made rarer.
    const float amount = static_cast<float>(std::max(1, count)) * effects.amount;
    const float whole = std::floor(amount);
    const int total = static_cast<int>(whole) + (amount > whole && m_random.chance(amount - whole) ? 1 : 0);
    m_particles.emit(kind, position, m_body.pixelsPerUnit(), total, m_random, effects.size);
}

void Companion::handleAnimationEvent(const QString& event, const World& world)
{
    // Events look like "name" or "name:number".
    const auto colon = event.indexOf(u':');
    const QStringView name = QStringView(event).left(colon < 0 ? event.size() : colon);
    const float amount = colon < 0 ? 0.0f : QStringView(event).mid(colon + 1).toFloat();
    const float k = m_body.pixelsPerUnit();
    const Vec2 centre = m_body.state().position;
    const Vec2 head = centre - Vec2{0.0f, m_character->physics.halfHeight * k};
    if (name == u"jump") m_body.jump(amount > 0.0f ? amount : 700.0f, 0.0f);
    else if (name == u"squash") m_body.nudge(amount);
    else if (name == u"hearts") emit(ParticleKind::Heart, head, static_cast<int>(amount), world);
    else if (name == u"stars") emit(ParticleKind::Star, head, static_cast<int>(amount), world);
    else if (name == u"dust") emit(ParticleKind::Dust, m_body.feet(), static_cast<int>(amount), world);
}

void Companion::reactToImpacts(const World& world)
{
    const float k = m_body.pixelsPerUnit();
    for (const Impact& impact : m_body.impacts()) {
        if (impact.surface != Impact::Surface::Floor) {
            if (impact.speed > 700.0f) m_mood.feel(Emotion::Surprised, 0.5f);
            continue;
        }
        if (impact.speed > kSoftLanding * 1.6f)
            emit(ParticleKind::Dust, {m_body.state().position.x, m_body.groundY() - 3.0f * k}, impact.speed > kHardLanding ? 8 : 4, world);
        if (impact.speed > kHardLanding) {
            m_mood.feel(Emotion::Surprised, 0.7f);
            emit(ParticleKind::Star, m_body.state().position - Vec2{0, m_character->physics.halfHeight * k}, 4, world);
        }
        if (impact.settled) {
            if (impact.speed > kSoftLanding || m_body.airTime() > 0.5f) perform(u"land"_s);
            m_task.remaining = std::max(m_task.remaining, 1.6f);
        }
    }
}

void Companion::update(float dt, const World& world)
{
    updateInteraction(world);
    if (m_body.mode() == BodyMode::Held) {
        if (world.cursor) m_body.dragTo(*world.cursor);
        m_heldTime += dt;
    }

    const bool asleep = m_posture == Posture::Sleeping;
    const bool moving = std::abs(m_body.state().velocity.x) > 5.0f;
    m_mood.advance(dt, asleep, moving, m_personality, world.habits.stamina);
    m_brain.advance(dt);
    updateTask(dt, world);

    m_body.advance(dt, world.desktop, world.physics);
    reactToImpacts(world);

    if (!world.desktop.isEmpty()) {
        const float scale = world.desktop.monitorNear(m_body.state().position).scale;
        // Resizing while held would move the body under the cursor, so wait until it is let go.
        if (scale != m_monitorScale && m_body.mode() != BodyMode::Held) {
            m_monitorScale = scale;
            m_body.setPixelsPerUnit(m_state.scale * m_monitorScale);
        }
    }

    m_effectTimer -= dt;
    if (m_petTime > 0.0f) {
        m_petTime -= dt;
        m_mood.petted(dt, m_personality);
        if (m_posture == Posture::Standing && m_task.rule) interruptTask(2.0f);
        if (m_effectTimer <= 0.0f) {
            emit(ParticleKind::Heart, m_body.state().position - Vec2{0, m_character->physics.halfHeight * 0.9f * m_body.pixelsPerUnit()}, 1, world);
            m_effectTimer = 0.45f;
        }
    } else if (m_posture == Posture::Sleeping && m_effectTimer <= 0.0f) {
        const float k = m_body.pixelsPerUnit();
        const Vec2 offset{m_character->physics.halfWidth * 0.55f * k, -m_character->physics.halfHeight * 0.55f * k};
        emit(ParticleKind::Snooze, m_body.state().position + offset, 1, world);
        m_effectTimer = 3.4f;
    }
    m_particles.advance(dt);
    m_shadows = world.shadows ? world.effects.shadow : 0.0f;

    updateGaze(dt, world);
    updateAnimation(dt, world);

    if (world.physics.secondaryMotion) {
        const float gravity = std::max(1.0f, m_character->physics.gravity);
        const Vec2 apparent = Vec2{0.0f, 1.0f} - m_body.accelerationUnits() / gravity;
        m_springs.advance(dt, (rotated(apparent, -m_body.state().angle) - Vec2{0.0f, 1.0f}) * world.physics.limbSwing);
    } else {
        m_springs.reset();
    }
}

Companion::Activity Companion::activity() const
{
    if (m_body.mode() != BodyMode::Grounded || !m_body.asleep() || m_interaction.pressed()) return Activity::Moving;
    const bool lively = !m_particles.isEmpty() || m_mixer.isPlaying(ActionLayer) || m_mixer.isPlaying(BlinkLayer) || !m_springs.settled()
                        || m_petTime > 0.0f || m_facing != m_direction || length(m_look - m_lookTarget) > 0.02f;
    if (m_posture == Posture::Sleeping && !m_mixer.isPlaying(ActionLayer) && m_petTime <= 0.0f) return Activity::Resting;
    return lively ? Activity::Lively : Activity::Idle;
}

void Companion::render(Vec2 origin, Mesh& mesh)
{
    m_mixer.evaluate(m_pose);
    applyFacing(m_character->rig.channels, m_facing, m_pose, m_poseScratch);

    const BodyState s = m_body.interpolated();
    const float k = m_body.pixelsPerUnit();
    RigFrame frame;
    frame.root = Affine::translation(-origin) * m_body.rigToDevice(s);
    frame.look = m_look;
    frame.ground = Vec2{s.position.x, m_body.groundY()} - origin;
    const float lowest = m_body.feet().y;
    const bool held = m_body.mode() == BodyMode::Held;
    frame.groundHeight = held ? 1.0e6f : std::max(0.0f, (m_body.groundY() - lowest) / k);
    frame.groundScale = k;
    frame.shadows = m_shadows;
    frame.swing = m_springs.angles();
    m_renderer.build(m_character->rig, m_pose, frame, mesh);
    m_particles.render(origin, extent(), mesh);
}

} // namespace deskbud
