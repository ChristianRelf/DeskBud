#include "TestSupport.h"

#include "entities/Companion.h"

#include <set>

using namespace deskbud;
using namespace Qt::StringLiterals;

namespace {

// Drives a companion the way the runtime does, without a window.
struct Stage {
    DesktopSpace desktop = test::singleMonitor();
    Companion companion;
    double time = 100.0;
    bool autonomy = false;
    std::optional<Vec2> cursor;
    Habits habits;
    bool shadows = true;

    explicit Stage(std::uint32_t seed = 1, CompanionState state = {.relativeX = 0.5f}) : companion(test::bub(), std::move(state), seed)
    {
        companion.placeOnFloor(desktop);
    }
    World world() const { return {.desktop = desktop, .cursor = cursor, .autonomy = autonomy, .habits = habits, .shadows = shadows, .time = time}; }
    void run(float seconds, float fps = 60)
    {
        for (float t = 0; t < seconds; t += 1.0f / fps) {
            time += 1.0 / fps;
            companion.update(1.0f / fps, world());
        }
    }
};

} // namespace

class CompanionTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void undisturbedCompanionsGoQuiet()
    {
        Stage stage;
        int quiet = 0;
        stage.run(3);
        for (int i = 0; i < 600; ++i) {
            stage.run(1.0f / 60);
            quiet += stage.companion.activity() == Companion::Activity::Idle ? 1 : 0;
            QVERIFY(stage.companion.activity() != Companion::Activity::Moving);
        }
        QVERIFY2(quiet > 300, qPrintable(QString::number(quiet))); // The rest is blinking and glancing around.
    }

    void clickPokesWithoutPickingUp()
    {
        Stage stage;
        stage.run(1);
        const Vec2 spot = stage.companion.centre();
        stage.companion.pointerPressed(spot, stage.world());
        stage.run(0.08f);
        stage.companion.pointerReleased(spot, stage.world());
        stage.run(0.05f);
        QVERIFY(stage.companion.body().mode() != BodyMode::Held); // A startled companion may hop.
        const AnimationClip* clip = stage.companion.mixer().current(2);
        QVERIFY(clip);
        QVERIFY2(clip->id.startsWith(u"poke"), qPrintable(clip->id));
    }

    void dragAndThrowLandsSafely()
    {
        Stage stage;
        stage.run(1);
        Vec2 cursor = stage.companion.centre() - Vec2{0, 20};
        stage.companion.pointerPressed(cursor, stage.world());
        for (int i = 0; i < 40; ++i) {
            cursor += {-6, -12};
            stage.time += 1.0 / 60;
            stage.companion.pointerMoved(cursor, stage.world());
            stage.companion.update(1.0f / 60, stage.world());
        }
        QCOMPARE(stage.companion.body().mode(), BodyMode::Held);
        stage.companion.pointerReleased(cursor, stage.world());
        QCOMPARE(stage.companion.body().mode(), BodyMode::Airborne);
        QVERIFY(stage.companion.body().state().velocity.x < -100);
        stage.run(8);
        QCOMPARE(stage.companion.body().mode(), BodyMode::Grounded);
        QVERIFY(std::abs(stage.companion.body().feet().y - 1032.0f) < 1.5f);
    }

    void losingThePointerDropsInsteadOfThrowing()
    {
        Stage stage;
        stage.run(1);
        const Vec2 start = stage.companion.centre();
        stage.companion.pointerPressed(start, stage.world());
        stage.companion.pointerMoved(start - Vec2{0, 300}, stage.world());
        stage.run(0.5f);
        stage.companion.pointerCancelled(stage.world());
        QVERIFY(stage.companion.body().mode() != BodyMode::Held);
        stage.run(5);
        QCOMPARE(stage.companion.body().mode(), BodyMode::Grounded);
    }

    void autonomousLifeIsVariedAndStaysOnScreen()
    {
        Stage stage(5);
        stage.autonomy = true;
        std::set<QString> seen;
        float left = 1e9f, right = -1e9f;
        for (int i = 0; i < 60 * 60 * 10; ++i) {
            stage.run(1.0f / 60);
            for (const int layer : {0, 2})
                if (const AnimationClip* clip = stage.companion.mixer().current(layer)) seen.insert(clip->id);
            const Vec2 p = stage.companion.centre();
            left = std::min(left, p.x);
            right = std::max(right, p.x);
            QVERIFY(p.x > 0 && p.x < 1920 && p.y < 1032);
        }
        QVERIFY2(seen.size() >= 8, qPrintable(QString::number(seen.size())));
        QVERIFY(right - left > 400);
    }

    void sleepsAndWakes()
    {
        Stage stage;
        stage.run(1);
        stage.companion.sleep();
        stage.run(6);
        QCOMPARE(stage.companion.posture(), Companion::Posture::Sleeping);
        QCOMPARE(stage.companion.activity(), Companion::Activity::Resting);
        stage.companion.wakeUp();
        stage.run(3);
        QCOMPARE(stage.companion.posture(), Companion::Posture::Standing);
    }

    void restedCompanionsRarelyNap()
    {
        int slept = 0;
        for (std::uint32_t seed = 1; seed <= 60; ++seed) {
            Stage stage(seed);
            stage.autonomy = true;
            for (int second = 0; second < 60 && stage.companion.posture() != Companion::Posture::Sleeping; ++second) stage.run(1, 30);
            slept += stage.companion.posture() == Companion::Posture::Sleeping ? 1 : 0;
        }
        QVERIFY2(slept <= 6, qPrintable(QString::number(slept)));
    }

    void napsCanBeTurnedOff()
    {
        for (std::uint32_t seed = 1; seed <= 8; ++seed) {
            Stage stage(seed, {.relativeX = 0.5f, .energy = 0.05f});
            stage.autonomy = true;
            stage.habits = {.naps = false, .night = true};
            for (int second = 0; second < 120; ++second) {
                stage.run(1, 30);
                QVERIFY(stage.companion.posture() != Companion::Posture::Sleeping);
            }
        }
    }

    void nightMakesNapsMoreLikely()
    {
        const auto asleepWithin = [](bool night) {
            int slept = 0;
            for (std::uint32_t seed = 1; seed <= 40; ++seed) {
                Stage stage(seed);
                stage.autonomy = true;
                stage.habits.night = night;
                for (int second = 0; second < 180 && stage.companion.posture() != Companion::Posture::Sleeping; ++second) stage.run(1, 30);
                slept += stage.companion.posture() == Companion::Posture::Sleeping ? 1 : 0;
            }
            return slept;
        };
        const int day = asleepWithin(false);
        const int night = asleepWithin(true);
        QVERIFY2(night > day * 2, qPrintable(QStringLiteral("%1 by day, %2 by night").arg(day).arg(night)));
    }

    void shadowsCanBeTurnedOff()
    {
        const auto feetRow = [](bool shadows) {
            Stage stage;
            stage.shadows = shadows;
            stage.run(1);
            Mesh mesh;
            stage.companion.render({}, mesh);
            return std::ranges::count_if(mesh.vertices, [](const Vertex& v) { return v.a > 0; });
        };
        QVERIFY(feetRow(false) < feetRow(true));
    }

    void adoptingAnEditedCharacterKeepsTheBudInPlace()
    {
        Stage stage;
        stage.run(2);
        const Vec2 before = stage.companion.centre();
        const auto edited = loadCharacter(test::bubDirectory()); // A separate definition of the same Bud.
        QVERIFY(edited);
        stage.companion.adopt(*edited);
        stage.run(1);
        QVERIFY(length(stage.companion.centre() - before) < 3.0f);
        Mesh mesh;
        stage.companion.render({}, mesh);
        QVERIFY(!mesh.vertices.empty());
    }

    void snapshotRestoresPosition()
    {
        Stage first;
        first.companion.dropFrom({1500, 900}, first.desktop);
        first.run(5);
        Stage second(2, first.companion.snapshot(first.desktop));
        second.run(1);
        QVERIFY(std::abs(first.companion.centre().x - second.companion.centre().x) < 2.0f);
    }

    void everyMenuActionDrawsInsideItsWindow()
    {
        for (const MenuAction& action : test::bub()->menuActions) {
            Stage stage;
            stage.run(1);
            QVERIFY2(stage.companion.perform(action.slot), qPrintable(action.slot));
            for (int i = 0; i < 240; ++i) {
                stage.run(1.0f / 60);
                Mesh mesh;
                const float half = stage.companion.extent() * 0.5f;
                stage.companion.render(stage.companion.centre() - Vec2{half, half}, mesh);
                QVERIFY(!mesh.vertices.empty());
                QCOMPARE(mesh.vertices.size() % 3, 0u);
                for (const Vertex& v : mesh.vertices) {
                    QVERIFY(std::isfinite(v.x) && std::isfinite(v.y));
                    const bool clipped = v.x < 0 || v.y < 0 || v.x > 2 * half || v.y > 2 * half;
                    if (clipped && v.a > 8) QFAIL(qPrintable(QStringLiteral("%1 frame %2: (%3, %4) of %5, alpha %6").arg(action.slot).arg(i).arg(v.x).arg(v.y).arg(half).arg(v.a)));
                }
            }
        }
    }
};

QTEST_GUILESS_MAIN(CompanionTest)
#include "tst_companion.moc"
