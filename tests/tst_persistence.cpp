#include "TestSupport.h"

#include "ipc/SingleInstance.h"
#include "persistence/Database.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUuid>

#include <atomic>
#include <thread>

using namespace deskbud;
using namespace Qt::StringLiterals;

class PersistenceTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void settingsSurviveReopening()
    {
        QTemporaryDir directory;
        const QString path = directory.filePath(u"nested/deskbud.db"_s);
        Settings changed;
        changed.clickThrough = true;
        changed.frameLimit = 60;
        changed.gravity = 1.75;
        {
            auto db = Database::open(path);
            QVERIFY2(db.has_value(), db ? "" : qPrintable(db.error().message));
            QCOMPARE((*db)->loadSettings(), Settings{});
            QVERIFY((*db)->saveSettings(changed));
        }
        auto db = Database::open(path);
        QVERIFY(db.has_value());
        QCOMPARE((*db)->loadSettings(), changed);
    }

    void invalidSettingValuesAreIgnored()
    {
        Settings settings;
        QVERIFY(!settings.assign(u"physics.gravity"_s, u"heavy"_s));
        QVERIFY(!settings.assign(u"physics.gravity"_s, 1e9));
        QVERIFY(!settings.assign(u"desktop.alwaysOnTop"_s, 3));
        QVERIFY(!settings.assign(u"unknown.key"_s, true));
        QCOMPARE(settings, Settings{});
        QVERIFY(settings.assign(u"physics.gravity"_s, 2.0));
        QCOMPARE(settings.gravity, 2.0);
    }

    void nightMayCrossMidnight()
    {
        Settings settings; // 22 to 6
        QVERIFY(settings.isNight(22) && settings.isNight(0) && settings.isNight(5));
        QVERIFY(!settings.isNight(6) && !settings.isNight(21));
        settings.nightStart = 1;
        settings.nightEnd = 9;
        QVERIFY(settings.isNight(1) && settings.isNight(8));
        QVERIFY(!settings.isNight(0) && !settings.isNight(9));
        settings.nightEnd = 1;
        for (int hour = 0; hour < 24; ++hour) QVERIFY(!settings.isNight(hour));
    }

    void everySettingRoundTripsThroughJson()
    {
        Settings changed;
        // The lowest allowed value of each number and the opposite of each switch.
        Settings::forEach(changed, [](const char*, auto& field, double min, double) {
            if constexpr (std::is_same_v<std::remove_cvref_t<decltype(field)>, bool>) field = !field;
            else field = static_cast<std::remove_cvref_t<decltype(field)>>(min);
        });
        Settings restored;
        const QJsonObject json = changed.toJson();
        for (auto it = json.begin(); it != json.end(); ++it) QVERIFY2(restored.assign(it.key(), it.value()), qPrintable(it.key()));
        QCOMPARE(restored, changed);
    }

    void companionsKeepOrderAndValues()
    {
        auto db = Database::open(u":memory:"_s);
        QVERIFY(db.has_value());
        std::vector<CompanionState> saved;
        for (int i = 0; i < 4; ++i)
            saved.push_back({.instanceId = QString::number(9 - i), .characterId = u"deskbud.bub"_s, .monitorId = u"main"_s,
                             .relativeX = 0.2f * static_cast<float>(i), .scale = 1.5f, .energy = 0.4f, .affection = 0.9f});
        QVERIFY((*db)->saveCompanions(saved));
        QVERIFY((*db)->saveCompanions(saved)); // Replaces rather than appends.
        const auto loaded = (*db)->loadCompanions();
        QCOMPARE(loaded.size(), saved.size());
        for (std::size_t i = 0; i < saved.size(); ++i) {
            QCOMPARE(loaded[i].instanceId, saved[i].instanceId);
            QCOMPARE(loaded[i].monitorId, saved[i].monitorId);
            QCOMPARE(loaded[i].relativeX, saved[i].relativeX);
            QCOMPARE(loaded[i].scale, saved[i].scale);
            QCOMPARE(loaded[i].affection, saved[i].affection);
        }
    }

    void corruptDatabaseIsReported()
    {
        QTemporaryDir directory;
        const QString path = directory.filePath(u"deskbud.db"_s);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray(8192, 'x'));
        file.close();
        QVERIFY(!Database::open(path));
    }

    void secondInstanceDeliversItsCommands()
    {
        const QString name = u"deskbud-test-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
        SingleInstance first(name);
        QVERIFY(first.claim({}));
        QSignalSpy received(&first, &SingleInstance::commandReceived);
        std::atomic<bool> claimed = true;
        std::thread other([&] { // Stands in for a second process.
            SingleInstance second(name);
            claimed = second.claim({u"recover"_s, u"spawn deskbud.bub"_s});
        });
        const bool arrived = QTest::qWaitFor([&] { return received.size() >= 2; }, 5000);
        other.join();
        QVERIFY(arrived);
        QVERIFY(!claimed);
        QCOMPARE(received.at(0).at(0).toString(), u"recover"_s);
        QCOMPARE(received.at(1).at(0).toString(), u"spawn deskbud.bub"_s);
    }
};

QTEST_GUILESS_MAIN(PersistenceTest)
#include "tst_persistence.moc"
