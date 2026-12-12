#include "TestSupport.h"

#include "input/InteractionTracker.h"

using namespace deskbud;

class InputTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void quickClickIsAPoke()
    {
        InteractionTracker tracker;
        tracker.press({10, 10}, 0.0);
        QVERIFY(!tracker.move({12, 11}, 0.03));
        QVERIFY(!tracker.poll(0.1));
        const auto release = tracker.release({12, 11}, 0.12);
        QVERIFY(!release.wasDrag);
        QVERIFY(!tracker.pressed());
    }

    void movingStartsADragFromThePressPoint()
    {
        InteractionTracker tracker;
        tracker.press({10, 10}, 0.0);
        const auto start = tracker.move({30, 10}, 0.02);
        QVERIFY(start);
        QCOMPARE(*start, (Vec2{10, 10}));
        QVERIFY(!tracker.move({40, 10}, 0.04)); // Only reported once.
    }

    void holdingStillPicksUp()
    {
        InteractionTracker tracker;
        tracker.press({10, 10}, 0.0);
        QVERIFY(!tracker.poll(0.1));
        QVERIFY(tracker.poll(0.3));
    }

    void releaseVelocityUsesRecentMovement()
    {
        InteractionTracker tracker;
        tracker.press({0, 0}, 0.0);
        for (int i = 1; i <= 20; ++i) (void)tracker.move({i * 10.0f, 0}, i * 0.01);
        const auto release = tracker.release({200, 0}, 0.2);
        QVERIFY(release.wasDrag);
        QVERIFY2(std::abs(release.velocity.x - 1000.0f) < 60.0f, qPrintable(QString::number(release.velocity.x)));
    }

    void pausingBeforeReleaseDropsGently()
    {
        InteractionTracker tracker;
        tracker.press({0, 0}, 0.0);
        for (int i = 1; i <= 20; ++i) (void)tracker.move({i * 10.0f, 0}, i * 0.01);
        QCOMPARE(tracker.release({200, 0}, 0.8).velocity, Vec2{});
    }

    void strokingIsPettingButCrossingIsNot()
    {
        InteractionTracker strokes;
        bool petted = false;
        for (int i = 0; i < 60; ++i) petted = strokes.hover({30.0f * std::sin(static_cast<float>(i) * 0.25f), 0}, i * 0.016) || petted;
        QVERIFY(petted);

        InteractionTracker crossing;
        for (int i = 0; i < 60; ++i) QVERIFY(!crossing.hover({i * 8.0f, 0}, i * 0.016));
    }
};

QTEST_GUILESS_MAIN(InputTest)
#include "tst_input.moc"
