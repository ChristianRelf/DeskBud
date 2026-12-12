#include "AnimationEditor.h"
#include "ClipUses.h"
#include "TestSupport.h"
#include "Workshop.h"

#include <QJsonDocument>
#include <QSignalSpy>
#include <QTemporaryDir>

using namespace deskbud;
using namespace Qt::StringLiterals;

// Animates Buds and shares them the way Studio's pages do.
class AnimationEditorTest : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_directory;
    std::unique_ptr<CharacterCatalog> m_catalog;
    std::unique_ptr<CharacterEditor> m_character;
    std::unique_ptr<AnimationEditor> m_editor;
    std::unique_ptr<Workshop> m_workshop;

    const clip_edits::Keys* keys(const QString& track) const
    {
        for (const AnimationEditor::Track& t : m_editor->tracks())
            if (t.name == track) return &t.keys;
        return nullptr;
    }
    double value(const QString& track) const { return m_editor->values()[track].toDouble(); }
    void startClip()
    {
        m_character->createNew();
        m_editor->create(u"Salute"_s);
        m_character->select(u"arm_right"_s);
    }

private Q_SLOTS:
    void init()
    {
        m_directory = std::make_unique<QTemporaryDir>();
        m_catalog = std::make_unique<CharacterCatalog>(DataDirectory{m_directory->path()});
        m_character = std::make_unique<CharacterEditor>(*m_catalog);
        m_editor = std::make_unique<AnimationEditor>(*m_character);
        m_workshop = std::make_unique<Workshop>(*m_catalog, *m_editor);
        connect(m_character.get(), &CharacterEditor::saved, m_catalog.get(), [this](const QString& id) { m_catalog->refresh(id); });
    }
    void cleanup()
    {
        m_workshop.reset();
        m_editor.reset();
        m_character.reset();
        m_catalog.reset();
    }

    void posingAddsKeysFromTheRestingPose()
    {
        startClip();
        QCOMPARE(m_editor->clip(), u"Salute"_s);
        m_editor->setTime(0.5);
        m_editor->setValue(u"arm_right.rotation"_s, -90);
        m_editor->endGesture();
        const auto* track = keys(u"arm_right.rotation"_s);
        QVERIFY(track);
        QCOMPARE(track->size(), 2u);
        QCOMPARE(track->front().value, 0.0);
        QCOMPARE(track->back().time, 0.5);
        m_editor->setTime(0.25);
        QVERIFY(value(u"arm_right.rotation"_s) < -10 && value(u"arm_right.rotation"_s) > -80);
        m_character->undo();
        QVERIFY(!keys(u"arm_right.rotation"_s));
    }

    void withoutAutoKeyTheWholeTrackMoves()
    {
        startClip();
        m_editor->setTime(0.5);
        m_editor->setValue(u"arm_right.y"_s, 10);
        m_editor->setProperty("autoKey", false);
        m_editor->setTime(0.2);
        m_editor->setValue(u"arm_right.y"_s, value(u"arm_right.y"_s) + 4);
        QCOMPARE(keys(u"arm_right.y"_s)->size(), 2u);
        QVERIFY(std::abs(keys(u"arm_right.y"_s)->front().value - 4) < 0.01);
        QVERIFY(std::abs(keys(u"arm_right.y"_s)->back().value - 14) < 0.01);
    }

    void theOtherSideFollowsInMirrorImage()
    {
        startClip();
        m_editor->setProperty("mirrored", true);
        m_editor->setTime(0.5);
        m_editor->turnPart(-40);
        QCOMPARE(keys(u"arm_left.rotation"_s)->back().value, 40.0);
        m_editor->movePart(3, 5);
        QVERIFY(std::abs(keys(u"arm_left.x"_s)->back().value + 3) < 0.01);
        QVERIFY(std::abs(keys(u"arm_left.y"_s)->back().value - 5) < 0.01);
    }

    void draggingKeysIsOneStepAndLosesNothingOnTheWay()
    {
        startClip();
        for (const double t : {0.0, 0.5, 1.0}) {
            m_editor->setTime(t);
            m_editor->setValue(u"arm_right.y"_s, t * 10 + 1);
            m_editor->endGesture();
        }
        m_editor->selectKeys({{u"arm_right.y"_s, 0.5}}, false);
        m_editor->beginMove();
        m_editor->moveKeys(0.5); // Right on top of another key...
        QCOMPARE(keys(u"arm_right.y"_s)->size(), 2u);
        m_editor->moveKeys(0.2); // ...and away from it again.
        QCOMPARE(keys(u"arm_right.y"_s)->size(), 3u);
        m_editor->endGesture();
        QVERIFY(m_editor->isSelected(u"arm_right.y"_s, 0.7));
        QVERIFY(std::abs(keys(u"arm_right.y"_s)->at(1).time - 0.7) < 1e-6);
        m_editor->beginMove();
        m_editor->moveKeys(50); // Stops at the end.
        m_editor->endGesture();
        QCOMPARE(keys(u"arm_right.y"_s)->back().time, m_editor->duration());
        m_character->undo();
        m_character->undo();
        QCOMPARE(keys(u"arm_right.y"_s)->at(1).time, 0.5);
    }

    void copiedKeysCanBeGivenToAnotherPart()
    {
        startClip();
        m_editor->setTime(0.3);
        m_editor->setValue(u"arm_right.rotation"_s, -50);
        m_editor->endGesture();
        m_editor->selectAll();
        m_editor->copy();
        QVERIFY(m_editor->canPaste());
        m_character->select(u"body"_s);
        m_editor->setTime(0.6);
        m_editor->paste();
        const auto* pasted = keys(u"body.rotation"_s);
        QVERIFY(pasted);
        QCOMPARE(pasted->size(), 2u);
        QVERIFY(std::abs(pasted->front().time - 0.6) < 1e-6 && std::abs(pasted->back().time - 0.9) < 1e-6);
        QCOMPARE(m_editor->selection()[u"count"_s].toInt(), 2);
        m_editor->removeSelected();
        QVERIFY(!keys(u"body.rotation"_s));
    }

    void easingsAreKeptAndShown()
    {
        startClip();
        m_editor->setTime(0.5);
        m_editor->setValue(u"arm_right.y"_s, 10);
        m_editor->selectKeys({{u"arm_right.y"_s, 0.0}}, false);
        m_editor->setSelectedEasing(u"bounce"_s);
        QCOMPARE(m_editor->selection()[u"easing"_s].toString(), u"bounce"_s);
        m_editor->setSelectedBezier({0.1, 0.9, 0.2, 1.0});
        QCOMPARE(m_editor->selection()[u"easing"_s].toString(), u"custom"_s);
        QVERIFY(m_editor->selection()[u"curve"_s].toList().at(10).toDouble() > 0.5);
        m_editor->setSelectedEasing(u"inOut"_s);
        QVERIFY(keys(u"arm_right.y"_s)->front().easing.isUndefined());
    }

    void reversingOrMirroringTwiceChangesNothing()
    {
        QVERIFY(m_character->openCharacter(u"deskbud.bub"_s));
        for (const QString& clip : {u"wave"_s, u"celebrate"_s, u"walk"_s}) {
            m_editor->openClip(clip);
            QCOMPARE(m_editor->clip(), clip);
            const auto before = m_editor->tracks();
            const QVariantList events = m_editor->events();
            for (const bool mirror : {false, true}) {
                mirror ? m_editor->mirror() : m_editor->reverse();
                mirror ? m_editor->mirror() : m_editor->reverse();
                for (const auto& track : before) {
                    const auto* now = keys(track.name);
                    QVERIFY2(now && now->size() == track.keys.size(), qPrintable(track.name));
                    for (std::size_t i = 0; i < now->size(); ++i) {
                        QVERIFY(std::abs(now->at(i).time - track.keys[i].time) < 1e-3);
                        QVERIFY(std::abs(now->at(i).value - track.keys[i].value) < 1e-3);
                    }
                }
                QCOMPARE(m_editor->events().size(), events.size());
            }
        }
    }

    void everyShippedAnimationCanBeReworked()
    {
        QVERIFY(m_character->openCharacter(u"deskbud.bub"_s));
        QSignalSpy problems(m_character.get(), &CharacterEditor::problem);
        for (const QVariant& entry : m_editor->clips()) {
            const QString clip = entry.toMap()[u"clip"_s].toString();
            if (clip.isEmpty()) continue;
            m_editor->openClip(clip);
            m_editor->reverse();
            m_editor->mirror();
            m_editor->retime(0.5);
            m_editor->makeSeamless();
            m_editor->duplicate();
            QVERIFY2(problems.isEmpty(), qPrintable(clip));
        }
    }

    void eventsStayInOrder()
    {
        startClip();
        m_editor->setTime(1.0);
        m_editor->addEvent(u"hearts"_s);
        m_editor->setTime(0.4);
        m_editor->addEvent(u"jump"_s);
        QCOMPARE(m_editor->selectedEvent(), 0);
        m_editor->moveEvent(1.3);
        QCOMPARE(m_editor->selectedEvent(), 1);
        QCOMPARE(m_editor->events().at(1).toMap()[u"kind"_s].toString(), u"jump"_s);
        m_editor->setEvent(u"jump"_s, 450);
        QCOMPARE(m_character->character().character->clips.at(u"Salute"_s).events.at(1).name, u"jump:450"_s);
        m_editor->removeSelected();
        QCOMPARE(m_editor->events().size(), 1);
    }

    void animationsCanBeRenamedAndRemovedWhereverTheyAreUsed()
    {
        startClip();
        m_editor->setInMenu(true);
        m_editor->setSpontaneous(true);
        m_editor->assign(u"poke"_s, false);
        QVERIFY(m_editor->isInMenu() && m_editor->isSpontaneous());
        QCOMPARE(m_editor->uses().size(), 1);
        m_editor->rename(u"At ease"_s);
        QCOMPARE(m_editor->clip(), u"At ease"_s);
        QVERIFY(m_editor->isInMenu() && m_editor->isSpontaneous());
        QCOMPARE(m_editor->uses().size(), 1);

        m_editor->remove();
        QVERIFY(m_editor->clip() != u"At ease");
        for (const auto& [path, document] : m_character->files().documents)
            QVERIFY2(!QJsonDocument(document).toJson().contains("At ease"), qPrintable(path));

        // Whatever is removed, the character must still load.
        QSignalSpy problems(m_character.get(), &CharacterEditor::problem);
        for (const QString& clip : {u"wave"_s, u"dance"_s, u"walk"_s, u"celebrate"_s}) {
            m_editor->openClip(clip);
            m_editor->remove();
            QVERIFY2(problems.isEmpty(), qPrintable(clip));
        }
        m_editor->openClip(u"breathe"_s);
        m_editor->remove(); // The only one for standing still.
        QCOMPARE(problems.size(), 1);
        QCOMPARE(m_editor->clip(), u"breathe"_s);
    }

    void undoGoesToTheAnimationItChanges()
    {
        startClip();
        m_editor->setTime(0.5);
        m_editor->setValue(u"arm_right.y"_s, 10);
        m_editor->endGesture();
        m_editor->openClip(u"wave"_s);
        m_character->undo();
        QCOMPARE(m_editor->clip(), u"Salute"_s);
    }

    void playbackRunsToTheEndOrAround()
    {
        startClip();
        m_editor->setPlaying(true);
        m_editor->advance(1.6); // The animation takes 1.5 seconds.
        QVERIFY(m_editor->isPlaying());
        QVERIFY(std::abs(m_editor->time() - 0.1) < 1e-6);
        m_editor->setProperty("repeat", false);
        m_editor->advance(2);
        QVERIFY(!m_editor->isPlaying());
        QCOMPARE(m_editor->time(), 1.5);
        m_editor->step(-1);
        QVERIFY(std::abs(m_editor->time() - (1.5 - 1.0 / 30)) < 1e-6);
    }

    void packsCanBeAddedToABudAndUndone()
    {
        QVERIFY(m_workshop->packs()->count() >= 3);
        m_character->createNew();
        const auto before = m_editor->clips();
        QVERIFY(m_workshop->addToOpenBud(u"deskbud.animations.party"_s) == 4);
        QVERIFY(m_workshop->addToOpenBud(u"deskbud.animations.party"_s) == 4); // Again, under other names.
        m_character->undo();
        m_character->undo();
        QCOMPARE(m_editor->clips(), before);
    }

    void animationsTravelThroughFiles()
    {
        QSignalSpy problems(m_workshop.get(), &Workshop::problem);
        startClip();
        m_editor->setTime(0.5);
        m_editor->setValue(u"arm_right.rotation"_s, -90);
        const int before = m_workshop->packs()->count();
        m_workshop->keepAnimation();
        QCOMPARE(m_workshop->packs()->count(), before + 1);
        const QString id = m_workshop->packs()->index(0).data(AnimationPacks::IdRole).toString();
        const QUrl file = QUrl::fromLocalFile(m_directory->filePath(u"My salute.budanim"_s));
        m_workshop->savePack(id, file);

        m_workshop->open({file});
        QCOMPARE(m_workshop->incoming()[u"kind"_s].toString(), u"animations"_s);
        QCOMPARE(m_workshop->incoming()[u"replaces"_s].toString(), u"Salute"_s);
        m_workshop->install(true);
        QCOMPARE(m_workshop->packs()->count(), before + 1);
        m_workshop->open({file});
        m_workshop->install(false);
        QCOMPARE(m_workshop->packs()->count(), before + 2);
        QVERIFY(m_workshop->incoming().isEmpty());
        QVERIFY(problems.isEmpty());
    }

    void budsTravelThroughFiles()
    {
        QVERIFY(m_character->openCharacter(u"deskbud.bub"_s));
        QVERIFY(m_character->save(u"Clover"_s));
        const QString id = m_character->characterId();
        const QUrl file = QUrl::fromLocalFile(m_directory->filePath(u"Clover.deskbud"_s));
        m_workshop->saveBud(id, file);

        const int before = m_catalog->count();
        m_workshop->open({file});
        QCOMPARE(m_workshop->incoming()[u"replaces"_s].toString(), u"Clover"_s);
        m_workshop->install(false);
        QCOMPARE(m_catalog->count(), before + 1);

        // A package that calls itself Bub must not take Bub's place.
        const QUrl bub = QUrl::fromLocalFile(m_directory->filePath(u"Bub.deskbud"_s));
        m_workshop->saveBud(u"deskbud.bub"_s, bub);
        m_workshop->open({bub});
        QVERIFY(!m_workshop->incoming().contains(u"replaces"_s));
        m_workshop->install(true);
        QVERIFY(m_catalog->isBuiltIn(u"deskbud.bub"_s));
        QCOMPARE(m_catalog->count(), before + 2);
        QSet<QString> names;
        for (int row = 0; row < m_catalog->count(); ++row) names.insert(m_catalog->entry(row)[u"name"_s].toString());
        QCOMPARE(names.size(), m_catalog->count());
    }

    void badFilesAreReportedAndTheRestContinues()
    {
        QSignalSpy problems(m_workshop.get(), &Workshop::problem);
        const QString bad = m_directory->filePath(u"holiday.jpg"_s);
        QFile file(bad);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("not a package");
        file.close();
        const QUrl good = QUrl::fromLocalFile(m_directory->filePath(u"Bub.deskbud"_s));
        m_workshop->saveBud(u"deskbud.bub"_s, good);
        m_workshop->open({QUrl::fromLocalFile(bad), good, QUrl(u"https://example.com/x.deskbud"_s)});
        QCOMPARE(problems.size(), 1);
        QCOMPARE(m_workshop->incoming()[u"name"_s].toString(), u"Bub"_s);
        m_workshop->dismiss();
        QCOMPARE(problems.size(), 2);
        QVERIFY(m_workshop->incoming().isEmpty());
    }
};

QTEST_GUILESS_MAIN(AnimationEditorTest)
#include "tst_animationeditor.moc"
