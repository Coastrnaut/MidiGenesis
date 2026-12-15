// MG-445 timeline comparison panel (offscreen): spoken names; side-by-side labels name before and after; keyboard zoom
// and scrolling on either view, and the scroll bar, keep both views on the same viewport; overlay hides the before view
// and shows the difference strip; the difference text; comparing, toggling and scrolling never change the open song,
// its undo depth, any branch head, the version history or the latest checkpoint; legacy mode compares the saved file.
// MG-1386: on the beat axis the same bar, on the time axis the same second is at the same column in both versions, also
// after a tempo change; a chosen bar is the same on both axes; switching back gives the first drawing again.
#include "mg_test_main.h"
#include <QComboBox>
#include <QImage>
#include <QLabel>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "accessible_naming.h"
#include "document.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "timeline_compare_panel.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song(int bars) {
    Composition c;
    for (int i = 0; i * 4 < bars; ++i) {
        Section s;
        s.label = "s" + std::to_string(i);
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    for (int b = 0; b < bars; ++b) t.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 60 + b % 12, 80});
    c.tracks.push_back(t);
    return c;
}
std::string dump(const Composition& c) { return toJson(c).dump(); }
bool sameVp(const roll::Viewport& a, const roll::Viewport& b) { return a.scrollX == b.scrollX && a.xOfTick(1920 * 7) == b.xOfTick(1920 * 7); }
int undoDepth(StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo()) { doc.undo(); ++n; }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}
}  // namespace

class TestTimelineComparePanel : public QObject {
    Q_OBJECT
private slots:
    void attachedSideBySideOverlayAndReadOnly() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        QVERIFY(doc.apply("seed", [](Composition& c) {
            c = song(16);
            return okStatus();
        }));
        auto* svc = doc.workspaceService();
        auto head = svc->snapshot("main").value();
        auto alt = svc->createBranch("template/pop-3", ws::BranchKind::Alternative, head.revision.id.str(), ws::Actor::user());
        QVERIFY(alt.ok());
        {
            Composition a = song(24);  // a longer alternative
            a.tracks[0].notes[2].pitch += 5;
            ws::ChangeRequest req;
            req.branch = alt->name;
            req.baseToken = head.token.str();
            req.proposed = ws::envelopeWithScore(head.envelope, a, "alt").value();
            req.kind = ws::ChangeKind::ManualEdit;
            QVERIFY(svc->commit(req, ws::Actor::user()).ok());
        }
        auto heads = [&] {
            QStringList v;
            auto all = svc->branches().take(); for (const auto& b : all) v << QString::fromStdString(b.name + "=" + (b.head ? b.head->str() : ""));
            return v;
        };
        const QStringList h0 = heads();
        QCOMPARE(h0.size(), 2);
        const auto n0 = svc->history("main", 1000).value().size();
        const std::string song0 = dump(doc.comp());
        const QString token0 = doc.revisionToken();

