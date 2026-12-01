// Arrangement timeline view (MG-433..MG-436), offscreen. The widget paints exactly the Qt-free draw list for its
// inputs; clicks and keys map to the Qt-free hit tests; it rebuilds from the document on change and never edits it.
#include <QAccessible>
#include <QImage>
#include <QPainter>
#include <QSignalSpy>
#include <QtTest>

#include "document.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/timeline/render.h"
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
        TimelineFrame f;
        f.timeline = view.timeline();
        f.markers = &view.markers();
        f.focusedMarker = view.focusedMarker();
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
