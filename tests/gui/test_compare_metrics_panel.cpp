// MG-502 compare metrics panel (offscreen): spoken names; Compare (keyboard) fills one row per symbolic metric with a
// base column and two candidate columns; unknown cells read "unknown"; the changed-only filter and the metric filter
// reduce the rows; findings are listed; the provenance names the fingerprint and the disclaimer; nothing is written.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QPushButton>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "compare_metrics_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestCompareMetricsPanel : public QObject {
    Q_OBJECT
private slots:
    void compareByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "compare", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 52).take();
        const auto events = store.read().value()->events(100000).value().size();

        CompareMetricsPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.setCandidates({QString::fromStdString(c1.recordHash), QString::fromStdString(c2.recordHash)});
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        auto* button = panel.findChild<QPushButton*>("compareMetricsRun");
        QVERIFY(button);
        button->setFocus();
        QTest::keyClick(button, Qt::Key_Space);
        QVERIFY2(panel.rowCount() >= 100, qPrintable(panel.statusText()));
        QCOMPARE(panel.columnCount(), 4);  // metric, base, candidate 1, candidate 2
        QVERIFY(panel.headerText(1).contains("base"));
        bool sawUnknown = false;
        for (int r = 0; r < panel.rowCount(); ++r)
            if (panel.cellText(r, 2).startsWith("unknown")) sawUnknown = true;
        QVERIFY(sawUnknown);
        const int all = panel.rowCount();
        panel.setChangedOnly(true);
        QVERIFY(panel.rowCount() > 0 && panel.rowCount() < all);
        panel.setChangedOnly(false);
        panel.setMetricFilter("pitch.");
        QVERIFY(panel.rowCount() > 0 && panel.rowCount() < all);
        for (int r = 0; r < panel.rowCount(); ++r) QVERIFY(panel.cellText(r, 0).startsWith("pitch."));
        panel.setMetricFilter({});
        QVERIFY(panel.provenanceText().contains(QString::fromStdString(panel.comparison().fingerprint)));
        QVERIFY(panel.provenanceText().contains("not musical quality"));
        QVERIFY(!panel.statusText().contains("best", Qt::CaseInsensitive));
        QCOMPARE(store.read().value()->events(100000).value().size(), events);

        // A chosen style: target ranges from the style table (named in the provenance); unknown styles are not offered.
        QVERIFY(panel.setStyle("pop_rock"));
        QVERIFY(panel.compare());
        QCOMPARE(panel.comparison().style, std::string("pop_rock"));
        QVERIFY(panel.provenanceText().contains("style pop_rock (chosen)"));
        QVERIFY(!panel.setStyle("no-such-style"));
        QVERIFY(panel.setStyle("none"));
        QVERIFY(panel.compare());
        QVERIFY(panel.comparison().style.empty() && panel.comparison().styleSource == "chosen");
        QVERIFY(panel.setStyle({}));

        // Without the base reference the first candidate is the reference.
        panel.setBaseReference(false);
        QVERIFY(panel.compare());
        QCOMPARE(panel.columnCount(), 3);
        // Nothing selected: refused with a reason.
        panel.setCandidates({});
        QVERIFY(!panel.compare());
        QVERIFY(panel.statusText().startsWith("Not compared"));
    }
};

MG_QTEST_MAIN(test_compare_metrics_panel, TestCompareMetricsPanel)
#include "test_compare_metrics_panel.moc"
