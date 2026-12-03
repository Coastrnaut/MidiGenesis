// MG-499 side-by-side roll (offscreen): base and candidate rolls stay on the same ticks and pitches after scroll and
// zoom in either view (keyboard and API); a selection on one side selects the same stable IDs on the other and names
// notes without a counterpart; every edit attempt on either side (draw, delete, move by keyboard) is refused through the
// read-only sink and changes neither song, the stored candidate or the workspace; promotion needs an explicit
// confirmation and only then emits the request; declining changes nothing.
#include "mg_test_main.h"
#include <QPushButton>
#include <QSignalSpy>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "midigenesis/core/project.h"
#include "pianoroll_raster.h"
#include "side_by_side_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {
std::string bytes(const Composition& c) { return toJson(c).dump(); }
}  // namespace

class TestSideBySidePanel : public QObject {
    Q_OBJECT
private slots:
    void synchronizedAndImmutable() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "sbs", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();

        SideBySideRollPanel panel(song);
        panel.resize(900, 700);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const std::size_t events0 = store.read().value()->events(100000).value().size();
        const auto main0 = song.snapshot("main").take().token.str();
        QVERIFY(panel.showCandidate(QString::fromStdString(cand.recordHash)));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        const std::string baseBytes = bytes(panel.baseSong()), candBytes = bytes(panel.candidateSong());

        // Scroll and zoom in either view: the other follows to the same ticks and pitches.
        auto* b = panel.baseRoll();
        auto* c = panel.candidateRoll();
        b->zoomTime(2, 100);
        b->panView(300, 40);
        QCOMPARE(c->viewport().scrollX, b->viewport().scrollX);
        QCOMPARE(c->viewport().scrollY, b->viewport().scrollY);
        QCOMPARE(c->viewport().zoom.num, b->viewport().zoom.num);
        QCOMPARE(c->viewport().zoom.den, b->viewport().zoom.den);
        QCOMPARE(c->viewport().visibleTicks().begin, b->viewport().visibleTicks().begin);
        c->setFocus();
        QTest::keyClick(c, Qt::Key_PageUp);  // one octave (keyboard)
        QTest::keyClick(c, Qt::Key_Equal, Qt::ControlModifier);
        QCOMPARE(b->viewport().scrollY, c->viewport().scrollY);
        QCOMPARE(b->viewport().zoom.num, c->viewport().zoom.num);
        QCOMPARE(b->viewport().zoom.den, c->viewport().zoom.den);
        QCOMPARE(b->viewport().pitchAtY(0), c->viewport().pitchAtY(0));

        // Selection: shared IDs follow; the candidate's added note has no counterpart.
        const StableId shared = panel.baseSong().tracks[0].notes[2].id;
        StableId added = 0;
        for (const auto& n : panel.candidateSong().tracks[0].notes)
            if (!panel.baseRoll()->scene()->findNote(n.id)) added = n.id;
        QVERIFY(added != 0);
        b->adoptSelection({shared});
        QCOMPARE(c->gesture().selectedIds(), std::vector<StableId>{shared});
        c->adoptSelection({shared, added});
        QCOMPARE(b->gesture().selectedIds(), std::vector<StableId>{shared});
        QVERIFY(panel.selectionText().contains("Only on the candidate side: " + QString::number(added)));

        // Edits are refused on both sides; nothing changes anywhere.
        for (auto* roll : {b, c}) {
            QSignalSpy refused(roll, &LayeredRollWidget::editRefused);
            roll->setFocus();
            roll->adoptSelection({shared});
            QTest::keyClick(roll, Qt::Key_Delete);
            QTest::keyClick(roll, Qt::Key_Up, Qt::AltModifier);
            QTest::keyClick(roll, Qt::Key_B);  // draw tool, then Ctrl+Enter adds a note after the cursor
            QTest::keyClick(roll, Qt::Key_Return, Qt::ControlModifier);
            QVERIFY(refused.count() >= 1);
        }
        QVERIFY(panel.refusedEdits() >= 2);
        QVERIFY(panel.statusText().contains("cannot be edited"));
        QCOMPARE(bytes(panel.baseSong()), baseBytes);
        QCOMPARE(bytes(panel.candidateSong()), candBytes);
        QCOMPARE(bytes(loadCandidate(song, cand.recordHash).take().envelope.score), candBytes);
        QCOMPARE(store.read().value()->events(100000).value().size(), events0);
        QCOMPARE(song.snapshot("main").take().token.str(), main0);

        // Promotion: explicit confirmation first; declining changes nothing; confirming only emits the request.
        QSignalSpy promote(&panel, &SideBySideRollPanel::promotionRequested);
        QString asked;
        panel.setConfirm([&asked](const QString& q) {
            asked = q;
            return false;
        });
        panel.findChild<QPushButton*>("sideBySidePromote")->click();
        QVERIFY(asked.contains("Promote candidate"));
        QCOMPARE(promote.count(), 0);
        QVERIFY(panel.statusText().contains("Not promoted"));
        panel.setConfirm([](const QString&) { return true; });
        panel.findChild<QPushButton*>("sideBySidePromote")->click();
        QCOMPARE(promote.count(), 1);
        QCOMPARE(promote.at(0).at(0).toString(), QString::fromStdString(cand.recordHash));
        QCOMPARE(store.read().value()->events(100000).value().size(), events0);
        QCOMPARE(song.snapshot("main").take().token.str(), main0);
        // The host's approval path is the promotion: the person's compare-and-commit of the stored candidate.
        QVERIFY(approveCandidate(person, cand.record, "promoted from side by side").ok());
        QVERIFY(song.snapshot("main").take().token.str() != main0);

        // Edge cases: a missing candidate is reported and the shown views stay as they were; songs shown directly
        // cannot be promoted.
        QVERIFY(!panel.showCandidate("missing"));
        QVERIFY(panel.statusText().contains("could not be read"));
        QCOMPARE(bytes(panel.candidateSong()), candBytes);
        QVERIFY(panel.showSongs(panel.baseSong(), panel.candidateSong(), "a", "b"));
        QVERIFY(!panel.findChild<QPushButton*>("sideBySidePromote")->isEnabled());
        const int before = promote.count();
        panel.requestPromotion();
        QCOMPARE(promote.count(), before);
        QVERIFY(panel.statusText().contains("Only a stored candidate can be promoted"));
    }
};

MG_QTEST_MAIN(test_side_by_side_panel, TestSideBySidePanel)
#include "test_side_by_side_panel.moc"
