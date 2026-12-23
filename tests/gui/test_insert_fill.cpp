// MG-3834: a drum fill before the selected section, from the studio window (offscreen, offline). The preview shows the
// fill in the section inspector and over the piano roll and changes nothing; Keep is one revision; Discard leaves the
// song as it was; Undo gives back the exact song. Planted failure: writing the fill at preview time.
#include "mg_test_main.h"
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/arrange/section_fill.h"
#include "midigenesis/core/project.h"
#include "pianoroll_raster.h"
#include "section_edit_panel.h"
#include "studio_shell.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick kBar = 1920;

std::string json(const Composition& c) { return toJson(c).dump(); }

// verse bars 1-4, chorus bars 5-8; bass and two drum parts.
Composition song(bool drums = true) {
    Composition c;
    c.title = "Fill";
    c.sections = {Section{"verse", "verse", 0, 4, 0.5, 0.5, false}, Section{"chorus", "chorus", 4, 4, 0.9, 0.5, false}};
    const auto add = [&](const char* name, TrackRole role, int channel, int pitch) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.channel = channel;
        for (int b = 0; b < 8; ++b)
            for (int q = 0; q < 4; ++q) t.notes.push_back({c.allocateId(), b * kBar + q * 480, 240, pitch, 90});
        c.tracks.push_back(t);
    };
    add("Bass", TrackRole::Bass, 0, 36);
    if (drums) {
        add("Kit", TrackRole::Drums, 9, 38);
        add("Shaker", TrackRole::Percussion, 9, 70);
    }
    return c;
}

MainWindow::Options opts(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}

int undoDepth(StudioDocument* doc) {
    int n = 0;
    while (doc->canUndo()) { doc->undo(); ++n; }
    for (int i = 0; i < n; ++i) doc->redo();
    return n;
}

struct Controls {
    QComboBox* part;
    QSpinBox* variation;
    QPushButton *preview, *keep, *discard;
    explicit Controls(SectionEditPanel* p)
        : part(p->findChild<QComboBox*>("sectionEditFillPart")), variation(p->findChild<QSpinBox*>("sectionEditFillVariation")),
          preview(p->findChild<QPushButton*>("sectionEditFillPreview")), keep(p->findChild<QPushButton*>("sectionEditFillKeep")),
          discard(p->findChild<QPushButton*>("sectionEditFillDiscard")) {}
    bool all() const { return part && variation && preview && keep && discard; }
};

void press(QPushButton* b) {
    b->setFocus();
    QTest::keyClick(b, Qt::Key_Space);
}
}  // namespace

class TestInsertFill : public QObject {
    Q_OBJECT
private slots:
    void previewKeepDiscardUndo() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        w.document()->loadSong(song(), QStringLiteral("fixture"));
        auto* doc = w.document();
        auto* panel = w.findChild<SectionEditPanel*>();
        auto* roll = w.studioShell()->layeredRoll();
        QVERIFY(panel && roll);
        const Controls c(panel);
        QVERIFY(c.all());
        const std::string original = json(doc->comp());
        const int base = undoDepth(doc);
        const bool dirty = doc->dirty();
        const bool couldUndo = doc->canUndo();
        panel->setSection(1);
        QCOMPARE(c.part->currentText(), QStringLiteral("Kit"));
        QVERIFY(c.preview->isEnabled() && !c.keep->isEnabled() && !c.discard->isEnabled());

        // The preview shows the fill and writes nothing.
        QTest::mouseClick(c.preview, Qt::LeftButton);
        QVERIFY2(panel->fillPreview(), qPrintable(panel->summaryText()));
        QCOMPARE(json(doc->comp()), original);  // the planted failure (written before Keep) stops here; the undo steps are
                                                // counted after Discard, because counting them moves through the song's versions
        QCOMPARE(doc->dirty(), dirty);
        QCOMPARE(doc->canUndo(), couldUndo);
        QVERIFY(panel->summaryText().contains("Drum fill in bar 4, before chorus."));
        QVERIFY(panel->summaryText().contains("Notes removed: 4."));
        QVERIFY(panel->statusText().contains("nothing has changed yet"));
        QVERIFY(roll->hasProposalPreview());
        QCOMPARE(int(roll->proposalPreview()->added), panel->fillPreview()->added);
        QCOMPARE(int(roll->proposalPreview()->removed), panel->fillPreview()->removed);

