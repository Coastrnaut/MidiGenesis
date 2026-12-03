// MG-545 interaction latency (evidence tool; CTest runs a smoke pass). Each MG-543 stress case is attached to a
// temporary durable workspace and shown in the real layered roll (StudioDocument + LayeredRollEditor +
// LayeredRollWidget, 1200x600, zoom 1/13, active track 3). Real QMouseEvents are delivered with
// QCoreApplication::sendEvent (synchronous dispatch through notify(), the handler path user input takes) and every timed
// interval ends after the roll has drawn the resulting frame through its own paintEvent (QWidget::render into an image,
// synchronous on every platform; a paint-event counter proves each sample produced a frame):
//   click_select  press + release on a note centre -> selection drawn           effect: selection == {that note}
//   drag_preview  one pointer move during a drag -> preview drawn                effect: the gesture is dragging
//   commit        release ending the drag -> edit applied through the editor, drawn   effect: the note moved in the song
//   durable_flush StudioDocument::flushAutosave after the commit (store returns)   effect: exactly one new version exists
//                 (when the editor already stored the version during commit, this is the residual flush cost)
//   hit_test_core roll::hitTest on note centres (core only, no event, no paint)  effect: a note is hit
//   store_ui_block (MG-547, schema v2) the event loop runs until the version is stored; sample = the longest single
//                 event-processing stretch on the UI thread (debounce timer, and before the fix the store itself)
//                 effect: the head is exactly one version newer
// The document is configured like the studio window: autosave pause --debounce (default 500 ms) and, unless
// --sync-store 1, stores on the workspace writer thread.
// After each drag the edit is undone (untimed; effect: the note is back). OS input queueing and display presentation
// are excluded. The 100 ms target applies to click_select, drag_preview, commit and store_ui_block.
// notes1m uses --drags-1m drags per run (default 3): each 1M-note commit and undo stores a full version (seconds).
// Usage: interaction_latency_bench --out FILE [--runs R] [--clicks N] [--drags D] [--drags-1m D] [--moves M] [--cases a,b]
//        exit 0 ok, 1 an effect check or run failed, 2 usage, 3 FILE exists
#include "mg_test_main.h"
#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QImage>
#include <QMouseEvent>
#include <QSaveFile>
#include <QStringList>
#include <QSysInfo>
#include <QTemporaryDir>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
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
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/stress.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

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
double msSince(Clock::time_point t0) { return std::chrono::duration<double, std::milli>(Clock::now() - t0).count(); }
qint64 sequenceOf(const QString& token) { return token.section(QLatin1Char('-'), 1, 1).toLongLong(); }

