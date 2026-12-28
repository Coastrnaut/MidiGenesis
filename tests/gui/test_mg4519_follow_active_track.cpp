// MG-4519: Alt+Up/Alt+Down in the layered roll or the single-track roll of the main window moves the shared selection's
// active track with it, so the inspector, the timeline and the Tracks panel's row name the track the roll now edits.
// Selected notes follow the roll's own rule. Several selected tracks stay selected when the new one is among them. Alt+Left/Right and opening a finding follow too.
// Opening a song selects nothing new; a second editor window moves only itself; no move adds an undo step or a version.
#include <QAction>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QLineEdit>
#include <QtTest>
#include <algorithm>

#include "mg1564_window.h"
#include "mg_test_main.h"

#include "aux_window.h"
#include "context_inspector.h"
#include "editors.h"
#include "finding_audition_panel.h"
#include "midigenesis/timeline/lanes.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;
using namespace mg1564;

namespace {
// Lead (program 79), Bass (program 37), Drums (channel 9), counted from 0; each with four notes.
Composition threeTracks() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track& lead = addTrack(c, "Lead", TrackRole::Lead);
    lead.program = 79;
    Track& bass = addTrack(c, "Bass", TrackRole::Bass);
    bass.program = 37;
    Track& drums = addTrack(c, "Drums", TrackRole::Drums);
    drums.channel = 9;
    for (Track& t : c.tracks)
        for (int n = 0; n < 4; ++n) addNote(c, t, Tick(n) * 480, 400, 60 + n);
    return c;
}

struct Rig : Studio {
    Rig() : Studio(threeTracks()) {}
    explicit Rig(const Composition& c) : Studio(c) {}
    StudioShell* shell() const { return w->studioShell(); }
    StableId id(int i) const { return song().tracks[std::size_t(i)].id; }
    const Track& track(int i) const { return song().tracks[std::size_t(i)]; }
    tl::SharedSelection& sel() const { return shell()->selection(); }
    // The person activates a track in the Tracks panel: the roll, the inspector and the timeline take it.
    void activate(int i) const { emit w->trackPanel()->trackActivated(id(i)); }
    void layeredStep(bool down) const { QTest::keyClick(roll, down ? Qt::Key_Down : Qt::Key_Up, Qt::AltModifier); }
    void singleStep(bool down) const { QTest::keyClick(w->pianoRoll(), down ? Qt::Key_Down : Qt::Key_Up, Qt::AltModifier); }
    int panelRow() const { return w->trackPanel()->currentRow(); }
    // The lane that the timeline above the layered roll marks: the thick frame over the whole lane in what it paints next. -1: none.
    int markedLane() const {
        const ArrangementTimelineView* t = shell()->editTimeline();
        const roll::DrawList painted = t->currentDrawList();
        int lane = -1;
        for (const auto& b : painted.batches) {
            if (b.layer != roll::DrawLayer::Selection || painted.styles[b.style].outline != roll::Outline::Thick) continue;
            for (const auto& r : b.rects)
                for (int i = 0; i < int(song().tracks.size()); ++i)
                    if (r.x == 0 && r.w == t->layout().width && r.y == tl::laneTop(t->layout(), std::size_t(i))) lane = i;
        }
        return lane;
    }
    // The inspector's Set instrument, as the person uses it. The box shows the number that is stored, from 0.
    void setInstrument(int program) const {
        shell()->inspector()->instrumentBox()->setValue(program);
        shell()->inspector()->instrumentApply()->click();
    }
    // Ctrl+click on a lane header of the timeline above the layered roll adds that lane's track.
    void ctrlClickLane(int lane) const {
        ArrangementTimelineView* t = shell()->editTimeline();
        t->show();
        QCoreApplication::processEvents();
        const auto& l = t->layout();
        QTest::mouseClick(t, Qt::LeftButton, Qt::ControlModifier, QPoint(4, tl::laneTop(l, std::size_t(lane)) + l.laneHeight / 2));
    }
    // The Tracks panel fills its rows with the next event after a song is loaded, as it has long done when a person presses a key.
    bool ok(int top = 72) {
        if (!ready(top)) return false;
        QCoreApplication::processEvents();
        return roll->isVisible() && w->trackPanel()->rowCount() == int(song().tracks.size());
    }
};
}  // namespace