        // Discard: the song, its history and the roll are as before.
        QTest::mouseClick(c.discard, Qt::LeftButton);
        QVERIFY(!panel->fillPreview() && !roll->hasProposalPreview() && !c.keep->isEnabled());
        QCOMPARE(json(doc->comp()), original);
        QCOMPARE(undoDepth(doc), base);

        // Keep: exactly the preview, as one undo step; only the drum part's bar 4 differs.
        panel->setSection(1);  // counting the steps went back to before the song was loaded
        QTest::mouseClick(c.preview, Qt::LeftButton);
        QVERIFY(panel->fillPreview());
        const std::string shown = json(panel->fillPreview()->result);
        QTest::mouseClick(c.keep, Qt::LeftButton);
        QCOMPARE(json(doc->comp()), shown);
        QVERIFY(shown != original);
        QCOMPARE(undoDepth(doc), base + 1);
        QVERIFY(!panel->fillPreview() && !roll->hasProposalPreview() && !c.keep->isEnabled());
        const Composition was = song();
        QCOMPARE(doc->comp().tracks[0].notes, was.tracks[0].notes);
        QCOMPARE(doc->comp().tracks[2].notes, was.tracks[2].notes);
        std::vector<Note> outside;
        for (const Note& n : doc->comp().tracks[1].notes)
            if (n.start < 3 * kBar || n.start >= 4 * kBar) outside.push_back(n);
        std::vector<Note> expected;
        for (const Note& n : was.tracks[1].notes)
            if (n.start < 3 * kBar || n.start >= 4 * kBar) expected.push_back(n);
        QCOMPARE(outside, expected);

