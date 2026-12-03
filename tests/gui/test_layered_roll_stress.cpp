// MG-430 large score in the real widget (offscreen): the roll shows the 100,000-note stress fixture through
// StudioDocument + LayeredRollEditor without creating any per-note widget (recursive child widget count equal to the
// empty-song count), paints it (timed real raster grabs, printed, not asserted), hits a note by mouse exactly like the
// core hit test, and reuses the bounded grid cache for repeated frames at the same view.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QtTest>

#include "document.h"
#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/stress.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;

namespace {

int childWidgets(const QWidget& w) { return int(w.findChildren<QWidget*>().size()); }

}  // namespace

class TestLayeredRollStress : public QObject {
    Q_OBJECT
private slots:
    void noPerNoteWidgetsAndMeasuredPaint();
};

void TestLayeredRollStress::noPerNoteWidgetsAndMeasuredPaint() {
    gui::StudioDocument doc;
    doc.setComposition(Composition{}, QStringLiteral("empty"));
    gui::LayeredRollWidget view;
    view.resize(1200, 600);
    view.show();
    gui::LayeredRollEditor editor(&doc, &view);
    const int emptyChildren = childWidgets(view);

    QElapsedTimer load;
    load.start();
    doc.setComposition(stressSong(7), QStringLiteral("stress"));
    editor.refresh();
    const qint64 loadMs = load.elapsed();
    QVERIFY(view.scene());
    QCOMPARE(view.scene()->noteCount(), std::size_t(100000));
    QCOMPARE(childWidgets(view), emptyChildren);  // no widget per note (or per track)

    Viewport vp = view.viewport();
    vp.rowHeight = 8;
    vp.zoom = {1, 13};
    vp.scrollX = vp.absX(80 * 1920);
    vp.scrollY = std::int64_t(127 - 90) * vp.rowHeight;
    view.setViewport(vp);

    std::vector<double> paintMs;
    for (int i = 0; i < 20; ++i) {
        QElapsedTimer t;
        t.start();
        const QImage img = view.grab().toImage();
        paintMs.push_back(double(t.nsecsElapsed()) / 1e6);
        QVERIFY(!img.isNull());
    }
    const FrameStats f = summarize(paintMs);
    qInfo("MG-430 widget (platform %s): load+scene %lld ms; 20 full grabs of 1200x600 with 100k notes: median %.2f ms, "
          "p95 %.2f ms, max %.2f ms; grid cache %zu hits / %zu misses",
          qPrintable(QGuiApplication::platformName()), loadMs, f.median, f.p95, f.max, view.gridCache().hits(), view.gridCache().misses());
    QVERIFY(view.gridCache().hits() >= 10);  // repeated frames at one view reuse the cached background and grid
    QVERIFY(view.gridCache().size() <= GridCache::kCapacity);

    // A click on a visible note of the active track selects exactly that note (same hit test as the core).
    const LayerOrder& order = view.layerOrder();
    const TrackItems* active = view.scene()->track(order.active);
    QVERIFY(active);
    std::vector<std::uint32_t> idx;
    active->query(vp.visibleTicks(), vp.visiblePitches(), idx);
    QVERIFY(!idx.empty());
    // A point covered by exactly one editable note (overlaps open the MG-415 pick list instead of selecting).
    std::int64_t cx = -1, cy = -1;
    HitResult h;
    for (std::uint32_t k : idx) {
        const PixelRect pr = view.viewport().noteRect(active->items[k]);
        const std::int64_t x = std::clamp<std::int64_t>(pr.x + pr.w / 2, 0, 1199), y = pr.y + pr.h / 2;
        if (y < 0 || y >= 600) continue;
        h = hitTest(*view.scene(), order, view.viewport(), x, y);
        if (h.hit() && h.candidates.size() == 1 && h.top.part == HitPart::Body) {
            cx = x;
            cy = y;
            break;
        }
    }
    QVERIFY(cx >= 0);
    QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(int(cx), int(cy)));
    QVERIFY(!view.gesture().selectedIds().empty());
    QCOMPARE(view.gesture().selectedIds().front(), h.top.noteId);
}

MG_QTEST_MAIN(test_layered_roll_stress, TestLayeredRollStress)
#include "test_layered_roll_stress.moc"
