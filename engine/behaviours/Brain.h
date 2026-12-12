#pragma once

#include "behaviours/Personality.h"
#include "core/Random.h"

#include <QString>

#include <span>
#include <utility>
#include <vector>

namespace deskbud {

// One thing a character may choose to do on its own, loaded from its behaviour file.
struct BehaviourRule {
    enum class Kind { Idle, Wander, Action, Sit, Sleep, FollowCursor };

    QString id;
    Kind kind = Kind::Idle;
    float weight = 1.0f;
    std::vector<std::pair<Trait, float>> traits; // Influence of each trait on the score.
    float tiredness = 0.0f;                      // Above 0 favours low energy, below 0 favours high energy.
    float cooldownMin = 0.0f, cooldownMax = 0.0f;
    float durationMin = 2.0f, durationMax = 5.0f;
    float speed = 60.0f;                         // Units per second for movement.
    std::vector<QString> actions;                // Action slots to choose from.
};

// Utility-based decision making: scores every rule, then picks by weighted chance. Cooldowns and
// minimum durations stop characters flitting between behaviours.
class Brain {
public:
    explicit Brain(std::span<const BehaviourRule> rules);

    struct Situation {
        float energy = 1.0f;
        bool cursorAvailable = false;
        bool movementAllowed = true;
        bool sleepAllowed = true;
        bool actionsAllowed = true;
    };

    struct Decision {
        const BehaviourRule* rule = nullptr;
        float duration = 0.0f;
    };

    void advance(float dt);
    [[nodiscard]] Decision choose(const Situation& situation, const Personality& personality, Random& random);
    [[nodiscard]] float score(const BehaviourRule& rule, const Situation& situation, const Personality& personality) const;

private:
    std::span<const BehaviourRule> m_rules;
    std::vector<float> m_cooldowns;
    std::vector<float> m_scores;
    const BehaviourRule* m_last = nullptr;
};

} // namespace deskbud
