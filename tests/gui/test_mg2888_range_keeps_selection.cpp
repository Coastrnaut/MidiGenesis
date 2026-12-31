// MG-2888: with a range of bars set on the timeline, an edit, an undo or a redo keeps the notes that the person chose in
// the piano roll. Real widget input (offscreen) on a made-up song.
#include "mg_test_main.h"
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>
#include <set>
#include <vector>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "context_inspector.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/timeline/selection.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"
#include "timeline_view.h"

using namespace mg;
namespace mtf = mg::roll::mtfx;

namespace {

// "Lead" has eight notes in bars 1 and 2, "Bass" has one; both bars are the section "verse".
struct Made {
    Composition song;
    std::vector<StableId> lead;
    StableId leadTrack = 0, bassTrack = 0;
    Made() {
        Track& a = mtf::fxTrack(song, "Lead");
        leadTrack = a.id;
        for (int i = 0; i < 8; ++i) a.notes.push_back(mtf::fxNote(song, Tick(i) * 480, 240, 60 + i));
        for (const Note& n : a.notes) lead.push_back(n.id);
        Track& b = mtf::fxTrack(song, "Bass");
        bassTrack = b.id;
        b.notes = {mtf::fxNote(song, 0, 240, 58)};
        song.sections = {{"verse", "verse", 0, 2, 0.5, 0.5, false}};
    }
};

// The timeline and the roll share one selection.
struct Rig {
    Made made;
    const std::vector<StableId>& lead = made.lead;
    gui::StudioDocument doc;
    bool stored = false;
    tl::SharedSelection shared;
    gui::LayeredRollWidget roll;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    std::unique_ptr<gui::ArrangementTimelineView> timeline;

    // The two views hear of a change in the order in which they were made; the result must not depend on it.
    // `folder`: the song is stored there, so it can have branches.
    explicit Rig(bool timelineFirst, const QString& folder = {}) {
        if (!folder.isEmpty()) stored = doc.attachWorkspace(folder).ok();
        doc.setComposition(made.song, QStringLiteral("fixture"));
        roll.resize(640, 120);
        if (timelineFirst) makeTimeline();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &roll);
        (void)editor->setActiveTrack(made.leadTrack);
        editor->setSharedSelection(&shared);
        roll.setViewport(mtf::multiTrackView());
        if (!timelineFirst) makeTimeline();
    }
    ~Rig() {
        editor->setSharedSelection(nullptr);
        timeline->setSelectionModel(nullptr);
    }
    void makeTimeline() {
        timeline = std::make_unique<gui::ArrangementTimelineView>(&doc);
        timeline->resize(760, 200);
        timeline->setSelectionModel(&shared);
    }
    void clickBar(int bar, Qt::KeyboardModifiers mods = {}) {
        const auto& lay = timeline->layout();
        const auto area = lay.canvasViewport(timeline->viewport());
        const int x = int(lay.headerWidth + area.xOfTick(doc.comp().timeMap.barToTick(bar)) + 3);
        QTest::mouseClick(timeline.get(), Qt::LeftButton, mods, QPoint(x, tl::laneTop(lay, 0) + 5));
    }
    void chooseBarsOneAndTwo() {
        clickBar(0);
        clickBar(1, Qt::ShiftModifier);
    }
    void clickSection() {
        const auto& lay = timeline->layout();
        const auto area = lay.canvasViewport(timeline->viewport());
        QTest::mouseClick(timeline.get(), Qt::LeftButton, {}, QPoint(int(lay.headerWidth + area.xOfTick(0) + 2), lay.markerRowY() + 5));
    }
    void clickNote(int index) {
        const Note& n = notes().at(std::size_t(index));
        QTest::mouseClick(&roll, Qt::LeftButton, {}, QPoint(int(roll.viewport().xOfTick(n.start + n.duration / 2)), int(roll.viewport().yOfPitch(n.pitch)) + 4));
    }
    void press(Qt::Key key) { QTest::keyClick(&roll, key); }
    const std::vector<Note>& notes() const { return doc.comp().tracks[0].notes; }
    std::vector<int> pitches() const {
        std::vector<int> out;
        for (const Note& n : notes()) out.push_back(n.pitch);
        return out;
    }
    std::set<StableId> chosen() const {
        const auto ids = roll.gesture().selectedIds();
        return {ids.begin(), ids.end()};
    }
    std::set<StableId> all() const { return {lead.begin(), lead.end()}; }
};

}  // namespace

