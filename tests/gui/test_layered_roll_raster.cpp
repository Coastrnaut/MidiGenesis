// MG-407 layered roll raster backend (offscreen): the same Qt-free draw list executed by the QPainter backend and by
// the recording oracle yields the same command stream; painting into a QImage and into a QPicture (replayed into a
// second QImage) gives identical pixels, which shows the paint routine depends only on QPainter (the path an optional
// QOpenGLWidget backend would reuse); sampled pixels match the draw list; the widget paints the same list.
#include <QImage>
#include <QPainter>
#include <QPicture>
#include <QtTest>

#include <cstdlib>
#include <map>
#include <set>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "midigenesis/pianoroll/palette.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
using mg::gui::paintDrawList;
namespace mtf = mg::roll::mtfx;

namespace {

Composition fixture() {
    Composition c;
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "T" + std::to_string(t);
        for (int i = 0; i < 6; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = Tick(i) * 480 + t * 120;
            n.duration = 360;
            n.pitch = 60 + t * 3 + (i % 2);
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

RenderTheme theme() {  // test fixture colours only (product palette: MG-410 tokens)
    RenderTheme th;
    th.trackColor = [](StableId id) {
        const Rgba cols[] = {{200, 30, 30, 255}, {30, 160, 30, 255}, {30, 30, 200, 255}};
        return cols[(id / 7) % 3];
    };
    return th;
}

QImage render(const DrawList& dl, RenderBackend* tee = nullptr) {
    QImage img(dl.width, dl.height, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::black);
    QPainter p(&img);
    paintDrawList(p, dl, tee);
    p.end();
    return img;
}

}  // namespace

class TestLayeredRollRaster : public QObject {
    Q_OBJECT
private slots:
    void sameCommandStream();
    void imageAndPictureIdentical();
    void pixelsMatchDrawList();
    void widgetPaintsSameList();
    void tokenThemedRender();  // MG-410
    void multiTrackPixelFixture();  // MG-411
    void widgetUsesLayerModel();    // MG-411
    void ghostOverlapOutlines();    // MG-412
};

void TestLayeredRollRaster::sameCommandStream() {
    Composition c = fixture();
    auto s = Scene::build(c);
    QVERIFY(s.ok());
    Viewport vp;
    vp.width = 400;
    vp.height = 200;
    vp.scrollY = 440;
    TimeMap tm(480);
    DrawList dl = buildDrawList(s.value(), LayerOrder::fromScene(s.value()), vp, theme(), &tm, {c.tracks[0].notes[0].id});
    QVERIFY(dl.noteRectCount() > 0);
    RecordingBackend direct;
    execute(dl, direct);
    RecordingBackend teed;
    render(dl, &teed);
    QCOMPARE(QString::fromStdString(teed.log()), QString::fromStdString(direct.log()));
    QCOMPARE(teed.commands(), dl.commandCount());
}

void TestLayeredRollRaster::imageAndPictureIdentical() {
    Composition c = fixture();
    auto s = Scene::build(c);
    QVERIFY(s.ok());
    Viewport vp;
    vp.width = 400;
    vp.height = 200;
    vp.scrollY = 440;
    TimeMap tm(480);
    DrawList dl = buildDrawList(s.value(), LayerOrder::fromScene(s.value()), vp, theme(), &tm);
    QImage a = render(dl);
    QPicture pic;
    {
        QPainter pp(&pic);
        paintDrawList(pp, dl);
    }
    QImage b(dl.width, dl.height, QImage::Format_ARGB32_Premultiplied);
    b.fill(Qt::black);
    {
        QPainter p(&b);
        p.drawPicture(0, 0, pic);
    }
    QCOMPARE(a, b);
}

void TestLayeredRollRaster::pixelsMatchDrawList() {
    Composition c = fixture();
    auto s = Scene::build(c);
    QVERIFY(s.ok());
    Viewport vp;
    vp.width = 400;
    vp.height = 200;
    vp.scrollY = 440;
    LayerOrder o = LayerOrder::fromScene(s.value());
    DrawList dl = buildDrawList(s.value(), o, vp, theme());
    QImage img = render(dl);
    int sampled = 0;
    for (const auto& b : dl.batches) {
        if (b.layer != DrawLayer::Active) continue;
        const Rgba f = dl.styles[b.style].fill;
        for (const auto& r : b.rects) {
            // Visible part of the (guard-band clipped) rectangle; the active layer is in front of everything here.
            const QRect vis = QRect(r.x, r.y, r.w, r.h).intersected(img.rect());
            if (vis.width() < 3 || vis.height() < 3) continue;
            const QColor px = img.pixelColor(vis.center());
            QCOMPARE(px, QColor(f.r, f.g, f.b, f.a));
            ++sampled;
        }
    }
    QVERIFY(sampled > 0);
    // An empty white-key row far right of all notes shows the background.
    const QColor bg = img.pixelColor(vp.width - 2, int(vp.yOfPitch(60)) + 2);
    QCOMPARE(bg, QColor(dl.styles[dl.batches.front().style].fill.r, dl.styles[dl.batches.front().style].fill.g,
                        dl.styles[dl.batches.front().style].fill.b));
}

void TestLayeredRollRaster::widgetPaintsSameList() {
    Composition c = fixture();
    auto s = Scene::build(c);
    QVERIFY(s.ok());
    auto scene = std::make_shared<const Scene>(std::move(s).take());
    gui::LayeredRollWidget w;
    w.resize(400, 200);
    w.setTheme(theme());
    w.setScene(scene);
    Viewport vp = w.viewport();
    vp.scrollY = 440;
    w.setViewport(vp);
    QCOMPARE(w.viewport().width, 400);
    DrawList dl = w.currentDrawList();
    QVERIFY(dl.noteRectCount() > 0);
    QImage grabbed = w.grab().toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QImage direct = render(dl);
    QCOMPARE(grabbed.size(), direct.size());
    QCOMPARE(grabbed, direct);
}

// MG-410: the token theme draws track patterns, a dashed outline for a locked note and labels in label ink; the
// QPainter backend still executes exactly the recorded command stream.
void TestLayeredRollRaster::tokenThemedRender() {
    Composition c = fixture();
    c.tracks[1].locked = true;
    auto s = Scene::build(c);
    QVERIFY(s.ok());
    auto layers = TrackLayerModel::fromSong(c).value();
    Viewport vp;
    vp.width = 400;
    vp.height = 200;
    vp.rowHeight = 14;
    vp.zoom = {1, 2};
    vp.scrollY = (127 - 70) * 14 - 10;
    const TrackPalette& pal = TrackPalette::builtin();
    const RenderTheme th = makeRenderTheme(pal, Theme::Light, &layers);
    DrawList dl = buildDrawList(s.value(), layers.renderOrder(), vp, th);
    int labels = 0, dashed = 0;
    Rgba ink{};
    for (const auto& b : dl.batches) {
        if (b.kind == CmdKind::Texts) { labels += int(b.texts.size()); ink = dl.styles[b.style].fill; }
        if (dl.styles[b.style].outline == Outline::Dashed) dashed += int(b.rects.size());
    }
    QVERIFY(labels > 0);
    QVERIFY(dashed > 0);
    RecordingBackend direct;
    execute(dl, direct);
    RecordingBackend teed;
    QImage img = render(dl, &teed);
    QCOMPARE(QString::fromStdString(teed.log()), QString::fromStdString(direct.log()));
    // Label ink pixels are present (text actually painted).
    const QColor inkColor(ink.r, ink.g, ink.b);
    int inkPixels = 0;
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x)
            if (img.pixelColor(x, y) == inkColor) ++inkPixels;
    QVERIFY(inkPixels > 0);
}

// MG-411 pixel fixture: the shared multi-track fixture rendered offscreen. At every pixel at least 2 px away from all
// note edges, the image equals the independent expectation: background (or black-key row) composited source-over with
// every drawn note fill covering the pixel in paint order (context fills translucent, active opaque and last). Also
// checks that each track's exclusive area shows that track and that overlaps show the active note in front.
void TestLayeredRollRaster::multiTrackPixelFixture() {
    const mtf::MultiTrack f = mtf::multiTrack();
    auto s = Scene::build(f.song);
    QVERIFY(s.ok());
    const LayerOrder o = mtf::multiTrackOrder(f);
    const Viewport vp = mtf::multiTrackView();
    const RenderTheme th = mtf::multiTrackTheme(f);
    const DrawList dl = buildDrawList(s.value(), o, vp, th);
    const std::vector<DrawnNote> dn = drawnNotes(dl, s.value());
    QVERIFY(!dn.empty());
    std::map<StableId, Rgba> fillOf;  // drawn fill per note, from the draw list styles
    for (const auto& b : dl.batches)
        if (b.layer == DrawLayer::Ghost || b.layer == DrawLayer::Active)
            for (const auto& r : b.rects) fillOf[r.noteId] = dl.styles[b.style].fill;
    const QImage img = render(dl);
    auto blackRow = [&](std::int64_t y) {
        const int p = vp.pitchAtY(y);
        const int pc = ((p % 12) + 12) % 12;
        return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    };
    int compared = 0, overlapCompared = 0, activeOverContext = 0;
    std::set<StableId> tracksSeen;
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x) {
            bool nearEdge = false;
            Rgba want = blackRow(y) ? th.rowAlt : th.background;
            int covering = 0;
            bool contextUnder = false;
            const DrawnNote* front = nullptr;
            for (const auto& d : dn) {
                const bool inOuter = x >= d.x - 1 && x < d.x + d.w + 1 && y >= d.y - 1 && y < d.y + d.h + 1;
                const bool inInner = x >= d.x + 2 && x < d.x + d.w - 2 && y >= d.y + 2 && y < d.y + d.h - 2;
                if (inOuter && !inInner) { nearEdge = true; break; }
                if (inInner) {
                    want = blendOver(fillOf[d.noteId], want);
                    ++covering;
                    if (d.layer == DrawLayer::Ghost) contextUnder = true;
                    front = &d;
                }
            }
            if (nearEdge) continue;
            const QColor px = img.pixelColor(x, y);
            if (std::abs(px.red() - want.r) > 2 || std::abs(px.green() - want.g) > 2 || std::abs(px.blue() - want.b) > 2)
                QFAIL(qPrintable(QString("pixel %1,%2 is %3 expected %4,%5,%6").arg(x).arg(y).arg(px.name())
                                     .arg(want.r).arg(want.g).arg(want.b)));
            ++compared;
            if (covering >= 2) ++overlapCompared;
            if (front) {
                tracksSeen.insert(front->trackId);
                if (front->layer == DrawLayer::Active && contextUnder) {
                    // Active note opaque in front: the pixel is exactly the active track colour.
                    const Rgba a = th.trackColor(f.b);
                    QCOMPARE(px, QColor(a.r, a.g, a.b));
                    ++activeOverContext;
                }
            }
        }
    QVERIFY(compared > 20000);
    QVERIFY(overlapCompared > 100);
    QVERIFY(activeOverContext > 50);
    QCOMPARE(tracksSeen, (std::set<StableId>{f.a, f.b, f.c}));  // hidden D never front-most anywhere
}