        TimelineComparisonPanel panel(&doc);
        panel.resize(900, 700);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.versionRefs().contains("main") && panel.versionRefs().contains("template/pop-3"));
        QVERIFY(panel.compare("main", "template/pop-3"));
        QVERIFY(panel.findChild<QLabel*>("timelineCompareBeforeLabel")->text().startsWith("Before: main @ w1-"));
        QVERIFY(panel.findChild<QLabel*>("timelineCompareAfterLabel")->text().startsWith("After: template/pop-3 @ w1-"));
        QVERIFY(panel.differenceText().contains("Track lead:"));
        QVERIFY(panel.differenceText().contains("Section s4: added"));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        auto* bv = panel.beforeView();
        auto* av = panel.afterView();
        QVERIFY(sameVp(bv->viewport(), av->viewport()));
        // zoom in on the before view, scroll the after view, move the after scroll bar: always identical
        bv->setFocus();
        QTest::keyClick(bv, Qt::Key_Plus);
        QVERIFY(sameVp(bv->viewport(), av->viewport()));
        av->setFocus();
        QTest::keyClick(av, Qt::Key_PageDown);
        QVERIFY(sameVp(bv->viewport(), av->viewport()));
        if (auto* bar = av->findChild<QScrollBar*>("timelineScrollBar")) {
            bar->setValue(bar->value() + bar->singleStep());
            QVERIFY(sameVp(bv->viewport(), av->viewport()));
        }
        // overlay
        panel.setOverlay(true);
        QVERIFY(!bv->isVisible());
        QVERIFY(panel.findChild<QWidget*>("timelineCompareStrip")->isVisible());
        av->setFocus();
        QTest::keyClick(av, Qt::Key_Minus);
        QVERIFY(sameVp(bv->viewport(), av->viewport()));
        panel.setOverlay(false);
        QVERIFY(bv->isVisible());
        // identical
        QVERIFY(panel.compare("main", "main"));
        QVERIFY(panel.statusText().contains("identical"));

        // nothing changed anywhere
        QCOMPARE(heads(), h0);
        QCOMPARE(svc->history("main", 1000).value().size(), n0);
        QCOMPARE(dump(doc.comp()), song0);
        QCOMPARE(doc.revisionToken(), token0);
        QVERIFY(!panel.compare("no-such-branch", "main"));
        QVERIFY(panel.statusText().startsWith("Not compared"));
    }

    void legacyComparesSavedFile() {
        QTemporaryDir dir;
        StudioDocument doc;
        TimelineComparisonPanel none(&doc);
        QVERIFY(!none.compare("file", "open"));
        doc.setComposition(song(8), "load");
        QVERIFY(doc.save(dir.filePath("s.mgproj")).ok());
        QVERIFY(doc.apply("edit", [](Composition& c) {
            c.tracks[0].notes[0].pitch += 2;
            return okStatus();
        }));
        const int depth = undoDepth(doc);
        TimelineComparisonPanel panel(&doc);
        QVERIFY(panel.compare("file", "open"));
        QVERIFY(panel.differenceText().contains("~1"));
        QCOMPARE(undoDepth(doc), depth);
    }

    void beatAndTimeViews() {
        StudioDocument doc;
        const std::string doc0 = dump(doc.comp());
        TimelineComparisonPanel panel(&doc);
        panel.resize(1100, 700);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const Composition before = song(16);  // 120 quarters per minute: 2 s per bar, 32 s
        Composition after = song(16);
        after.timeMap.setTempo(8 * 1920, 60);  // from bar 9 on 4 s per bar: 48 s
        panel.compareSongs(before, after, "steady", "slower end");
        auto* bv = panel.beforeView();
        auto* av = panel.afterView();
        auto xOf = [](const ArrangementTimelineView* v, Tick t) { return v->viewport().xOfTick(v->axisPlace(t)); };

        // Beats first: the same bar is at the same column.
        auto* axis = panel.findChild<QComboBox*>("timelineCompareAxis");
        QVERIFY(axis);
        QCOMPARE(axis->currentText(), QString("Beats"));
        QVERIFY2(panel.statusText().endsWith("Axis: beats."), qPrintable(panel.statusText()));
        for (int bar = 0; bar <= 16; ++bar) QCOMPARE(xOf(bv, Tick(bar) * 1920), xOf(av, Tick(bar) * 1920));
        // A click in the middle of bar 12 (after the tempo change) chooses bar 12.
        QSignalSpy chosen(av, &ArrangementTimelineView::rangeSelected);
        auto clickBar12 = [&] {
            const auto x = (xOf(av, 11 * 1920) + xOf(av, 12 * 1920)) / 2;
            QTest::mouseClick(av, Qt::LeftButton, Qt::NoModifier, QPoint(av->layout().headerWidth + int(x), av->layout().lanesY() + 5));
        };
        clickBar12();
        QCOMPARE(chosen.size(), 1);
        QCOMPARE(chosen.last().at(0).toLongLong(), qint64(11 * 1920));
        QCOMPARE(chosen.last().at(1).toLongLong(), qint64(12 * 1920));

        // Zoomed in before the switch: going back to beats has to show this again, not the whole song.
        const std::string whole = av->currentDrawList().digest();
        av->setFocus();
        QTest::keyClick(av, Qt::Key_Plus);
        const std::string beats0 = bv->currentDrawList().digest(), beats1 = av->currentDrawList().digest();
        QVERIFY(beats1 != whole);

        // One key on the list: time. The same second is at most one pixel apart; bars after the tempo change are not.
        axis->setFocus();
        QTest::keyClick(axis, Qt::Key_Down);
        QCOMPARE(axis->currentText(), QString("Time"));
        QVERIFY2(panel.statusText().endsWith("Axis: time (seconds from the start)."), qPrintable(panel.statusText()));
        QCOMPARE(bv->viewport().scrollX, av->viewport().scrollX);
        QVERIFY(bv->viewport().zoom == av->viewport().zoom);
        for (int second = 0; second <= 32; ++second) {
            const auto a = xOf(bv, before.timeMap.secondsToTick(second)), b = xOf(av, after.timeMap.secondsToTick(second));
            QVERIFY2(std::abs(a - b) <= 1, qPrintable(QString("second %1: %2 and %3").arg(second).arg(a).arg(b)));
        }
        QVERIFY(xOf(av, 12 * 1920) > xOf(bv, 12 * 1920) + 10);
        QVERIFY(xOf(av, 16 * 1920) <= av->layout().canvasWidth());  // the whole longer version is shown
        QVERIFY(av->currentDrawList().digest() != beats1);

        // The same click on the same bar gives the same musical range; zooming keeps both versions together.
        clickBar12();
        QCOMPARE(chosen.size(), 2);
        QCOMPARE(chosen.last().at(0).toLongLong(), qint64(11 * 1920));
        QCOMPARE(chosen.last().at(1).toLongLong(), qint64(12 * 1920));
        av->setFocus();
        QTest::keyClick(av, Qt::Key_Plus);
        QCOMPARE(bv->viewport().scrollX, av->viewport().scrollX);
        QVERIFY(bv->viewport().zoom == av->viewport().zoom);

        // Back to beats: the first drawing, and neither the versions nor the open song changed.
        axis->setFocus();
        QTest::keyClick(axis, Qt::Key_Up);
        QVERIFY(!panel.timeAxis());
        QCOMPARE(av->currentDrawList().digest(), beats1);
        QCOMPARE(bv->currentDrawList().digest(), beats0);
        QCOMPARE(dump(doc.comp()), doc0);
        {  // QVERIFY2, not QFAIL in a loop: MSVC Debug reports the loop increment as unreachable (C4702)
            const auto ds = namingDefects(&panel);
            QVERIFY2(ds.isEmpty(), qPrintable(ds.isEmpty() ? QString() : ds.front().rule + " " + ds.front().path + " " + ds.front().detail));
        }
    }

    // MG-1386: the marks of changed places, sections, tracks and scrolling on both axes, with two tempo changes.
    void marksAndChoicesOnBothAxes() {
        StudioDocument doc;
        TimelineComparisonPanel panel(&doc);
        panel.resize(1100, 700);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const Composition before = song(16);
        Composition after = song(16);
        after.timeMap.setTempo(4 * 1920, 90);
        after.timeMap.setTempo(8 * 1920, 60);
        after.tracks[0].notes[11].pitch += 5;  // bar 12
        panel.compareSongs(before, after, "steady", "slower twice");
        auto* bv = panel.beforeView();
        auto* av = panel.afterView();
        auto xOf = [](const ArrangementTimelineView* v, Tick t) { return v->viewport().xOfTick(v->axisPlace(t)); };
        auto* strip = panel.findChild<QWidget*>("timelineCompareStrip");
        QVERIFY(strip);
        QCOMPARE(panel.comparison().cells.size(), std::size_t(1));
        const Tick changed = after.timeMap.barToTick(panel.comparison().cells[0].startBar);
        // The first drawn column of the strip right of the header, next to where the changed bar stands on the axis.
        auto markIsAtItsBar = [&] {
            panel.setOverlay(true);
            QCoreApplication::processEvents();
            const QImage img = strip->grab().toImage();
            const double scale = double(img.width()) / std::max(1, strip->width());
            const QRgb empty = img.pixel(int((av->layout().headerWidth + 1) * scale), img.height() / 2);
            int x = int((av->layout().headerWidth + 1) * scale);
            while (x < img.width() && img.pixel(x, img.height() / 2) == empty) ++x;
            const double wanted = av->layout().headerWidth + double(xOf(av, changed));
            panel.setOverlay(false);
            QCoreApplication::processEvents();
            return x < img.width() && std::abs(x / scale - wanted) <= 3.0;
        };
        QSignalSpy section(av, &ArrangementTimelineView::sectionActivated), track(av, &ArrangementTimelineView::trackActivated);
        auto choose = [&] {  // the third section by its name, then the track by its name
            const auto x = (xOf(av, 8 * 1920) + xOf(av, 12 * 1920)) / 2;
            QTest::mouseClick(av, Qt::LeftButton, Qt::NoModifier, QPoint(av->layout().headerWidth + int(x), av->layout().markerRowY() + av->layout().markerRowHeight / 2));
            QTest::mouseClick(av, Qt::LeftButton, Qt::NoModifier, QPoint(5, av->layout().lanesY() + 5));
        };

        for (int bar = 0; bar <= 16; ++bar) QCOMPARE(av->axisPlace(Tick(bar) * 1920), Tick(bar) * 1920);  // beats: ticks as they are
        QVERIFY(markIsAtItsBar());
        choose();
        const auto onBeats = section.last();
        QCOMPARE(onBeats.at(0).toInt(), 2);
        QCOMPARE(track.last().at(0).toULongLong(), qulonglong(after.tracks[0].id));
        const auto beatsX = xOf(av, changed);

        panel.setTimeAxis(true);
        for (int second = 0; second <= 32; ++second)  // both tempo changes are counted
            QVERIFY(std::abs(xOf(bv, before.timeMap.secondsToTick(second)) - xOf(av, after.timeMap.secondsToTick(second))) <= 1);
        QVERIFY(std::abs(double(xOf(av, changed) - beatsX)) > 5.0);
        QVERIFY(markIsAtItsBar());
        section.clear();
        track.clear();
        choose();
        QVERIFY(!section.isEmpty() && !track.isEmpty());
        QCOMPARE(section.last(), onBeats);
        QCOMPARE(track.last().at(0).toULongLong(), qulonglong(after.tracks[0].id));

        // Scrolling one version scrolls the other to the same second.
        av->setFocus();
        for (int i = 0; i < 4; ++i) QTest::keyClick(av, Qt::Key_Plus);
        QTest::keyClick(av, Qt::Key_Home);
        const auto start = av->viewport().scrollX;
        QTest::keyClick(av, Qt::Key_PageDown);
        QVERIFY(av->viewport().scrollX > start);
        QCOMPARE(bv->viewport().scrollX, av->viewport().scrollX);
        QVERIFY(bv->viewport().zoom == av->viewport().zoom);
        // Other versions in the panel: the chosen axis stays.
        panel.compareSongs(after, before, "slower twice", "steady");
        QVERIFY(panel.timeAxis());
        QVERIFY2(panel.statusText().endsWith("Axis: time (seconds from the start)."), qPrintable(panel.statusText()));
    }
};

MG_QTEST_MAIN(test_timeline_compare_panel, TestTimelineComparePanel)
#include "test_timeline_compare_panel.moc"
