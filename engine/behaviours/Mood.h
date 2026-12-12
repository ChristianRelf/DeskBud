#pragma once

#include "behaviours/Personality.h"

#include <QString>

namespace deskbud {

enum class Emotion { Neutral, Happy, Excited, Curious, Bored, Tired, Sleeping, Annoyed, Sad, Playful, Surprised };

[[nodiscard]] QString emotionName(Emotion emotion);

// Slow-moving feelings that colour behaviour. Nothing here declines while DeskBud is closed.
class Mood {
public:
    void advance(float dt, bool asleep, bool moving, const Personality& personality, float stamina = 1.0f);

    void poked(const Personality& personality, float patience = 1.0f);
    void petted(float dt, const Personality& personality);
    void feel(Emotion emotion, float seconds); // Short-lived reaction shown over the underlying mood.

    [[nodiscard]] Emotion emotion(bool asleep) const;
    [[nodiscard]] float energy() const { return m_energy; }
    [[nodiscard]] float annoyance() const { return m_annoyance; }
    [[nodiscard]] float affection() const { return m_affection; }
    void restore(float energy, float affection);

private:
    float m_energy = 0.85f;
    float m_annoyance = 0.0f;
    float m_joy = 0.0f;
    float m_affection = 0.3f;
    Emotion m_reaction = Emotion::Neutral;
    float m_reactionTime = 0.0f;
};

} // namespace deskbud
