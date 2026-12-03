// MG-497 candidate browser panel (offscreen): spoken names on every control; an empty song says so; stored candidates
// of two tasks appear with their status in words; the section and status filters narrow the rows exactly like the
// Qt-free filter; Enter on a row emits the record hash; browsing stores nothing. Scripted fixtures only.
#include "mg_test_main.h"
#include <QComboBox>
#include <QSignalSpy>
#include <QTableWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "candidate_browser_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestCandidateBrowserPanel : public QObject {
    Q_OBJECT
private slots:
    void browseAndFilter() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "browser", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();

        CandidateBrowserPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(panel.rowCount(), 0);
        QVERIFY(panel.statusText().contains("No candidates are stored"));

        auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).take();
        const std::size_t before = store.read().value()->events(100000).value().size();
        QVERIFY(panel.refresh());
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.rowCount(), 2);
        QCOMPARE(panel.recordHashAt(0), QString::fromStdString(a.recordHash));
        QVERIFY(panel.rowText(0).contains("undecided") && panel.rowText(0).contains("intro"));
        auto* table = panel.findChild<QTableWidget*>("candidateBrowserTable");
        QCOMPARE(table->item(0, 0)->text(), QString("undecided"));

        auto* section = panel.findChild<QComboBox*>("candidateBrowserSection");
        section->setCurrentIndex(section->findData("verse"));
        QCOMPARE(panel.rowCount(), 1);
        QCOMPARE(panel.recordHashAt(0), QString::fromStdString(b.recordHash));
        QCOMPARE(panel.shown().rows, filterCandidates(panel.all(), panel.filter()).rows);
        auto* status = panel.findChild<QComboBox*>("candidateBrowserStatus");
        QVERIFY(status->findData("approved") < 0);  // values come from the stored candidates only

        CandidateFilter none;
        none.section = "verse";              // only values the stored candidates offer can be chosen;
        none.task = a.record.task.str();     // this combination matches nothing (the intro task has no verse)
        panel.setFilter(none);
        QCOMPARE(panel.rowCount(), 0);
        QVERIFY(panel.statusText().contains("No candidate matches"));
        panel.setFilter(CandidateFilter{});
        QCOMPARE(panel.rowCount(), 2);

        QSignalSpy chosen(&panel, &CandidateBrowserPanel::candidateChosen);
        table->setFocus();
        table->selectRow(1);
        QTest::keyClick(table, Qt::Key_Return);
        QCOMPARE(chosen.count(), 1);
        QCOMPARE(chosen.at(0).at(0).toString(), QString::fromStdString(b.recordHash));
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
    }
};

MG_QTEST_MAIN(test_candidate_browser_panel, TestCandidateBrowserPanel)
#include "test_candidate_browser_panel.moc"
