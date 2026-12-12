#include "CharacterEditor.h"
#include "TestSupport.h"

#include <QSignalSpy>
#include <QTemporaryDir>

using namespace deskbud;
using namespace Qt::StringLiterals;

// Edits characters the way Studio's pages do, in a folder of their own.
class StudioTest : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_directory;
    std::unique_ptr<CharacterCatalog> m_catalog;
    std::unique_ptr<CharacterEditor> m_editor;

private Q_SLOTS:
    void init()
    {
        m_directory = std::make_unique<QTemporaryDir>();
        m_catalog = std::make_unique<CharacterCatalog>(DataDirectory{m_directory->path()});
        m_editor = std::make_unique<CharacterEditor>(*m_catalog);
        connect(m_editor.get(), &CharacterEditor::saved, m_catalog.get(), [this](const QString& id) { m_catalog->refresh(id); });
        QVERIFY2(m_catalog->character(u"deskbud.bub"_s).isValid(), "The built-in characters must sit next to the test.");
    }
    void cleanup()
    {
        m_editor.reset();
        m_catalog.reset();
    }

    void changesCanBeUndoneAndRedone()
    {
        m_editor->createNew();
        const QVariantMap before = m_editor->paletteColours();
        m_editor->setPaletteColour(u"body"_s, QColor(u"#ff0000"_s));
        const QVariantMap after = m_editor->paletteColours();
        QVERIFY(before != after);
        m_editor->undo();
        QCOMPARE(m_editor->paletteColours(), before);
        QVERIFY(!m_editor->canUndo());
        m_editor->redo();
        QCOMPARE(m_editor->paletteColours(), after);
    }

    void oneGestureIsOneUndoStep()
    {
        m_editor->createNew();
        const QVariantMap before = m_editor->traits();
        for (int i = 10; i < 60; ++i) m_editor->setTrait(u"energy"_s, i);
        m_editor->endGesture();
        m_editor->undo();
        QCOMPARE(m_editor->traits(), before);
        QVERIFY(!m_editor->canUndo());
    }

    void everyPartTemplateCanBeAddedAndRemoved()
    {
        m_editor->createNew();
        const QVariantList templates = m_editor->partTemplates();
        QVERIFY(templates.size() >= 8);
        const QVariantList before = m_editor->parts();
        for (const QVariant& entry : templates) {
            const QString id = entry.toMap()[u"id"_s].toString();
            m_editor->addPart(id);
            QVERIFY2(m_editor->parts().size() > before.size(), qPrintable(id));
            m_editor->removePart();
            QVERIFY2(m_editor->parts() == before, qPrintable(id));
        }
    }

    void pairsMoveTogether()
    {
        m_editor->createNew();
        m_editor->addPart(u"bunnyEars"_s);
        if (m_editor->partner().isEmpty()) m_editor->addPart(m_editor->partTemplates().first().toMap()[u"id"_s].toString());
        const QString first = m_editor->selected();
        const QString second = m_editor->partner();
        QVERIFY(!second.isEmpty());
        const double x1 = m_editor->part()[u"x"_s].toDouble();
        m_editor->select(second);
        const double x2 = m_editor->part()[u"x"_s].toDouble();
        m_editor->select(first);
        m_editor->movePart(5, 3);
        QCOMPARE(m_editor->part()[u"x"_s].toDouble(), x1 + 5);
        m_editor->select(second);
        QCOMPARE(m_editor->part()[u"x"_s].toDouble(), x2 - 5);
    }

    void savingCreatesACharacterOfItsOwn()
    {
        QSignalSpy saved(m_editor.get(), &CharacterEditor::saved);
        QVERIFY(m_editor->openCharacter(u"deskbud.bub"_s));
        QVERIFY(m_editor->needsName()); // Built-in characters are never overwritten.
        m_editor->setPaletteColour(u"body"_s, QColor(u"#00ff00"_s));
        const QVariantMap colours = m_editor->paletteColours();
        QVERIFY(m_editor->save(u"Clover / ..\\evil"_s));
        QCOMPARE(saved.count(), 1);
        QVERIFY(!m_editor->isUnsaved());
        const QString id = m_editor->characterId();
        QVERIFY(id != u"deskbud.bub");
        QVERIFY(m_catalog->directoryOf(id).startsWith(DataDirectory{m_directory->path()}.characters()));

        m_editor->closeCharacter();
        QVERIFY(m_editor->openCharacter(id));
        QCOMPARE(m_editor->paletteColours(), colours);
        QVERIFY(!m_editor->needsName());
    }

    void searchNarrowsTheCatalogue()
    {
        QVERIFY(!m_catalog->duplicate(u"deskbud.bub"_s).isEmpty());
        CharacterFilter filter;
        filter.setSourceModel(m_catalog.get());
        const int all = filter.count();
        QVERIFY(all >= 2);
        filter.setOwnOnly(true);
        QCOMPARE(filter.count(), 1);
        filter.setText(u"no such bud"_s);
        QCOMPARE(filter.count(), 0);
        filter.setText({});
        filter.setOwnOnly(false);
        QCOMPARE(filter.count(), all);
    }
};

QTEST_GUILESS_MAIN(StudioTest)
#include "tst_studio.moc"
