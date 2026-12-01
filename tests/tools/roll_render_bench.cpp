// MG-429 / MG-430 layered roll rendering benchmark (evidence tool; CTest runs only a smoke pass).
// For seeded scenes of 10k, 50k and 100k notes (7 tracks, 160 bars) at a typical view (1200x600, ~8 bars x 75 rows) it
// measures, per frame over random scroll positions:
//   prep   - building the backend-neutral draw list (Qt-free core),
//   raster - executing it with QPainter into a QImage (the software path of the roll),
//   gl     - executing it with QPainter on an OpenGL framebuffer object, glFinish included (the accelerated path),
//            only when an OpenGL context exists on this platform; otherwise reported as not available.
// It prints the host CPU, the render probe and median / p95 / max / mean per path, and compares one GL frame with the
// raster frame (per-channel tolerance 48, fraction of differing pixels). Real measurements of the running host only.
// Usage: roll_render_bench [--frames N] [--sizes 10000,50000,100000]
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

void print(const char* what, std::size_t notes, const FrameStats& f) {
    std::printf("%-7s %6zu notes: n=%zu median %.3f ms, p95 %.3f ms, max %.3f ms, mean %.3f ms\n", what, notes, f.n, f.median,
                f.p95, f.max, f.mean);
}

}  // namespace

int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    int frames = 60;
    std::vector<std::size_t> sizes{10000, 50000, 100000};
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--frames") == 0) frames = std::max(1, std::atoi(argv[++i]));
        else if (std::strcmp(argv[i], "--sizes") == 0) {
            sizes.clear();
            for (const QString& s : QString::fromLatin1(argv[++i]).split(QLatin1Char(','))) sizes.push_back(s.toULongLong());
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
        double diffFraction = -1.0;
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
                    std::size_t differ = 0;
                    for (int y = 0; y < vp.height; ++y)
                        for (int x = 0; x < vp.width; ++x) {
                            const QRgb a = img.pixel(x, y), b = g.pixel(x, y);
                            if (std::abs(qRed(a) - qRed(b)) > 48 || std::abs(qGreen(a) - qGreen(b)) > 48 || std::abs(qBlue(a) - qBlue(b)) > 48)
                                ++differ;
                        }
                    diffFraction = double(differ) / double(vp.width * vp.height);
                }
            }
#endif
        }
        print("prep", notes, summarize(prep));
        print("raster", notes, summarize(raster));
        if (gl) {
            print("gl", notes, summarize(glMs));
            std::printf("gl-vs-raster image: %.4f%% of pixels differ by more than 48 in a channel (first frame)\n", diffFraction * 100.0);
        } else {
            std::printf("gl     %6zu notes: not available on this platform (no OpenGL context)\n", notes);
        }
    }
    std::printf("roll_render_bench: done\n");
    return 0;
}
