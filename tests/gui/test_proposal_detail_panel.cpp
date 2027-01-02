// MG-455 proposal detail panel (offscreen): spoken names; the header names role, source (mock), profile and model; the
// changed note is one table row with bar and beat; without a recorded summary the panel says so; with one it shows it
// with the disclaimer and never as reasoning; viewing stores nothing.
#include "mg_test_main.h"
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "proposal_detail_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestProposalDetailPanel : public QObject {
    Q_OBJECT
private slots:
    // MG-3013 (AC-1, backlog.cap_3013.ac01_detail_role): a candidate without a role is refused when it is stored, so the
    // header always has a role to name (the words for an empty role: core.role_completion).
    void emptyRole() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "detail", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        const std::string none;
        const auto refused = mgtest::produceCandidateAs(song, sessions, sid, "bass@s01", "main", 43, &none);
        QVERIFY(!refused.ok());
        QCOMPARE(refused.error().code, std::string("cand.provenance"));
        auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();
        ProposalDetailPanel panel(song);
        QVERIFY(panel.showCandidate(QString::fromStdString(cand.recordHash)));
        QVERIFY2(panel.headerText().startsWith("Role bass_specialist"), qPrintable(panel.headerText()));
    }
    void showDetail() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "detail", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();

        ProposalDetailPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const std::size_t before = store.read().value()->events(100000).value().size();
        QVERIFY(panel.showCandidate(QString::fromStdString(cand.recordHash)));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.headerText().contains("bass_specialist") && panel.headerText().contains("scripted test result (mock)"));
        QVERIFY(panel.headerText().contains("scripted-fixture"));
        QCOMPARE(panel.changeRows(), 1);
        auto* changes = panel.findChild<QTableWidget*>("proposalDetailChanges");
        QCOMPARE(changes->item(0, 0)->text(), QString("added"));
        QCOMPARE(changes->item(0, 2)->text(), QString("bar 1 beat 3"));
        auto* rationale = panel.findChild<QPlainTextEdit*>("proposalDetailRationale");
        QCOMPARE(rationale->toPlainText(), QString("No summary was recorded with this result."));
        QVERIFY(panel.statusText().contains("bars 1-1"));
        QCOMPARE(store.read().value()->events(100000).value().size(), before);

        QVERIFY(recordCandidateRationale(song, ids, CandidateRationale{cand.recordHash, RationaleSource::Result, "Adds a passing tone.", {}},
                                         ws::UtcTime{1700000000000})
                    .ok());
        QVERIFY(panel.showCandidate(QString::fromStdString(cand.recordHash)));
        QVERIFY(rationale->toPlainText().startsWith("Adds a passing tone."));
        QVERIFY(rationale->toPlainText().contains("not the model's internal reasoning"));
        QVERIFY(!panel.detailText().contains("chain of thought") && !panel.detailText().contains("thinking"));
        QVERIFY(!panel.showCandidate("missing"));
        QVERIFY(panel.statusText().contains("could not be read"));
    }
};

MG_QTEST_MAIN(test_proposal_detail_panel, TestProposalDetailPanel)
#include "test_proposal_detail_panel.moc"
