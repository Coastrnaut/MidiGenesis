// MG-2888: with a range of bars set on the timeline, an edit, an undo or a redo keeps the notes that the person chose in
// the piano roll. Real widget input (offscreen) on a made-up song.
#include "mg_test_main.h"
#include <QtTest>

#include <memory>
#include <set>
#include <vector>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/timeline/selection.h"
#include "midigenesis/timeline/selection_carry.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "timeline_view.h"

using namespace mg;
namespace mtf = mg::roll::mtfx;

namespace {

// "Lead" has eight notes in bars 1 and 2, "Bass" has one. The timeline and the roll share one selection.
struct Rig {
    std::vector<StableId> lead;
    StableId leadTrack = 0, bassTrack = 0;
    gui::StudioDocument doc;
    tl::SharedSelection shared;
    gui::LayeredRollWidget roll;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    std::unique_ptr<gui::ArrangementTimelineView> timeline;

    // The two views hear of a change in the order in which they were made; the result must not depend on it.
    explicit Rig(bool timelineFirst) {
        Composition song;
        Track& a = mtf::fxTrack(song, "Lead");
        leadTrack = a.id;
        for (int i = 0; i < 8; ++i) a.notes.push_back(mtf::fxNote(song, Tick(i) * 480, 240, 60 + i));
        for (const Note& n : a.notes) lead.push_back(n.id);
        Track& b = mtf::fxTrack(song, "Bass");
        bassTrack = b.id;
        b.notes = {mtf::fxNote(song, 0, 240, 58)};
        doc.setComposition(song, QStringLiteral("fixture"));
        roll.resize(640, 120);
        if (timelineFirst) makeTimeline();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &roll);
        (void)editor->setActiveTrack(leadTrack);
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
    void anotherVersionKeepsTheNote_data() { orders(); }
    void anotherVersionKeepsTheNote();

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
    r.press(Qt::Key_Up);
    QCOMPARE(r.chosen(), r.all());
    r.press(Qt::Key_Up);
    QCOMPARE(r.pitches(), (std::vector<int>{62, 63, 64, 65, 66, 67, 68, 69}));
    r.doc.undo();
    QCOMPARE(r.chosen(), r.all());
    QVERIFY(r.shared.selectTrack(r.bassTrack, true));  // another view tells of a change that is not about notes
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

void TestRangeKeepsSelection::anotherVersionKeepsTheNote() {
    QFETCH(bool, timelineFirst);
    Rig r(timelineFirst);
    r.chooseBarsOneAndTwo();
    r.clickNote(2);
    const tl::SelectionState before = tl::selectionStateOf(r.shared);
    QVERIFY(r.doc.apply(QStringLiteral("longer"), [](Composition& c) {
        c.tracks[0].notes[6].duration += 60;
        return okStatus();
    }));
    tl::applyCarried(r.shared, tl::carrySelection(before, r.doc.comp()));  // what a change of branch does
    QCOMPARE(r.chosen(), std::set<StableId>{r.lead[2]});
    QVERIFY(r.shared.range().has_value());
}

MG_QTEST_MAIN(test_mg2888_range_keeps_selection, TestRangeKeepsSelection)
#include "test_mg2888_range_keeps_selection.moc"
