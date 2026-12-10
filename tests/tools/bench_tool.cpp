// Measured benchmarks (MG-075, reused by MG-124). Prints JSON; never invents numbers.
//   bench_tool compose <runs>            CPU time to compose the 160-bar reference song (algorithmic engine)
//   bench_tool worker <mock_worker> <n>  round-trip latency of the worker protocol against the MOCK worker
//   bench_tool pipeline <runs> <dir>     per-stage time of compose, analysis, WAV render, bundle export, MIDI re-read
//                                        plus process working set (MG-124)
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <cstdio>
#include <vector>

#include <QDir>

#include "midigenesis/core/platform.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/qt/playback.h"
#include "midigenesis/qt/worker.h"

static QJsonObject stats(std::vector<double> v, const char* unit) {
    std::sort(v.begin(), v.end());
    auto pct = [&](double p) { return v[static_cast<std::size_t>(std::min<double>(double(v.size() - 1), p * double(v.size() - 1) + 0.5))]; };
    return {{"n", static_cast<int>(v.size())}, {"unit", unit}, {"min", v.front()}, {"p50", pct(0.5)}, {"p95", pct(0.95)}, {"max", v.back()}};
}

// Process memory through the platform seam (chore C47a; Windows: GetProcessMemoryInfo, PrivateUsage = PagefileUsage).
static QJsonObject memory() {
    const mg::platform::ProcessMemory m = mg::platform::processMemory();
    return {{"workingSetMiB", double(m.workingSet) / 1048576.0}, {"peakWorkingSetMiB", double(m.peakWorkingSet) / 1048576.0},
            {"privateMiB", double(m.privateBytes) / 1048576.0}};
}

