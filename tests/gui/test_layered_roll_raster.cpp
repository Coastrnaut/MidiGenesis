// MG-407 layered roll raster backend (offscreen): the same Qt-free draw list executed by the QPainter backend and by
// the recording oracle yields the same command stream; painting into a QImage and into a QPicture (replayed into a
// second QImage) gives identical pixels, which shows the paint routine depends only on QPainter (the path an optional
// QOpenGLWidget backend would reuse); sampled pixels match the draw list; the widget paints the same list.
#include "mg_test_main.h"
#include <QImage>
#include <QPainter>
#include <QPen>
#include <QPicture>
#include <QtTest>

#include <cstdlib>
#include <map>
#include <set>
#include <span>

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
    void outlineStripsMatchDrawRect();  // MG-551 follow-up
    void framedPaintMatchesDirect();  // MG-3081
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

// MG-551 follow-up: the backend fills an opaque Thin/Thick outline as border strips instead of an aliased pen drawRect.
// Reference: the drawRect path reproduced here exactly as it was (inset pen rectangle, MiterJoin, no antialiasing).
// Every size 1..14 x 1..14, at positions inside, on and beyond the image edges (guard band), over a patterned
// background, gives identical pixels; a translated painter too; alpha strokes, dashed outlines and scaled painters keep
// the drawRect path (identical by construction).
void TestLayeredRollRaster::outlineStripsMatchDrawRect() {
    auto reference = [](QImage& img, const DrawStyle& s, const RectCmd& c, QPoint offset) {
        QPainter p(&img);
        p.translate(offset);
        p.setRenderHint(QPainter::Antialiasing, false);
        p.setClipRect(QRect(0, 0, img.width(), img.height()));
        if (s.fill.a != 0) p.fillRect(QRect(c.x, c.y, c.w, c.h), QColor(s.fill.r, s.fill.g, s.fill.b, s.fill.a));
        const int w = s.outline == Outline::Thick ? 2 : 1;
        QPen pen(QColor(s.stroke.r, s.stroke.g, s.stroke.b, s.stroke.a), w, Qt::SolidLine);
        pen.setJoinStyle(Qt::MiterJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        const qreal inset = w / 2.0;
        p.drawRect(QRectF(c.x + inset, c.y + inset, c.w - w, c.h - w));
    };
    auto background = [](QImage& img) {
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x) img.setPixelColor(x, y, QColor((x * 37) % 256, (y * 53) % 256, ((x + y) * 11) % 256));
    };
    int compared = 0;
    for (Outline o : {Outline::Thin, Outline::Thick})
        for (std::uint8_t fillA : {std::uint8_t(0), std::uint8_t(96), std::uint8_t(255)})
            for (QPoint offset : {QPoint(0, 0), QPoint(3, -2)})
                for (int w = 1; w <= 14; ++w)
                    for (int h = 1; h <= 14; ++h)
                        for (QPoint at : {QPoint(5, 6), QPoint(-3, 4), QPoint(24, -5), QPoint(30, 27), QPoint(-6, -6)}) {
                            const DrawStyle s{{10, 200, 40, fillA}, {250, 20, 90, 255}, FillPattern::Solid, o};
                            const RectCmd c{at.x(), at.y(), w, h, 1};
                            QImage want(36, 32, QImage::Format_ARGB32_Premultiplied), got(36, 32, QImage::Format_ARGB32_Premultiplied);
                            background(want);
                            background(got);
                            reference(want, s, c, offset);
                            {
                                QPainter p(&got);
                                p.translate(offset);
                                mg::gui::QPainterRollBackend backend(p);
                                backend.begin(got.width(), got.height());
                                backend.rects(DrawLayer::GhostEdge, s, std::span<const RectCmd>(&c, 1));
                                backend.end();
                            }
                            if (want != got)
                                QFAIL(qPrintable(QString("outline %1 fill alpha %2 rect %3,%4 %5x%6 offset %7,%8 differs")
                                                     .arg(int(o)).arg(fillA).arg(at.x()).arg(at.y()).arg(w).arg(h)
                                                     .arg(offset.x()).arg(offset.y())));
                            ++compared;
                        }
    QCOMPARE(compared, 2 * 3 * 2 * 14 * 14 * 5);
}

