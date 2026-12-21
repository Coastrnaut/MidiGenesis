// MG-3803 input to shown frame (evidence tool; CTest runs a short pass that judges structure and arithmetic, never speed).
// A real roll window (LayeredRollWidget, 1200x600) shows a stress song. A mouse event is posted to the window's queue and
// the clock runs until the frame that shows its effect has been handed over. The number is measured from end to end; it is
// never built from its parts. For each input:
//   input_to_frame  event posted -> frame shown
//   paint           the roll's own paintEvent inside that time, reported beside it
// "Shown" on the windows platform: after the flush of the window, the desktop compositor has finished its next pass
// (DwmFlush). On other platforms (offscreen in CTest) it is the flush to the window system. The report says which.
// The mouse, the USB path, the system's input queue and the panel are not included; that needs a camera or a light sensor.
// Conditions:
//   idle           nothing else runs
//   during_render  the song's preview audio is rendering on its worker thread for the whole of every counted sample
//   after_zoom     a Ctrl+wheel zoom was shown just before, so the press is the first input on the new zoom
// Inputs: press (a note is pressed; its selection is drawn) and drag (one move of a drag; its preview is drawn). Each drag
// is dropped with Escape, so the song never changes. Every sample is counted; the spread of the drag delay is in the row.
// Audio start (play to the first rendered chunk) is a number of its own. No audio device is opened: MG-3804 measures one.
// Usage: input_frame_bench --out FILE [--case NAME] [--gestures N] [--moves M] [--handler-delay MS]
//   --handler-delay: sleeps that long before the roll handles each timed input (shows that time outside painting counts)
//   exit 0 ok, 1 a check of the measurement failed, 2 usage, 3 FILE exists. A missed target is printed, never an error.
#include "mg_test_main.h"
#include <QApplication>
#include <QFile>
#include <QKeyEvent>
#include <QLibrary>
#include <QMouseEvent>
#include <QSaveFile>
#include <QStringList>
#include <QTemporaryDir>
#include <QWheelEvent>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "document.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/export/streaming.h"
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
constexpr double kTargetMs = 100.0;  // p95, the interaction target of MG-545
constexpr double kGiveUpMs = 30000.0;

// DwmFlush. Its calling convention needs a name only on Windows; elsewhere the pointer stays null.
#ifdef _WIN32
using CompositorWait = long(__stdcall*)();
#else
using CompositorWait = long (*)();
#endif

double msBetween(Clock::time_point a, Clock::time_point b) { return std::chrono::duration<double, std::milli>(b - a).count(); }
double r4(double v) { return std::round(v * 10000.0) / 10000.0; }

// Sees every event at delivery: times the roll's paint and notices when the window's update (paint and flush) is over.
class FrameApp : public QApplication {
public:
    using QApplication::QApplication;
    QObject* view = nullptr;
    int handlerDelayMs = 0;
    bool waiting = false;  // an input is on its way to its frame
    bool handled = false, painted = false, flushed = false;
    double paintMs = 0;
    Clock::time_point flushedAt;

    bool notify(QObject* o, QEvent* e) override {
        const QEvent::Type type = e->type();
        if (waiting && o == view && (type == QEvent::MouseButtonPress || type == QEvent::MouseMove)) {
            if (handlerDelayMs > 0) std::this_thread::sleep_for(std::chrono::milliseconds(handlerDelayMs));
            const bool r = QApplication::notify(o, e);
            handled = true;
            return r;
        }
        if (waiting && handled && o == view && type == QEvent::Paint) {
            const auto t0 = Clock::now();
            const bool r = QApplication::notify(o, e);
            paintMs += msBetween(t0, Clock::now());
            painted = true;
            return r;
        }
        const bool r = QApplication::notify(o, e);
        // The widgets paint and flush inside the delivery of the window's update request.
        if (waiting && painted && !flushed && type == QEvent::UpdateRequest) {
            flushedAt = Clock::now();
            flushed = true;
        }
        return r;
    }
};

struct Sample {
    double frameMs = 0, paintMs = 0;
};

struct Row {
    std::string condition, input;
    std::vector<Sample> samples;
    int dropped = 0;  // the render ended inside the sample, so it was not "during a render"
};

double nearestRank(std::vector<double> v, double q) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[std::max<std::size_t>(static_cast<std::size_t>(std::ceil(q * double(v.size()))), 1) - 1];
}

