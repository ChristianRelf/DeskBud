#include "TestSupport.h"

#include "assets/BudPackage.h"
#include "assets/ZipArchive.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QRandomGenerator>
#include <QTemporaryDir>

using namespace deskbud;
using namespace Qt::StringLiterals;

namespace {

CharacterFiles bubFiles()
{
    auto files = readCharacterFiles(test::bubDirectory());
    return files ? *files : CharacterFiles();
}

QByteArray archiveOf(const CharacterFiles& files)
{
    ArchiveEntries entries;
    for (const auto& [path, document] : files.documents) entries.emplace(path, QJsonDocument(document).toJson());
    return writeArchive(entries);
}

CharacterFiles waving()
{
    CharacterFiles pack{u"pack"_s, {}};
    pack.documents[u"manifest.json"_s] = {{"formatVersion"_L1, 1}, {"id"_L1, "test.pack"_L1}, {"name"_L1, "Waving"_L1}};
    pack.documents[u"animations/wave.json"_s] = {{"Big wave"_L1, QJsonObject{{"duration"_L1, 1}, {"tracks"_L1, QJsonObject{{"tentacle.rotation"_L1, 4}}}}}};
    return pack;
}

} // namespace

class PackageTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void archivesSurviveARoundTrip()
    {
        ArchiveEntries entries{{u"empty.json"_s, {}}, {u"a/short.json"_s, "x"}, {u"a/ünï.json"_s, "name"}};
        QByteArray repetitive, noise;
        for (int i = 0; i < 40000; ++i) repetitive += QByteArray::number(i % 97);
        for (int i = 0; i < 200000; ++i) noise += static_cast<char>(QRandomGenerator::global()->bounded(256));
        entries[u"long.json"_s] = repetitive;
        entries[u"noise.bin"_s] = noise;
        const QByteArray archive = writeArchive(entries);
        QVERIFY(archive.size() < repetitive.size() + noise.size());
        const auto read = readArchive(archive);
        QVERIFY2(read, read ? "" : qPrintable(read.error().message));
        QVERIFY(*read == entries);
    }

    void inflateUnderstandsEveryCompressionLevel()
    {
        QByteArray text;
        for (int i = 0; i < 9000; ++i) text += "Bud " + QByteArray::number(i * i) + (i % 7 ? " hops" : " sleeps\n");
        for (int level = 0; level <= 9; ++level) {
            const QByteArray wrapped = qCompress(text, level);
            const auto out = inflate(QByteArrayView(wrapped).sliced(6, wrapped.size() - 10), text.size());
            QVERIFY(out);
            QVERIFY(*out == text);
        }
    }

    void damagedArchivesNeverCrash()
    {
        const QByteArray good = archiveOf(bubFiles());
        QRandomGenerator random(7);
        for (int round = 0; round < 1500; ++round) {
            QByteArray bad = good;
            if (round % 3 == 0) bad.truncate(random.bounded(static_cast<int>(bad.size())));
            for (int i = 0, n = 1 + random.bounded(6); i < n && !bad.isEmpty(); ++i) bad[random.bounded(static_cast<int>(bad.size()))] = static_cast<char>(random.bounded(256));
            if (bad == good) continue;
            (void)parsePackage(bad, u"damaged"_s);
        }
        for (int round = 0; round < 3000; ++round) { // Straight into the decoder, without a checksum in the way.
            QByteArray noise(1 + random.bounded(200), '\0');
            for (char& c : noise) c = static_cast<char>(random.bounded(256));
            (void)inflate(noise, random.bounded(5000));
        }
    }

    void hostileNamesAreRefused_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("climbs out") << u"../../evil.json"_s;
        QTest::newRow("climbs inside") << u"animations/../../evil.json"_s;
        QTest::newRow("absolute") << u"/etc/passwd"_s;
        QTest::newRow("drive") << u"C:/Windows/evil.json"_s;
        QTest::newRow("backslash") << u"animations\\..\\evil.json"_s;
        QTest::newRow("alternate stream") << u"manifest.json:evil"_s;
        QTest::newRow("program") << u"setup.exe"_s;
        QTest::newRow("script") << u"behaviours/run.lua"_s;
        QTest::newRow("device") << u"animations/con.json"_s;
        QTest::newRow("folder too deep") << u"animations/more/walk.json"_s;
    }
    void hostileNamesAreRefused()
    {
        QFETCH(QString, name);
        ArchiveEntries entries;
        for (const auto& [path, document] : bubFiles().documents) entries.emplace(path, QJsonDocument(document).toJson());
        QVERIFY(parsePackage(writeArchive(entries), u"good"_s));
        entries[name] = "{}";
        QVERIFY(!parsePackage(writeArchive(entries), u"bad"_s));
    }

    void bombsAreRefused()
    {
        // Compresses to almost nothing and would unpack to more than is allowed.
        QVERIFY(!readArchive(writeArchive({{u"a.json"_s, QByteArray(9 * 1024 * 1024, ' ')}})));
        ArchiveEntries many;
        for (int i = 0; i < 10; ++i) many[u"%1.json"_s.arg(i)] = QByteArray(7 * 1024 * 1024, ' ');
        QVERIFY(!readArchive(writeArchive(many)));
        // Claims to be small but is not.
        QByteArray lying = writeArchive({{u"a.json"_s, QByteArray(1024 * 1024, ' ')}});
        const qsizetype directory = lying.lastIndexOf("PK\x01\x02");
        lying[directory + 24] = 10;
        lying[directory + 25] = lying[directory + 26] = 0;
        QVERIFY(!readArchive(lying));
    }

    void charactersCanBeShared()
    {
        QTemporaryDir directory;
        const QString path = directory.filePath(u"Bub.deskbud"_s);
        const CharacterFiles files = bubFiles();
        QVERIFY(writePackage(files, path));
        const auto package = readPackage(path);
        QVERIFY2(package, package ? "" : qPrintable(package.error().message));
        QCOMPARE(package->kind, BudPackage::Kind::Character);
        QVERIFY(package->files == files);
    }

    void animationsNeedNoParticularCharacter()
    {
        const auto package = parsePackage(archiveOf(waving()), u"waving"_s);
        QVERIFY2(package, package ? "" : qPrintable(package.error().message));
        QCOMPARE(package->kind, BudPackage::Kind::Animations);
    }

    void brokenAnimationsAreRefused()
    {
        CharacterFiles empty = waving();
        empty.documents.erase(u"animations/wave.json"_s);
        QVERIFY(!parsePackage(archiveOf(empty), u"empty"_s));

        CharacterFiles wrong = waving();
        wrong.documents[u"animations/wave.json"_s] = {{"Big wave"_L1, QJsonObject{{"duration"_L1, -1}}}};
        QVERIFY(!parsePackage(archiveOf(wrong), u"wrong"_s));

        CharacterFiles future = waving();
        future.documents[u"manifest.json"_s]["formatVersion"_L1] = 99;
        QVERIFY(!parsePackage(archiveOf(future), u"future"_s));
    }

    void shippedPacksFitBub()
    {
        const QDir root(QStringLiteral(DESKBUD_RESOURCES "/animations"));
        const QStringList folders = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        QVERIFY(folders.size() >= 3);
        for (const QString& folder : folders) {
            const auto pack = readAnimationPack(root.filePath(folder));
            QVERIFY2(pack, qPrintable(folder));
            CharacterFiles dressed = bubFiles();
            for (const auto& [path, document] : pack->documents)
                if (path != u"manifest.json") dressed.documents[path] = document;
            const auto loaded = loadCharacter(dressed); // Every track must name one of Bub's parts.
            QVERIFY2(loaded, loaded ? "" : qPrintable(loaded.error().message));
        }
    }
};

QTEST_GUILESS_MAIN(PackageTest)
#include "tst_package.moc"