class TestMg4519FollowActiveTrack : public QObject {
    Q_OBJECT
private slots:
    void layeredMoveFollows() {
        Rig r;
        QVERIFY(r.ok());
        r.activate(0);
        QCOMPARE(r.sel().activeTrack(), r.id(0));
        QCOMPARE(r.markedLane(), 0);
        r.layeredStep(true);
        QCOMPARE(r.shell()->rollEditor()->layers().active(), r.id(1));
        QCOMPARE(r.sel().activeTrack(), r.id(1));
        QCOMPARE(r.sel().tracks(), std::vector<StableId>{r.id(1)});
        QCOMPARE(r.markedLane(), 1);
        QCOMPARE(r.panelRow(), 1);
        r.setInstrument(33);
        QCOMPARE(r.track(1).program, 33);
        QCOMPARE(r.track(0).program, 79);
    }
    void singleMoveFollows() {
        Rig r;
        QVERIFY(r.ok());
        r.activate(0);
        r.w->pianoRoll()->setTrack(r.id(0));
        r.singleStep(true);
        QCOMPARE(r.w->pianoRoll()->track(), r.id(1));
        QCOMPARE(r.sel().activeTrack(), r.id(1));
        QCOMPARE(r.markedLane(), 1);
        QCOMPARE(r.panelRow(), 1);
        r.setInstrument(33);
        QCOMPARE(r.track(1).program, 33);
        QCOMPARE(r.track(0).program, 79);
    }
    void renameAndLockActOnNewTrack() {
        Rig r;
        QVERIFY(r.ok());
        r.activate(0);
        r.layeredStep(true);
        ContextInspectorPanel* in = r.shell()->inspector();
        in->nameField()->setText(QStringLiteral("Low end"));
        in->renameApply()->click();
        QCOMPARE(QString::fromStdString(r.track(1).name), QStringLiteral("Low end"));
        QCOMPARE(QString::fromStdString(r.track(0).name), QStringLiteral("Lead"));
        in->lockTrackButton()->click();
        QVERIFY(r.track(1).locked);
        QVERIFY(!r.track(0).locked);
    }
    void shiftSelectionKept() {
        Rig r;
        QVERIFY(r.ok());
        r.activate(0);
        r.ctrlClickLane(1);
        QCOMPARE(r.sel().tracks().size(), std::size_t(2));
        QCOMPARE(r.sel().activeTrack(), r.id(1));
        QCOMPARE(r.shell()->rollEditor()->layers().active(), r.id(1));
        r.layeredStep(false);  // to Lead: both kept, Lead active
        QCOMPARE(r.sel().tracks().size(), std::size_t(2));
        QCOMPARE(r.sel().activeTrack(), r.id(0));
        r.layeredStep(true);   // Bass: still both
        r.layeredStep(true);   // Drums: not selected, so it alone
        QCOMPARE(r.sel().tracks(), std::vector<StableId>{r.id(2)});
        QCOMPARE(r.sel().activeTrack(), r.id(2));
    }
    void backForwardAndFindingFollow() {
        Rig r;
        QVERIFY(r.ok());
        r.activate(0);
        emit r.shell()->findingAudition()->openRequested(1, 0, -1);  // a finding on Bass
        QCOMPARE(r.sel().activeTrack(), r.id(1));
        QCOMPARE(r.panelRow(), 1);
        QVERIFY(r.choose("actionViewBack"));
        QCOMPARE(r.shell()->rollEditor()->layers().active(), r.id(0));
        QCOMPARE(r.sel().activeTrack(), r.id(0));
        QVERIFY(r.choose("actionViewForward"));
        QCOMPARE(r.sel().activeTrack(), r.id(1));
    }
    void songOpenSelectsNothingNew() {
        Rig r;
        QVERIFY(r.ok());
        QVERIFY(r.sel().clearTracks() || r.sel().tracks().empty());
        r.doc().loadSong(threeTracks(), QStringLiteral("again"));
        QCoreApplication::processEvents();
        QVERIFY(r.sel().tracks().empty());
        QCOMPARE(r.sel().activeTrack(), StableId{0});
    }
    void auxWindowOnlyMovesItself() {
        Rig r;
        QVERIFY(r.ok());
        r.activate(0);
        AuxWindow* aux = r.shell()->openAuxWindow(shell::AuxKind::Editor);
        QVERIFY(aux && aux->roll() && aux->rollEditor());
        (void)aux->rollEditor()->setActiveTrack(r.id(0));
        QTest::keyClick(aux->roll(), Qt::Key_Down, Qt::AltModifier);
        QCOMPARE(aux->rollEditor()->layers().active(), r.id(1));
        QCOMPARE(r.sel().activeTrack(), r.id(0));
        QCOMPARE(r.sel().tracks(), std::vector<StableId>{r.id(0)});
        QCOMPARE(r.shell()->rollEditor()->layers().active(), r.id(0));
        aux->close();
    }
    void movesAddNoUndo() {
        Rig r;
        QVERIFY(r.ok());
        r.activate(0);
        const QString rev = r.doc().revisionToken();
        const bool canUndo = r.doc().canUndo();
        const std::string before = r.json();
        r.layeredStep(true);
        r.layeredStep(false);
        r.singleStep(true);
        r.ctrlClickLane(2);
        emit r.shell()->findingAudition()->openRequested(1, 0, -1);  // a finding on Bass
        QVERIFY(r.choose("actionViewBack"));
        QVERIFY(r.choose("actionViewForward"));
        QCOMPARE(r.doc().revisionToken(), rev);
        QCOMPARE(r.doc().canUndo(), canUndo);
        QCOMPARE(r.json(), before);
    }
    void lockedTrackCanBeActive() {
        Composition c = threeTracks();
        c.tracks[1].locked = true;
        Rig r(c);
        QVERIFY(r.ok());
        r.activate(0);
        r.layeredStep(true);
        QCOMPARE(r.sel().activeTrack(), r.id(1));
        QCOMPARE(r.panelRow(), 1);
    }
    void removedActiveTrackLeavesSelection() {
        Rig r;
        QVERIFY(r.ok());
        r.activate(0);
        r.layeredStep(true);  // Bass active
        const StableId bass = r.id(1);
        QVERIFY(r.doc().apply(QStringLiteral("remove Bass"), [bass](Composition& c) {
            c.tracks.erase(std::remove_if(c.tracks.begin(), c.tracks.end(), [bass](const Track& t) { return t.id == bass; }), c.tracks.end());
            return okStatus();
        }));
        QCoreApplication::processEvents();
        QVERIFY(!r.sel().isSelected(bass));
        QVERIFY(r.sel().activeTrack() != bass);
    }
    void rangeAndNotesKept() {
        Rig r;
        QVERIFY(r.ok());
        r.activate(0);
        tl::RangeScope range;
        range.tracks = {r.id(0)};
        range.begin = 0;
        range.end = 1920;
        QVERIFY(r.sel().setRange(range));
        const auto same = [&] { return r.sel().range() && r.sel().range()->begin == range.begin && r.sel().range()->end == range.end; };
        QVERIFY2(same(), "the range is not selected");
        r.layeredStep(true);
        QVERIFY2(same(), "the move changed the range");
        QCOMPARE(r.sel().activeTrack(), r.id(1));
        // The inspector's track fields now name Bass.
        QCOMPARE(r.shell()->inspector()->instrumentBox()->value(), 37);
        QCOMPARE(r.shell()->inspector()->nameField()->text(), QStringLiteral("Bass"));
    }
    // Two notes of Lead are selected. The roll drops them with the move when it edits one track only, and keeps them when it edits
    // both tracks. The inspector shows what the roll has, and its track fields belong to Bass.
    void selectedNotesFollowTheRoll() {
        for (const bool bothTracks : {false, true}) {
            Rig r;
            QVERIFY(r.ok());
            r.activate(0);
            if (bothTracks) r.shell()->rollEditor()->setMultiTrack({r.id(0), r.id(1)});
            const std::vector<StableId> two{r.track(0).notes[0].id, r.track(0).notes[1].id};
            QVERIFY(r.sel().setNotes(two));
            const ContextInspectorPanel* in = r.shell()->inspector();
            QCOMPARE(in->inspection().notes, two);
            QCOMPARE(in->instrumentBox()->value(), 79);
            r.layeredStep(true);
            const std::vector<StableId> kept = bothTracks ? two : std::vector<StableId>{};
            QCOMPARE(r.selected(), kept);
            QCOMPARE(r.sel().notes(), kept);
            QCOMPARE(in->inspection().notes, kept);
            QCOMPARE(in->properties()->item(0, 1)->text(), bothTracks ? QStringLiteral("2") : QStringLiteral("Bass"));
            QCOMPARE(in->instrumentBox()->value(), 37);
            QCOMPARE(in->nameField()->text(), QStringLiteral("Bass"));
            r.setInstrument(33);
            QCOMPARE(r.track(1).program, 33);
            QCOMPARE(r.track(0).program, 79);
        }
    }
};

MG_QTEST_MAIN(test_mg4519_follow_active_track, TestMg4519FollowActiveTrack)
#include "test_mg4519_follow_active_track.moc"
