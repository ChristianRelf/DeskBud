#include "TestSupport.h"

#include "behaviours/Brain.h"
#include "behaviours/Mood.h"

#include <map>

using namespace deskbud;
using namespace Qt::StringLiterals;
using Kind = BehaviourRule::Kind;

namespace {

BehaviourRule rule(const char* id, Kind kind, float weight = 1.0f)
{
    BehaviourRule r;
    r.id = QString::fromLatin1(id);
    r.kind = kind;
    r.weight = weight;
    return r;
}

std::map<QString, int> tally(const std::vector<BehaviourRule>& rules, const Brain::Situation& situation, const Personality& personality)
{
    Brain brain(rules);
    Random random(7);
    std::map<QString, int> counts;
    for (int i = 0; i < 3000; ++i) {
        brain.advance(100.0f);
        if (const auto decision = brain.choose(situation, personality, random); decision.rule) ++counts[decision.rule->id];
    }
    return counts;
}

} // namespace

class BehaviourTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void traitNamesRoundTrip()
    {
        for (int i = 0; i < static_cast<int>(Trait::Count); ++i) QCOMPARE(traitFromName(traitName(static_cast<Trait>(i))), static_cast<Trait>(i));
        QVERIFY(!traitFromName(u"hunger"));
    }

    void averageTraitsHaveNoInfluence()
    {
        Personality p;
        QCOMPARE(p.factor(Trait::Energy, 3.0f), 1.0f);
        p[Trait::Energy] = 100;
        QCOMPARE(p.factor(Trait::Energy, 1.0f), 2.0f);
        p[Trait::Energy] = 0;
        QVERIFY(p.factor(Trait::Energy, 5.0f) > 0.0f);
    }

    void personalityShiftsChoices()
    {
        std::vector<BehaviourRule> rules{rule("idle", Kind::Idle), rule("wander", Kind::Wander), rule("sit", Kind::Sit)};
        rules[1].traits = {{Trait::Energy, 1.0f}};
        rules[2].traits = {{Trait::Laziness, 1.0f}};
        Personality energetic, lazy;
        energetic[Trait::Energy] = 100;
        energetic[Trait::Laziness] = 5;
        lazy[Trait::Energy] = 5;
        lazy[Trait::Laziness] = 100;
        auto active = tally(rules, {}, energetic);
        auto slow = tally(rules, {}, lazy);
        QVERIFY(active[u"wander"_s] > 2 * slow[u"wander"_s]);
        QVERIFY(slow[u"sit"_s] > 2 * active[u"sit"_s]);
    }

    void tirednessLeadsToSleep()
    {
        std::vector<BehaviourRule> rules{rule("idle", Kind::Idle), rule("sleep", Kind::Sleep)};
        rules[1].tiredness = 1.0f;
        auto fresh = tally(rules, {.energy = 1.0f}, {});
        auto tired = tally(rules, {.energy = 0.1f}, {});
        QCOMPARE(fresh[u"sleep"_s], 0);
        QVERIFY(tired[u"sleep"_s] > 1000);
    }

    void cooldownsAndCapabilitiesAreRespected()
    {
        std::vector<BehaviourRule> rules{rule("dance", Kind::Action), rule("follow", Kind::FollowCursor), rule("wander", Kind::Wander)};
        rules[0].cooldownMin = rules[0].cooldownMax = 30.0f;
        Brain brain(rules);
        Random random(3);
        const Brain::Situation still{.cursorAvailable = false, .movementAllowed = false};
        QCOMPARE(brain.choose(still, {}, random).rule, &rules[0]);
        QCOMPARE(brain.choose(still, {}, random).rule, nullptr);
        brain.advance(31.0f);
        QCOMPARE(brain.choose(still, {}, random).rule, &rules[0]);
        QCOMPARE(brain.score(rules[1], {.cursorAvailable = false}, {}), 0.0f);
        QVERIFY(brain.score(rules[1], {.cursorAvailable = true}, {}) > 0.0f);
    }

    void pokingAnnoysAndForgives()
    {
        Mood mood;
        for (int i = 0; i < 12; ++i) mood.poked({});
        for (int i = 0; i < 180; ++i) mood.advance(1.0f / 60, false, false, {}); // Let the immediate surprise pass.
        QCOMPARE(mood.emotion(false), Emotion::Annoyed);
        for (int i = 0; i < 120; ++i) mood.advance(1.0f, false, false, {});
        QVERIFY(mood.emotion(false) != Emotion::Annoyed);
    }

    void pettingBuildsAffection()
    {
        Mood mood;
        const float before = mood.affection();
        for (int i = 0; i < 300; ++i) mood.petted(1.0f / 60, {});
        QVERIFY(mood.affection() > before);
        QCOMPARE(mood.emotion(false), Emotion::Happy);
        QVERIFY(mood.affection() <= 1.0f);
    }

    void sleepRestoresEnergy()
    {
        Mood mood;
        mood.restore(0.2f, 0.3f);
        for (int i = 0; i < 60; ++i) mood.advance(1.0f, true, false, {});
        QVERIFY(mood.energy() > 0.2f);
        QCOMPARE(mood.emotion(true), Emotion::Sleeping);
    }
};

QTEST_GUILESS_MAIN(BehaviourTest)
#include "tst_behaviour.moc"
