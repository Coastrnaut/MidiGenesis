// MG-506 variant ranking panel (offscreen): spoken names; adding a criterion and ranking by keyboard lists every
// candidate with an explanation and the inputs fingerprint; the same criteria give the same fingerprint again; the
// panel has no approve or promote control and ranking writes nothing; no criterion is refused with a reason.
#include "mg_test_main.h"
#include <QPushButton>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "variant_ranking_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestVariantRankingPanel : public QObject {
    Q_OBJECT
private slots:
    void rankByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "rank", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 60).take();
        mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 30).take();
        const auto events = store.read().value()->events(100000).value().size();
        const auto mainBefore = song.snapshot("main").take().token.str();

        VariantRankingPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.setTaskOf(QString::fromStdString(c1.recordHash)));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        for (auto* b : panel.findChildren<QPushButton*>()) {
            const QString t = b->text().toLower();  // action labels; spoken names may say "nothing is approved"
            QVERIFY2(!t.contains("approve") && !t.contains("promote") && !t.contains("accept"), qPrintable(t));
        }

        // No criterion: refused.
        QVERIFY(!panel.rank());
        QVERIFY(panel.statusText().startsWith("Not ranked"));

        QVERIFY(panel.addMetricCriterion("pitch.range_semitones", analysis::ObjectiveSense::More, 1.0));
        QVERIFY(!panel.addMetricCriterion("no.such.metric", analysis::ObjectiveSense::More, 1.0));
        QCOMPARE(panel.criteriaLines().size(), 1);
        auto* rank = panel.findChild<QPushButton*>("variantRankingRun");
        rank->setFocus();
        QTest::keyClick(rank, Qt::Key_Space);
        QCOMPARE(panel.resultLines().size(), 3);
        QVERIFY(panel.resultLines().front().startsWith("1. "));
        QVERIFY(panel.explanation(1).contains("pitch.range_semitones"));
        QCOMPARE(panel.inputsHash().size(), 64);
        QVERIFY(panel.statusText().contains("approves nothing"));
        const QString hash = panel.inputsHash();
        QVERIFY(panel.rank());
        QCOMPARE(panel.inputsHash(), hash);
        // Choices with no recorded choices: unknown for everyone, never zero.
        panel.setPreferenceWeight(1.0);
        panel.setUnknownLast(true);
        panel.setDiversity(0.3);
        QVERIFY(panel.rank());
        QVERIFY(panel.resultLines().front().contains("unknown"));
        QVERIFY(panel.inputsHash() != hash);

        // A target band criterion (FR-001); an inverted band is refused with a reason.
        QVERIFY(!panel.addMetricCriterion("pitch.range_semitones", analysis::ObjectiveSense::Target, 1.0, 0.8, 0.2));
        QVERIFY(panel.statusText().contains("target band"));
        panel.clearCriteria();
        panel.setPreferenceWeight(0.0);
        QVERIFY(panel.addMetricCriterion("pitch.range_semitones", analysis::ObjectiveSense::Target, 1.0, 0.2, 0.4));
        QVERIFY(panel.criteriaLines().front().contains("band 0.2..0.4"));
        QVERIFY(panel.rank());
        QVERIFY(panel.explanation(1).contains("target 0.2..0.4"));

        QCOMPARE(store.read().value()->events(100000).value().size(), events);
        QCOMPARE(song.snapshot("main").take().token.str(), mainBefore);
    }
};

MG_QTEST_MAIN(test_variant_ranking_panel, TestVariantRankingPanel)
#include "test_variant_ranking_panel.moc"
