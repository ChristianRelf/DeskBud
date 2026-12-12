#include "behaviours/Brain.h"

#include "core/Math.h"

namespace deskbud {

Brain::Brain(std::span<const BehaviourRule> rules)
    : m_rules(rules), m_cooldowns(rules.size(), 0.0f), m_scores(rules.size(), 0.0f)
{
}

void Brain::advance(float dt)
{
    for (float& cooldown : m_cooldowns) cooldown = std::max(0.0f, cooldown - dt);
}

float Brain::score(const BehaviourRule& rule, const Situation& situation, const Personality& personality) const
{
    using Kind = BehaviourRule::Kind;
    const bool moves = rule.kind == Kind::Wander || rule.kind == Kind::FollowCursor;
    if (moves && !situation.movementAllowed) return 0.0f;
    if (rule.kind == Kind::FollowCursor && !situation.cursorAvailable) return 0.0f;
    if (rule.kind == Kind::Sleep && !situation.sleepAllowed) return 0.0f;
    if (rule.kind == Kind::Action && !situation.actionsAllowed) return 0.0f;

    float score = rule.weight;
    for (const auto& [trait, influence] : rule.traits) score *= personality.factor(trait, influence);
    if (rule.tiredness > 0.0f) {
        // Cubed so a slightly tired character rarely acts on it; 1 when half exhausted.
        const float tired = 1.0f - situation.energy;
        score *= lerp(1.0f, tired * tired * tired * 8.0f, clamp01(rule.tiredness));
    } else if (rule.tiredness < 0.0f) {
        score *= lerp(1.0f, situation.energy, clamp01(-rule.tiredness));
    }
    return std::max(0.0f, score);
}

Brain::Decision Brain::choose(const Situation& situation, const Personality& personality, Random& random)
{
    float total = 0.0f;
    for (std::size_t i = 0; i < m_rules.size(); ++i) {
        const BehaviourRule& rule = m_rules[i];
        float s = m_cooldowns[i] > 0.0f ? 0.0f : score(rule, situation, personality);
        if (&rule == m_last && rule.kind != BehaviourRule::Kind::Idle) s *= 0.3f;
        m_scores[i] = s;
        total += s;
    }
    if (total <= 0.0f) return {nullptr, 2.0f};

    float pick = random.range(0.0f, total);
    std::size_t chosen = 0;
    for (std::size_t i = 0; i < m_rules.size(); ++i) {
        if (m_scores[i] <= 0.0f) continue;
        chosen = i;
        if ((pick -= m_scores[i]) < 0.0f) break;
    }
    const BehaviourRule& rule = m_rules[chosen];
    m_cooldowns[chosen] = random.range(rule.cooldownMin, rule.cooldownMax);
    m_last = &rule;
    return {&rule, random.range(rule.durationMin, rule.durationMax)};
}

} // namespace deskbud