// MG-411: the view takes the MG-409 layer model and MG-410 palette; applying them never changes the song.
void TestLayeredRollRaster::widgetUsesLayerModel() {
    mtf::MultiTrack f = mtf::multiTrack();
    const std::string before = toJson(f.song).dump();
    auto s = Scene::build(f.song);
    QVERIFY(s.ok());
    auto scene = std::make_shared<const Scene>(std::move(s).take());
    auto model = TrackLayerModel::fromSong(f.song).value();
    QVERIFY(model.setVisible(f.d, false).ok());
    QVERIFY(model.setActive(f.c).ok());
    gui::LayeredRollWidget w;
    w.resize(320, 120);
    w.setScene(scene);
    w.setLayerModel(model);
    w.setTrackPalette(TrackPalette::builtin(), Theme::Light, &model);
    Viewport vp = mtf::multiTrackView();
    w.setViewport(vp);
    QCOMPARE(w.layerOrder().active, f.c);
    QVERIFY(w.layerOrder().layers == model.renderOrder().layers);
    const DrawList dl = w.currentDrawList();
    const std::vector<DrawnNote> dn = drawnNotes(dl, *scene);
    QVERIFY(!dn.empty());
    for (const auto& d : dn) {
        QVERIFY(d.trackId != f.d);
        QCOMPARE(d.layer == DrawLayer::Active, d.trackId == f.c);
    }
    QCOMPARE(dn.back().trackId, f.c);  // active drawn last
    QImage grabbed = w.grab().toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QCOMPARE(grabbed, render(dl));
    QCOMPARE(toJson(f.song).dump(), before);
}

