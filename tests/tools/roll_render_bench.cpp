// MG-429 / MG-430 layered roll rendering benchmark (evidence tool; CTest runs only a smoke pass).
// For seeded scenes of 10k, 50k and 100k notes (7 tracks, 160 bars) at a typical view (1200x600, ~8 bars x 75 rows) it
// measures, per frame over random scroll positions:
//   prep   - building the backend-neutral draw list (Qt-free core),
//   raster - executing it with QPainter into a QImage (the software path of the roll),
//   gl     - executing it with QPainter on an OpenGL framebuffer object, glFinish included (the accelerated path),
//            only when an OpenGL context exists on this platform; otherwise reported as not available.
// It prints the host CPU, the render probe and median / p95 / max / mean per path, and compares one GL frame with the
// raster frame (per-channel tolerance 48, fraction of differing pixels over the whole frame and outside the label text
// boxes, plus luminance; MG-429 T012). Real measurements of the running host only.
// --diagnose DIR additionally compares the first frame per draw-list variant (no text, no lines, ...) and writes the
// raster, GL and difference-mask PNGs to DIR.
// Usage: roll_render_bench [--frames N] [--sizes 10000,50000,100000] [--diagnose DIR]
#include "mg_test_main.h"
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QStringList>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "pianoroll_accel.h"
#include "pianoroll_raster.h"

#if defined(MG_HAVE_QT_OPENGL)
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QOpenGLPaintDevice>
#endif

using namespace mg;
using namespace mg::roll;
using Clock = std::chrono::steady_clock;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

std::string cpuName() {
    std::string cpu = "unknown CPU";
#if defined(_MSC_VER)
    int regs[4] = {};
    char brand[49] = {};
    __cpuid(regs, int(0x80000000));
    if (unsigned(regs[0]) >= 0x80000004u) {
        for (int i = 0; i < 3; ++i) {
            __cpuid(regs, int(0x80000002 + i));
            std::memcpy(brand + 16 * i, regs, 16);
        }
        cpu = brand;
        cpu.erase(0, cpu.find_first_not_of(' '));
    }
#endif
    return cpu;
}

Composition song(std::size_t notes, std::uint64_t seed) {
    Lcg rng{seed};
    Composition c;
    const Tick end = Tick(160) * 1920;
    for (int t = 0; t < 7; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "T" + std::to_string(t);
        const std::size_t n = t == 6 ? notes - 6 * (notes / 7) : notes / 7;
        for (std::size_t i = 0; i < n; ++i) {
            Note x;
            x.id = c.allocateId();
            x.duration = 120 * rng.range(1, 8);
            x.start = std::min<Tick>(120 * rng.range(0, end / 120 - 1), end - x.duration);
            x.pitch = int(rng.range(28 + 6 * t, 64 + 6 * t));
            x.velocity = int(rng.range(40, 120));
            tr.notes.push_back(x);
        }
        c.tracks.push_back(std::move(tr));
    }
    return c;
}

RenderTheme theme() {
    RenderTheme t;
    t.trackColor = [](StableId id) { return Rgba{std::uint8_t(30 * (id % 7)), std::uint8_t(80 + id % 120), 190, 255}; };
    t.noteLabel = [](const NoteItem& n, bool) { return std::to_string(n.trackId); };
    return t;
}

double ms(Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }

// Fraction of pixels whose red, green or blue channel differs by more than `tol` (alpha ignored: both are opaque).
// With `exclude`, pixels set in it are left out of numerator and denominator.
double differFraction(const QImage& a, const QImage& b, int tol, QImage* mask = nullptr, const std::vector<bool>* exclude = nullptr) {
    if (a.size() != b.size()) return 1.0;
    if (mask) {
        *mask = QImage(a.size(), QImage::Format_RGB32);
        mask->fill(Qt::white);
    }
    std::size_t differ = 0, counted = 0;
    for (int y = 0; y < a.height(); ++y)
        for (int x = 0; x < a.width(); ++x) {
            if (exclude && (*exclude)[std::size_t(y) * std::size_t(a.width()) + std::size_t(x)]) continue;
            ++counted;
            const QRgb p = a.pixel(x, y), q = b.pixel(x, y);
            if (std::abs(qRed(p) - qRed(q)) > tol || std::abs(qGreen(p) - qGreen(q)) > tol || std::abs(qBlue(p) - qBlue(q)) > tol) {
                ++differ;
                if (mask) mask->setPixel(x, y, qRgb(255, 0, 0));
            }
        }
    return counted ? double(differ) / double(counted) : 0.0;
}

