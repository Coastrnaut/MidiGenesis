// MG-472 agent findings panel (offscreen): spoken names; one row per stored finding with the severity as a word (a
// non-colour cue) and "not recorded" when no severity was stored; Enter and double-click on a row emit the navigation
// target (track, tick range, present notes); the caveat area follows the current row (registry caveats with the
// measurement basis for metric findings); viewing stores nothing; an unknown session is reported. MG-2243: the Support
// column and a whole-song finding that keeps the view.
#include "mg_test_main.h"
#include <QPlainTextEdit>
#include <QSignalSpy>
#include <QTableWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "agent_findings_panel.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/orchestration/proposal_detail.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestAgentFindingsPanel : public QObject {
    Q_OBJECT
private slots:
    void showAndNavigate() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "findings", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        const auto view = sessions.load(sid).take();
        const ws::TaskId harmony = view.task("harmony@song")->record.id;
        const Composition head = song.snapshot("main").take().envelope.score;
        const StableId bar6 = head.tracks[0].notes[5].id;
        const std::string metric = analysis::metricRegistry().front().id;
        CriticReport report;
        CriticFinding f;
        f.id = metric + "@bar5";
        f.metric = metric;
        f.kind = "bar";
        f.bar = 6;
        f.track = "Bass";
        f.value = 0.9;
        f.typical = 0.5;
        f.deviation = 0.4;
        f.severity = 0.8;
        f.confidence = 0.7;
        f.noteIds = {bar6};
        f.text = "Bass measures high in bar 6.";
        report.findings = {f};
        QCOMPARE(recordCriticFindings(song, ids, harmony, report, ws::UtcTime{1700000100000}).value(), std::size_t{1});
        auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s03", "main").take();
        QVERIFY(recordCandidateRationale(song, ids, CandidateRationale{cand.recordHash, RationaleSource::Result, "Adds a pickup.", {{"Bass", 14, "Leaves space."}}},
                                         ws::UtcTime{1700000300000})
                    .ok());

        AgentFindingsPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const std::size_t before = store.read().value()->events(100000).value().size();
        QVERIFY(panel.showSession(QString::fromStdString(sid.str())));
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.rowCount(), 2);
        QCOMPARE(panel.cellText(0, 0), QString("high (0.8)"));
        QCOMPARE(panel.cellText(1, 0), QString("not recorded"));
        // MG-2243: the support of each finding, right after its severity
        auto* header = panel.findChild<QTableWidget*>("agentFindingsTable")->horizontalHeaderItem(1);
        QVERIFY(header && header->text() == "Support");
        QCOMPARE(panel.cellText(0, 1), QString("confidence 0.7; 1 of 1 cited notes present"));
        QCOMPARE(panel.cellText(1, 1), QString("support not recorded"));
        QVERIFY(panel.viewText().contains("high severity (0.8), support: confidence 0.7; 1 of 1 cited notes present"));
        QVERIFY(panel.cellText(0, 3).contains("bars 6-6") && panel.cellText(0, 3).contains("verse"));
        QCOMPARE(panel.cellText(1, 4), QString("Leaves space."));
        QVERIFY(panel.statusText().contains("2 finding"));

        QSignalSpy spy(&panel, &AgentFindingsPanel::navigateRequested);
        auto* table = panel.findChild<QTableWidget*>("agentFindingsTable");
        QVERIFY(table);
        table->setFocus();
        table->setCurrentCell(0, 0);
        QVERIFY(panel.caveatText().contains(QString::fromStdString(kMeasurementBasis)));
        QVERIFY2(panel.caveatText().startsWith("Source: ") && panel.caveatText().section('\n', 0, 0).contains(" measured ") &&
                     panel.caveatText().section('\n', 0, 0).endsWith("bars 6-6 (verse)."),  // MG-2705: the source comes first
                 qPrintable(panel.caveatText()));
        QTest::keyClick(table, Qt::Key_Return);
        QCOMPARE(spy.count(), 1);
        auto args = spy.takeFirst();
        QCOMPARE(args.at(0).toString(), QString("Bass"));
        QCOMPARE(args.at(1).toLongLong(), qint64{9600});
        QCOMPARE(args.at(2).toLongLong(), qint64{11520});
        QCOMPARE(args.at(3).value<QList<qint64>>(), QList<qint64>{static_cast<qint64>(bar6)});
        QVERIFY(panel.lastTarget() && panel.lastTarget()->fromBar == 6);

        table->setCurrentCell(1, 0);
        QCOMPARE(panel.caveatText(), QString("Source: no measured value was recorded; bars 14-14 (chorus).\n") + QString::fromStdString(kStatedFindingCaveat));
        const QRect r = table->visualItemRect(table->item(1, 1));
        QTest::mouseClick(table->viewport(), Qt::LeftButton, Qt::NoModifier, r.center());  // the press a real double-click begins with
        QCOMPARE(spy.count(), 0);
        QTest::mouseDClick(table->viewport(), Qt::LeftButton, Qt::NoModifier, r.center());
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(1).toLongLong(), qint64{13 * mgtest::kModeBar});
        QVERIFY(!panel.activateRow(7));
        QVERIFY(!panel.viewText().contains("chain of thought") && !panel.viewText().contains("thinking"));

        QVERIFY(!panel.showSession("ses_missing"));
        QVERIFY(panel.statusText().contains("could not be read"));
        QCOMPARE(panel.rowCount(), 0);
    }

    // MG-2243 AC-5: a finding over every bar of the song that cites no notes is shown as "whole song" and Enter on it
    // moves no view; a bar finding of the same session still navigates.
    void wholeSongKeepsView() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "findings", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        const ws::TaskId harmony = sessions.load(sid).take().task("harmony@song")->record.id;
        const std::string metric = analysis::metricRegistry().front().id;
        CriticFinding whole;
        whole.id = metric + "@track0";
        whole.metric = metric;
        whole.kind = "track";
        whole.bar = 1;
        whole.bars = 20;
        whole.track = "Bass";
        whole.severity = 0.9;
        whole.confidence = 0.6;
        whole.text = "Bass measures high over the song.";
        CriticFinding bar = whole;
        bar.id = metric + "@bar5";
        bar.kind = "bar";
        bar.bar = 6;
        bar.bars = 1;
        bar.severity = 0.5;
        bar.text = "Bass measures high in bar 6.";
        CriticReport report;
        report.findings = {whole, bar};
        QVERIFY(recordCriticFindings(song, ids, harmony, report, ws::UtcTime{1700000100000}).ok());
        AgentFindingsPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.showSession(QString::fromStdString(sid.str())));
        QCOMPARE(panel.rowCount(), 2);
        QCOMPARE(panel.cellText(0, 3), QString("Bass, whole song"));
        QCOMPARE(panel.cellText(0, 1), QString("confidence 0.6; no notes cited"));
        QSignalSpy spy(&panel, &AgentFindingsPanel::navigateRequested);
        auto* table = panel.findChild<QTableWidget*>("agentFindingsTable");
        table->setFocus();
        table->setCurrentCell(0, 0);
        QTest::keyClick(table, Qt::Key_Return);
        QCOMPARE(spy.count(), 0);
        QVERIFY(!panel.lastTarget());
        QCOMPARE(panel.statusText(), QString("This finding is about the whole song; the view stays where it is."));
        table->setCurrentCell(1, 0);
        QTest::keyClick(table, Qt::Key_Return);
        QCOMPARE(spy.count(), 1);
        QVERIFY(panel.lastTarget() && panel.lastTarget()->fromBar == 6);
    }
};

MG_QTEST_MAIN(test_agent_findings_panel, TestAgentFindingsPanel)
#include "test_agent_findings_panel.moc"