// MG-3081: the picture made with direct pixel fills is the one QPainter draws, for every fill, see-through colour, pattern
// and outline, on rectangles inside, across and outside the edges, with text and lines between them.
void TestLayeredRollRaster::framedPaintMatchesDirect() {
    const int W = 300, H = 200;
    std::uint32_t seed = 3081;
    const auto next = [&](int n) { return int((seed = seed * 1664525u + 1013904223u) >> 8) % n; };
    bool cut = true;  // rectangles across and outside the edges too
    const auto rects = [&](int n) {
        std::vector<RectCmd> v;
        for (int i = 0; i < n; ++i) {
            const int w = 1 + next(24), h = 1 + next(16);
            v.push_back({cut ? next(W + 20) - 15 : next(W - w + 1), cut ? next(H + 20) - 15 : next(H - h + 1), w, h, StableId(i + 1)});
        }
        return v;
    };
    for (QPoint offset : {QPoint(0, 0), QPoint(7, 4)}) {
    // Qt draws a dashed or thick outline that a clip cuts a little differently from one that the picture's edge cuts, so
    // the cut ones are compared on a picture of the list's own size, and the moved list has none.
    cut = offset.isNull();
    const QSize device = cut ? QSize(W, H) : QSize(W + 20, H + 20);
    DrawList dl;
    dl.width = W;
    dl.height = H;
    const auto add = [&](DrawStyle style, std::vector<RectCmd> r, std::vector<LineCmd> l = {}, std::vector<TextCmd> t = {}) {
        DrawBatch b;
        b.kind = !l.empty() ? CmdKind::Lines : !t.empty() ? CmdKind::Texts : CmdKind::Rects;
        b.style = std::uint32_t(dl.styles.size());
        b.rects = std::move(r);
        b.lines = std::move(l);
        b.texts = std::move(t);
        dl.styles.push_back(style);
        dl.batches.push_back(std::move(b));
    };
    add({{90, 110, 130, 255}, {}, FillPattern::Solid, Outline::None}, {{0, 0, W, H, 0}});
    const Rgba fills[] = {{220, 40, 30, 255}, {40, 60, 210, 96}, {200, 200, 40, 3}, {0, 0, 0, 0}, {255, 255, 255, 254}};
    const Rgba strokes[] = {{20, 160, 60, 255}, {10, 20, 30, 128}};
    for (const Rgba& f : fills)
        for (const Rgba& st : strokes)
            for (FillPattern pattern : {FillPattern::Solid, FillPattern::Diagonal, FillPattern::Dots, FillPattern::CrossHatch})
                for (Outline outline : {Outline::None, Outline::Thin, Outline::Thick, Outline::Dashed}) add({f, st, pattern, outline}, rects(60));
    add({{}, {0, 0, 0, 255}, FillPattern::Solid, Outline::Thin}, {}, {{10, 0, 10, H}, {0, 50, W, 90}});
    add({{}, {255, 255, 255, 255}, FillPattern::Solid, Outline::None}, {}, {}, {{20, 20, "Bar 4"}});
    add({{40, 60, 210, 96}, {220, 40, 30, 255}, FillPattern::Solid, Outline::Thin}, rects(60));  // over the text
        QImage frame;
        QImage want(device, QImage::Format_RGB32), got(device, QImage::Format_RGB32);
        for (QImage* img : {&want, &got}) {
            img->fill(QColor(1, 2, 3));
            QPainter p(img);
            p.translate(offset);
            p.setClipRect(0, 0, W, H);  // as a widget: nothing is drawn outside it
            if (img == &want) paintDrawList(p, dl);
            else mg::gui::paintDrawListFramed(p, dl, frame);
        }
        QCOMPARE(frame.size(), QSize(W, H));  // the picture was used
        int differ = 0;
        QString first;
        for (int y = 0; y < want.height(); ++y)
            for (int x = 0; x < want.width(); ++x)
                if (want.pixel(x, y) != got.pixel(x, y) && differ++ == 0)
                    first = QString("%1,%2: %3 not %4").arg(x).arg(y).arg(got.pixel(x, y), 8, 16).arg(want.pixel(x, y), 8, 16);
        QVERIFY2(differ == 0, qPrintable(QString("offset %1: %2 pixels differ, first %3").arg(offset.x()).arg(differ).arg(first)));
    }
}

MG_QTEST_MAIN(test_layered_roll_raster, TestLayeredRollRaster)
#include "test_layered_roll_raster.moc"