class TestRangeKeepsSelection : public QObject {
    Q_OBJECT
private slots:
    void oneNoteStaysChosen_data() { orders(); }
    void oneNoteStaysChosen();
    void deleteTakesOneNote_data() { orders(); }
    void deleteTakesOneNote();
    void wholeRangeStaysChosen_data() { orders(); }
    void wholeRangeStaysChosen();
    void choosingTheRangeAgain_data() { orders(); }
    void choosingTheRangeAgain();
    void theRangeGoes_data() { orders(); }
    void theRangeGoes();
    void aSectionTwice_data() { orders(); }
    void aSectionTwice();
    void anotherBranchKeepsTheNote_data() { orders(); }
    void anotherBranchKeepsTheNote();
    void theWindowShowsTheRange();

private:
    static void orders() {
        QTest::addColumn<bool>("timelineFirst");
        QTest::newRow("timeline first") << true;
        QTest::newRow("roll first") << false;
    }
};

void TestRangeKeepsSelection::oneNoteStaysChosen() {
    QFETCH(bool, timelineFirst);
    Rig r(timelineFirst);
    r.chooseBarsOneAndTwo();
    QVERIFY(r.shared.range().has_value());
    QCOMPARE(r.chosen(), r.all());
    r.clickNote(2);
    const std::set<StableId> one = {r.lead[2]};
    QCOMPARE(r.chosen(), one);
    r.press(Qt::Key_Up);
    QCOMPARE(r.pitches(), (std::vector<int>{60, 61, 63, 63, 64, 65, 66, 67}));
    QCOMPARE(r.chosen(), one);
    r.press(Qt::Key_Up);
    const std::vector<int> twice = {60, 61, 64, 63, 64, 65, 66, 67};
    QCOMPARE(r.pitches(), twice);
    r.doc.undo();
    QCOMPARE(r.pitches(), (std::vector<int>{60, 61, 63, 63, 64, 65, 66, 67}));
    QCOMPARE(r.chosen(), one);
    r.doc.redo();
    QCOMPARE(r.pitches(), twice);
    QCOMPARE(r.chosen(), one);
    // The range itself is still set, on the song as it is now, and the shared selection says the same as the roll.
    QVERIFY(r.shared.range().has_value());
    QVERIFY(tl::validateScope(*r.shared.range(), r.doc.comp()).ok());
    QCOMPARE(r.shared.notes(), std::vector<StableId>{r.lead[2]});
}

void TestRangeKeepsSelection::deleteTakesOneNote() {
    QFETCH(bool, timelineFirst);
    Rig r(timelineFirst);
    r.chooseBarsOneAndTwo();
    r.clickNote(2);
    r.press(Qt::Key_Up);
    r.press(Qt::Key_Delete);
    QCOMPARE(r.pitches(), (std::vector<int>{60, 61, 63, 64, 65, 66, 67}));
    QVERIFY(r.chosen().empty());
    r.press(Qt::Key_Delete);  // nothing is chosen, so nothing more goes
    QCOMPARE(r.notes().size(), std::size_t(7));
    r.doc.undo();
    QCOMPARE(r.notes().size(), std::size_t(8));
    QVERIFY(r.chosen().size() <= 1);
}

void TestRangeKeepsSelection::wholeRangeStaysChosen() {
    QFETCH(bool, timelineFirst);
    Rig r(timelineFirst);
    r.clickNote(4);  // what was chosen before the range must not come back
    r.chooseBarsOneAndTwo();
    QCOMPARE(r.chosen(), r.all());
    QCOMPARE(r.shared.newest(), tl::SelectionPart::Range);  // for the other views the bars are what is selected
    QCOMPARE(r.shared.notes(), std::vector<StableId>{r.lead[4]});  // MG-4079: the roll writes no notes of the bars there
    r.press(Qt::Key_Up);
    QCOMPARE(r.chosen(), r.all());
    r.press(Qt::Key_Up);
    QCOMPARE(r.pitches(), (std::vector<int>{62, 63, 64, 65, 66, 67, 68, 69}));
    r.doc.undo();
    QCOMPARE(r.chosen(), r.all());
    QVERIFY(r.shared.selectTrack(r.made.bassTrack, true));  // another view tells of a change that is not about notes
    QCOMPARE(r.chosen(), r.all());
}

void TestRangeKeepsSelection::choosingTheRangeAgain() {
    QFETCH(bool, timelineFirst);
    Rig r(timelineFirst);
    r.chooseBarsOneAndTwo();
    r.clickNote(2);
    r.press(Qt::Key_Up);
    QCOMPARE(r.chosen().size(), std::size_t(1));
    r.clickBar(1, Qt::ShiftModifier);  // the range that is set already
    QCOMPARE(r.chosen(), r.all());
    r.clickNote(3);
    r.clickBar(0);  // a smaller range
    QCOMPARE(r.chosen(), (std::set<StableId>{r.lead[0], r.lead[1], r.lead[2], r.lead[3]}));
}