void mouse(QWidget* w, QEvent::Type type, QPointF p, Qt::MouseButtons buttons) {
    QMouseEvent e(type, p, w->mapToGlobal(p), type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(w, &e);
}

const Note* findNote(const Composition& c, StableId id) {
    for (const Track& t : c.tracks)
        for (const Note& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

// Counts paint events delivered to the roll: every timed sample must have produced a frame.
class PaintCounter : public QObject {
public:
    int paints = 0;
    bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() == QEvent::Paint) ++paints;
        return QObject::eventFilter(o, e);
    }
};

struct Point {
    StableId id;
    QPointF centre;
};

int usage() {
    std::fprintf(stderr, "usage: interaction_latency_bench --out FILE [--runs R] [--clicks N] [--drags D] [--drags-1m D] [--moves M] [--cases a,b]"
                         " [--debounce MS] [--sync-store 0|1]\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(interaction_latency_bench, int argc, char** argv) {
    QApplication app(argc, argv);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    QString out;
    int runs = 3, clicks = 200, drags = 20, drags1m = 3, moves = 25;
    int debounce = 500;    // MG-547: the studio window's autosave pause (MainWindow::Options::autosaveDebounceMs)
    bool syncStore = false;  // MG-547: 1 = stores stay on the UI thread (the behaviour before the fix)
    QStringList cases = {"song160", "notes100k", "notes1m"};
    const QStringList args = QCoreApplication::arguments().mid(1);
    for (int i = 0; i + 1 < args.size(); i += 2) {
        const int v = args[i + 1].toInt();
        if (args[i] == "--out") out = args[i + 1];
        else if (args[i] == "--runs") runs = std::max(1, v);
        else if (args[i] == "--clicks") clicks = std::max(1, v);
        else if (args[i] == "--drags") drags = std::max(1, v);
        else if (args[i] == "--drags-1m") drags1m = std::max(1, v);
        else if (args[i] == "--moves") moves = std::max(1, v);
        else if (args[i] == "--cases") cases = args[i + 1].split(QLatin1Char(','), Qt::SkipEmptyParts);
        else if (args[i] == "--debounce") debounce = std::clamp(v, 0, 2000);
        else if (args[i] == "--sync-store") syncStore = v != 0;
        else return usage();
    }
    if (args.size() % 2 != 0 || out.isEmpty()) return usage();
    for (const QString& c : cases)
        if (!findStressCase(c.toStdString())) return usage();
    if (QFile::exists(out)) {
        std::fprintf(stderr, "interaction_latency_bench: %s exists; refusing to overwrite\n", qPrintable(out));
        return 3;
    }
    const double loadBefore = cpuLoad();
    std::printf("interaction_latency_bench: platform %s, %s\n", qPrintable(QGuiApplication::platformName()), cpuName().c_str());
    QJsonArray rows;
    bool failed = false;
    std::map<std::string, int> failures;
    bool offThreadAll = true;
    auto fail = [&](const char* what, const QString& c) {
        const int n = ++failures[c.toStdString() + ": " + what];
        if (n <= 3) std::fprintf(stderr, "interaction_latency_bench: %s: effect check failed: %s\n", qPrintable(c), what);
        failed = true;
    };
    for (const QString& caseName : cases) {
        auto made = makeStressCase(caseName.toStdString());
        if (!made.ok()) return 1;
        QTemporaryDir dir;
        if (!dir.isValid()) return 1;
        gui::StudioDocument doc;
        if (!doc.attachWorkspace(dir.path(), QStringLiteral("MG-545 latency")).ok()) return 1;
        doc.setComposition(made.value(), QStringLiteral("seed"));
        QString err;
        if (!doc.flushAutosave(&err)) return 1;
        // MG-547: configured like the studio window (MainWindow: setAutosaveOptions({debounce, max(debounce, 2000)})).
        doc.setOffThreadStoreAllowed(!syncStore);
        if (!doc.setAutosaveOptions({debounce, std::max(debounce, 2000)}).ok()) return 1;
        offThreadAll = offThreadAll && doc.storesOffUiThread();
        gui::LayeredRollWidget view;
        view.resize(kW, kH);
        view.show();
        gui::LayeredRollEditor editor(&doc, &view);
        PaintCounter painted;
        view.installEventFilter(&painted);
        QImage frame(kW, kH, QImage::Format_ARGB32_Premultiplied);
        // Draws the frame that shows the effect: the roll's own paint path (paintEvent) into an image, synchronously.
        auto drawFrame = [&] {
            const int before = painted.paints;
            view.render(&frame);
            return painted.paints > before;
        };
        const StableId active = doc.comp().tracks[3].id;
        if (!editor.setActiveTrack(active).ok()) return 1;
        Viewport vp = view.viewport();
        vp.width = kW;
        vp.height = kH;
        vp.rowHeight = 8;
        vp.zoom = {1, 13};
        vp.scrollX = 0;
        vp.scrollY = std::int64_t(127 - 96) * vp.rowHeight;
        view.setViewport(vp);
        // Note centres of the active track that are wide enough to press the body (not a resize handle) and where the
        // press is unambiguous: exactly one candidate, its body, that note (an overlap would open the MG-415 pick list).
        std::vector<Point> points;
        for (const DrawnNote& d : drawnNotes(view.currentDrawList(), *view.scene())) {
            if (d.layer != DrawLayer::Active || d.w < 16 || d.h < 4 || d.x < 0 || d.x + d.w > kW - 160 || d.y < 0 || d.y + d.h > kH) continue;
            const QPointF c(d.x + d.w / 2, d.y + d.h / 2);
            const HitResult h = hitTest(*view.scene(), view.layerOrder(), view.viewport(), std::int64_t(c.x()), std::int64_t(c.y()),
                                        HitPolicy::ActiveTrackOnly);
            if (h.candidates.size() == 1 && h.top.noteId == d.noteId && h.top.part == HitPart::Body) points.push_back({d.noteId, c});
        }
        if (points.size() < 4) {
            std::fprintf(stderr, "interaction_latency_bench: %s: too few pressable notes in view (%zu)\n", qPrintable(caseName), points.size());
            return 1;
        }
        std::map<std::string, std::vector<std::vector<double>>> samples;  // interaction -> runs -> ms
        std::map<std::string, std::size_t> verified;
        for (int r = 0; r < runs; ++r) {
            // Core hit test (no event, no paint).
            std::vector<double> hit;
            for (int k = 0; k < 10000; ++k) {
                const Point& p = points[std::size_t(k) % points.size()];
                const auto t0 = Clock::now();
                const HitResult h = hitTest(*view.scene(), view.layerOrder(), view.viewport(), std::int64_t(p.centre.x()),
                                            std::int64_t(p.centre.y()), HitPolicy::ActiveTrackOnly);
                hit.push_back(msSince(t0));
                if (h.hit()) ++verified["hit_test_core"];
                else fail("hit test found no note at a note centre", caseName);
            }
            samples["hit_test_core"].push_back(std::move(hit));
            // Click select.
            std::vector<double> click;
            for (int k = 0; k < clicks; ++k) {
                const Point& p = points[std::size_t(k * 3) % points.size()];
                const auto t0 = Clock::now();
                mouse(&view, QEvent::MouseButtonPress, p.centre, Qt::LeftButton);
                mouse(&view, QEvent::MouseButtonRelease, p.centre, Qt::NoButton);
                const bool drew = drawFrame();
                click.push_back(msSince(t0));
                const auto& sel = view.gesture().selectedIds();
                if (drew && sel.size() == 1 && *sel.begin() == p.id) ++verified["click_select"];
                else fail("click did not select exactly the clicked note", caseName);
            }
            samples["click_select"].push_back(std::move(click));
            // Drags: preview moves, commit, durable flush, then undo (untimed).
            std::vector<double> preview, commit, flush, blocks;
            const int caseDrags = caseName == QLatin1String("notes1m") ? drags1m : drags;
            for (int k = 0; k < caseDrags; ++k) {
                const Point& p = points[std::size_t(k * 7 + 1) % points.size()];
                const Note* before = findNote(doc.comp(), p.id);
                if (!before) {
                    fail("drag note not found", caseName);
                    continue;
                }
                const Tick startBefore = before->start;
                const qint64 seqBefore = sequenceOf(doc.revisionToken());
                QPointF at = p.centre;
                mouse(&view, QEvent::MouseButtonPress, at, Qt::LeftButton);
                at.rx() += 8;
                mouse(&view, QEvent::MouseMove, at, Qt::LeftButton);  // leaves the press tolerance (untimed)
                for (int m = 0; m < moves; ++m) {
                    at.rx() += 4;
                    const auto t0 = Clock::now();
                    mouse(&view, QEvent::MouseMove, at, Qt::LeftButton);
                    const bool drew = drawFrame();
                    preview.push_back(msSince(t0));
                    if (drew && view.gesture().dragging()) ++verified["drag_preview"];
                    else fail("move during a drag shows no drag preview", caseName);
                }
                const auto c0 = Clock::now();
                mouse(&view, QEvent::MouseButtonRelease, at, Qt::NoButton);
                const bool drew = drawFrame();
                commit.push_back(msSince(c0));
                const Note* moved = findNote(doc.comp(), p.id);
                const bool changed = moved && moved->start != startBefore;
                if (drew && changed) ++verified["commit"];
                else fail("release did not move the note in the song", caseName);
                // MG-547 store_ui_block: the UI thread keeps processing events (as the studio's event loop does) until
                // the version is stored; the sample is the longest single event-processing stretch, i.e. the longest
                // time input would have waited. The debounce timer and, before the fix, the store itself run here.
                {
                    double longest = 0.0;
                    const auto w0 = Clock::now();
                    bool timedOut = false;
                    while (doc.hasPendingEdits()) {
                        const auto e0 = Clock::now();
                        QCoreApplication::processEvents(QEventLoop::AllEvents);
                        longest = std::max(longest, msSince(e0));
                        if (msSince(w0) > 120000.0) {
                            timedOut = true;
                            break;
                        }
                        std::this_thread::sleep_for(std::chrono::microseconds(500));
                    }
                    blocks.push_back(longest);
                    if (!timedOut && sequenceOf(doc.committedRevisionToken()) == seqBefore + 1) ++verified["store_ui_block"];
                    else fail("the version was not stored while the event loop ran", caseName);
                }
                const auto f0 = Clock::now();
                const bool flushed = doc.flushAutosave(&err);
                flush.push_back(msSince(f0));
                if (flushed && sequenceOf(doc.revisionToken()) == seqBefore + 1) ++verified["durable_flush"];
                else fail("the edit was not stored as exactly one new version", caseName);
                if (!changed) continue;  // nothing to undo (never undo an earlier version)
                doc.undo();
                doc.flushAutosave(&err);
                const Note* back = findNote(doc.comp(), p.id);
                if (!back || back->start != startBefore) fail("undo did not restore the note", caseName);
            }
            samples["drag_preview"].push_back(std::move(preview));
            samples["commit"].push_back(std::move(commit));
            samples["durable_flush"].push_back(std::move(flush));
            samples["store_ui_block"].push_back(std::move(blocks));
        }
        for (const char* name : {"hit_test_core", "click_select", "drag_preview", "commit", "durable_flush", "store_ui_block"}) {
            const auto& per = samples[name];
            QJsonObject row;
            row["case"] = caseName;
            row["interaction"] = QString::fromLatin1(name);
            row["samples"] = qint64(per.empty() ? 0 : per.front().size());
            QJsonArray runArr;
            std::vector<double> p95s;
            for (const auto& ms : per) {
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
            const double med = sorted.empty() ? 0.0 : sorted[(sorted.size() - 1) / 2];
            const bool applies = std::strcmp(name, "click_select") == 0 || std::strcmp(name, "drag_preview") == 0 ||
                                 std::strcmp(name, "commit") == 0 || std::strcmp(name, "store_ui_block") == 0;
            row["runs"] = runArr;
            row["p95_median_ms"] = med;
            row["p95_spread_ms"] = sorted.empty() ? 0.0 : r4(sorted.back() - sorted.front());
            row["target_applies"] = applies;
            if (applies) row["meets_100"] = med <= 100.0;
            row["effects_verified"] = qint64(verified[name]);
            rows.append(row);
            std::printf("%-9s %-13s p95 runs", qPrintable(caseName), name);
            for (double v : p95s) std::printf(" %.3f", v);
            std::printf(" ms; median p95 %.3f ms%s; effects verified %zu\n", med,
                        applies ? (med <= 100.0 ? "; 100 ms met" : "; 100 ms MISSED") : " (target not applicable)", verified[name]);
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
    meta["timestamp_utc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    meta["load_before"] = r4(loadBefore);
    meta["load_after"] = r4(loadAfter);
    meta["loaded_host"] = loadBefore > 0.5 || loadAfter > 0.5;
    meta["runs"] = runs;
    meta["autosave_debounce_ms"] = debounce;
    meta["store_off_ui_thread"] = offThreadAll;  // true only when every case stored on the writer thread
    QJsonObject report;
    report["schema"] = "mg.interaction.latency.v2";
    report["metadata"] = meta;
    report["target_ms"] = 100.0;
    report["rows"] = rows;
    QSaveFile f(out);
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(report).toJson(QJsonDocument::Indented)) < 0 || !f.commit()) return 1;
    std::printf("interaction_latency_bench: report written (%d rows, load before %.2f after %.2f)%s\n", int(rows.size()), loadBefore,
                loadAfter, failed ? " WITH FAILED EFFECT CHECKS" : "");
    return failed ? 1 : 0;
}
