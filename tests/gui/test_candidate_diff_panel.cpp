// MG-498 before/after note diff panel (offscreen): spoken names; a stored candidate's added note is listed with its
// label and cue and drawn over the base in the read-only roll; the legend states the cues in words; arrow keys move
// through the list and select the note in the roll when it exists in the shown version; edits in the roll are refused
// (no edit path); viewing stores nothing; a missing candidate is reported.
#include "mg_test_main.h"
#include <QListWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "candidate_diff_panel.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestCandidateDiffPanel : public QObject {
    Q_OBJECT
private slots:
    void showsLabelledDiff() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "diff", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();

        CandidateDiffPanel panel(song);
        panel.resize(900, 600);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const std::size_t before = store.read().value()->events(100000).value().size();
        QVERIFY(panel.showCandidate(QString::fromStdString(cand.recordHash)));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.summaryText().contains("1 added, 0 removed, 0 changed, 20 unchanged"));
        QVERIFY(panel.legendText().contains("+ added") && panel.legendText().contains("x removed") && panel.legendText().contains("~ changed"));
        QCOMPARE(panel.changeRows(), 1);
        QVERIFY(panel.changeText(0).startsWith("+  Added - Added: Bass note"));
        QVERIFY(panel.roll()->hasProposalPreview());
        QCOMPARE(panel.roll()->proposalPreview()->added, std::size_t(1));
        QVERIFY(panel.roll()->accessibleDescription().contains("Added: Bass note"));
        auto* list = panel.findChild<QListWidget*>("candidateDiffList");
        list->setFocus();
        QTest::keyClick(list, Qt::Key_Down);
        QVERIFY(panel.statusText().contains("Added: Bass note"));
        // Two songs directly: a changed and a removed note; arrowing to the changed one selects it in the roll.
        Composition a = mgtest::modeSong(), b = a;
        b.tracks[0].notes[3].pitch += 2;
        const StableId changedId = b.tracks[0].notes[3].id;
        b.tracks[0].notes.erase(b.tracks[0].notes.begin() + 7);
        QVERIFY(panel.showSongs(a, b, "before", "after"));
        QCOMPARE(panel.changeRows(), 2);
        QVERIFY(panel.changeText(0).contains("Changed: pitch"));
        QVERIFY(panel.changeText(1).contains("Removed"));
        list->setCurrentRow(0);
        QCOMPARE(panel.roll()->gesture().selectedIds(), std::vector<StableId>{changedId});
        // The roll has no edit path: a delete key on the selection is refused, the shown song is unchanged.
        QSignalSpy refused(panel.roll(), &LayeredRollWidget::editRefused);
        panel.roll()->setFocus();
        QTest::keyClick(panel.roll(), Qt::Key_Delete);
        QVERIFY(refused.count() >= 1);
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
        QVERIFY(!panel.showCandidate("missing"));
        QVERIFY(panel.statusText().contains("could not be computed"));
    }
};

MG_QTEST_MAIN(test_candidate_diff_panel, TestCandidateDiffPanel)
#include "test_candidate_diff_panel.moc"
