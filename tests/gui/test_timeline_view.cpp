// Arrangement timeline view (MG-433..MG-436), offscreen. The widget paints exactly the Qt-free draw list for its
// inputs; clicks and keys map to the Qt-free hit tests; it rebuilds from the document on change and never edits it.
#include <QAccessible>
#include <QImage>
#include <QPainter>
#include <QSignalSpy>
#include <QtTest>

#include "document.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/timeline/lanes.h"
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
        doc.setComposition(Composition{}, "empty");
        QVERIFY(view.markers().empty());
        QCOMPARE(view.statusText(), QString("No sections"));
    }
};

QTEST_MAIN(TestTimelineView)
#include "test_timeline_view.moc"
