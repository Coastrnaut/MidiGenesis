// MG-480 reviewer dashboard panel (offscreen): spoken names; the measurement basis is visible; counts equal the rows
// listed; coverage rows say in words whether each section was reviewed; findings rows name metric, bars and section;
// Refresh with Alt+U measures again after the song changed (coverage moves to "older version"); nothing is written.
#include "mg_test_main.h"
#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTreeWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "reviewer_dashboard_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestReviewerDashboardPanel : public QObject {
    Q_OBJECT
private slots:
    void readByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "review", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        Composition c = mgtest::modeSong();
        for (int i = 0; i < 24; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = 8 * mgtest::kModeBar + i * (mgtest::kModeBar / 12);
            n.duration = mgtest::kModeBar / 16;
            n.pitch = 52 + (i % 7);
            c.tracks[0].notes.push_back(n);
        }
        QVERIFY(person.edit(c, "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded})
            QVERIFY(mgtest::moveTask(sessions, sid, "review@song", to, TaskActor::systemActor()).ok());
        const std::size_t before = store.read().value()->events(100000).value().size();

        ReviewerDashboardPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.basisText(), QString::fromUtf8(kMeasurementBasis));
        QCOMPARE(panel.findingTexts().size(), static_cast<int>(panel.dashboard().unresolvedCount()));
        QVERIFY(panel.findingTexts().size() > 0);
        QVERIFY(panel.countsText().contains(QString::number(panel.dashboard().unresolvedCount()) + " unresolved"));
        QCOMPARE(panel.coverageTexts().size(), 3);
        for (const auto& row : panel.coverageTexts()) QVERIFY(row.contains("reviewed at this version"));
        QCOMPARE(panel.notMeasuredTexts().size(), static_cast<int>(panel.dashboard().notMeasuredCount()));

        // The song changes; Refresh by keyboard.
        Composition c2 = song.snapshot("main").take().envelope.score;
        c2.tracks[0].notes.front().pitch += 1;
        QVERIFY(person.edit(c2, "edit").ok());
        const std::size_t afterEdit = store.read().value()->events(100000).value().size();
        auto* coverage = panel.findChild<QTreeWidget*>("reviewerDashboardCoverage");
        coverage->setFocus();
        QTest::keyClick(coverage, Qt::Key_U, Qt::AltModifier);
        for (const auto& row : panel.coverageTexts()) QVERIFY(row.contains("older version"));
        QCOMPARE(store.read().value()->events(100000).value().size(), afterEdit);
        QVERIFY(afterEdit > before);  // only the person's edit wrote anything
        const QString all = (panel.countsText() + panel.coverageTexts().join(" ") + panel.findingTexts().join(" ")).toLower();
        for (const char* w : {"grade", "quality score", "heard", "listen", "excellent"}) QVERIFY(!all.contains(w));
    }

    // MG-3333 FR-007: a finding that is no longer flagged, but whose round changed nothing, is a row of its own state, and the
    // reason is in the text a screen reader gets.
    void notResolvedRowSaysWhy() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "review", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        CritiqueRoundRecord gone;
        gone.loop = "loop1";
        gone.round = 1;
        gone.kept = true;  // and no stored version: the round cannot show that it changed the bars
        gone.findingId = "absent@bar3";
        gone.citation = CritiqueCitation{"critic", "no_such_metric_now", "phrase", "", 3, 1, 1.0, 0.5, 2.0};
        {
            auto tx = store.write();
            QVERIFY(tx.ok());
            QVERIFY(tx.value()->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().value(), kCritiqueRoundEvent,
                                                            mgtest::taskId(sessions, sid, "review@song").str(), critiqueRoundToJson(gone).dump(),
                                                            ws::UtcTime{1700000000000}}).ok());
            QVERIFY(tx.value()->commit().ok());
        }
        ReviewerDashboardPanel panel(song, sessions);
        QCOMPARE(panel.dashboard().notResolvedCount(), std::size_t(1));
        auto* findings = panel.findChild<QTreeWidget*>("reviewerDashboardFindings");
        QVERIFY(findings);
        QTreeWidgetItem* row = nullptr;
        int rows = 0;
        for (int i = 0; i < findings->topLevelItemCount(); ++i)
            if (findings->topLevelItem(i)->text(1) == QStringLiteral("no_such_metric_now")) row = findings->topLevelItem(i), ++rows;
        QCOMPARE(rows, 1);
        QCOMPARE(row->text(0), QStringLiteral("not counted as resolved"));
        QCOMPARE(row->text(2), QStringLiteral("bar 3"));
        const QString spoken = row->data(0, Qt::AccessibleTextRole).toString();
        QVERIFY2(spoken.contains(QStringLiteral("not counted as resolved: ") + QString::fromUtf8(kNoRoundVersion)), qPrintable(spoken));
    }

    // MG-2672 T010: a round without a place in the song shows no bar, on the screen and to a screen reader.
    void unlocatedRoundShowsNoBar() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "review", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        CritiqueRoundRecord round;
        round.loop = "loop1";
        round.round = 1;
        round.kept = true;
        round.findingId = "planted.gone@gone";
        round.citation = roundCitation(CriticReport{}, round.findingId, "planted.gone", "");
        {
            auto tx = store.write();
            QVERIFY(tx.ok());
            QVERIFY(tx.value()->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().value(), kCritiqueRoundEvent,
                                                            mgtest::taskId(sessions, sid, "review@song").str(), critiqueRoundToJson(round).dump(),
                                                            ws::UtcTime{1700000000000}}).ok());
            QVERIFY(tx.value()->commit().ok());
        }
        ReviewerDashboardPanel panel(song, sessions);
        auto* findings = panel.findChild<QTreeWidget*>("reviewerDashboardFindings");
        QVERIFY(findings);
        QTreeWidgetItem* row = nullptr;
        for (int i = 0; i < findings->topLevelItemCount(); ++i)
            if (findings->topLevelItem(i)->text(1) == QStringLiteral("planted.gone")) row = findings->topLevelItem(i);
        QVERIFY(row);
        QCOMPARE(row->text(0), QStringLiteral("not counted as resolved"));
        QCOMPARE(row->text(2), QStringLiteral("not located"));
        const QString spoken = row->data(0, Qt::AccessibleTextRole).toString();
        QVERIFY2(spoken.contains(QStringLiteral("not located in the song")) && !spoken.contains(QStringLiteral("bar 1")), qPrintable(spoken));
    }
};

MG_QTEST_MAIN(test_reviewer_dashboard_panel, TestReviewerDashboardPanel)
#include "test_reviewer_dashboard_panel.moc"