// Fraction of pixels whose luminance (Rec. 709 weights) differs by more than `tol`.
double lumaDifferFraction(const QImage& a, const QImage& b, int tol) {
    if (a.size() != b.size()) return 1.0;
    auto luma = [](QRgb c) { return 0.2126 * qRed(c) + 0.7152 * qGreen(c) + 0.0722 * qBlue(c); };
    std::size_t differ = 0;
    for (int y = 0; y < a.height(); ++y)
        for (int x = 0; x < a.width(); ++x)
            if (std::abs(luma(a.pixel(x, y)) - luma(b.pixel(x, y))) > tol) ++differ;
    return double(differ) / double(a.width() * a.height());
}

// Pixels covered by the label text boxes of a draw list (advance + 2 px margin, font height + 2 px), measured with the
// font the backend uses (the painter default on a QImage).
std::vector<bool> textBoxes(const DrawList& list) {
    std::vector<bool> m(std::size_t(list.width) * std::size_t(list.height), false);
    QImage probe(1, 1, QImage::Format_ARGB32_Premultiplied);
    QPainter p(&probe);
    const QFontMetrics fm = p.fontMetrics();
    for (const DrawBatch& b : list.batches)
        for (const TextCmd& t : b.texts) {
            const int x0 = std::max(0, t.x - 2), y0 = std::max(0, t.y - 2);
            const int x1 = std::min(list.width, t.x + fm.horizontalAdvance(QString::fromStdString(t.text)) + 2);
            const int y1 = std::min(list.height, t.y + fm.height() + 2);
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x) m[std::size_t(y) * std::size_t(list.width) + std::size_t(x)] = true;
        }
    return m;
}

double coveredFraction(const std::vector<bool>& m) {
    return m.empty() ? 0.0 : double(std::count(m.begin(), m.end(), true)) / double(m.size());
}

// Diagnostic variants of one draw list (MG-429 T012): keep only some layers / command kinds, or drop outlines.
DrawList filtered(const DrawList& in, bool keepTexts, bool keepLines, bool keepOutlines, bool keepNotes) {
    DrawList out = in;
    out.batches.clear();
    for (const DrawBatch& b : in.batches) {
        if (b.kind == CmdKind::Texts && !keepTexts) continue;
        if (b.kind == CmdKind::Lines && !keepLines) continue;
        const bool note = b.layer == DrawLayer::Ghost || b.layer == DrawLayer::GhostEdge || b.layer == DrawLayer::Active ||
                          b.layer == DrawLayer::Selection || b.layer == DrawLayer::Label;
        if (note && !keepNotes) continue;
        out.batches.push_back(b);
    }
    if (!keepOutlines)
        for (DrawStyle& s : out.styles) s.outline = Outline::None;
    return out;
}

void print(const char* what, std::size_t notes, const FrameStats& f) {
    std::printf("%-7s %6zu notes: n=%zu median %.3f ms, p95 %.3f ms, max %.3f ms, mean %.3f ms\n", what, notes, f.n, f.median,
                f.p95, f.max, f.mean);
}

}  // namespace

