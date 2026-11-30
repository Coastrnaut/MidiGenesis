// MG-407 layered roll raster backend (offscreen): the same Qt-free draw list executed by the QPainter backend and by
// the recording oracle yields the same command stream; painting into a QImage and into a QPicture (replayed into a
// second QImage) gives identical pixels, which shows the paint routine depends only on QPainter (the path an optional
// QOpenGLWidget backend would reuse); sampled pixels match the draw list; the widget paints the same list.
#include <QImage>
#include <QPainter>
#include <QPicture>
#include <QtTest>

#include "midigenesis/pianoroll/palette.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
using mg::gui::paintDrawList;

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

QTEST_MAIN(TestLayeredRollRaster)
#include "test_layered_roll_raster.moc"