// Escape on the timeline: what only the range selected goes with it; a note clicked after it stays.
void TestRangeKeepsSelection::theRangeGoes() {
    QFETCH(bool, timelineFirst);
    Rig r(timelineFirst);
    r.chooseBarsOneAndTwo();
    QTest::keyClick(r.timeline.get(), Qt::Key_Escape);
    QVERIFY(!r.shared.range() && r.chosen().empty());
    r.chooseBarsOneAndTwo();
    r.clickNote(2);
    QTest::keyClick(r.timeline.get(), Qt::Key_Escape);
    QCOMPARE(r.chosen(), std::set<StableId>{r.lead[2]});
}

// A section covers both tracks, the roll edits one: the second click does the same as the first, and no note of the other track is changed.
void TestRangeKeepsSelection::aSectionTwice() {
    QFETCH(bool, timelineFirst);
    Rig r(timelineFirst);
    for (int i = 0; i < 2; ++i) {
        r.clickNote(2);
        r.clickSection();
        QVERIFY(r.shared.range().has_value());
        QCOMPARE(r.shared.range()->tracks.size(), std::size_t(2));
        QCOMPARE(r.chosen(), r.all());
        QCOMPARE(r.shared.newest(), tl::SelectionPart::Range);
        QCOMPARE(r.shared.notes(), std::vector<StableId>{r.lead[2]});  // of the click before; none of the bars
    }
    r.press(Qt::Key_Up);
    QCOMPARE(r.pitches(), (std::vector<int>{61, 62, 63, 64, 65, 66, 67, 68}));
    QCOMPARE(int(r.doc.comp().tracks[1].notes[0].pitch), 58);
}

void TestRangeKeepsSelection::anotherBranchKeepsTheNote() {
    QFETCH(bool, timelineFirst);
    QTemporaryDir folder;
    Rig r(timelineFirst, folder.filePath(QStringLiteral("song")));
    QVERIFY(r.stored);
    QVERIFY(r.doc.workspaceService()->createBranch("other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    QString why;
    QVERIFY2(r.doc.switchBranch(QStringLiteral("other"), &r.shared, &why), qPrintable(why));
    QVERIFY(r.doc.apply(QStringLiteral("longer"), [](Composition& c) {
        c.tracks[0].notes[6].duration += 60;
        return okStatus();
    }));
    QVERIFY2(r.doc.switchBranch(QStringLiteral("main"), &r.shared, &why), qPrintable(why));
    r.chooseBarsOneAndTwo();
    r.clickNote(2);
    QVERIFY2(r.doc.switchBranch(QStringLiteral("other"), &r.shared, &why), qPrintable(why));
    QCOMPARE(int(r.notes()[6].duration), 300);
    QCOMPARE(r.chosen(), std::set<StableId>{r.lead[2]});
    QVERIFY(r.shared.range().has_value());
}

// In the real window the inspector and the AI actions see the bars, the first and the second time, also with a note selected before.
void TestRangeKeepsSelection::theWindowShowsTheRange() {
    QTemporaryDir d;
    gui::MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("song.mgworkspace");
    o.autosaveDebounceMs = 0;
    gui::MainWindow w(o);
    const Made made;
    w.document()->setComposition(made.song, QStringLiteral("fixture"));
    auto* inspector = w.findChild<gui::ContextInspectorPanel*>(QStringLiteral("contextInspector"));
    QVERIFY(inspector);
    auto& shared = w.studioShell()->selection();
    QVERIFY(shared.setNotes({made.lead[4]}));
    const Composition& song = w.document()->comp();
    auto lanes = tl::Timeline::build(song);
    QVERIFY(lanes.ok());
    for (int i = 0; i < 2; ++i) {
        auto section = tl::selectSectionRange(lanes.value(), song, 0);
        QVERIFY(section.ok());
        shared.chooseRange(std::move(section).take());
        QCOMPARE(inspector->titleLabel()->text(), QStringLiteral("Bars 1-2"));
        QVERIFY(inspector->inspection().notes.empty() && !inspector->inspection().canEditNotes);  // its transpose has no notes, so none of the Bass
        const auto context = orch::editorContextFromSelection(shared, orch::ContextSurface::Timeline);
        const auto target = orch::toolbarTarget(orch::contextTargets(song, context));
        QVERIFY(target.has_value() && *target == orch::ContextTargetKind::Section);
    }
}

MG_QTEST_MAIN(test_mg2888_range_keeps_selection, TestRangeKeepsSelection)
#include "test_mg2888_range_keeps_selection.moc"
