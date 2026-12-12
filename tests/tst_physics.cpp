#include "TestSupport.h"

#include "physics/BodySimulation.h"

using namespace deskbud;

namespace {

struct Landing { float seconds = 0.0f; float x = 0.0f; int floorHits = 0; float lowest = 0.0f; };

Landing simulateThrow(const DesktopSpace& desktop, float fps, Vec2 velocity, Vec2 start = {900, 300})
{
    BodySimulation body({}, 1.0f);
    body.placeFeet(start);
    body.grab(start - Vec2{0, 45});
    body.release(velocity, desktop, {});
    Landing result;
    while (!body.asleep() && result.seconds < 20.0f) {
        body.advance(1.0f / fps, desktop, {});
        result.seconds += 1.0f / fps;
        result.lowest = std::max(result.lowest, body.state().position.y);
        for (const Impact& hit : body.impacts()) result.floorHits += hit.surface == Impact::Surface::Floor ? 1 : 0;
    }
    result.x = body.feet().x;
    return result;
}

} // namespace

class PhysicsTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void fallsBouncesAndComesToRestOnTheTaskbar()
    {
        const DesktopSpace desktop = test::singleMonitor();
        BodySimulation body({}, 1.0f);
        body.placeFeet({500, 200});
        int hits = 0;
        float seconds = 0.0f;
        for (; !body.asleep() && seconds < 10.0f; seconds += 1.0f / 60) {
            body.advance(1.0f / 60, desktop, {});
            for (const Impact& i : body.impacts()) hits += i.surface == Impact::Surface::Floor ? 1 : 0;
        }
        QVERIFY(body.asleep());
        QVERIFY(seconds > 0.5f && seconds < 6.0f);
        QVERIFY(hits >= 2);
        QVERIFY(std::abs(body.feet().y - 1032.0f) < 1.0f);
        QCOMPARE(body.state().angle, 0.0f);
    }

    void sameResultAtEveryRefreshRate()
    {
        const DesktopSpace desktop = test::singleMonitor();
        const Landing reference = simulateThrow(desktop, 120, {700, -500});
        for (const float fps : {30.0f, 60.0f, 75.0f, 144.0f, 180.0f, 240.0f}) {
            const Landing other = simulateThrow(desktop, fps, {700, -500});
            QVERIFY2(std::abs(other.x - reference.x) < 3.0f, qPrintable(QString::number(other.x - reference.x)));
            QVERIFY(std::abs(other.seconds - reference.seconds) < 0.12f);
        }
    }

    void throwsAreClampedAndNeverTunnel()
    {
        const DesktopSpace desktop = test::singleMonitor();
        const PhysicsSettings settings;
        for (const Vec2 velocity : {Vec2{1e6f, 1e6f}, Vec2{-1e6f, -1e6f}, Vec2{0, 1e7f}, Vec2{-5e5f, 0}}) {
            BodySimulation body(settings, 1.0f);
            body.placeFeet({960, 500});
            body.grab({960, 450});
            body.release(velocity, desktop, {});
            QVERIFY(length(body.state().velocity) <= settings.maxSpeed * 1.01f);
            for (int i = 0; i < 900; ++i) {
                body.advance(1.0f / 60, desktop, {});
                const Vec2 p = body.state().position;
                QVERIFY(std::isfinite(p.x) && std::isfinite(p.y));
                QVERIFY2(p.x >= 0 && p.x <= 1920 && p.y <= 1032, qPrintable(QStringLiteral("%1, %2").arg(p.x).arg(p.y)));
            }
        }
    }

    void extremeSettingsStayOnScreenAndSettle()
    {
        const DesktopSpace desktop = test::singleMonitor();
        const PhysicsSettings settings;
        const PhysicsTuning wild{.gravity = 4, .throwStrength = 4, .bounce = 3, .wobble = 2.5f, .airResistance = 0, .grip = 0.1f, .tumble = 3, .topSpeed = 2};
        const PhysicsTuning slow{.gravity = 0.1f, .bounce = 0, .wobble = 0, .airResistance = 10, .grip = 3, .tumble = 0, .topSpeed = 0.2f};
        for (const PhysicsTuning& tuning : {wild, slow}) {
            BodySimulation body(settings, 1.0f);
            body.placeFeet({960, 500});
            body.grab({960, 450});
            body.release({9000, -9000}, desktop, tuning);
            QVERIFY(length(body.state().velocity) <= settings.maxSpeed * tuning.topSpeed * 1.01f);
            for (int i = 0; i < 60 * 60 && !body.asleep(); ++i) {
                body.advance(1.0f / 60, desktop, tuning);
                const Vec2 p = body.state().position;
                QVERIFY2(p.x >= 0 && p.x <= 1920 && p.y <= 1032, qPrintable(QStringLiteral("%1, %2").arg(p.x).arg(p.y)));
            }
            QVERIFY(body.asleep());
        }
    }

    void survivesLongStalls()
    {
        const DesktopSpace desktop = test::singleMonitor();
        BodySimulation body({}, 1.0f);
        body.placeFeet({500, 100});
        for (int i = 0; i < 100; ++i) body.advance(5.0f, desktop, {}); // E.g. waking from sleep.
        QVERIFY(body.feet().y <= 1033.0f);
    }

    void heldBodyFollowsTheCursor()
    {
        const DesktopSpace desktop = test::singleMonitor();
        BodySimulation body({}, 1.0f);
        body.placeFeet({500, 1032});
        const Vec2 grip = body.state().position - Vec2{0, 30};
        body.grab(grip);
        QCOMPARE(body.mode(), BodyMode::Held);
        body.dragTo({900, 400});
        for (int i = 0; i < 600; ++i) body.advance(1.0f / 60, desktop, {});
        // Hangs below the cursor from the point it was picked up by.
        QVERIFY(std::abs(body.state().position.x - 900.0f) < 2.0f);
        QVERIFY(std::abs(body.state().position.y - 430.0f) < 3.0f);
    }

    void walkingOffALedgeFalls()
    {
        const DesktopSpace desktop = test::unevenMonitors();
        BodySimulation body({}, 1.0f);
        body.placeFeet({2700, 1032});
        for (int i = 0; i < 120; ++i) body.advance(1.0f / 60, desktop, {});
        QVERIFY(std::abs(body.feet().y - 1032.0f) < 1.0f);
        body.walk(-120);
        bool fell = false;
        for (int i = 0; i < 400; ++i) {
            body.advance(1.0f / 60, desktop, {});
            fell = fell || body.mode() == BodyMode::Airborne;
        }
        QVERIFY(fell);
        QVERIFY(body.feet().x < 2560);
        QVERIFY(std::abs(body.feet().y - 1392.0f) < 1.5f);
    }

    void aTallerNeighbourIsAWall()
    {
        const DesktopSpace desktop = test::unevenMonitors();
        BodySimulation body({}, 1.0f);
        body.placeFeet({2400, 1392});
        body.walk(200);
        for (int i = 0; i < 600; ++i) body.advance(1.0f / 60, desktop, {});
        QVERIFY(body.feet().x < 2560);
        QVERIFY(std::abs(body.feet().y - 1392.0f) < 1.0f);
    }

    void throwCrossesBetweenMonitors()
    {
        const DesktopSpace desktop = test::unevenMonitors();
        const Landing landing = simulateThrow(desktop, 60, {2600, -600}, {2000, 500});
        QVERIFY2(landing.x > 2560, qPrintable(QString::number(landing.x)));
    }

    void desktopFloorsAndClamping()
    {
        const DesktopSpace desktop = test::unevenMonitors();
        QCOMPARE(desktop.floorBelow(100, 500), 1392.0f);
        QCOMPARE(desktop.floorBelow(3000, 500), 1032.0f);
        QCOMPARE(desktop.monitorNear({9000, 9000}).id, QStringLiteral("side"));
        const auto high = desktop.openSpan(100, 500);
        QCOMPARE(high.left, 0.0f);
        QCOMPARE(high.right, 4480.0f);
        const auto low = desktop.openSpan(100, 1392);
        QCOMPARE(low.right, 2560.0f);
        const Vec2 rescued = desktop.clampInside({-5000, 9000}, 50);
        QVERIFY(desktop.primary().workArea.contains(rescued));
    }

    void negativeCoordinatesWork()
    {
        const DesktopSpace desktop({test::monitor("left", {-1920, 200, 0, 1280}), test::monitor("main", {0, 0, 1920, 1080}, 48, true)});
        QCOMPARE(desktop.floorBelow(-500, 300), 1232.0f);
        BodySimulation body({}, 1.0f);
        body.placeFeet({-900, 400});
        for (int i = 0; i < 600; ++i) body.advance(1.0f / 60, desktop, {});
        QVERIFY(std::abs(body.feet().y - 1232.0f) < 1.0f);
    }

    void restingBodyNoticesTheFloorMoving()
    {
        BodySimulation body({}, 1.0f);
        body.placeFeet({500, 1032});
        for (int i = 0; i < 300; ++i) body.advance(1.0f / 60, test::singleMonitor(), {});
        QVERIFY(body.asleep());
        const DesktopSpace withoutTaskbar({test::monitor("main", {0, 0, 1920, 1080}, 0, true)});
        for (int i = 0; i < 300; ++i) body.advance(1.0f / 60, withoutTaskbar, {});
        QVERIFY(std::abs(body.feet().y - 1080.0f) < 1.0f);
        for (int i = 0; i < 300; ++i) body.advance(1.0f / 60, test::singleMonitor(), {});
        QVERIFY2(std::abs(body.feet().y - 1032.0f) < 1.0f, qPrintable(QString::number(body.feet().y)));
    }
};

QTEST_GUILESS_MAIN(PhysicsTest)
#include "tst_physics.moc"
