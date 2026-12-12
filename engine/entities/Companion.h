#pragma once

#include "animation/AnimationMixer.h"
#include "behaviours/Brain.h"
#include "behaviours/Mood.h"
#include "core/Random.h"
#include "entities/CharacterDefinition.h"
#include "input/InteractionTracker.h"
#include "particles/ParticleSystem.h"
#include "physics/BodySimulation.h"
#include "physics/SpringBones.h"
#include "rendering/RigRenderer.h"

#include <optional>

namespace deskbud {

// How Buds behave when left to themselves.
struct Habits {
    float liveliness = 1.0f;  // Above 1 they idle for less time.
    float walkSpeed = 1.0f;
    bool followCursor = true;
    bool naps = true;
    bool night = false;       // Tires them as if they had been up all day.
};

// What a companion can perceive during one update.
struct World {
    const DesktopSpace& desktop;
    std::optional<Vec2> cursor;   // Absent when the platform cannot provide it.
    PhysicsTuning physics;
    bool autonomy = true;
    bool cursorAwareness = true;
    bool particles = true;
    Habits habits;
    bool shadows = true;
    double time = 0.0;            // Monotonic seconds.
};

// Values kept between sessions.
struct CompanionState {
    QString instanceId;
    QString characterId;
    QString monitorId;
    float relativeX = 0.5f;       // Position along the monitor's floor, 0..1.
    float scale = 1.0f;
    float energy = 0.85f;
    float affection = 0.3f;
};

// One living character: combines physics, animation, mood and behaviour into a drawable body.
class Companion {
public:
    enum class Posture { Standing, Sitting, Sleeping };
    // How often the companion needs to be redrawn.
    enum class Activity {
        Resting, // Breathing in its sleep.
        Idle,    // Breathing.
        Lively,  // Blinking, glancing, gesturing: smooth at 60 fps.
        Moving   // Crossing the screen, where every refresh shows.
    };

    Companion(CharacterPtr character, CompanionState state, std::uint32_t seed);

    void placeOnFloor(const DesktopSpace& desktop);   // Where the saved state says.
    void dropFrom(Vec2 feet, const DesktopSpace& desktop);

    void update(float dt, const World& world);
    // Appends the character to `mesh` relative to `origin`, both in device pixels.
    void render(Vec2 origin, Mesh& mesh);

    void pointerPressed(Vec2 position, const World& world);
    void pointerMoved(Vec2 position, const World& world);
    void pointerReleased(Vec2 position, const World& world);
    void pointerCancelled(const World& world);
    void doubleClicked(const World& world);

    bool perform(const QString& slot); // Plays an action; false when it cannot interrupt the current one.
    void sleep();
    void wakeUp();
    void setScale(float scale);
    // Switches to an edited version of its character without interrupting what it is doing.
    void adopt(CharacterPtr character);

    [[nodiscard]] const CharacterDefinition& character() const { return *m_character; }
    [[nodiscard]] const CompanionState& state() const { return m_state; }
    [[nodiscard]] CompanionState snapshot(const DesktopSpace& desktop) const;
    [[nodiscard]] Activity activity() const;
    [[nodiscard]] Posture posture() const { return m_posture; }
    [[nodiscard]] const Mood& mood() const { return m_mood; }
    [[nodiscard]] const BodySimulation& body() const { return m_body; }
    [[nodiscard]] const RigRenderer& renderer() const { return m_renderer; }
    [[nodiscard]] const AnimationMixer& mixer() const { return m_mixer; }
    [[nodiscard]] Vec2 centre() const { return m_body.interpolated().position; }
    // Side of the square that always contains the character, including deformation and effects.
    [[nodiscard]] float extent() const;

private:
    enum Layer { BaseLayer, FaceLayer, ActionLayer, BlinkLayer, LayerCount };

    struct Task {
        const BehaviourRule* rule = nullptr;
        float remaining = 1.5f;
        float targetX = 0.0f;
        float stuck = 0.0f;
    };

    void updateInteraction(const World& world);
    void startDrag(Vec2 position);
    void poke(const World& world);
    void updateTask(float dt, const World& world);
    void beginTask(const Brain::Decision& decision, const World& world);
    void walkTowards(float x, float speed, float dt);
    void updateGaze(float dt, const World& world);
    void updateAnimation(float dt, const World& world);
    void updateBlink(float dt);
    void reactToImpacts(const World& world);
    void handleAnimationEvent(const QString& event, const World& world);
    void interruptTask(float pause);
    [[nodiscard]] QString baseSlot() const;
    [[nodiscard]] const AnimationClip* pickClip(const QString& slot);
    [[nodiscard]] Vec2 toBodySpace(Vec2 position) const;

    CharacterPtr m_character;
    CompanionState m_state;
    Random m_random;
    Personality m_personality;
    Mood m_mood;
    Brain m_brain;
    BodySimulation m_body;
    SpringBones m_springs;
    AnimationMixer m_mixer;
    RigRenderer m_renderer;
    ParticleSystem m_particles;
    InteractionTracker m_interaction;

    Pose m_pose;
    std::vector<float> m_poseScratch;

    Posture m_posture = Posture::Standing;
    Task m_task;
    QString m_baseSlot;
    float m_monitorScale = 1.0f;

    Vec2 m_look;
    Vec2 m_lookTarget;
    Vec2 m_idleGaze;
    float m_gazeTimer = 0.0f;
    std::optional<Vec2> m_lastCursor;
    float m_cursorStill = 1000.0f;

    float m_direction = 1.0f;
    float m_facing = 1.0f;
    float m_blinkTimer = 2.0f;
    float m_petTime = 0.0f;
    float m_effectTimer = 0.0f;
    bool m_shadows = true;
    float m_heldTime = 0.0f;
};

} // namespace deskbud
