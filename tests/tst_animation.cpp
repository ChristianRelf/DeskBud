#include "TestSupport.h"

#include "animation/AnimationMixer.h"

using namespace deskbud;
using namespace Qt::StringLiterals;

namespace {

ChannelLayout layoutOf(int channels)
{
    return {std::vector<float>(static_cast<std::size_t>(channels), 0.0f), {}, {}};
}

AnimationClip constant(const char* id, int channel, float value, bool loop, int priority = 0)
{
    AnimationClip clip;
    clip.id = QString::fromLatin1(id);
    clip.loop = loop;
    clip.priority = priority;
    clip.fadeIn = clip.fadeOut = 0.2f;
    clip.tracks.push_back({channel, {{0.0f, value, {}}}});
    return clip;
}

} // namespace

class AnimationTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void everyEasingStartsAndEndsExactly()
    {
        using Type = Easing::Type;
        for (const Type type : {Type::Linear, Type::EaseIn, Type::EaseOut, Type::EaseInOut, Type::Elastic, Type::Bounce}) {
            const Easing easing{type};
            QVERIFY(std::abs(easing.evaluate(0.0f)) < 1e-3f);
            QVERIFY(std::abs(easing.evaluate(1.0f) - 1.0f) < 1e-3f);
        }
        for (const Easing& easing : {Easing::bezier(0.2f, 0.9f, 0.3f, 1.2f), Easing::spring(0.3f, 3)}) {
            QVERIFY(std::abs(easing.evaluate(0.0f)) < 1e-3f);
            QVERIFY(std::abs(easing.evaluate(1.0f) - 1.0f) < 1e-3f);
        }
    }

    void bezierMatchesLinearWhenHandlesAreLinear()
    {
        const Easing easing = Easing::bezier(1.0f / 3, 1.0f / 3, 2.0f / 3, 2.0f / 3);
        for (float t = 0.0f; t <= 1.0f; t += 0.1f) QVERIFY(std::abs(easing.evaluate(t) - t) < 2e-3f);
    }

    void unknownEasingNamesAreRejected() { QVERIFY(!Easing::fromName(u"wobbly")); }

    void tracksInterpolateAndHoldTheirEnds()
    {
        const AnimationTrack track{0, {{1.0f, 10.0f, {Easing::Type::Linear}}, {3.0f, 30.0f, {Easing::Type::Step}}, {4.0f, 5.0f, {}}}};
        QCOMPARE(track.sample(0.0f), 10.0f);
        QCOMPARE(track.sample(2.0f), 20.0f);
        QCOMPARE(track.sample(3.9f), 30.0f);
        QCOMPARE(track.sample(9.0f), 5.0f);
    }

    void transitionsNeverPop()
    {
        const ChannelLayout layout = layoutOf(1);
        AnimationMixer mixer(layout, 1);
        const AnimationClip low = constant("low", 0, 0.0f, true), high = constant("high", 0, 10.0f, true);
        Pose pose;
        mixer.play(0, &low);
        for (int i = 0; i < 60; ++i) mixer.advance(1.0f / 60);
        mixer.play(0, &high);
        float previous = 0.0f;
        for (int i = 0; i < 40; ++i) {
            if (i == 6) mixer.play(0, &low); // Interrupt halfway: the pose must carry on from where it is.
            mixer.advance(1.0f / 60);
            mixer.evaluate(pose);
            QVERIFY2(std::abs(pose.values[0] - previous) < 1.6f, qPrintable(QString::number(pose.values[0] - previous)));
            previous = pose.values[0];
        }
        QCOMPARE(previous, 0.0f);
    }

    void layersOnlyOverrideTheirOwnChannels()
    {
        const ChannelLayout layout = layoutOf(2);
        AnimationMixer mixer(layout, 2);
        const AnimationClip walk = constant("walk", 0, 3.0f, true), wave = constant("wave", 1, 7.0f, true);
        mixer.play(0, &walk);
        mixer.play(1, &wave);
        for (int i = 0; i < 60; ++i) mixer.advance(1.0f / 60);
        Pose pose;
        mixer.evaluate(pose);
        QCOMPARE(pose.values[0], 3.0f);
        QCOMPARE(pose.values[1], 7.0f);
    }

    void priorityAndInterruptibility()
    {
        const ChannelLayout layout = layoutOf(1);
        AnimationMixer mixer(layout, 1);
        const AnimationClip minor = constant("minor", 0, 1, false, 0), major = constant("major", 0, 2, false, 5);
        AnimationClip stubborn = constant("stubborn", 0, 3, false, 5);
        stubborn.interruptible = false;
        QVERIFY(mixer.play(0, &major));
        QVERIFY(!mixer.play(0, &minor));
        QCOMPARE(mixer.current(0), &major);
        QVERIFY(mixer.play(0, &stubborn));
        QVERIFY(!mixer.play(0, &major));
        QVERIFY(mixer.play(0, &minor, {.force = true}));
    }

    void oneShotsFinishAndFireEventsOnce()
    {
        const ChannelLayout layout = layoutOf(1);
        AnimationMixer mixer(layout, 1);
        AnimationClip clip = constant("hop", 0, 1, false);
        clip.duration = 0.5f;
        clip.events = {{0.0f, u"start"_s}, {0.25f, u"jump:400"_s}};
        mixer.play(0, &clip);
        QStringList events;
        int finished = 0;
        for (int i = 0; i < 60; ++i) {
            mixer.advance(1.0f / 60);
            for (const QString& e : mixer.events()) events << e;
            finished += static_cast<int>(mixer.finished().size());
        }
        QCOMPARE(events, (QStringList{u"start"_s, u"jump:400"_s}));
        QCOMPARE(finished, 1);
        QVERIFY(!mixer.isPlaying(0));
    }

    void loopsWrapAndRepeatEvents()
    {
        const ChannelLayout layout = layoutOf(1);
        AnimationMixer mixer(layout, 1);
        AnimationClip clip = constant("walk", 0, 1, true);
        clip.duration = 0.5f;
        clip.events = {{0.1f, u"step"_s}};
        mixer.play(0, &clip);
        int steps = 0;
        for (int i = 0; i < 120; ++i) {
            mixer.advance(1.0f / 60);
            steps += static_cast<int>(mixer.events().size());
        }
        QCOMPARE(steps, 4);
        QVERIFY(mixer.time(0) < clip.duration);
    }

    void mirroringTwiceRestoresThePose()
    {
        const ChannelLayout& layout = test::bub()->rig.channels;
        Pose pose;
        pose.reset(layout);
        for (std::size_t i = 0; i < pose.values.size(); ++i) pose.values[i] += static_cast<float>(i % 7) * 0.1f;
        const std::vector<float> before = pose.values;
        std::vector<float> scratch;
        applyFacing(layout, -1.0f, pose, scratch);
        QVERIFY(pose.values != before);
        applyFacing(layout, -1.0f, pose, scratch);
        for (std::size_t i = 0; i < before.size(); ++i) QVERIFY(std::abs(pose.values[i] - before[i]) < 1e-5f);
    }
};

QTEST_GUILESS_MAIN(AnimationTest)
#include "tst_animation.moc"
