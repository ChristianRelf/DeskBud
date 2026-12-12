#include "behaviours/Mood.h"

#include "core/Math.h"

#include <array>

namespace deskbud {

QString emotionName(Emotion emotion)
{
    static constexpr std::array names{"neutral", "happy", "excited", "curious", "bored", "tired",
                                      "sleeping", "annoyed", "sad", "playful", "surprised"};
    return QString::fromLatin1(names[static_cast<std::size_t>(emotion)]);
}

void Mood::advance(float dt, bool asleep, bool moving, const Personality& personality, float stamina)
{
    if (asleep) {
        m_energy += dt / 240.0f;
    } else {
        // Roughly 25 minutes from rested to sleepy, sooner when lazy or active.
        m_energy -= dt / (1500.0f * stamina) * personality.factor(Trait::Laziness, 0.5f) * (moving ? 1.6f : 1.0f);
    }
    m_energy = clamp01(m_energy);
    m_annoyance = std::max(0.0f, m_annoyance - dt / 14.0f);
    m_joy = std::max(0.0f, m_joy - dt / 20.0f);
    m_reactionTime = std::max(0.0f, m_reactionTime - dt);
}

void Mood::poked(const Personality& personality, float patience)
{
    m_annoyance = clamp01(m_annoyance + 0.17f / patience * personality.factor(Trait::Irritability, 0.7f));
    m_joy *= 0.8f;
}

void Mood::petted(float dt, const Personality& personality)
{
    const float gain = personality.factor(Trait::Affection, 0.5f);
    m_joy = clamp01(m_joy + dt * 0.8f * gain);
    m_affection = clamp01(m_affection + dt * 0.01f * gain);
    m_annoyance = std::max(0.0f, m_annoyance - dt * 0.6f);
}

void Mood::feel(Emotion emotion, float seconds)
{
    m_reaction = emotion;
    m_reactionTime = seconds;
}

Emotion Mood::emotion(bool asleep) const
{
    if (asleep) return Emotion::Sleeping;
    if (m_reactionTime > 0.0f) return m_reaction;
    if (m_annoyance > 0.45f) return Emotion::Annoyed;
    if (m_joy > 0.3f) return Emotion::Happy;
    if (m_energy < 0.18f) return Emotion::Tired;
    return Emotion::Neutral;
}

void Mood::restore(float energy, float affection)
{
    m_energy = clamp01(energy);
    m_affection = clamp01(affection);
}

} // namespace deskbud
