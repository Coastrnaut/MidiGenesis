// Arrangement timeline view (MG-433..MG-436), offscreen. The widget paints exactly the Qt-free draw list for its
// inputs; clicks and keys map to the Qt-free hit tests; it rebuilds from the document on change and never edits it.
#include "mg_test_main.h"
#include <QAccessible>
#include <QImage>
#include <QPainter>
#include <QScrollBar>
#include <QWheelEvent>
#include <QSignalSpy>
#include <QtTest>

#include "document.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/navigation.h"
#include "midigenesis/timeline/render.h"
#include "midigenesis/timeline/selection.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::tl;
using mg::gui::ArrangementTimelineView;
using mg::gui::StudioDocument;

namespace {

Composition fixture() {
    Composition c;
    c.title = "Timeline view fixture";
    c.timeMap.setTempoMicros(4 * 1920, 400000);
    c.timeMap.setMeter(8, 3, 4);
    c.sections = {Section{"Intro", "intro", 0, 4, 0.3, 0.3, false}, Section{"Build", "build", 4, 4, 0.5, 0.5, true},
                  Section{"Drop", "drop", 9, 4, 0.9, 0.6, false}};
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "Track " + std::to_string(t);
        for (int i = 0; i < 12; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = Tick(i) * 1440 + t * 60;
            n.duration = 240;
            n.pitch = 48 + t * 5;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

}  // namespace

class TestTimelineView : public QObject {
    Q_OBJECT
private slots:
    void drawListMatchesModel() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        ArrangementTimelineView view(&doc);
        view.resize(760, 200);
        QVERIFY(view.timeline() != nullptr);
        QCOMPARE(view.markers().size(), std::size_t(3));
        QVERIFY(view.scene() != nullptr);
        TimelineFrame f;
        f.timeline = view.timeline();
        f.markers = &view.markers();
        f.focusedMarker = view.focusedMarker();
        f.scene = view.scene();
        f.palette = &roll::TrackPalette::builtin();
        f.theme = roll::Theme::Light;
        const auto th = timelineTheme(roll::TrackPalette::builtin(), roll::Theme::Light);
        QCOMPARE(QString::fromStdString(view.currentDrawList().digest()),
                 QString::fromStdString(buildTimelineDrawList(f, view.layout(), view.viewport(), th).digest()));
        QImage img(view.size(), QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::black);
        view.render(&img);
        QVERIFY(img.pixelColor(5, 5) != QColor(Qt::black));  // painted
    }

    void clickSelectsSection() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        ArrangementTimelineView view(&doc);
        view.resize(760, 200);
        QSignalSpy spy(&view, &ArrangementTimelineView::sectionActivated);
        const auto cv = view.layout().canvasViewport(view.viewport());
        const auto& m = view.markers()[1];
        const int x = int(view.layout().headerWidth + cv.xOfTick(m.begin) + 2);
        const int y = view.layout().markerRowY() + view.layout().markerRowHeight / 2;
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(x, y));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(0).toInt(), 1);
        QCOMPARE(spy.at(0).at(1).toLongLong(), qint64(m.begin));
        QCOMPARE(spy.at(0).at(2).toLongLong(), qint64(m.end));
        QVERIFY(view.statusText().contains("bars 5-8"));
        // the gap between Build (ends bar 8) and Drop (bar 9) selects nothing
        const auto gx = int(view.layout().headerWidth + cv.xOfTick(doc.comp().timeMap.barToTick(8)) + 1);
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(gx, y));
        QCOMPARE(spy.count(), 1);
    }

    void keyboardMovesBetweenMarkers() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        ArrangementTimelineView view(&doc);
        view.resize(760, 200);
        QSignalSpy spy(&view, &ArrangementTimelineView::sectionActivated);
        QTest::keyClick(&view, Qt::Key_Right);
        QTest::keyClick(&view, Qt::Key_Right);
        QTest::keyClick(&view, Qt::Key_Left);
        QCOMPARE(spy.count(), 3);
        QCOMPARE(spy.at(0).at(0).toInt(), 0);
        QCOMPARE(spy.at(1).at(0).toInt(), 1);
        QCOMPARE(spy.at(2).at(0).toInt(), 0);
        QCOMPARE(view.accessibleName(), QString("Arrangement timeline"));
        QVERIFY(view.accessibleDescription().contains("Intro 'Intro'"));
        QVERIFY(view.focusPolicy() & Qt::TabFocus);
    }

    void focusFollowsSectionKey() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        ArrangementTimelineView view(&doc);
        view.resize(760, 200);
        QTest::keyClick(&view, Qt::Key_Right);
        QTest::keyClick(&view, Qt::Key_Right);  // Build (index 1)
        QCOMPARE(view.focusedMarker(), std::optional<std::size_t>(1));
        QVERIFY(doc.apply("drop the last section", [](Composition& c) { c.sections.pop_back(); return okStatus(); }));
        QCOMPARE(view.focusedMarker(), std::optional<std::size_t>(1));  // same key, same section
        QVERIFY(view.statusText().contains("'Build'"));
        QVERIFY(doc.apply("insert a section first", [](Composition& c) {
            c.sections.insert(c.sections.begin(), Section{"Pre", "intro", 20, 1, 0.5, 0.5, false});
            return okStatus();
        }));
        QVERIFY(!view.focusedMarker().has_value());  // keys moved: cleared, never silently re-pointed
    }

    void laneSelectionIsShared() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        const std::string before = toJson(doc.comp()).dump();
        mg::tl::SharedSelection sel;
        auto layers = roll::TrackLayerModel::fromSong(doc.comp()).take();
        ArrangementTimelineView view(&doc);
        view.resize(760, 200);
        view.setSelectionModel(&sel);
        view.setLayerModel(&layers);
        QSignalSpy spy(&view, &ArrangementTimelineView::trackActivated);
        const auto& lay = view.layout();
        const StableId t1 = doc.comp().tracks[1].id;
        // click the header of lane 1 -> shared selection and the roll's active layer follow
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(20, mg::tl::laneTop(lay, 1) + 5));
        QCOMPARE(sel.activeTrack(), t1);
        QCOMPARE(layers.active(), t1);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(0).toULongLong(), quint64(t1));
        const QString laneDesc = QString("Track 1, track %1: 12 notes in").arg(t1);
        QVERIFY2(view.statusText().startsWith(laneDesc), qPrintable(view.statusText()));
        QVERIFY(view.accessibleDescription().startsWith(laneDesc));
        // Down moves to lane 2, Up back to lane 1
        QTest::keyClick(&view, Qt::Key_Down);
        QCOMPARE(sel.activeTrack(), doc.comp().tracks[2].id);
        QCOMPARE(layers.active(), doc.comp().tracks[2].id);
        QTest::keyClick(&view, Qt::Key_Up);
        QCOMPARE(sel.activeTrack(), t1);
        // selection from elsewhere highlights the lane (Thick outline on lane 0 in the next paint)
        const StableId t0 = doc.comp().tracks[0].id;
        sel.selectTrack(t0);
        bool highlighted = false;
        const auto dl = view.currentDrawList();
        for (const auto& b : dl.batches)
            if (b.layer == roll::DrawLayer::Selection && dl.styles[b.style].outline == roll::Outline::Thick)
                for (const auto& r : b.rects) highlighted = highlighted || r.y == mg::tl::laneTop(lay, 0);
        QVERIFY(highlighted);
        // a hidden roll layer refuses to become active: shared selection still selects, refusal is reported
        QVERIFY(layers.setVisible(doc.comp().tracks[2].id, false).ok());
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(300, mg::tl::laneTop(lay, 2) + 5));
        QCOMPARE(sel.activeTrack(), doc.comp().tracks[2].id);
        QVERIFY(layers.active() != doc.comp().tracks[2].id);
        QVERIFY(view.statusText().contains("hidden"));
        QCOMPARE(QString::fromStdString(toJson(doc.comp()).dump()), QString::fromStdString(before));
    }

    void rangeSelectionWithoutDragging() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        const std::string before = toJson(doc.comp()).dump();
        mg::tl::SharedSelection sel;
        int notes = 0;
        sel.subscribe([&](const mg::tl::SharedSelection&) { ++notes; });
        ArrangementTimelineView view(&doc);
        view.resize(760, 200);
        view.setSelectionModel(&sel);
        QSignalSpy spy(&view, &ArrangementTimelineView::rangeSelected);
        const auto& lay = view.layout();
        const auto cv = lay.canvasViewport(view.viewport());
        const auto& tm = doc.comp().timeMap;
        // marker click -> the section's scope over all tracks
        const auto& m = view.markers()[1];
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier,
                          QPoint(int(lay.headerWidth + cv.xOfTick(m.begin) + 2), lay.markerRowY() + 5));
        QVERIFY(sel.range().has_value());
        QCOMPARE(sel.range()->begin, m.begin);
        QCOMPARE(sel.range()->end, m.end);
        QCOMPARE(sel.range()->tracks.size(), std::size_t(3));
        QCOMPARE(spy.count(), 1);
        // lane click on bar 2 then shift-click on bar 5 (0-based) of lane 1 == selectBars(2, 6, {track 1})
        const StableId t1 = doc.comp().tracks[1].id;
        auto xBar = [&](int bar) { return int(lay.headerWidth + cv.xOfTick(tm.barToTick(bar)) + 3); };
        const int y1 = mg::tl::laneTop(lay, 1) + 5;
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(xBar(2), y1));
        QTest::mouseClick(&view, Qt::LeftButton, Qt::ShiftModifier, QPoint(xBar(5), y1));
        const auto want = mg::tl::selectBars(*view.timeline(), doc.comp(), 2, 6, {t1}).take();
        QVERIFY(sel.range().has_value());
        QVERIFY(*sel.range() == want);
        QVERIFY2(view.statusText().contains("selected: Bars 3-6"), qPrintable(view.statusText()));
        QVERIFY(view.accessibleDescription().contains("selected: Bars 3-6"));
        // keyboard: click bar 2, Shift+Right twice -> bars 2..4 (0-based), same as the pointer path
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(xBar(2), y1));
        QTest::keyClick(&view, Qt::Key_Right, Qt::ShiftModifier);
        QTest::keyClick(&view, Qt::Key_Right, Qt::ShiftModifier);
        QVERIFY(*sel.range() == mg::tl::selectBars(*view.timeline(), doc.comp(), 2, 5, {t1}).value());
        QTest::keyClick(&view, Qt::Key_Left, Qt::ShiftModifier);
        QVERIFY(*sel.range() == mg::tl::selectBars(*view.timeline(), doc.comp(), 2, 4, {t1}).value());
        // Ctrl+click adds lane 2; a lane range then covers both selected tracks
        const StableId t2 = doc.comp().tracks[2].id;
        QTest::mouseClick(&view, Qt::LeftButton, Qt::ControlModifier, QPoint(xBar(1), mg::tl::laneTop(lay, 2) + 5));
        QVERIFY(sel.isSelected(t1) && sel.isSelected(t2));
        QVERIFY(*sel.range() == mg::tl::selectBars(*view.timeline(), doc.comp(), 1, 2, {t1, t2}).value());
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(xBar(2), y1));  // plain click: back to one track
        QCOMPARE(sel.tracks().size(), std::size_t(1));
        // Escape clears with exactly one notification
        const int n0 = notes;
        QTest::keyClick(&view, Qt::Key_Escape);
        QVERIFY(!sel.range().has_value());
        QCOMPARE(notes, n0 + 1);
        // a document change remaps a live scope to the new snapshot (fingerprint follows)
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(xBar(2), y1));
        QVERIFY(doc.apply("nudge", [](Composition& c) { c.tracks[1].notes[0].pitch += 1; return okStatus(); }));
        QVERIFY(sel.range().has_value());
        QVERIFY(mg::tl::validateScope(*sel.range(), doc.comp()).ok());
        QCOMPARE(QString::fromStdString(toJson(doc.comp()).dump()).size() > 0, true);
        QVERIFY(toJson(doc.comp()).dump() != before);  // only the explicit document edit changed the song
    }

    void navigationKeysWheelScrollBar() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        const std::string before = toJson(doc.comp()).dump();
        ArrangementTimelineView view(&doc);
        view.resize(760, 220);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const auto& tl = *view.timeline();
        const auto cw = view.layout().canvasWidth();
        // opens fitted to the song
        QCOMPARE(view.viewport().xOfTick(0), std::int64_t(mg::tl::kNavMargin));
        QVERIFY(view.viewport().xOfTick(tl.endTick()) <= cw - mg::tl::kNavMargin);
        auto* bar = view.findChild<QScrollBar*>("timelineScrollBar");
        QVERIFY(bar != nullptr);
        QCOMPARE(qint64(bar->value()), qint64(view.viewport().scrollX));
        // + zooms in (factor 2), - zooms out
        const auto z0 = view.viewport().zoom;
        QTest::keyClick(&view, Qt::Key_Plus);
        QVERIFY(!(view.viewport().zoom == z0));
        QTest::keyClick(&view, Qt::Key_Minus);
        QCOMPARE(view.viewport().zoom, z0);
        QTest::keyClick(&view, Qt::Key_Plus);
        QTest::keyClick(&view, Qt::Key_Plus);
        // End / Home / PageDown move within the clamped extent; the scroll bar follows
        QTest::keyClick(&view, Qt::Key_End);
        QCOMPARE(view.viewport().scrollX, mg::tl::scrollExtent(view.layout().canvasViewport(view.viewport()), tl).second);
        QCOMPARE(qint64(bar->value()), qint64(view.viewport().scrollX));
        QTest::keyClick(&view, Qt::Key_Home);
        QCOMPARE(view.viewport().scrollX, std::int64_t(-mg::tl::kNavMargin));
        QTest::keyClick(&view, Qt::Key_PageDown);
        QCOMPARE(view.viewport().scrollX, std::int64_t(-mg::tl::kNavMargin + cw));
        // the scroll bar drives the view
        bar->setValue(bar->value() + 50);
        QCOMPARE(view.viewport().scrollX, std::int64_t(-mg::tl::kNavMargin + cw + 50));
        // wheel scrolls; Ctrl+wheel zooms
        const auto zBefore = view.viewport().zoom;
        const auto sBefore = view.viewport().scrollX;
        QWheelEvent w1(QPointF(300, 100), QPointF(300, 100), QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(&view, &w1);
        QVERIFY(view.viewport().scrollX != sBefore);
        QWheelEvent w2(QPointF(300, 100), QPointF(300, 100), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::ControlModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(&view, &w2);
        QVERIFY(!(view.viewport().zoom == zBefore));
        // F fits the song again; Shift+F fits the focused section
        QTest::keyClick(&view, Qt::Key_F);
        QCOMPARE(view.viewport().xOfTick(0), std::int64_t(mg::tl::kNavMargin));
        QTest::keyClick(&view, Qt::Key_Right);  // focus marker 0
        QTest::keyClick(&view, Qt::Key_Right);  // focus marker 1
        QTest::keyClick(&view, Qt::Key_F, Qt::ShiftModifier);
        QCOMPARE(view.viewport().xOfTick(view.markers()[1].begin), std::int64_t(mg::tl::kNavMargin));
        // overview strip click centres the view on that tick
        const auto ov = mg::tl::overview(tl, view.layout().canvasViewport(view.viewport()), cw, view.layout().minimapHeight);
        QVERIFY(view.layout().minimapHeight > 0);
        const int sx = cw / 2;
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(view.layout().headerWidth + sx, view.layout().minimapHeight / 2));
        const auto want = mg::tl::overviewJump(ov, view.layout().canvasViewport(view.viewport()), tl, sx);
        QCOMPARE(view.viewport().scrollX, want.scrollX);
        QCOMPARE(QString::fromStdString(toJson(doc.comp()).dump()), QString::fromStdString(before));
    }

    void sharedPlayheadAcrossViews() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        mg::tl::SharedPlayhead ph;
        ArrangementTimelineView a(&doc), b(&doc);
        a.resize(760, 220);
        b.resize(400, 220);
        a.setPlayhead(&ph);
        b.setPlayhead(&ph);
        auto lineX = [](const ArrangementTimelineView& v) -> std::optional<std::int64_t> {
            const auto dl = v.currentDrawList();
            for (const auto& bt : dl.batches)
                if (bt.layer == roll::DrawLayer::Overlay)
                    for (const auto& r : bt.rects)
                        if (r.w == 1 && r.y == v.layout().markerRowY()) return std::int64_t(r.x);
            return std::nullopt;
        };
        const Tick t = 1920 * 3 + 240;
        ph.setTick(t);
        for (const auto* v : {&a, &b}) {
            const auto x = lineX(*v);
            QVERIFY(x.has_value());
            QCOMPARE(*x, v->layout().canvasViewport(v->viewport()).xOfTick(t) + v->layout().headerWidth);
        }
        // follow pages when the playhead leaves the view; a manual scroll suspends follow for that view only
        QTest::keyClick(&a, Qt::Key_Plus);
        QTest::keyClick(&a, Qt::Key_Plus);
        QTest::keyClick(&a, Qt::Key_Plus);
        const Tick far = doc.comp().timeMap.barToTick(11);
        ph.setTick(far);
        const auto ca = a.layout().canvasViewport(a.viewport());
        QCOMPARE(ca.xOfTick(far), std::int64_t(ca.width / 10));
        QVERIFY(!a.followSuspended());
        QTest::keyClick(&a, Qt::Key_Home);  // manual scroll
        QVERIFY(a.followSuspended());
        const auto sx = a.viewport().scrollX;
        ph.setTick(far + 10);
        QCOMPARE(a.viewport().scrollX, sx);  // suspended: not paged
        QTest::keyClick(&a, Qt::Key_F);      // fit resumes follow
        QVERIFY(!a.followSuspended());
        QTest::keyClick(&a, Qt::Key_End);    // suspend again, then re-enable the shared follow preference
        QVERIFY(a.followSuspended());
        ph.setFollow(false);
        ph.setFollow(true);
        QVERIFY(!a.followSuspended());
    }

    void songTooLongToFitIsReported() {
        Composition c = fixture();
        Note far;
        far.id = c.allocateId();
        far.start = 20'000'000'000;  // beyond what the smallest zoom can fit into a few hundred pixels
        far.duration = 480;
        c.tracks[0].notes.push_back(far);
        StudioDocument doc;
        doc.setComposition(c, "long");
        ArrangementTimelineView view(&doc);
        view.resize(500, 200);
        QTest::keyClick(&view, Qt::Key_F);
        QVERIFY2(view.statusText().contains("does not fit"), qPrintable(view.statusText()));
        QVERIFY(view.viewport().zoom.validate().ok());
    }

    void laneColoursFollowRollTheme() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        auto layers = roll::TrackLayerModel::fromSong(doc.comp()).take();
        QVERIFY(layers.setColor(doc.comp().tracks[0].id, std::string("#E0E0E0")).ok());  // accepted on dark only
        ArrangementTimelineView view(&doc);
        view.resize(760, 200);
        view.setLayerModel(&layers);
        for (roll::Theme t : {roll::Theme::Dark, roll::Theme::Light, roll::Theme::HighContrast}) {
            view.setTheme(t);
            const auto rt = roll::makeRenderTheme(roll::TrackPalette::builtin(), t, &layers);  // the roll's colours
            const auto dl = view.currentDrawList();
            int checked = 0;
            for (const auto& b : dl.batches) {
                if (b.layer != roll::DrawLayer::Ghost) continue;
                for (const auto& r : b.rects) {
                    const auto lane = mg::tl::laneAt(view.layout(), r.y, view.timeline()->lanes().size());
                    QVERIFY(lane.has_value());
                    QCOMPARE(dl.styles[b.style].fill, rt.trackColor(view.timeline()->lanes()[*lane].trackId));
                    ++checked;
                }
            }
            QVERIFY(checked >= 3);
        }
    }

    void rebuildsOnChangeWithoutEditing() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        ArrangementTimelineView view(&doc);
        view.resize(760, 200);
        const std::string before = toJson(doc.comp()).dump();
        QTest::keyClick(&view, Qt::Key_Right);
        QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(200, 30));
        QCOMPARE(QString::fromStdString(toJson(doc.comp()).dump()), QString::fromStdString(before));  // never edits
        QVERIFY(doc.apply("drop the last section", [](Composition& c) { c.sections.pop_back(); return okStatus(); }));
        QVERIFY(view.timeline()->isCurrentFor(doc.comp()));
        QCOMPARE(view.markers().size(), std::size_t(2));
        QVERIFY(doc.loadSong(Composition{}, "empty").ok());  // another song: the locked section of the last one stays behind
        QVERIFY(view.markers().empty());
        QCOMPARE(view.statusText(), QString("No sections"));
    }
};

MG_QTEST_MAIN(test_timeline_view, TestTimelineView)
#include "test_timeline_view.moc"
