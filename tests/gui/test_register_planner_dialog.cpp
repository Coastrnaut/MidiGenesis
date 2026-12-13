// MG-638 register planner dialog (offscreen): spoken names on every control; opening and closing never change the song;
// Apply commits exactly the proposed octave moves as one undo step whose register collisions equal the shown after
// value; a locked track is listed as fixed and its notes stay; a song with nothing to gain disables Apply; a song changed
// after opening is refused as stale and stays as it is.
#include "mg_test_main.h"
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "midigenesis/arrange/register_planner.h"
#include "register_planner_dialog.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string dump(const Composition& c) { return toJson(c).dump(); }

// Pad and keys in the same middle notes over a low bass.
Composition crowded() {
    Composition c;
    auto track = [&](const char* name, TrackRole role, int program, int channel) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.program = program;
        t.channel = channel;
        return t;
    };
    Track bass = track("bass", TrackRole::Bass, 33, 0), pad = track("pad", TrackRole::Pad, 89, 1), keys = track("keys", TrackRole::Piano, 0, 2);
    const Tick bar = 1920;
    for (int b = 0; b < 4; ++b) {
        bass.notes.push_back({c.allocateId(), b * bar, bar, 33, 80});
        for (int p : {57, 60, 64}) pad.notes.push_back({c.allocateId(), b * bar, bar, p, 70});
        for (int k = 0; k < 4; ++k) keys.notes.push_back({c.allocateId(), b * bar + k * 480, 480, 58 + 2 * (k % 3), 80});
    }
    Section s;
    s.label = "verse";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    c.sections.push_back(s);
    c.tracks = {bass, pad, keys};
    return c;
}

int undoDepth(StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo()) { doc.undo(); ++n; }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}
}  // namespace

class TestRegisterPlannerDialog : public QObject {
    Q_OBJECT
private slots:
    void namesAndNoChangeOnOpen() {
        StudioDocument doc;
        doc.setComposition(crowded(), "load");
        const std::string before = dump(doc.comp());
        const int depth = undoDepth(doc);
        {
            RegisterPlannerDialog dlg(&doc);
            dlg.show();
            QVERIFY(QTest::qWaitForWindowExposed(&dlg));
            const auto defects = namingDefects(&dlg);
            for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
            QVERIFY(defects.isEmpty());
            for (const char* name : {"registerPlannerSummary", "registerPlannerTable", "registerPlannerOverlaps", "registerPlannerApply",
                                     "registerPlannerClose"}) {
                auto* w = dlg.findChild<QWidget*>(name);
                QVERIFY2(w, name);
                QVERIFY2(w->focusPolicy() & Qt::TabFocus, name);
                // A label is announced by its own text (a fixed accessible name would hide it); other controls carry a name.
                if (auto* label = qobject_cast<QLabel*>(w)) QVERIFY2(!label->text().isEmpty(), name);
                else QVERIFY2(!w->accessibleName().isEmpty(), name);
            }
            QVERIFY(dlg.plan().changed);
            QCOMPARE(dlg.table()->rowCount(), 3);
            QVERIFY(dlg.overlapList()->count() >= 1);
            QVERIFY(dlg.applyButton()->isEnabled());
            QVERIFY(dlg.summaryText().contains("Nothing changes until you apply it"));
            dlg.findChild<QPushButton*>("registerPlannerClose")->click();
        }
        QCOMPARE(dump(doc.comp()), before);
        QCOMPARE(undoDepth(doc), depth);
    }

    void applyIsOneUndoStep() {
        StudioDocument doc;
        doc.setComposition(crowded(), "load");
        const std::string before = dump(doc.comp());
        const int depth = undoDepth(doc);
        RegisterPlannerDialog dlg(&doc);
        const auto plan = dlg.plan();
        QVERIFY(plan.changed);
        QString why;
        QVERIFY2(dlg.applyProposal(&why), qPrintable(why));
        QCOMPARE(undoDepth(doc), depth + 1);
        const auto after = arrange::registerCollisions(doc.comp());
        QCOMPARE(after.collidingNotes, plan.after.collidingNotes);
        QVERIFY(after.collidingNotes < plan.before.collidingNotes);
        QCOMPARE(dump(doc.comp()), dump(arrange::applyScoreRegisterPlan(crowded(), plan)));
        doc.undo();
        QCOMPARE(dump(doc.comp()), before);
    }

    void lockedTrackIsFixed() {
        StudioDocument doc;
        Composition c = crowded();
        c.tracks[1].locked = true;  // pad
        doc.setComposition(c, "load");
        RegisterPlannerDialog dlg(&doc);
        bool sawLocked = false;
        for (int r = 0; r < dlg.table()->rowCount(); ++r)
            if (dlg.table()->item(r, 0)->text() == "pad") {
                QVERIFY(dlg.table()->item(r, 6)->text().contains("locked"));
                QCOMPARE(dlg.table()->item(r, 5)->text(), QString("none"));
                sawLocked = true;
            }
        QVERIFY(sawLocked);
        QString why;
        QVERIFY2(dlg.applyProposal(&why), qPrintable(why));
        QCOMPARE(doc.comp().tracks[1].notes, c.tracks[1].notes);
    }

    void nothingToGainDisablesApply() {
        StudioDocument doc;
        Composition c = crowded();
        c.tracks.resize(1);  // bass only
        doc.setComposition(c, "load");
        RegisterPlannerDialog dlg(&doc);
        QVERIFY(!dlg.plan().changed);
        QVERIFY(!dlg.applyButton()->isEnabled());
        QVERIFY(dlg.summaryText().contains("current layout is kept"));
        QVERIFY(!dlg.applyProposal());
        QCOMPARE(dump(doc.comp()), dump(c));
    }

    void staleSongIsRefused() {
        StudioDocument doc;
        doc.setComposition(crowded(), "load");
        RegisterPlannerDialog dlg(&doc);
        Composition edited = crowded();
        edited.title = "edited elsewhere";
        doc.setComposition(edited, "edit");
        QString why;
        QVERIFY(!dlg.applyProposal(&why));
        QVERIFY(!why.isEmpty());
        QVERIFY(dlg.summaryText().startsWith("Not applied"));
        QCOMPARE(dump(doc.comp()), dump(edited));
        QVERIFY(!dlg.summaryText().contains("harmony"));  // MG-1623: no warning when no chord or key changed
    }

    // MG-1623: chords written over the planned bars after the dialog opened are named; nothing is applied.
    void staleHarmonyIsNamed() {
        StudioDocument doc;
        doc.setComposition(crowded(), "load");
        RegisterPlannerDialog dlg(&doc);
        QVERIFY(dlg.plan().changed);
        Composition edited = crowded();
        ChordEvent e;
        e.start = edited.timeMap.barToTick(1);
        e.duration = edited.timeMap.ticksPerBar(1);
        e.symbol = "F";
        e.root = 5;
        e.pitchClasses = {5, 9, 0};
        edited.chords.push_back(e);
        doc.setComposition(edited, "chord");
        QString why;
        QVERIFY(!dlg.applyProposal(&why));
        QVERIFY2(dlg.summaryText().startsWith("Not applied") && why.endsWith("The harmony under this part changed after it was prepared: chords bars 2."),
                 qPrintable(why));
        QCOMPARE(dump(doc.comp()), dump(edited));
    }
};

MG_QTEST_MAIN(test_register_planner_dialog, TestRegisterPlannerDialog)
#include "test_register_planner_dialog.moc"