        // Undo: the exact song.
        doc->undo();
        QCOMPARE(json(doc->comp()), original);
    }

    void workspaceStoresOneVersionOnKeep() {
        QTemporaryDir d;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(d.filePath("song")).ok());
        doc.setComposition(song(), QStringLiteral("seed"));
        SectionEditPanel panel(&doc);
        panel.setSection(1);
        const std::string original = json(doc.comp());
        const auto versions = doc.historyEntries().size();
        const QString token = doc.revisionToken();
        QVERIFY(panel.previewFill());
        QCOMPARE(doc.historyEntries().size(), versions);
        panel.discardFill();
        QCOMPARE(doc.historyEntries().size(), versions);
        QCOMPARE(doc.revisionToken(), token);
        QVERIFY(panel.previewFill());
        const std::string shown = json(panel.fillPreview()->result);
        QVERIFY2(panel.keepFill(), qPrintable(panel.statusText()));
        QCOMPARE(doc.historyEntries().size(), versions + 1);
        QCOMPARE(json(doc.comp()), shown);
        doc.undo();
        QCOMPARE(json(doc.comp()), original);
    }

    void keyboardAndNames() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        SectionEditPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        const auto defects = namingDefects(&panel);
        for (const auto& x : defects) qWarning() << x.rule << x.path << x.name << x.detail;
        QVERIFY(defects.isEmpty());
        const Controls c(&panel);
        for (QWidget* x : {static_cast<QWidget*>(c.part), static_cast<QWidget*>(c.variation), static_cast<QWidget*>(c.preview),
                           static_cast<QWidget*>(c.keep), static_cast<QWidget*>(c.discard)}) {
            QVERIFY(!x->accessibleName().isEmpty());
            QVERIFY2(x->focusPolicy() & Qt::TabFocus, qPrintable(x->objectName()));
        }
        panel.setSection(1);
        press(c.preview);
        QVERIFY(panel.fillPreview());
        press(c.keep);
        QVERIFY(json(doc.comp()) != json(song()));
        QVERIFY(panel.statusText().contains("one undo step"));
    }

    void previewIsDroppedByAnyChange() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        SectionEditPanel panel(&doc);
        const Controls c(&panel);
        panel.setSection(1);
        QVERIFY(panel.previewFill());
        c.part->setCurrentIndex(1);  // the other drum part
        QVERIFY(!panel.fillPreview() && !c.keep->isEnabled());
        QVERIFY(panel.previewFill());
        QCOMPARE(QString::fromStdString(panel.fillPreview()->part), QStringLiteral("Shaker"));
        panel.setFillVariation(2);
        QVERIFY(!panel.fillPreview());
        QVERIFY(panel.previewFill());
        panel.setSection(0);
        QVERIFY(!panel.fillPreview());
        panel.setSection(1);
        QVERIFY(panel.previewFill());
        QVERIFY(doc.apply(QStringLiteral("touch"), [](Composition& s) { s.tracks[0].notes[0].velocity = 80; return okStatus(); }));
        QVERIFY(!panel.fillPreview() && !c.keep->isEnabled());
        QVERIFY(panel.summaryText().contains("out of date"));
        const std::string now = json(doc.comp());
        QVERIFY(!panel.keepFill());
        QCOMPARE(json(doc.comp()), now);
        // One preview at a time.
        QVERIFY(panel.previewFill());
        QVERIFY(panel.preview());
        QVERIFY(!panel.fillPreview() && panel.hasValidPreview());
        QVERIFY(panel.previewFill());
        QVERIFY(panel.fillPreview() && !panel.hasValidPreview());
    }

    void refusalsKeepTheSong() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        SectionEditPanel panel(&doc);
        const Controls c(&panel);
        const std::string before = json(doc.comp());
        panel.setSection(0);
        QVERIFY(!panel.previewFill());
        QVERIFY(panel.summaryText().contains("fill.no_bar_before"));
        QVERIFY(!c.keep->isEnabled());
        QCOMPARE(json(doc.comp()), before);
        // The bar before the chorus lies in a locked section.
        Composition locked = song();
        locked.sections[0].locked = true;
        doc.setComposition(locked, "locked");
        panel.setSection(1);
        QVERIFY(!panel.previewFill());
        QVERIFY(panel.summaryText().contains("regen.locked") && panel.summaryText().contains("verse"));
        QCOMPARE(json(doc.comp()), json(locked));
        // No drum part: the controls are off and say why.
        QVERIFY(doc.loadSong(song(false), "no drums").ok());  // another song: the lock of the last one does not hold for it
        QVERIFY(!c.preview->isEnabled() && !c.part->isEnabled());
        QVERIFY(c.preview->toolTip().contains("no drum part"));
        QCOMPARE(c.preview->accessibleDescription(), c.preview->toolTip());
    }

    void timelineSectionIsTheInspectorsSection() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->loadSong(song(), QStringLiteral("fixture"));
        auto* panel = w.findChild<SectionEditPanel*>();
        auto* section = panel ? panel->findChild<QComboBox*>("sectionEditSection") : nullptr;
        QVERIFY(section);
        for (ArrangementTimelineView* tl : {w.studioShell()->arrangeTimeline(), w.studioShell()->editTimeline()}) {
            QVERIFY(tl);
            panel->setSection(0);
            tl->resize(900, 300);
            QTest::keyClick(tl, Qt::Key_Right);  // the first section marker, then the second
            QTest::keyClick(tl, Qt::Key_Right);
            QCOMPARE(section->currentIndex(), 1);
        }
    }
};

MG_QTEST_MAIN(test_insert_fill, TestInsertFill)
#include "test_insert_fill.moc"