Json statsOf(const std::vector<double>& ms) {
    Json j = Json::object();
    j["p50_ms"] = r4(nearestRank(ms, 0.50));
    j["p95_ms"] = r4(nearestRank(ms, 0.95));
    j["max_ms"] = r4(nearestRank(ms, 1.0));
    return j;
}

Json spreadOf(const std::vector<double>& ms) {
    double mean = 0, sq = 0;
    for (double v : ms) mean += v / double(ms.size());
    for (double v : ms) sq += (v - mean) * (v - mean) / double(ms.size());
    Json j = Json::object();
    j["min_ms"] = r4(nearestRank(ms, 0));
    j["max_ms"] = r4(nearestRank(ms, 1.0));
    j["p95_minus_p50_ms"] = r4(nearestRank(ms, 0.95) - nearestRank(ms, 0.50));
    j["standard_deviation_ms"] = r4(std::sqrt(sq));
    return j;
}

Json rowJson(const Row& row) {
    std::vector<double> frame, paint, outside;
    for (const Sample& s : row.samples) {
        frame.push_back(s.frameMs);
        paint.push_back(s.paintMs);
        outside.push_back(s.frameMs - s.paintMs);
    }
    Json j = Json::object();
    j["condition"] = row.condition;
    j["input"] = row.input;
    j["samples"] = Json(static_cast<std::int64_t>(row.samples.size()));
    j["samples_dropped"] = Json(static_cast<std::int64_t>(row.dropped));
    j["input_to_frame"] = statsOf(frame);
    j["paint"] = statsOf(paint);
    j["least_time_outside_paint_ms"] = r4(nearestRank(outside, 0));
    if (row.input == "drag") j["drag_delay_spread"] = spreadOf(frame);
    j["target_p95_ms"] = kTargetMs;
    j["within_target"] = nearestRank(frame, 0.95) <= kTargetMs;
    return j;
}

