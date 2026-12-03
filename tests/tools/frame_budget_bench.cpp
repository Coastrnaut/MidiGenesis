// MG-544 frame budget (evidence tool; CTest runs a smoke pass). Drives the real layered roll (StudioDocument +
// LayeredRollEditor + LayeredRollWidget, 1200x600, row height 8, active track 3) through three gestures on the MG-543
// stress cases and times the visible-frame work of every frame:
//   raster      - setViewport [+ setPlayhead] + QWidget::render into an image (the widget's own paint path)
//   accelerated - setViewport [+ setPlayhead] + currentDrawList() + paintRollFrame into an OpenGL framebuffer object +
//                 glFinish (the routine RollGlSurface::paintGL runs); only when an OpenGL context exists, else the row
//                 is "not_available". A software GL (llvmpipe, GDI Generic) is flagged software_gl, never hardware.
// Gestures (frames each): scroll (zoom 1/13, +37 px per frame, wraps), zoom (1/4 .. 1/256 and back, anchored at the
// view centre), overlay (scroll + proposal preview of ~2% of the notes + 1,000 selected notes + playing playhead with
// a 4-bar loop). One warm-up pass, then R runs; nearest-rank p50/p95/max per run; target labels compare the median of
// the run p95 values with 16.7 ms and 33 ms. Presentation (backing store flush, compositor, display) is excluded.
// notes1m uses --frames-1m frames per run (default 24): one of its frames can take seconds on a software path.
// Usage: frame_budget_bench --out FILE [--frames N] [--frames-1m N] [--runs R] [--cases a,b]   exit 0 ok, 1 failure, 2 usage, 3 FILE exists
#include "mg_test_main.h"
#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QSaveFile>
#include <QStringList>
#include <QSysInfo>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <intrin.h>

#include "document.h"
#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/proposal.h"
#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/workspace/content_hash.h"
#include "pianoroll_accel.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

#if defined(MG_HAVE_QT_OPENGL)
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QOpenGLPaintDevice>
#endif

#define MG_STR2(x) #x
#define MG_STR(x) MG_STR2(x)
#ifndef MG_BUILD_CONFIG
#define MG_BUILD_CONFIG unknown
#endif

using namespace mg;
using namespace mg::roll;
using Clock = std::chrono::steady_clock;

