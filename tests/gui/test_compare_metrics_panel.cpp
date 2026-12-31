// MG-502 compare metrics panel (offscreen): spoken names; Compare (keyboard) fills one row per symbolic metric with a
// base column and two candidate columns; unknown cells read "unknown"; the changed-only filter and the metric filter
// reduce the rows; findings are listed; the provenance names the fingerprint and the disclaimer; nothing is written.
// MG-1385: values by section for both versions; a silent section reads "unmeasured (reason)" and has no drawn point;
// sections without a change keep equal values; the selected rows choose the metrics; at most eight are shown.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QtTest>
#include <algorithm>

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
        // MG-2630 T023: the panel says what the values rest on, and the stored comparison stays as it is.
        auto* sample = panel.findChild<QLabel*>("compareMetricsSample");
        QVERIFY(sample);
        QCOMPARE(sample->text(), QString("One version of each: no spread between seeds and no interval."));
        QVERIFY(!comparisonSample(panel.comparison()).interval && !panel.provenanceText().contains("One version of each"));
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
        QVERIFY(sample->text().isEmpty());
    }

    void sectionTrajectoryUnmeasured() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "sections", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        Composition seed = mgtest::modeSong();  // intro 1-4, verse 5-12, chorus 13-20
        auto& bass = seed.tracks[0].notes;      // the verse is silent
        bass.erase(std::remove_if(bass.begin(), bass.end(),
                                  [](const Note& note) { return note.start >= 4 * mgtest::kModeBar && note.start < 12 * mgtest::kModeBar; }),
                   bass.end());
        QVERIFY(person.edit(seed, "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto candidate = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 55).take();  // changes the intro only
        const auto events = store.read().value()->events(100000).value().size();

        CompareMetricsPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.sectionNoteText().contains("compare candidates first"));
        panel.setCandidates({QString::fromStdString(candidate.recordHash)});
        QVERIFY2(panel.compare(), qPrintable(panel.statusText()));

        // Before a choice: the metrics that changed most, for both versions, one entry per section in song order.
        {
            const auto& lines = panel.sections();
            QCOMPARE(lines.sections.size(), std::size_t(3));
            QCOMPARE(lines.sections[0].text(), std::string("intro, bars 1-4"));
            QCOMPARE(lines.sections[1].text(), std::string("verse, bars 5-12"));
            QCOMPARE(lines.sections[2].text(), std::string("chorus, bars 13-20"));
            QVERIFY(!lines.lines.empty());
            QCOMPARE(lines.lines.size(), panel.comparison().localizedMetrics.size() * 2);
            int measured = 0, drawn = 0;
            for (std::size_t r = 0; r < lines.lines.size(); ++r) {
                const auto& line = lines.lines[r];
                QCOMPARE(line.values.size(), std::size_t(3));
                QVERIFY(!line.values[1].measured);
                QCOMPARE(line.values[1].reason, std::string("no notes in this section"));
                QCOMPARE(panel.sectionCellText(int(r), 3), QString("unmeasured (no notes in this section)"));
                for (std::size_t s = 0; s < 3; ++s) {
                    const bool known = line.values[s].measured;
                    measured += known ? 1 : 0;
                    drawn += known && line.metric == lines.lines[0].metric ? 1 : 0;
                    QVERIFY(known || !line.values[s].reason.empty());
                    QCOMPARE(panel.sectionCellText(int(r), int(s) + 2).startsWith("unmeasured ("), !known);
                }
            }
            QVERIFY(measured > 0);
            // Only the intro differs: the chorus values of both versions are equal.
            for (std::size_t r = 0; r + 1 < lines.lines.size(); r += 2) QVERIFY(lines.lines[r].values[2] == lines.lines[r + 1].values[2]);
            // ... and the intro itself differs: a section's value comes from that section, not from the song.
            bool introDiffers = false;
            for (std::size_t r = 0; r + 1 < lines.lines.size(); r += 2) introDiffers = introDiffers || !(lines.lines[r].values[0] == lines.lines[r + 1].values[0]);
            QVERIFY(introDiffers);
            // Names and units are those of the upper table; the versions differ by shape and line, told in words; no total, no rank.
            auto* upper = panel.findChild<QTableWidget*>("compareMetricsTable");
            auto* bySection = panel.findChild<QTableWidget*>("compareMetricsSections");
            QVERIFY(upper && bySection);
            QCOMPARE(bySection->columnCount(), 2 + 3);  // metric, version and one column per section: nothing summed up
            for (std::size_t r = 0; r < lines.lines.size(); ++r) {
                const auto& line = lines.lines[r];
                const auto& rows = panel.comparison().rows;
                const auto row = std::find_if(rows.begin(), rows.end(), [&](const MetricComparisonRow& x) { return x.id == line.metric; });
                QVERIFY(row != rows.end());
                QCOMPARE(line.units, row->units);
                QCOMPARE(panel.sectionCellText(int(r), 0), QString::fromStdString(line.metric));
                if (line.values[0].measured) QVERIFY(panel.sectionCellText(int(r), 2).endsWith(QString::fromStdString(line.units)));
                QVERIFY(panel.sectionCellText(int(r), 1).endsWith(r % 2 == 0 ? "(circles, solid line)" : "(squares, dashed line)"));
            }
            for (const char* word : {"total", "rank", "better", "best", "worse", "quality"}) {
                QVERIFY2(!panel.sectionNoteText().contains(word, Qt::CaseInsensitive), word);
                for (int c = 0; c < bySection->columnCount(); ++c)
                    QVERIFY2(!bySection->horizontalHeaderItem(c)->text().contains(word, Qt::CaseInsensitive), word);
            }
            // The drawing has one point per measured value of its metric and says the gap in words.
            QCOMPARE(panel.sectionDrawing()->pointCount(), drawn);
            QVERIFY(panel.sectionDrawing()->accessibleDescription().contains("verse, bars 5-12: unmeasured (no notes in this section)"));
        }
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        // The selected rows of the upper table choose the metrics, with the keyboard alone; at most eight at once.
        auto* table = panel.findChild<QTableWidget*>("compareMetricsTable");
        QVERIFY(table);
        table->setFocus();
        table->clearSelection();
        table->setCurrentCell(0, 0);
        QCOMPARE(panel.sections().lines.size(), std::size_t(2));
        QCOMPARE(panel.sectionCellText(0, 0), panel.cellText(0, 0));
        for (int i = 0; i < 9; ++i) QTest::keyClick(table, Qt::Key_Down, Qt::ShiftModifier);
        QCOMPARE(panel.sections().lines.size(), std::size_t(16));
        QCOMPARE(panel.sections().leftOut, std::size_t(2));
        QVERIFY2(panel.sectionNoteText().contains("2 more selected"), qPrintable(panel.sectionNoteText()));

        // The arrow keys in the section table choose the drawn metric.
        auto* bySection = panel.findChild<QTableWidget*>("compareMetricsSections");
        QVERIFY(bySection);
        bySection->setFocus();
        bySection->setCurrentCell(0, 0);
        const QString first = QString::fromStdString(panel.sections().lines[0].metric), second = QString::fromStdString(panel.sections().lines[2].metric);
        QVERIFY(panel.sectionDrawing()->accessibleDescription().startsWith(first + ". "));
        QTest::keyClick(bySection, Qt::Key_Down);
        QTest::keyClick(bySection, Qt::Key_Down);
        QVERIFY(panel.sectionDrawing()->accessibleDescription().startsWith(second + ". "));

        // A refused comparison clears the section values; reading wrote nothing.
        panel.setCandidates({});
        QVERIFY(!panel.compare());
        QVERIFY(panel.sections().lines.empty());
        QCOMPARE(panel.sectionDrawing()->pointCount(), 0);
        QCOMPARE(store.read().value()->events(100000).value().size(), events);
    }
};

MG_QTEST_MAIN(test_compare_metrics_panel, TestCompareMetricsPanel)
#include "test_compare_metrics_panel.moc"