int usage() {
    std::fprintf(stderr, "usage: input_frame_bench --out FILE [--case NAME] [--gestures N] [--moves M] [--handler-delay MS]\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(input_frame_bench, int argc, char** argv) {
    FrameApp app(argc, argv);
    QString out, caseName = QStringLiteral("song160");
    int gestures = 20, moves = 10;
    const QStringList args = QCoreApplication::arguments().mid(1);
    for (int i = 0; i + 1 < args.size(); i += 2) {
        const int v = args[i + 1].toInt();
        if (args[i] == "--out") out = args[i + 1];
        else if (args[i] == "--case") caseName = args[i + 1];
        else if (args[i] == "--gestures") gestures = std::clamp(v, 1, 1000);
        else if (args[i] == "--moves") moves = std::clamp(v, 1, 100);
        else if (args[i] == "--handler-delay") app.handlerDelayMs = std::clamp(v, 0, 1000);
        else return usage();
    }
    if (args.size() % 2 != 0 || out.isEmpty() || !findStressCase(caseName.toStdString())) return usage();
    if (QFile::exists(out)) {
        std::fprintf(stderr, "input_frame_bench: %s exists; refusing to overwrite\n", qPrintable(out));
        return 3;
    }
    auto failed = [](const std::string& what) {
        std::fprintf(stderr, "input_frame_bench: FAILED: %s\n", what.c_str());
        return 1;
    };
    const auto load = [] { return r4(mg::platform::hostCpuLoad(std::chrono::seconds(1)).value_or(-1.0)); };
    const double loadBefore = load();

    // The compositor's own wait, looked up at run time so that no platform library is linked.
    const std::string platform = QGuiApplication::platformName().toStdString();
    CompositorWait waitForCompositor = nullptr;
    if (platform == "windows") waitForCompositor = reinterpret_cast<CompositorWait>(QLibrary::resolve(QStringLiteral("dwmapi"), "DwmFlush"));

    auto song = makeStressCase(caseName.toStdString());
    if (!song.ok()) return failed("the song was not made");
    gui::StudioDocument doc;
    doc.setComposition(song.value(), QStringLiteral("seed"));
    gui::LayeredRollWidget view;
    view.resize(kW, kH);
    gui::LayeredRollEditor editor(&doc, &view);
    if (!editor.setActiveTrack(doc.comp().tracks[std::min<std::size_t>(3, doc.comp().tracks.size() - 1)].id).ok()) return failed("no active track");
    view.show();
    view.activateWindow();
    view.setFocus();
    app.view = &view;
    Viewport vp = view.viewport();
    vp.rowHeight = 8;
    vp.zoom = {1, 13};
    vp.scrollX = 0;
    vp.scrollY = std::int64_t(127 - 96) * vp.rowHeight;
    view.setViewport(vp);
    for (int i = 0; i < 20; ++i) QCoreApplication::processEvents();

    const auto mouse = [&](QEvent::Type type, QPointF p, Qt::MouseButtons buttons) {
        return new QMouseEvent(type, p, view.mapToGlobal(p), type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, buttons, Qt::NoModifier);
    };
    // Posts one input and waits for its frame. False: no frame came.
    const auto timed = [&](QEvent* input, Sample& s) {
        app.handled = app.painted = app.flushed = false;
        app.paintMs = 0;
        app.waiting = true;
        const auto t0 = Clock::now();
        QCoreApplication::postEvent(&view, input);
        while (!app.flushed && msBetween(t0, Clock::now()) < kGiveUpMs) QCoreApplication::processEvents(QEventLoop::AllEvents);
        app.waiting = false;
        if (!app.flushed) return false;
        auto shown = app.flushedAt;
        if (waitForCompositor && waitForCompositor() == 0) shown = Clock::now();
        s = {msBetween(t0, shown), app.paintMs};
        return true;
    };
    const auto settle = [&] {
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(QEventLoop::AllEvents);
    };
    // Centres of notes of the active track that can only be meant as a press on that note.
    const auto pressable = [&] {
        std::vector<QPointF> points;
        for (const DrawnNote& d : drawnNotes(view.currentDrawList(), *view.scene())) {
            if (d.layer != DrawLayer::Active || d.w < 14 || d.h < 4 || d.x < 0 || d.x + d.w > kW - 100 || d.y < 0 || d.y + d.h > kH) continue;
            const QPointF c(d.x + d.w / 2, d.y + d.h / 2);
            const HitResult h = hitTest(*view.scene(), view.layerOrder(), view.viewport(), std::int64_t(c.x()), std::int64_t(c.y()),
                                        HitPolicy::ActiveTrackOnly);
            if (h.candidates.size() == 1 && h.top.noteId == d.noteId && h.top.part == HitPart::Body) points.push_back(c);
        }
        return points;
    };

    // The preview audio of the same song, rendered on its worker thread; far enough ahead that it never waits for a reader.
    exporter::StreamOptions so;
    so.chunkSeconds = 0.5;
    so.chunksAhead = 1 << 20;
    auto stream = exporter::makeSongStream(doc.comp(), audio::RenderOptions{}, so);
    if (!stream.ok()) return failed("no preview render: " + stream.error().code);
    exporter::ChunkStream& render = *stream.value();
    std::vector<double> audioStart;
    for (int i = 0; i < 5; ++i) {
        render.start(0);
        if (!render.waitFor([](const exporter::StreamStats& s) { return s.firstChunkMs >= 0; }, 30000)) return failed("the render did not start");
        audioStart.push_back(render.stats().firstChunkMs);
    }
    render.cancel();
    const auto rendering = [&] {
        const auto s = render.stats();
        return render.running() && !s.finished && s.error.empty();
    };

    std::vector<Row> rows;
    for (const char* condition : {"idle", "during_render", "after_zoom"}) {
        const bool withRender = std::string(condition) == "during_render", withZoom = std::string(condition) == "after_zoom";
        Row press{condition, "press", {}, 0}, drag{condition, "drag", {}, 0};
        for (int g = 0; g < gestures; ++g) {
            if (withZoom) {  // in, out, in, out: the zoom's own frame is shown before the timed press
                const QPointF at(kW / 2, kH / 2);
                const auto before = view.viewport().zoom;
                QWheelEvent wheel(at, view.mapToGlobal(at), {}, QPoint(0, g % 2 ? -120 : 120), Qt::NoButton, Qt::ControlModifier, Qt::NoScrollPhase, false);
                QCoreApplication::sendEvent(&view, &wheel);
                if (view.viewport().zoom == before) return failed("the zoom did not change");
                settle();
            }
            const std::vector<QPointF> points = pressable();
            if (points.empty()) return failed("no note to press");
            QPointF at = points[std::size_t(g * 7) % points.size()];
            if (withRender && !rendering()) render.start(0);
            // One timed input under the condition; a render that ended inside a sample is started again and the sample is dropped.
            const auto take = [&](Row& row, QEvent* input) {
                Sample s;
                if (!timed(input, s)) return false;
                if (withRender && !rendering()) {
                    ++row.dropped;
                    render.start(0);
                } else {
                    row.samples.push_back(s);
                }
                return true;
            };
            if (!take(press, mouse(QEvent::MouseButtonPress, at, Qt::LeftButton))) return failed("a press showed no frame");
            if (view.gesture().selectedIds().empty()) return failed("a press selected no note");
            const double dir = at.x() < kW / 2 ? 4 : -4;
            at.rx() += 2 * dir;
            Sample leaving;  // leaves the press tolerance; not one of the drag samples
            if (!timed(mouse(QEvent::MouseMove, at, Qt::LeftButton), leaving)) return failed("a move showed no frame");
            for (int m = 0; m < moves; ++m) {
                at.rx() += dir;
                if (!take(drag, mouse(QEvent::MouseMove, at, Qt::LeftButton))) return failed("a drag move showed no frame");
                if (!view.gesture().dragging()) return failed("a move did not drag");
            }
            QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
            QCoreApplication::sendEvent(&view, &escape);
            QCoreApplication::postEvent(&view, mouse(QEvent::MouseButtonRelease, at, Qt::NoButton));
            settle();
        }
        render.cancel();
        if (press.samples.empty() || drag.samples.empty()) return failed(std::string("no sample counted: ") + condition);
        rows.push_back(std::move(press));
        rows.push_back(std::move(drag));
    }
    if (doc.comp().tracks != song.value().tracks) return failed("the song changed");

    Json report = Json::object();
    report["schema"] = "mg.bench.input_frame/1";
    report["song"] = caseName.toStdString();
    Json how = Json::object();
    how["starts"] = "the input event is posted to the roll window's event queue";
    how["ends"] = waitForCompositor ? "the desktop compositor finished its next pass after the window's flush"
                                    : "the window's frame was flushed to the window system";
    how["platform"] = platform;
    how["screen"] = waitForCompositor != nullptr;
    how["not_included"] = "the mouse, the system's input queue and the panel";
    report["measured"] = std::move(how);
    report["handler_delay_ms"] = Json(static_cast<std::int64_t>(app.handlerDelayMs));
    Json rowsJson = Json::array();
    for (const Row& r : rows) {
        Json j = rowJson(r);
        const Json &f = j["input_to_frame"], &p = j["paint"];
        std::printf("%-13s %-5s input to frame p50 %.2f p95 %.2f max %.2f ms; paint p95 %.2f ms; %d samples, %d dropped; target p95 %.0f ms %s\n",
                    r.condition.c_str(), r.input.c_str(), f["p50_ms"].asDouble(), f["p95_ms"].asDouble(), f["max_ms"].asDouble(),
                    p["p95_ms"].asDouble(), int(r.samples.size()), r.dropped, kTargetMs, j["within_target"].asBool() ? "met" : "MISSED");
        rowsJson.push(std::move(j));
    }
    report["rows"] = std::move(rowsJson);
    Json audioJson = statsOf(audioStart);
    audioJson["what"] = "play to the first rendered chunk of preview audio (0.5 s chunks)";
    audioJson["samples"] = Json(static_cast<std::int64_t>(audioStart.size()));
    audioJson["device_latency"] = "not measured: no audio device is opened here";
    report["audio_start"] = std::move(audioJson);
    report["rule"] = "input to frame, paint and audio start are separate numbers; input to frame is measured from end to end";
    report["target_note"] = "within_target is a reading; a missed target is reported, never repaired by repeating the run";
    Json host = Json::object();
    host["cpu"] = mg::platform::cpuBrand().value_or("unknown CPU");
    host["logical_processors"] = Json(static_cast<std::int64_t>(std::thread::hardware_concurrency()));
    host["build_config"] = MG_STR(MG_BUILD_CONFIG);
    host["qt"] = qVersion();
    host["load_before"] = loadBefore;  // busy share of all processors over one second; -1 unknown
    host["load_after"] = load();
    report["host"] = std::move(host);
    const std::string text = report.dump(2) + "\n";
    QSaveFile f(out);
    if (!f.open(QIODevice::WriteOnly) || f.write(text.data(), qint64(text.size())) != qint64(text.size()) || !f.commit()) return failed("the report was not written");
    std::printf("input_frame_bench: report written\n");
    return 0;
}
