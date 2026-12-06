// MG-730 (R6-199) ux.r6_metric_tooltip (offscreen): in the Compare metrics view every metric row's name cell shows the
// registry card text as the first tooltip line and as its accessible description (screen readers); moving the current
// row with the keyboard shows the same text in the status line (no hover needed); `unchecked` metrics read
// `Validity: unchecked.`; the text is also recomputed here from the card fields; no new widget, names stay complete.
// Scripted candidates only: no provider, no network, 0 USD.
#include "mg_test_main.h"
#include <QPushButton>
#include <QTableWidget>
#include <QtTest>

#include "../../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "compare_metrics_panel.h"
#include "midigenesis/analysis/metric_registry.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {
QString recomputed(const analysis::MetricCard& c) {
    return QString::fromStdString("Validity: " + analysis::evidenceStatusName(c.status) + ". " + c.interpretation +
                                  ". Construct: " + c.construct + ". Evidence: " + c.reference + ". Known failure modes: " +
                                  c.failureModes + ".");
}
}  // namespace

class TestR6MetricTooltip : public QObject {
    Q_OBJECT
private slots:
    void tooltipAndKeyboardShowCard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "tooltip", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 52).take();

        CompareMetricsPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.setCandidates({QString::fromStdString(c1.recordHash), QString::fromStdString(c2.recordHash)});
        auto* button = panel.findChild<QPushButton*>("compareMetricsRun");
        QVERIFY(button);
        button->setFocus();
        QTest::keyClick(button, Qt::Key_Space);
        QVERIFY2(panel.rowCount() >= 100, qPrintable(panel.statusText()));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        auto* table = panel.findChild<QTableWidget*>("compareMetricsTable");
        QVERIFY(table);
        int unchecked = 0;
        for (int r = 0; r < table->rowCount(); ++r) {
            auto* it = table->item(r, 0);
            QVERIFY(it);
            const analysis::MetricSpec* m = analysis::findMetricSpec(it->text().toStdString());
            QVERIFY2(m, qPrintable(it->text()));
            const QString card = QString::fromStdString(analysis::metricCardText(m->card));
            QCOMPARE(card, recomputed(m->card));
            QCOMPARE(it->toolTip().section('\n', 0, 0), card);
            QVERIFY(it->toolTip().section('\n', 1).startsWith("Higher means "));
            QCOMPARE(it->data(Qt::AccessibleDescriptionRole).toString(), card);
            if (m->card.status == analysis::EvidenceStatus::Unchecked) {
                ++unchecked;
                QVERIFY(it->toolTip().startsWith("Validity: unchecked."));
            }
        }
        QVERIFY(unchecked > 0);

        // Keyboard: focus the table, move the current row with Down; the status line shows the row's card text.
        table->setFocus();
        table->setCurrentCell(1, 0);  // so that the move to row 0 is a change
        table->setCurrentCell(0, 0);
        QCOMPARE(panel.statusText(), table->item(0, 0)->data(Qt::AccessibleDescriptionRole).toString());
        for (int step = 1; step <= 3; ++step) {
            QTest::keyClick(table, Qt::Key_Down);
            QCOMPARE(table->currentRow(), step);
            QCOMPARE(panel.statusText(), table->item(step, 0)->data(Qt::AccessibleDescriptionRole).toString());
            QVERIFY(panel.statusText().startsWith("Validity: "));
        }
        // A new Compare run restores the measurement summary.
        QVERIFY(panel.compare());
        QVERIFY(panel.statusText().startsWith("Measured "));
    }
};

MG_QTEST_MAIN(test_r6_metric_tooltip, TestR6MetricTooltip)
#include "test_metric_tooltip.moc"
