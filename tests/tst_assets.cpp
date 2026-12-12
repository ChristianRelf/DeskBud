#include "TestSupport.h"

#include "assets/CharacterLibrary.h"

#include <QDirIterator>
#include <QTemporaryDir>

using namespace deskbud;
using namespace Qt::StringLiterals;

namespace {

void copyTree(const QString& from, const QString& to)
{
    QDirIterator it(from, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString source = it.next();
        const QString target = to + u'/' + QDir(from).relativeFilePath(source);
        QDir().mkpath(QFileInfo(target).path());
        QVERIFY(QFile::copy(source, target));
        QFile::setPermissions(target, QFile::ReadOwner | QFile::WriteOwner);
    }
}

void write(const QString& path, const QByteArray& content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(content);
}

} // namespace

class AssetsTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void bubLoadsCompletely()
    {
        const CharacterPtr bub = test::bub();
        QCOMPARE(bub->id, u"deskbud.bub"_s);
        for (const char16_t* part : {u"body.x", u"eye_left.y", u"eye_right.y", u"arm_left.rotation", u"foot_right.y", u"cheek_left.opacity"})
            QVERIFY2(bub->rig.channelIndex(QString::fromUtf16(part)) >= 0, qPrintable(QString::fromUtf16(part)));
        for (const char16_t* slot : {u"idle", u"walk", u"run", u"held", u"fall", u"land", u"sit", u"sleep", u"poke", u"blink", u"emotion.excited"})
            QVERIFY2(bub->clipsFor(QString::fromUtf16(slot)), qPrintable(QString::fromUtf16(slot)));
        QVERIFY(!bub->behaviours.empty());
        QVERIFY(!bub->menuActions.empty());
        QVERIFY(!bub->clipsFor(u"teleport"_s));
    }

    void invalidCharactersAreRejected_data()
    {
        QTest::addColumn<QString>("file");
        QTest::addColumn<QByteArray>("content");
        QTest::newRow("broken json") << u"rig.json"_s << QByteArray("{ nope");
        QTest::newRow("empty rig") << u"rig.json"_s << QByteArray(R"({"size":[100,100],"components":[]})");
        QTest::newRow("absurd size") << u"rig.json"_s << QByteArray(R"({"size":[1e9,100],"components":[{"id":"a"}]})");
        QTest::newRow("unknown parent") << u"rig.json"_s << QByteArray(R"({"size":[100,100],"components":[{"id":"a","parent":"ghost"}]})");
        QTest::newRow("parent loop") << u"rig.json"_s
                                     << QByteArray(R"({"size":[100,100],"components":[{"id":"a","parent":"b"},{"id":"b","parent":"a"}]})");
        QTest::newRow("duplicate id") << u"rig.json"_s << QByteArray(R"({"size":[100,100],"components":[{"id":"a"},{"id":"a"}]})");
        QTest::newRow("future format") << u"manifest.json"_s << QByteArray(R"({"formatVersion":999,"id":"x.y","name":"X"})");
        QTest::newRow("missing id") << u"manifest.json"_s << QByteArray(R"({"formatVersion":1,"name":"X"})");
        QTest::newRow("unknown track") << u"animations/idle.json"_s << QByteArray(R"({"breathe":{"tracks":{"tail.x":1}}})");
        QTest::newRow("keys out of order") << u"animations/idle.json"_s << QByteArray(R"({"breathe":{"tracks":{"body.x":[[1,0],[0,1]]}}})");
        QTest::newRow("no idle") << u"character.json"_s << QByteArray(R"({"actions":{}})");
        QTest::newRow("unknown behaviour") << u"behaviours/default.json"_s << QByteArray(R"({"behaviours":[{"id":"a","kind":"hack"}]})");
        QTest::newRow("unknown trait") << u"personality.json"_s << QByteArray(R"({"traits":{"hunger":5}})");
    }

    void invalidCharactersAreRejected()
    {
        QFETCH(QString, file);
        QFETCH(QByteArray, content);
        QTemporaryDir directory;
        copyTree(test::bubDirectory(), directory.path());
        write(directory.filePath(file), content);
        const auto loaded = loadCharacter(directory.path());
        QVERIFY(!loaded);
        QVERIFY(!loaded.error().message.isEmpty());
        qInfo().noquote() << loaded.error().message.section(u'\n', 0, 0);
    }

    void paletteColoursReachTheArtwork()
    {
        auto files = readCharacterFiles(test::bubDirectory());
        QVERIFY(files);
        const auto before = loadCharacter(*files);
        QJsonObject rig = files->document(u"rig.json"_s);
        QJsonObject palette = rig["palette"_L1].toObject();
        QVERIFY(palette.contains("body"_L1));
        palette["body"_L1] = "#ff0000";
        rig["palette"_L1] = palette;
        files->documents[u"rig.json"_s] = rig;
        const auto after = loadCharacter(*files);
        QVERIFY(before && after);
        QCOMPARE((*before)->rig.nodes.size(), (*after)->rig.nodes.size());

        palette.remove("body"_L1); // Colours that name it can no longer be resolved.
        rig["palette"_L1] = palette;
        files->documents[u"rig.json"_s] = rig;
        QVERIFY(!loadCharacter(*files));
    }

    void savedCharactersReadBackUnchanged()
    {
        QTemporaryDir directory;
        const auto files = readCharacterFiles(test::bubDirectory());
        QVERIFY(files);
        const QString target = directory.filePath(u"characters/copy"_s);
        QVERIFY(writeCharacterFiles(*files, target, directory.filePath(u"staging"_s)));
        QVERIFY(writeCharacterFiles(*files, target, directory.filePath(u"staging"_s))); // Replaces the first.
        const auto again = readCharacterFiles(target);
        QVERIFY(again);
        QVERIFY(*files == *again);
        QVERIFY(QDir(directory.filePath(u"staging"_s)).isEmpty());
    }

    void missingFolderIsAnError() { QVERIFY(!loadCharacter(u"Z:/definitely/not/here"_s)); }

    void librarySharesDefinitionsAndSkipsBrokenOnes()
    {
        QTemporaryDir directory;
        copyTree(test::bubDirectory(), directory.filePath(u"bub"_s));
        QDir().mkpath(directory.filePath(u"broken"_s));
        write(directory.filePath(u"broken/manifest.json"_s), "{");
        CharacterLibrary library({directory.path()});
        QCOMPARE(library.entries().size(), 1u);
        const auto first = library.load(u"deskbud.bub"_s);
        const auto second = library.load(u"deskbud.bub"_s);
        QVERIFY(first && second);
        QCOMPARE(first->get(), second->get());
        QVERIFY(!library.load(u"nobody"_s));
    }
};

QTEST_GUILESS_MAIN(AssetsTest)
#include "tst_assets.moc"