MG_TEST_MAIN_ARGS(roll_render_bench, int argc, char** argv) {
    QGuiApplication app(argc, argv);
    int frames = 60;
    std::vector<std::size_t> sizes{10000, 50000, 100000};
    QString diagnoseDir;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--frames") == 0) frames = std::max(1, std::atoi(argv[++i]));
        else if (std::strcmp(argv[i], "--diagnose") == 0) diagnoseDir = QString::fromLocal8Bit(argv[++i]);
        else if (std::strcmp(argv[i], "--sizes") == 0) {
            sizes.clear();
            for (const QString& s : QString::fromLatin1(argv[++i]).split(QLatin1Char(','))) sizes.push_back(s.toULongLong());
        }
    }
    if (!diagnoseDir.isEmpty()) {
        // Text antialiasing actually produced by the raster engine for each font style strategy (coloured = subpixel).
        const std::pair<const char*, int> strategies[] = {{"default", 0},
                                                          {"NoSubpixelAntialias", int(QFont::NoSubpixelAntialias)},
                                                          {"NoAntialias", int(QFont::NoAntialias)}};
        for (const auto& [name, strat] : strategies) {
            for (QImage::Format fmt : {QImage::Format_ARGB32_Premultiplied, QImage::Format_RGB32}) {
                QImage t(80, 20, fmt);
                t.fill(Qt::white);
                {
                    QPainter p(&t);
                    QFont font = p.font();
                    font.setStyleStrategy(QFont::StyleStrategy(strat));
                    p.setFont(font);
                    p.setPen(Qt::black);
                    p.drawText(QPoint(2, 15), QStringLiteral("7146"));
                }
                int coloured = 0, grey = 0;
                for (int y = 0; y < t.height(); ++y)
                    for (int x = 0; x < t.width(); ++x) {
                        const QRgb c = t.pixel(x, y);
                        if (qRed(c) != qGreen(c) || qGreen(c) != qBlue(c)) ++coloured;
                        else if (qRed(c) != 255 && qRed(c) != 0) ++grey;
                    }
                std::printf("diagnose text %-20s format %d: %d coloured, %d grey partial pixels\n", name, int(fmt), coloured, grey);
            }
        }
    }
    const RenderProbe probe = gui::probeRendering();
    std::printf("roll_render_bench: platform %s\n", qPrintable(QGuiApplication::platformName()));
    std::printf("host: %s, %u hardware threads\n", cpuName().c_str(), std::thread::hardware_concurrency());
    std::printf("probe: %s\n", qPrintable(gui::describeProbe(probe)));
    std::printf("auto decision: %s\n", decideBackend(RenderPreference::Auto, probe).text.c_str());
    const RenderTheme th = theme();
#if defined(MG_HAVE_QT_OPENGL)
    QOffscreenSurface surface;
    surface.create();
    QOpenGLContext ctx;
    const bool gl = probe.contextCreated && ctx.create() && ctx.makeCurrent(&surface);
#else
    const bool gl = false;