// MG-412: overlapping ghosts stay distinguishable. A's ghost (x 0..59) is drawn before C's ghost (x 45..74) at pitch 60;
// the outline pass paints A's right edge inside C's area and C's left edge inside A's area in full stroke colour, and the
// dimmed overlap interior blends both fills. The active layer (B) is hidden here so nothing covers the ghosts.
void TestLayeredRollRaster::ghostOverlapOutlines() {
    const mtf::MultiTrack f = mtf::multiTrack();
    auto s = Scene::build(f.song);
    QVERIFY(s.ok());
    LayerOrder o = mtf::multiTrackOrder(f);
    o.layers[1].visible = false;  // B (active) hidden
    const Viewport vp = mtf::multiTrackView();
    const RenderTheme th = mtf::multiTrackTheme(f);
    const QImage img = render(buildDrawList(s.value(), o, vp, th));
    const int y = int(vp.yOfPitch(60)) + 3;
    const Rgba a = th.trackColor(f.a), c = th.trackColor(f.c);
    QCOMPARE(img.pixelColor(59, y), QColor(a.r, a.g, a.b));  // A's right outline over C's fill
    QCOMPARE(img.pixelColor(45, y), QColor(c.r, c.g, c.b));  // C's left outline over A's fill
    Rgba fa = a, fc = c;
    fa.a = fc.a = effectiveGhostAlpha(th);
    const Rgba both = blendOver(fc, blendOver(fa, th.background));
    const QColor px = img.pixelColor(52, y);
    QVERIFY(std::abs(px.red() - both.r) <= 2 && std::abs(px.green() - both.g) <= 2 && std::abs(px.blue() - both.b) <= 2);
    const Rgba onlyA = blendOver(fa, th.background);
    const QColor pa = img.pixelColor(20, y);
    QVERIFY(std::abs(pa.red() - onlyA.r) <= 2 && std::abs(pa.green() - onlyA.g) <= 2 && std::abs(pa.blue() - onlyA.b) <= 2);
    QVERIFY(px != pa);
}

QTEST_MAIN(TestLayeredRollRaster)
#include "test_layered_roll_raster.moc"