MG_TEST_MAIN_ARGS(bench_tool, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QStringList a = app.arguments();
    QJsonObject out;
#ifdef NDEBUG
    out["build"] = "Release";
#else
    out["build"] = "Debug";
#endif
    if (a.size() >= 3 && a[1] == "compose") {
        int runs = a[2].toInt();
        std::vector<double> ms;
        std::size_t notes = 0;
        for (int i = 0; i < runs; ++i) {
            mg::gen::ComposeRequest req;
            req.preset = "progressive_trance"; req.tempo = 128; req.key = mg::KeySignature{2, "minor"}; req.seed = 2026 + static_cast<std::uint64_t>(i);
            QElapsedTimer t; t.start();
            auto c = mg::gen::composeSong(req);
            ms.push_back(double(t.nsecsElapsed()) / 1e6);
            if (!c) { std::fprintf(stderr, "compose failed\n"); return 1; }
            notes = 0; for (auto& tr : c.value().tracks) notes += tr.notes.size();
        }
        out["benchmark"] = "compose_reference_160_bars";
        out["engine"] = "algorithmic (CPU, single thread)";
        out["notes_last_run"] = static_cast<qint64>(notes);
        out["timing"] = stats(ms, "ms");
    } else if (a.size() >= 4 && a[1] == "pipeline") {
        int runs = a[2].toInt();
        QDir().mkpath(a[3]);
        out["memoryAtStart"] = memory();
        std::vector<double> tc, ta, tw, te, tr;
        std::size_t notes = 0;
        for (int i = 0; i < runs; ++i) {
            mg::gen::ComposeRequest req;
            req.preset = "progressive_trance"; req.tempo = 128; req.key = mg::KeySignature{2, "minor"}; req.seed = 2026 + static_cast<std::uint64_t>(i);
            QElapsedTimer t; t.start();
            auto c = mg::gen::composeSong(req);
            tc.push_back(double(t.nsecsElapsed()) / 1e6);
            if (!c) { std::fprintf(stderr, "compose failed\n"); return 1; }
            notes = 0; for (auto& trk : c.value().tracks) notes += trk.notes.size();
            t.restart();
            auto metrics = mg::analysis::computeMetrics(c.value());
            auto prof = mg::analysis::weightProfileFor(req.preset);
            auto score = mg::analysis::compositeScore(metrics, prof ? prof.value() : mg::analysis::WeightProfile{});
            ta.push_back(double(t.nsecsElapsed()) / 1e6);
            (void)score;
            t.restart();
            auto wav = mg::exporter::renderWav(c.value(), (a[3] + "/bench.wav").toStdString());
            tw.push_back(double(t.nsecsElapsed()) / 1e6);
            if (!wav) { std::fprintf(stderr, "render failed\n"); return 1; }
            mg::exporter::BundleOptions bo;
            bo.replace = true;  // MG-1041: the benchmark re-exports into Bench_0 / Bench_1 on purpose
            t.restart();
            auto b = mg::exporter::exportBundle(c.value(), &req, a[3].toStdString(), "Bench_" + std::to_string(i % 2), bo);
            te.push_back(double(t.nsecsElapsed()) / 1e6);
            if (!b) { std::fprintf(stderr, "export failed: %s\n", b.error().message.c_str()); return 1; }
            t.restart();
            auto bytes = mg::midi::readFileBytes(b.value().directory + "/full_composition.mid");
            auto smf = bytes ? mg::midi::readSmf(bytes.value()) : mg::Result<mg::midi::SmfFile>::fail("io", "read");
            tr.push_back(double(t.nsecsElapsed()) / 1e6);
            if (!smf) { std::fprintf(stderr, "re-read failed\n"); return 1; }
        }
        out["benchmark"] = "pipeline_reference_160_bars";
        out["engine"] = "algorithmic (CPU, single thread); audio = original oscillator synth";
        out["notes_last_run"] = static_cast<qint64>(notes);
        out["compose"] = stats(tc, "ms");
        out["analysis"] = stats(ta, "ms");
        out["render_wav"] = stats(tw, "ms");
        out["export_bundle"] = stats(te, "ms");
        out["midi_reread"] = stats(tr, "ms");
        out["memoryAtEnd"] = memory();
    } else if (a.size() >= 4 && a[1] == "worker") {
        mg::qt::WorkerHost h;
        auto info = h.start(a[2], {"normal"});
        if (!info) { std::fprintf(stderr, "worker start failed\n"); return 1; }
        int n = a[3].toInt();
        std::vector<double> us;
        for (int i = 0; i < n; ++i) {
            QElapsedTimer t; t.start();
            auto r = h.request("infill", {{"start", 0}, {"end", 1920}});
            us.push_back(double(t.nsecsElapsed()) / 1e3);
            if (!r) { std::fprintf(stderr, "request failed\n"); return 1; }
        }
        out["benchmark"] = "worker_protocol_roundtrip";
        out["worker"] = info.value().name;
        out["mock"] = true;
        out["note"] = "Measures JSON-lines IPC overhead with the mock worker only; says nothing about model inference speed.";
        out["timing"] = stats(us, "us");
    } else if (a.size() >= 2 && a[1] == "audio-smoke") {
        auto r = mg::qt::smokeTestDefaultOutput(a.size() >= 3 ? a[2].toInt() : 400);
        out["benchmark"] = "real_default_output_smoke";
        out["deviceFound"] = r.deviceFound;
        out["device"] = r.deviceName;
        out["started"] = r.started;
        out["bytesConsumed"] = r.bytesConsumed;
        out["error"] = r.error;
        out["note"] = "API-level smoke on the real default output device; audibility was not confirmed by a human.";
        std::printf("%s\n", QJsonDocument(out).toJson(QJsonDocument::Indented).constData());
        return r.started ? 0 : 1;
    } else {
        std::fprintf(stderr, "usage: bench_tool compose <runs> | pipeline <runs> <dir> | worker <mock_worker> <n> | audio-smoke [ms]\n");
        return 2;
    }
    std::printf("%s\n", QJsonDocument(out).toJson(QJsonDocument::Indented).constData());
    return 0;
}