namespace {

constexpr int kW = 1200, kH = 600;
constexpr double kTargets[2] = {16.7, 33.0};

std::string cpuName() {
    int regs[4] = {};
    char brand[49] = {};
    __cpuid(regs, int(0x80000000));
    if (unsigned(regs[0]) < 0x80000004u) return "unknown CPU";
    for (int i = 0; i < 3; ++i) {
        __cpuid(regs, int(0x80000002 + i));
        std::memcpy(brand + 16 * i, regs, 16);
    }
    std::string s = brand;
    s.erase(0, s.find_first_not_of(' '));
    s.erase(s.find_last_not_of(' ') + 1);
    return s;
}
std::uint64_t ft(const FILETIME& f) { return (std::uint64_t(f.dwHighDateTime) << 32) | f.dwLowDateTime; }
double cpuLoad() {
    FILETIME i0, k0, u0, i1, k1, u1;
    if (!GetSystemTimes(&i0, &k0, &u0)) return 0;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    if (!GetSystemTimes(&i1, &k1, &u1)) return 0;
    const double total = double(ft(k1) - ft(k0)) + double(ft(u1) - ft(u0));
    return total > 0 ? std::clamp(1.0 - double(ft(i1) - ft(i0)) / total, 0.0, 1.0) : 0.0;
}
double r4(double v) { return std::round(v * 10000.0) / 10000.0; }

// One frame of a gesture: the view to show and, for the overlay gesture, the playhead.
struct Frame {
    Viewport vp;
    PlayheadView playhead;
    bool withPlayhead = false;
};

std::vector<Frame> gesture(const std::string& g, const Viewport& base, Tick songEnd, int frames) {
    std::vector<Frame> out;
    Viewport vp = base;
    const std::int64_t endX = vp.absX(songEnd);
    if (g == "zoom") {
        // Geometric steps 1/4 -> 1/256 -> 1/4, anchored at the view centre.
        const int half = std::max(1, frames / 2);
        for (int f = 0; f < frames; ++f) {
            const int k = f < half ? f : frames - 1 - f;
            const double t = double(k) / double(std::max(1, half - 1));
            const std::int64_t den = std::int64_t(std::llround(4.0 * std::pow(64.0, std::clamp(t, 0.0, 1.0))));
            Viewport z = vp.zoomedAt(Zoom{1, den}, kW / 2);
            z.scrollX = std::clamp<std::int64_t>(z.scrollX, 0, std::max<std::int64_t>(0, z.absX(songEnd) - kW));
            out.push_back({z, {}, false});
        }
        return out;
    }
    for (int f = 0; f < frames; ++f) {
        vp.scrollX = (std::int64_t(f) * 37) % std::max<std::int64_t>(1, endX - kW);
        Frame fr{vp, {}, false};
        if (g == "overlay") {
            const Tick at = vp.tickAtX(kW / 3);
            fr.playhead.visible = true;
            fr.playhead.playing = true;
            fr.playhead.tick = at;
            const Tick bar = 1920;
            fr.playhead.loop = TickRange{(at / bar) * bar, (at / bar) * bar + 4 * bar};
            fr.withPlayhead = true;
        }
        out.push_back(fr);
    }
    return out;
}

// About 2% of the notes changed: every 50th changed (pitch +1, velocity -1), every 200th removed, one added per 200.
Composition proposalOf(const Composition& base) {
    Composition c = base;
    for (Track& t : c.tracks) {
        std::vector<Note> kept;
        kept.reserve(t.notes.size() + t.notes.size() / 200 + 1);
        std::vector<Note> added;
        for (std::size_t i = 0; i < t.notes.size(); ++i) {
            Note n = t.notes[i];
            if (i % 200 == 199) {
                Note a = n;
                a.id = c.allocateId();
                a.pitch = std::min(127, n.pitch + 3);
                added.push_back(a);
                continue;  // removed
            }
            if (i % 50 == 0) {
                n.pitch = std::min(127, n.pitch + 1);
                n.velocity = std::max(1, n.velocity - 1);
            }
            kept.push_back(n);
        }
        for (const Note& a : added) kept.push_back(a);
        t.notes = std::move(kept);
    }
    return c;
}

std::size_t overlayBatches(const DrawList& l) {
    std::size_t n = 0;
    for (const DrawBatch& b : l.batches)
        if (b.layer == DrawLayer::Overlay) ++n;
    return n;
}

struct RowResult {
    QJsonObject json;
    bool ok = true;
};

int usage() {
    std::fprintf(stderr, "usage: frame_budget_bench --out FILE [--frames N] [--frames-1m N] [--runs R] [--cases a,b]\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(frame_budget_bench, int argc, char** argv) {
    QApplication app(argc, argv);
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // progress lines appear immediately in logs
    QString out;
    int frames = 240, frames1m = 24, runs = 3;
    QStringList cases = {"song160", "notes100k", "notes1m"};
    const QStringList args = QCoreApplication::arguments().mid(1);
    for (int i = 0; i + 1 < args.size(); i += 2) {
        if (args[i] == "--out") out = args[i + 1];
        else if (args[i] == "--frames") frames = std::max(4, args[i + 1].toInt());
        else if (args[i] == "--frames-1m") frames1m = std::max(4, args[i + 1].toInt());
        else if (args[i] == "--runs") runs = std::max(1, args[i + 1].toInt());
        else if (args[i] == "--cases") cases = args[i + 1].split(QLatin1Char(','), Qt::SkipEmptyParts);
        else return usage();
    }
    if (args.size() % 2 != 0 || out.isEmpty()) return usage();
    for (const QString& c : cases)
        if (!findStressCase(c.toStdString())) return usage();
    if (QFile::exists(out)) {
        std::fprintf(stderr, "frame_budget_bench: %s exists; refusing to overwrite\n", qPrintable(out));
        return 3;
    }
    const double loadBefore = cpuLoad();
    const RenderProbe probe = gui::probeRendering();

#if defined(MG_HAVE_QT_OPENGL)
    QOffscreenSurface surface;
    surface.create();
    QOpenGLContext ctx;
    const bool gl = probe.contextCreated && ctx.create() && ctx.makeCurrent(&surface);
    std::unique_ptr<QOpenGLFramebufferObject> fbo;
    if (gl) fbo = std::make_unique<QOpenGLFramebufferObject>(kW, kH, QOpenGLFramebufferObject::CombinedDepthStencil);
#else
    const bool gl = false;
#endif
    const bool softwareGl = gl && isSoftwareRenderer(probe.renderer, probe.vendor);
    std::printf("frame_budget_bench: platform %s, %s, GL %s%s\n", qPrintable(QGuiApplication::platformName()), cpuName().c_str(),
                gl ? probe.renderer.c_str() : "not available", softwareGl ? " (software OpenGL)" : "");

    QJsonArray rows;
    bool failed = false;
    for (const QString& caseName : cases) {
        auto made = makeStressCase(caseName.toStdString());
        if (!made.ok()) return 1;
        const Composition song = made.value();
        const Composition candidate = proposalOf(song);
        gui::StudioDocument doc;
        doc.setComposition(song, QStringLiteral("frame budget"));
        gui::LayeredRollWidget view;
        view.resize(kW, kH);
        // Frames are drawn into an image or a framebuffer object, never to the screen; keep the widget off the desktop
        // so a long notes1m frame (seconds) does not leave a "Not Responding" window on the person's screen (MG-551).
        view.setAttribute(Qt::WA_DontShowOnScreen);
        view.show();
        gui::LayeredRollEditor editor(&doc, &view);
        if (!editor.setActiveTrack(doc.comp().tracks[3].id).ok()) return 1;
        Viewport base = view.viewport();
        base.width = kW;
        base.height = kH;
        base.rowHeight = 8;
        base.zoom = {1, 13};
        base.scrollX = 0;
        base.scrollY = std::int64_t(127 - 96) * base.rowHeight;
        view.setViewport(base);
        const Tick songEnd = Tick(160) * 1920;
        QImage img(kW, kH, QImage::Format_ARGB32_Premultiplied);
        for (const char* g : {"scroll", "zoom", "overlay"}) {
            const std::string gs = g;
            const bool overlay = gs == "overlay";
            if (overlay) {
                auto diff = diffProposal(doc.comp(), candidate);
                if (!diff.ok()) return 1;
                QStringList lines;
                for (const std::string& l : proposalLines(diff.value(), doc.comp())) lines << QString::fromStdString(l);
                if (!view.setProposalPreview(diff.value(), lines)) {
                    std::fprintf(stderr, "frame_budget_bench: proposal preview refused\n");
                    return 1;
                }
                std::vector<StableId> sel;
                for (const Note& n : doc.comp().tracks[3].notes) {
                    if (sel.size() == 1000) break;
                    sel.push_back(n.id);
                }
                view.adoptSelection(sel);
            }
            const int caseFrames = caseName == QLatin1String("notes1m") ? frames1m : frames;
            const std::vector<Frame> seq = gesture(gs, base, songEnd, caseFrames);
            for (const char* p : {"raster", "accelerated"}) {
                const bool accel = std::strcmp(p, "accelerated") == 0;
                QJsonObject row;
                row["case"] = caseName;
                row["gesture"] = QString::fromLatin1(g);
                row["path"] = QString::fromLatin1(p);
                row["frames"] = caseFrames;
                if (accel && !gl) {
                    row["status"] = "not_available";
                    rows.append(row);
                    std::printf("%-9s %-7s %-11s not available (no OpenGL context)\n", qPrintable(caseName), g, p);
                    continue;
                }
                auto frameWork = [&](const Frame& fr) {
                    const auto t0 = Clock::now();
                    view.setViewport(fr.vp);
                    if (fr.withPlayhead) view.setPlayhead(fr.playhead);
                    if (!accel) {
                        view.render(&img);
                    } else {
#if defined(MG_HAVE_QT_OPENGL)
                        const DrawList list = view.currentDrawList();
                        fbo->bind();
                        {
                            QOpenGLPaintDevice dev(kW, kH);
                            QPainter painter(&dev);
                            gui::paintRollFrame(painter, list);
                        }
                        ctx.functions()->glFinish();
                        fbo->release();
#endif
                    }
                    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
                };
                // Frame-0 facts (FR-006): overlay commands and the digest both paths consume.
                view.setViewport(seq.front().vp);
                if (seq.front().withPlayhead) view.setPlayhead(seq.front().playhead);
                const DrawList first = view.currentDrawList();
                const std::size_t ovl = overlayBatches(first);
                if (overlay && ovl == 0) {
                    std::fprintf(stderr, "frame_budget_bench: overlay gesture draws no overlay commands\n");
                    failed = true;
                }
                row["overlay_batches"] = qint64(ovl);
                row["digest"] = QString::fromStdString(ws::contentHash(ws::BlobKind::Diagnostic, first.digest()).substr(0, 16));
                for (const Frame& fr : seq) frameWork(fr);  // warm-up pass
                QJsonArray runArr;
                std::vector<double> p95s;
                for (int r = 0; r < runs; ++r) {
                    std::vector<double> ms;
                    ms.reserve(seq.size());
                    for (const Frame& fr : seq) ms.push_back(frameWork(fr));
                    const FrameStats s = summarize(ms);
                    QJsonObject run;
                    run["p50_ms"] = r4(s.median);
                    run["p95_ms"] = r4(s.p95);
                    run["max_ms"] = r4(s.max);
                    runArr.append(run);
                    p95s.push_back(r4(s.p95));
                }
                std::vector<double> sorted = p95s;
                std::sort(sorted.begin(), sorted.end());
                const double med = sorted[(sorted.size() - 1) / 2];
                row["status"] = "measured";
                row["runs"] = runArr;
                row["p95_median_ms"] = med;
                row["p95_spread_ms"] = r4(sorted.back() - sorted.front());
                row["meets_16_7"] = med <= kTargets[0];
                row["meets_33"] = med <= kTargets[1];
                rows.append(row);
                std::printf("%-9s %-7s %-11s p95 runs", qPrintable(caseName), g, p);
                for (double v : p95s) std::printf(" %.2f", v);
                std::printf(" ms; median p95 %.2f ms; 16.7 ms %s, 33 ms %s\n", med, med <= kTargets[0] ? "met" : "MISSED",
                            med <= kTargets[1] ? "met" : "MISSED");
            }
            if (overlay) {
                view.clearProposalPreview();
                view.adoptSelection({});
                view.setPlayhead(PlayheadView{});
            }
        }
    }
    const double loadAfter = cpuLoad();
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    GlobalMemoryStatusEx(&mem);
    QJsonObject meta;
    meta["cpu"] = QString::fromStdString(cpuName());
    meta["logical_processors"] = qint64(std::thread::hardware_concurrency());
    meta["physical_memory_bytes"] = qint64(mem.ullTotalPhys);
    meta["os"] = QSysInfo::prettyProductName() + QStringLiteral(" kernel ") + QSysInfo::kernelVersion();
    meta["compiler"] = QStringLiteral("MSVC %1").arg(_MSC_FULL_VER);
    meta["qt"] = QString::fromLatin1(qVersion());
    meta["build_config"] = QStringLiteral(MG_STR(MG_BUILD_CONFIG));
    meta["platform"] = QGuiApplication::platformName();
    meta["window_on_screen"] = false;  // MG-551: the measured widget is never mapped on the desktop
    meta["timestamp_utc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    meta["load_before"] = r4(loadBefore);
    meta["load_after"] = r4(loadAfter);
    meta["loaded_host"] = loadBefore > 0.5 || loadAfter > 0.5;
    meta["gl_renderer"] = gl ? QString::fromStdString(probe.renderer) : QString();
    meta["gl_vendor"] = gl ? QString::fromStdString(probe.vendor) : QString();
    meta["gl_version"] = gl ? QStringLiteral("%1.%2").arg(probe.glMajor).arg(probe.glMinor) : QString();
    meta["software_gl"] = softwareGl;
    meta["remote_session"] = probe.remoteSession;
    meta["frames"] = frames;
    meta["runs"] = runs;
    QJsonObject report;
    report["schema"] = "mg.frame.budget.v1";
    report["metadata"] = meta;
    report["targets_ms"] = QJsonArray{16.7, 33.0};
    report["rows"] = rows;
    QSaveFile f(out);
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(report).toJson(QJsonDocument::Indented)) < 0 || !f.commit()) return 1;
    std::printf("frame_budget_bench: report written (%d rows, load before %.2f after %.2f)%s\n", int(rows.size()), loadBefore,
                loadAfter, failed ? " WITH FAILURES" : "");
    return failed ? 1 : 0;
}