#endif
    for (std::size_t notes : sizes) {
        const Composition c = song(notes, 0x4290000 + notes);
        const Scene scene = Scene::build(c).value();
        LayerOrder order = LayerOrder::fromScene(scene);
        order.active = c.tracks[3].id;
        Viewport vp;
        vp.width = 1200;
        vp.height = 600;
        vp.rowHeight = 8;
        vp.zoom = {1, 13};
        Lcg rng{notes};
        std::vector<double> prep, raster, glMs;
        QImage img(vp.width, vp.height, QImage::Format_ARGB32_Premultiplied);
        double diffFraction = -1.0, nonTextFraction = -1.0, lumaFraction = -1.0, textCover = 0.0;
#if defined(MG_HAVE_QT_OPENGL)
        std::unique_ptr<QOpenGLFramebufferObject> fbo;
        if (gl) fbo = std::make_unique<QOpenGLFramebufferObject>(vp.width, vp.height, QOpenGLFramebufferObject::CombinedDepthStencil);
#endif
        for (int f = 0; f < frames; ++f) {
            vp.scrollX = rng.range(0, vp.absX(160 * 1920) - vp.width);
            vp.scrollY = rng.range(0, std::int64_t(128) * vp.rowHeight - vp.height);
            const auto t0 = Clock::now();
            const DrawList list = buildDrawList(scene, order, vp, th, &c.timeMap);
            const auto t1 = Clock::now();
            {
                QPainter p(&img);
                gui::paintRollFrame(p, list);
            }
            const auto t2 = Clock::now();
            prep.push_back(ms(t1 - t0));
            raster.push_back(ms(t2 - t1));
#if defined(MG_HAVE_QT_OPENGL)
            if (gl) {
                const auto g0 = Clock::now();
                fbo->bind();
                {
                    QOpenGLPaintDevice dev(vp.width, vp.height);
                    QPainter p(&dev);
                    gui::paintRollFrame(p, list);
                }
                ctx.functions()->glFinish();
                fbo->release();
                glMs.push_back(ms(Clock::now() - g0));
                if (f == 0) {
                    const QImage g = fbo->toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
                    diffFraction = differFraction(img, g, 48);
                    const std::vector<bool> boxes = textBoxes(list);
                    textCover = coveredFraction(boxes);
                    nonTextFraction = differFraction(img, g, 48, nullptr, &boxes);
                    lumaFraction = lumaDifferFraction(img, g, 48);
                    if (!diagnoseDir.isEmpty()) {
                        auto rasterOf = [&](const DrawList& l) {
                            QImage r(vp.width, vp.height, QImage::Format_ARGB32_Premultiplied);
                            r.fill(Qt::black);
                            QPainter p(&r);
                            gui::paintRollFrame(p, l);
                            return r;
                        };
                        auto glOf = [&](const DrawList& l) {
                            fbo->bind();
                            {
                                QOpenGLPaintDevice dev(vp.width, vp.height);
                                QPainter p(&dev);
                                p.fillRect(QRect(0, 0, vp.width, vp.height), Qt::black);
                                gui::paintRollFrame(p, l);
                            }
                            ctx.functions()->glFinish();
                            fbo->release();
                            return fbo->toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
                        };
                        struct Variant { const char* name; bool texts, lines, outlines, notes; };
                        const Variant variants[] = {{"full", true, true, true, true},
                                                    {"background-grid-only", false, true, true, false},
                                                    {"no-texts", false, true, true, true},
                                                    {"no-lines", true, false, true, true},
                                                    {"no-outlines", true, true, false, true},
                                                    {"fills-only", false, false, false, true}};
                        for (const Variant& v : variants) {
                            const DrawList l = filtered(list, v.texts, v.lines, v.outlines, v.notes);
                            const QImage a = rasterOf(l), b = glOf(l);
                            QImage mask;
                            const double d = differFraction(a, b, 48, &mask);
                            const double any = differFraction(a, b, 0);
                            std::printf("diagnose %6zu %-21s: %.4f%% > 48, %.4f%% any difference\n", notes, v.name, d * 100.0, any * 100.0);
                            const QString base = diagnoseDir + QStringLiteral("/%1-%2").arg(notes).arg(QLatin1String(v.name));
                            a.save(base + QStringLiteral("-raster.png"));
                            b.save(base + QStringLiteral("-gl.png"));
                            mask.save(base + QStringLiteral("-diff.png"));
                        }
                    }
                }
            }
#endif
        }
        print("prep", notes, summarize(prep));
        print("raster", notes, summarize(raster));
        if (gl) {
            print("gl", notes, summarize(glMs));
            std::printf("gl-vs-raster image: %.4f%% of pixels differ by more than 48 in a channel (first frame)\n", diffFraction * 100.0);
            std::printf("gl-vs-raster outside label text boxes (%.2f%% of the frame are text boxes): %.4f%% of pixels differ by more "
                        "than 48 in a channel; parity %s (tolerance 2%%)\n",
                        textCover * 100.0, nonTextFraction * 100.0, nonTextFraction <= 0.02 ? "within tolerance" : "MISSED");
            std::printf("gl-vs-raster luminance: %.4f%% of pixels differ by more than 48 in luminance (whole frame)\n", lumaFraction * 100.0);
        } else {
            std::printf("gl     %6zu notes: not available on this platform (no OpenGL context)\n", notes);
        }
    }
    std::printf("roll_render_bench: done\n");
    return 0;
}
