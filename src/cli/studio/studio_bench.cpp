// MG-719 (R6-151): `studio bench run [--params JSON] [--out FILE [--overwrite]]` (studio family mg.studio.cli/1).
// Headless performance benchmark: per grid cell (bars x tracks) a deterministic synthetic song is built and the stages
// mgl_compile, analyze_all, critic, export_smf, export_musicxml and pipeline are timed with a steady clock around the
// existing mg_core calls (the core is not instrumented); every registered engine is timed on its catalogue fixture.
// Each timing is warm-ups plus measured iterations summarised as median, nearest-rank p95 and a seeded bootstrap CI of
// the median; never a single iteration. Earlier invocations (`merge`: their report files) give invocation-level
// summaries. Host and build metadata without paths, user or machine names; a non-Release build is labelled
// comparable=false with a warning; no load figure is recorded (Windows has none) and the bench never refuses on load.
// Offline: no provider, no network, no process launches. Contract:
// specs/719-mg-719-headless-performance-benchmark-suite-for-engines/contracts/bench.md and
// docs/cli/README.md#benchmark-reports. Qt-free.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <intrin.h>
#include <psapi.h>
#elif defined(__linux__)
#include <sys/resource.h>
#include <sys/utsname.h>
#include <unistd.h>

#include <fstream>
#elif defined(__APPLE__)
#include <sys/resource.h>
#include <sys/sysctl.h>
#include <sys/utsname.h>
#endif

#include "studio_core.h"

#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/streaming.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/pianoroll/edit_latency.h"
#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/shell/simple.h"

#ifndef MG_BUILD_PRESET
#define MG_BUILD_PRESET "unknown"
#endif

namespace mg::studio {

namespace {

constexpr const char* kBenchSchema = "mg.bench.v1";
constexpr std::uint64_t kBenchSeed = 20261203;
constexpr int kBootstrapResamples = 1000;
constexpr std::size_t kMaxMergeFileBytes = 4u * 1024u * 1024u;
const std::vector<std::string> kStages = {"mgl_compile", "analyze_all", "critic", "export_smf", "export_musicxml", "pipeline"};

struct Grid {
    std::vector<int> bars, tracks;
};

Grid gridOf(const std::string& name) {
    if (name == "full") return {{8, 16, 32, 64, 128, 256, 512}, {1, 2, 4, 8, 16}};
    return {{8, 16}, {1, 2}};
}

// ---------------- statistics ----------------

double medianOf(std::vector<double> v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    const std::size_t n = v.size();
    return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

Json timingJson(const std::vector<double>& samples, const std::string& name) {
    Json j = Json::object();
    j["ok"] = true;
    j["samples"] = Json(static_cast<std::int64_t>(samples.size()));
    std::vector<double> s = samples;
    std::sort(s.begin(), s.end());
    const std::size_t n = s.size();
    j["median_ms"] = medianOf(s);
    const std::size_t rank = static_cast<std::size_t>(std::ceil(0.95 * static_cast<double>(n)));  // nearest rank
    j["p95_ms"] = s[std::max<std::size_t>(rank, 1) - 1];
    RandomStream rng = RandomStream(kBenchSeed).substream(name);
    std::vector<double> medians;
    medians.reserve(kBootstrapResamples);
    std::vector<double> re(n);
    for (int b = 0; b < kBootstrapResamples; ++b) {
        for (std::size_t i = 0; i < n; ++i) re[i] = s[static_cast<std::size_t>(rng.below(n))];
        medians.push_back(medianOf(re));
    }
    std::sort(medians.begin(), medians.end());
    j["ci_low_ms"] = medians[25];    // 2.5th percentile of 1000 resample medians
    j["ci_high_ms"] = medians[974];  // 97.5th percentile
    return j;
}

Json failedTiming(const std::string& code) {
    Json j = Json::object();
    j["ok"] = false;
    j["samples"] = Json(static_cast<std::int64_t>(0));
    for (const char* k : {"median_ms", "p95_ms", "ci_low_ms", "ci_high_ms"}) j[k] = 0.0;
    j["error"] = code;
    return j;
}

// Runs `body` warmup + iterations times; returns the timing record (or the failure with its error code).
Json timeStage(const std::string& name, int warmup, int iterations, const std::function<std::string()>& body) {
    std::vector<double> samples;
    for (int i = 0; i < warmup + iterations; ++i) {
        std::string err;
        const auto t0 = std::chrono::steady_clock::now();
        try {
            err = body();
        } catch (const std::exception&) {
            err = "bench.stage.exception";
        } catch (...) {
            err = "bench.stage.exception";
        }
        const auto t1 = std::chrono::steady_clock::now();
        if (!err.empty()) return failedTiming(err);
        if (i >= warmup) samples.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
    }
    return timingJson(samples, name);
}

// ---------------- the synthetic song ----------------

struct TrackSpec {
    const char* engine;
    const char* role;
    const char* reg;  // "" = engine default
};
const TrackSpec kTracks[] = {{"bass_octave", "BASS", "C2..C3"},
                             {"comp_block", "PIANO", ""},
                             {"arp_up", "ARPEGGIO", ""},
                             {"pad_voice_led", "PAD", ""},
                             {"contour_arch", "LEAD", "C5..C6"}};

std::string syntheticMgl(int bars, int tracks) {
    std::string t = "MGL 1\nCOMPOSITION \"Bench " + std::to_string(bars) + " bars " + std::to_string(tracks) +
                    " tracks\"\nTEMPO 120\nKEY C_MAJOR\nMETER 4/4\n";
    for (int s = 0; s < bars / 8; ++s) t += "SECTION S" + std::to_string(s + 1) + " 8 BARS\n";
    t += "HARMONY { C | Am | F | G }\n";
    for (int i = 0; i < tracks; ++i) {
        const TrackSpec& k = kTracks[static_cast<std::size_t>(i) % std::size(kTracks)];
        t += "TRACK T" + std::to_string(i + 1) + " { ENGINE " + k.engine + "; ROLE " + k.role;
        if (*k.reg) t += std::string("; REGISTER ") + k.reg;
        t += " }\n";
    }
    return t;
}

std::string firstErrorCode(const std::vector<mgl::Diagnostic>& d, const char* fallback) {
    for (const auto& x : d)
        if (x.severity == mgl::Severity::Error) return x.code;
    return fallback;
}

Result<Composition> compileText(const std::string& text) {
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return Result<Composition>::fail(firstErrorCode(parsed.diagnostics, "bench.mgl.parse"), "parse failed");
    auto compiled = mgl::compile(*parsed.document);
    if (!compiled.ok()) return Result<Composition>::fail(firstErrorCode(compiled.diagnostics, "bench.mgl.compile"), "compile failed");
    return *compiled.composition;
}

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

// Brief, offline plan, compose, analyze and both exports. The preset decides the instrumentation; the cell's bars give
// the target length (2 s per bar at 120 qpm, inside the planner's 60..1200 s range).
std::string runPipeline(int bars) {
    shell::SimpleSettings s;
    s.tempo = 120;
    s.seconds = std::clamp(bars * 2, shell::kMinSeconds, shell::kMaxSeconds);
    s.seed = kBenchSeed;
    auto req = shell::simpleRequest("an instrumental pop song", s);
    if (!req.ok()) return req.error().code;
    auto song = gen::composeSong(req.value());
    if (!song.ok()) return song.error().code;
    const auto report = analysis::registryReport(song.value());
    (void)report;
    const auto smf = midi::writeSmf(midi::compositionToSmf(song.value()));
    if (smf.empty()) return "bench.export.smf";
    auto xml = exporter::toMusicXml(song.value());
    if (!xml.ok()) return xml.error().code;
    return {};
}

Json cellJson(int bars, int tracks, int warmup, int iterations) {
    Json cell = Json::object();
    cell["bars"] = Json(static_cast<std::int64_t>(bars));
    cell["tracks"] = Json(static_cast<std::int64_t>(tracks));
    const std::string text = syntheticMgl(bars, tracks);
    const std::string id = std::to_string(bars) + "x" + std::to_string(tracks) + "/";
    Json stages = Json::object();
    stages["mgl_compile"] = timeStage(id + "mgl_compile", warmup, iterations, [&] {
        auto c = compileText(text);
        return c.ok() ? std::string() : c.error().code;
    });
    auto song = compileText(text);
    cell["notes"] = Json(static_cast<std::int64_t>(song.ok() ? noteCount(song.value()) : 0));
    if (!song.ok()) {
        for (const auto& s : kStages)
            if (s != "mgl_compile" && s != "pipeline") stages[s] = failedTiming(song.error().code);
    } else {
        const Composition& c = song.value();
        stages["analyze_all"] = timeStage(id + "analyze_all", warmup, iterations, [&] {
            const auto r = analysis::registryReport(c);
            (void)r;
            return std::string();
        });
        stages["critic"] = timeStage(id + "critic", warmup, iterations, [&] {
            orch::CriticInput in;
            in.score = c;
            const auto r = orch::critique(in);
            (void)r;
            return std::string();
        });
        stages["export_smf"] = timeStage(id + "export_smf", warmup, iterations, [&] {
            return midi::writeSmf(midi::compositionToSmf(c)).empty() ? std::string("bench.export.smf") : std::string();
        });
        stages["export_musicxml"] = timeStage(id + "export_musicxml", warmup, iterations, [&] {
            auto x = exporter::toMusicXml(c);
            return x.ok() ? std::string() : x.error().code;
        });
    }
    stages["pipeline"] = timeStage(id + "pipeline", warmup, iterations, [&] { return runPipeline(bars); });
    cell["stages"] = std::move(stages);
    return cell;
}


// ---------------- MG-1814 AC-1: three separate numbers on a large project ----------------

constexpr int kLargeBars = 128;
constexpr int kLargeTracks = 8;
constexpr int kEditsPerIteration = 20;
constexpr double kCompletionBudgetMs = 20000.0;
constexpr double kEditBudgetMs = 250.0;
constexpr double kFirstPlayableBudgetMs = 5000.0;

double nearestRank(const std::vector<double>& sorted, double q) {
    if (sorted.empty()) return 0;
    const std::size_t rank = static_cast<std::size_t>(std::ceil(q * static_cast<double>(sorted.size())));
    return sorted[std::max<std::size_t>(rank, 1) - 1];
}

void withBudget(Json& entry, const char* what, const char* statistic, double budget) {
    entry["what"] = what;
    entry["statistic"] = statistic;
    entry["budget_ms"] = budget;
    entry["within_budget"] = entry["ok"].asBool() && entry[statistic].asDouble() <= budget;
}

// One note edit (velocity of note i mod n of the first track with notes) followed by the SMF bytes, the playable output.
std::string applyEdit(Composition& c, int i) {
    for (auto& t : c.tracks) {
        if (t.notes.empty()) continue;
        t.notes[static_cast<std::size_t>(i) % t.notes.size()].velocity = 20 + (i % 100);
        return midi::writeSmf(midi::compositionToSmf(c)).empty() ? std::string("bench.export.smf") : std::string();
    }
    return "bench.edit.no_notes";
}

// MG-2500: one-note edits of the notes1m song's lead track, each rebuilt into the scene taking over the untouched tracks,
// against full rebuilds; fixed counts (3 + 20 active, 2 + 5 full). Timings are left out when `error` is set.
Json activeTrackEditJson(bool comparable) {
    Json a = Json::object();
    a["case"] = "notes1m";
    a["rule"] = "one note edit on the active track to a rebuilt scene; the scene takes over every untouched track";
    a["comparable"] = comparable;
    auto song = roll::makeStressCase("notes1m");
    const Track* lead = nullptr;
    if (song.ok())
        for (const auto& t : song->tracks)
            if (t.role == TrackRole::Lead) lead = &t;
    const auto r = song.ok() && lead ? roll::activeTrackEditTiming(song.value(), lead->id, 3, 20, 2, 5) : roll::ActiveTrackEditTiming{};
    const std::string error = !song.ok() ? song.error().code : !lead ? std::string("roll.edit_latency.no_track") : r.error;
    a["notes"] = Json(static_cast<std::int64_t>(song.ok() ? r.notes : 0));
    a["active_track"] = r.activeTrack;
    a["warmups"] = Json(static_cast<std::int64_t>(3));
    a["edits"] = Json(static_cast<std::int64_t>(20));
    a["tracks"] = Json(static_cast<std::int64_t>(r.tracks));
    if (!error.empty()) a["error"] = error;  // absent when the timings were taken
    if (error.empty()) {
        auto stats = [](const roll::EditTimingStats& s) {
            Json x = Json::object();
            x["median_ms"] = s.medianMs;
            x["p95_ms"] = s.p95Ms;
            x["max_ms"] = s.maxMs;
            return x;
        };
        a["active"] = stats(r.active);
        Json full = stats(r.full);
        full["warmups"] = Json(static_cast<std::int64_t>(2));
        full["edits"] = Json(static_cast<std::int64_t>(5));
        a["full"] = std::move(full);
        Json reused = Json::object();
        reused["min"] = Json(static_cast<std::int64_t>(r.reusedMin));
        reused["max"] = Json(static_cast<std::int64_t>(r.reusedMax));
        a["reused"] = std::move(reused);
    }
    return a;
}

Json editLatencyJson(int warmup, int iterations, bool activeTrackEdit, bool comparable) {
    Json out = Json::object();
    const std::string text = syntheticMgl(kLargeBars, kLargeTracks);
    auto song = compileText(text);
    Json project = Json::object();
    project["bars"] = Json(static_cast<std::int64_t>(kLargeBars));
    project["tracks"] = Json(static_cast<std::int64_t>(kLargeTracks));
    project["notes"] = Json(static_cast<std::int64_t>(song.ok() ? noteCount(song.value()) : 0));
    project["source"] = "the bench's own synthetic MGL song (no user file)";
    out["project"] = std::move(project);

    Json completion = timeStage("large/completion", warmup, iterations, [&] {
        auto c = compileText(text);
        if (!c.ok()) return c.error().code;
        const auto r = analysis::registryReport(c.value());
        (void)r;
        if (midi::writeSmf(midi::compositionToSmf(c.value())).empty()) return std::string("bench.export.smf");
        auto x = exporter::toMusicXml(c.value());
        return x.ok() ? std::string() : x.error().code;
    });
    withBudget(completion, "compile, analyze-all and both exports of the whole project", "median_ms", kCompletionBudgetMs);

    Json edit = Json::object();
    if (!song.ok()) {
        edit = failedTiming(song.error().code);
    } else {
        Composition work = song.value();
        std::vector<double> samples;
        std::string err;
        int edit_i = 0;
        for (int it = 0; it < warmup + iterations && err.empty(); ++it)
            for (int e = 0; e < kEditsPerIteration && err.empty(); ++e) {
                const auto t0 = std::chrono::steady_clock::now();
                err = applyEdit(work, edit_i++);
                const auto t1 = std::chrono::steady_clock::now();
                if (it >= warmup) samples.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            }
        if (!err.empty()) {
            edit = failedTiming(err);
        } else {
            edit = timingJson(samples, "large/edit");
            std::sort(samples.begin(), samples.end());
            edit["p50_ms"] = nearestRank(samples, 0.50);
            edit["p90_ms"] = nearestRank(samples, 0.90);
            edit["p95_ms"] = nearestRank(samples, 0.95);
            edit["p99_ms"] = nearestRank(samples, 0.99);
        }
        edit["edits"] = Json(static_cast<std::int64_t>(edit["ok"].asBool() ? samples.size() : 0));
    }
    if (!edit.contains("p50_ms"))
        for (const char* k : {"p50_ms", "p90_ms", "p99_ms"}) edit[k] = 0.0;
    if (!edit.contains("edits")) edit["edits"] = Json(static_cast<std::int64_t>(0));
    withBudget(edit, "one note edit to playable SMF bytes", "p95_ms", kEditBudgetMs);

    Json first = timeStage("large/first_playable", warmup, iterations, [&] {
        auto c = compileText(text);
        if (!c.ok()) return c.error().code;
        return midi::writeSmf(midi::compositionToSmf(c.value())).empty() ? std::string("bench.export.smf") : std::string();
    });
    withBudget(first, "MGL text to the first playable SMF bytes", "median_ms", kFirstPlayableBudgetMs);

    out["completion"] = std::move(completion);
    out["edit"] = std::move(edit);
    out["first_playable"] = std::move(first);
    if (activeTrackEdit) out["active_track_edit"] = activeTrackEditJson(comparable);  // MG-2500
    out["rule"] = "completion, edit latency and time to first playable output are separate numbers; none is a sum or "
                  "combination of the others";
    out["budget_note"] = "budgets are stated, uncalibrated engineering targets; within_budget is a reading, not a pass "
                         "or fail of the run";
    return out;
}

// ---------------- MG-3805: edit and export latency of each fixture ----------------

// A fixture is a song the bench builds: every cell of the grid, then the large project.
Json fixtureJson(int bars, int tracks, int warmup, int iterations) {
    const std::string id = std::to_string(bars) + "x" + std::to_string(tracks);
    Json f = Json::object();
    f["fixture"] = id;
    f["bars"] = Json(static_cast<std::int64_t>(bars));
    f["tracks"] = Json(static_cast<std::int64_t>(tracks));
    auto song = compileText(syntheticMgl(bars, tracks));
    f["notes"] = Json(static_cast<std::int64_t>(song.ok() ? noteCount(song.value()) : 0));
    if (!song.ok()) {
        f["edit"] = failedTiming(song.error().code);
        f["export"] = failedTiming(song.error().code);
        return f;
    }
    Composition work = song.value();
    int next = 0;
    f["edit"] = timeStage(id + "/fixture_edit", warmup * kEditsPerIteration, iterations * kEditsPerIteration,
                          [&] { return applyEdit(work, next++); });
    f["export"] = timeStage(id + "/fixture_export", warmup, iterations, [&] {
        if (midi::writeSmf(midi::compositionToSmf(song.value())).empty()) return std::string("bench.export.smf");
        auto x = exporter::toMusicXml(song.value());
        return x.ok() ? std::string() : x.error().code;
    });
    return f;
}

Json fixtureLatencyJson(const Grid& grid, int warmup, int iterations) {
    Json out = Json::object();
    Json rows = Json::array();
    for (int b : grid.bars)
        for (int t : grid.tracks) rows.push(fixtureJson(b, t, warmup, iterations));
    rows.push(fixtureJson(kLargeBars, kLargeTracks, warmup, iterations));
    out["fixtures"] = std::move(rows);
    out["edit"] = "one note edit to playable SMF bytes";
    out["export"] = "the SMF and the MusicXML file of the whole song";
    out["rule"] = "edit and export are separate numbers of each fixture; there is no number over all fixtures";
    return out;
}

// ---------------- MG-3805: what is heard after the last note, and how fast a preview gives way ----------------

constexpr double kAudibleDbfs = -60.0;
constexpr int kPreemptionsPerIteration = 5;

// The release that is still heard after the last note has ended, read from the rendered samples. No clock is involved, so
// the number is the same on every run.
Json renderTailJson(const Composition& c) {
    Json j = Json::object();
    j["what"] = "audio still heard after the last note's end, in the offline render of the large project";
    j["audible_above_dbfs"] = kAudibleDbfs;
    const audio::RenderOptions opt;
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    const std::size_t first = static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(end) * opt.sampleRate));
    auto tail = audio::renderRegion(c, opt, first, audio::kToEnd);
    j["ok"] = tail.ok() && end > 0;
    if (!j["ok"].asBool()) {
        j["error"] = tail.ok() ? std::string("bench.edit.no_notes") : tail.error().code;
        return j;
    }
    const float level = static_cast<float>(std::pow(10.0, kAudibleDbfs / 20.0));
    const audio::Buffer& b = tail.value();
    std::size_t heard = 0;
    for (std::size_t i = 0; i < b.samples.size(); ++i)
        if (std::abs(b.samples[i]) > level) heard = i / static_cast<std::size_t>(b.channels) + 1;
    j["audible_ms"] = 1000.0 * static_cast<double>(heard) / b.sampleRate;
    j["rendered_ms"] = 1000.0 * b.seconds();
    return j;
}

Json percentilesJson(std::vector<double> ms, const char* what) {
    std::sort(ms.begin(), ms.end());
    Json j = Json::object();
    j["what"] = what;
    j["p50_ms"] = nearestRank(ms, 0.50);
    j["p95_ms"] = nearestRank(ms, 0.95);
    j["max_ms"] = nearestRank(ms, 1.0);
    return j;
}

// A preview of the large project is rendering and playing when another song claims the preview (the studio's streamed
// path, MG-519). Two times, both from the claim: until the old song is silent and its worker has stopped, and until the
// first audio of the new song can be read.
Json renderPreemptionJson(const Composition& oldSong, const Composition& newSong, int iterations) {
    Json j = Json::object();
    j["what"] = "another song claims the preview while the large project is rendering";
    std::vector<double> silent, audible;
    std::size_t oldFramesAfter = 0;
    int finishedBefore = 0;
    std::string err;
    std::vector<float> block(512 * 2);
    for (int i = 0; i < iterations * kPreemptionsPerIteration && err.empty(); ++i) {
        auto a = exporter::makeSongStream(oldSong, audio::RenderOptions{});
        auto b = exporter::makeSongStream(newSong, audio::RenderOptions{});
        if (!a.ok() || !b.ok()) {
            err = a.ok() ? b.error().code : a.error().code;
            break;
        }
        exporter::ChunkStream &playing = *a.value(), &claiming = *b.value();
        playing.start(0);
        const auto firstChunk = [](const exporter::StreamStats& s) { return s.firstChunkMs >= 0 || !s.error.empty(); };
        if (!playing.waitFor(firstChunk, 60000) || playing.read(block.data(), 512).audioFrames != 512) {
            err = "bench.preempt.no_audio";
            break;
        }
        if (!playing.running()) ++finishedBefore;  // nothing left to interrupt: reported, not hidden
        const auto t0 = std::chrono::steady_clock::now();
        playing.cancel();
        const std::size_t after = playing.read(block.data(), 512).audioFrames;
        const auto t1 = std::chrono::steady_clock::now();
        claiming.start(0);
        if (!claiming.waitFor(firstChunk, 60000) || claiming.read(block.data(), 512).audioFrames != 512) err = "bench.preempt.no_audio";
        const auto t2 = std::chrono::steady_clock::now();
        oldFramesAfter += after;
        silent.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        audible.push_back(std::chrono::duration<double, std::milli>(t2 - t0).count());
    }
    j["ok"] = err.empty();
    if (!err.empty()) {
        j["error"] = err;
        return j;
    }
    j["samples"] = Json(static_cast<std::int64_t>(silent.size()));
    j["render_already_finished"] = Json(static_cast<std::int64_t>(finishedBefore));
    j["old_frames_after_claim"] = Json(static_cast<std::int64_t>(oldFramesAfter));
    j["old_silent"] = percentilesJson(silent, "from the claim until the old song gives no more audio and its render has stopped");
    j["new_audible"] = percentilesJson(audible, "from the claim until the first audio of the new song can be read");
    return j;
}

Json renderLatencyJson(int iterations) {
    Json out = Json::object();
    auto large = compileText(syntheticMgl(kLargeBars, kLargeTracks));
    auto small = compileText(syntheticMgl(8, 1));
    if (!large.ok() || !small.ok()) {
        const std::string code = large.ok() ? small.error().code : large.error().code;
        for (const char* k : {"tail", "preemption"}) {
            out[k] = Json::object();
            out[k]["ok"] = false;
            out[k]["error"] = code;
        }
    } else {
        out["tail"] = renderTailJson(large.value());
        out["preemption"] = renderPreemptionJson(large.value(), small.value(), iterations);
    }
    out["rule"] = "the tail is a length of audio and the preemption is a waiting time; they are separate numbers and neither "
                  "is the time of a whole render";
    out["device"] = "no audio device is opened; what the device buffers is not included";
    return out;
}

Json enginesJson(int warmup, int iterations) {
    Json out = Json::array();
    const auto& reg = gen::GeneratorRegistry::builtin();
    for (const auto& info : reg.list()) {
        Json row = timeStage("engine/" + info.id, warmup, iterations, [&] {
            auto r = reg.run(info.id, gen::catalogFixtureInput(info), RandomStream(gen::kCatalogFixtureSeed));
            return r.ok() ? std::string() : r.error().code;
        });
        Json e = Json::object();
        e["id"] = info.id;
        for (const auto& [k, v] : row.asObject()) e[k] = v;
        out.push(std::move(e));
    }
    return out;
}

// ---------------- host and build ----------------

[[maybe_unused]] std::string trim(std::string s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\0')) s.pop_back();
    std::size_t a = 0;
    while (a < s.size() && s[a] == ' ') ++a;
    return s.substr(a);
}

Json hostJson() {
    Json h = Json::object();
    std::string cpu = "unknown";
    std::int64_t logical = 0, ram = 0;
    std::string os = "unknown";
#ifdef _WIN32
    int regs[4] = {0, 0, 0, 0};
    __cpuid(regs, static_cast<int>(0x80000000u));
    if (static_cast<unsigned>(regs[0]) >= 0x80000004u) {
        char brand[49] = {};
        for (unsigned i = 0; i < 3; ++i) {
            __cpuid(regs, static_cast<int>(0x80000002u + i));
            std::memcpy(brand + i * 16, regs, 16);
        }
        cpu = trim(brand);
    }
    logical = static_cast<std::int64_t>(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
    MEMORYSTATUSEX m{};
    m.dwLength = sizeof m;
    if (GlobalMemoryStatusEx(&m)) ram = static_cast<std::int64_t>(m.ullTotalPhys);
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    if (HMODULE nt = GetModuleHandleW(L"ntdll.dll")) {
        if (auto fn = reinterpret_cast<RtlGetVersionFn>(reinterpret_cast<void*>(GetProcAddress(nt, "RtlGetVersion")))) {
            OSVERSIONINFOW v{};
            v.dwOSVersionInfoSize = sizeof v;
            if (fn(&v) == 0)
                os = "Windows " + std::to_string(v.dwMajorVersion) + "." + std::to_string(v.dwMinorVersion) + " build " +
                     std::to_string(v.dwBuildNumber);
        }
    }
#elif defined(__linux__)
    // MG-991: the same four facts from the kernel; an unreadable fact stays "unknown" or 0.
    {
        std::ifstream info("/proc/cpuinfo");
        std::string line;
        while (std::getline(info, line)) {
            if (line.rfind("model name", 0) != 0) continue;
            const auto colon = line.find(':');
            if (colon != std::string::npos) cpu = trim(line.substr(colon + 1));
            break;
        }
    }
    const long online = sysconf(_SC_NPROCESSORS_ONLN);
    if (online > 0) logical = static_cast<std::int64_t>(online);
    const long pages = sysconf(_SC_PHYS_PAGES), pageSize = sysconf(_SC_PAGE_SIZE);
    if (pages > 0 && pageSize > 0) ram = static_cast<std::int64_t>(pages) * static_cast<std::int64_t>(pageSize);
    struct utsname u {};
    if (uname(&u) == 0) os = std::string(u.sysname) + " " + u.release;
#elif defined(__APPLE__)
    // MAC-RUN-005: the same four facts from sysctl; an unreadable fact stays "unknown" or 0.
    auto sysctlText = [](const char* name) {
        std::size_t n = 0;
        if (sysctlbyname(name, nullptr, &n, nullptr, 0) != 0 || n == 0) return std::string();
        std::string v(n, '\0');
        if (sysctlbyname(name, v.data(), &n, nullptr, 0) != 0) return std::string();
        return std::string(v.c_str());
    };
    cpu = trim(sysctlText("machdep.cpu.brand_string"));
    int ncpu = 0;
    std::size_t len = sizeof ncpu;
    if (sysctlbyname("hw.logicalcpu", &ncpu, &len, nullptr, 0) == 0 && ncpu > 0) logical = ncpu;
    std::uint64_t mem = 0;
    len = sizeof mem;
    if (sysctlbyname("hw.memsize", &mem, &len, nullptr, 0) == 0) ram = static_cast<std::int64_t>(mem);
    if (const std::string v = sysctlText("kern.osproductversion"); !v.empty()) {
        os = "macOS " + v;
    } else {
        struct utsname u {};
        if (uname(&u) == 0) os = std::string(u.sysname) + " " + u.release;
    }
#endif
    h["cpu"] = cpu.empty() ? std::string("unknown") : cpu;
    h["logical_processors"] = Json(logical);
    h["ram_bytes"] = Json(ram);
    h["os"] = os;
    return h;
}

std::int64_t peakWorkingSet() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc{};
    pmc.cb = sizeof pmc;
    if (K32GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof pmc)) return static_cast<std::int64_t>(pmc.PeakWorkingSetSize);
#elif defined(__linux__)
    // MG-991: peak resident set; Linux reports ru_maxrss in kilobytes.
    struct rusage ru {};
    if (getrusage(RUSAGE_SELF, &ru) == 0 && ru.ru_maxrss > 0) return static_cast<std::int64_t>(ru.ru_maxrss) * 1024;
#elif defined(__APPLE__)
    // MAC-RUN-005: macOS reports ru_maxrss in bytes.
    struct rusage ru {};
    if (getrusage(RUSAGE_SELF, &ru) == 0 && ru.ru_maxrss > 0) return static_cast<std::int64_t>(ru.ru_maxrss);
#endif
    return 0;
}

Json buildJson() {
    const BuildProvenance& b = thisBuild();
    Json j = Json::object();
    j["compiler"] = b.compiler;
    j["build_type"] = b.buildType;
    j["preset"] = std::string(MG_BUILD_PRESET);  // the build tree's folder name, never a path
    j["fp_mode"] = b.fpMode;
    j["engine_version"] = b.engineVersion;
    j["source_commit"] = b.sourceCommit;
    return j;
}

// ---------------- merge ----------------

Result<std::vector<Json>> readMerged(const Json& files, const Json& self) {
    using R = Result<std::vector<Json>>;
    std::vector<Json> out;
    if (!files.isArray()) return out;
    for (const auto& f : files.asArray()) {
        const std::string path = f.asString();
        const std::string shown = pathToUtf8(pathFromUtf8(path).filename());
        auto t = readText(path, kMaxMergeFileBytes + 1);
        if (!t.ok() || t.value().size() > kMaxMergeFileBytes)
            return R::fail("studio.io.bench_merge", "cannot read the merge file " + shown);
        auto j = Json::parse(t.value());
        if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kBenchSchema || !j.value()["cells"].isArray())
            return R::fail("studio.validation.bench_merge", "the merge file " + shown + " is not a " + kBenchSchema + " report");
        const Json& r = j.value();
        for (const char* k : {"grid", "warmup", "iterations"})
            if (r[k].dump() != self[k].dump())
                return R::fail("studio.validation.bench_merge", "the merge file " + shown + " has a different " + k);
        for (const char* k : {"compiler", "build_type", "source_commit"})
            if (r["build"][k].dump() != self["build"][k].dump())
                return R::fail("studio.validation.bench_merge", "the merge file " + shown + " comes from a different build (" + k + ")");
        out.push_back(r);
    }
    return out;
}

Json summaryRow(const std::vector<double>& medians) {
    Json s = Json::object();
    s["median_ms"] = medianOf(medians);
    s["min_ms"] = medians.empty() ? 0.0 : *std::min_element(medians.begin(), medians.end());
    s["max_ms"] = medians.empty() ? 0.0 : *std::max_element(medians.begin(), medians.end());
    s["invocations"] = Json(static_cast<std::int64_t>(medians.size()));
    return s;
}

// Median of the invocation medians per cell and stage and per engine (ok timings only).
Json summaryJson(const std::vector<const Json*>& reports) {
    Json sum = Json::object();
    Json cells = Json::array();
    const Json& first = *reports.back();
    for (std::size_t ci = 0; ci < first["cells"].size(); ++ci) {
        const Json& cell = first["cells"].asArray()[ci];
        Json c = Json::object();
        c["bars"] = cell["bars"];
        c["tracks"] = cell["tracks"];
        Json stages = Json::object();
        for (const auto& st : kStages) {
            std::vector<double> m;
            for (const Json* r : reports) {
                if (ci >= (*r)["cells"].size()) continue;
                const Json& t = (*r)["cells"].asArray()[ci]["stages"][st];
                if (t["ok"].isBool() && t["ok"].asBool()) m.push_back(t["median_ms"].asDouble());
            }
            stages[st] = summaryRow(m);
        }
        c["stages"] = std::move(stages);
        cells.push(std::move(c));
    }
    Json engines = Json::array();
    for (const auto& e : first["engines"].asArray()) {
        std::vector<double> m;
        for (const Json* r : reports)
            for (const auto& o : (*r)["engines"].asArray())
                if (o["id"].asString() == e["id"].asString() && o["ok"].isBool() && o["ok"].asBool()) m.push_back(o["median_ms"].asDouble());
        Json row = summaryRow(m);
        row["id"] = e["id"];
        engines.push(std::move(row));
    }
    sum["cells"] = std::move(cells);
    sum["engines"] = std::move(engines);
    return sum;
}

// ---------------- the command ----------------

int intParam(const Json& v, int fallback) { return v.isNumber() ? static_cast<int>(v.asInt()) : fallback; }

Result<Json> cmdBenchRun(Invocation& inv) {
    const std::string gridName = inv.params["grid"].isString() ? inv.params["grid"].asString() : std::string("smoke");
    const int warmup = intParam(inv.params["warmup"], 2);
    const int iterations = intParam(inv.params["iterations"], 10);
    const Grid grid = gridOf(gridName);

    Json r = Json::object();
    r["schema"] = kBenchSchema;
    r["grid"] = gridName;
    Json bars = Json::array(), tracks = Json::array();
    for (int b : grid.bars) bars.push(Json(static_cast<std::int64_t>(b)));
    for (int t : grid.tracks) tracks.push(Json(static_cast<std::int64_t>(t)));
    r["bars"] = std::move(bars);
    r["tracks"] = std::move(tracks);
    r["warmup"] = Json(static_cast<std::int64_t>(warmup));
    r["iterations"] = Json(static_cast<std::int64_t>(iterations));
    r["seed"] = Json(static_cast<std::int64_t>(kBenchSeed));
    r["build"] = buildJson();

    // The output file and the merge files are checked before any timing runs (a refusal wastes no time).
    if (inv.params["out"].isString()) {
        const bool dry = inv.dryRun;
        inv.dryRun = true;  // every check of writeOutput, nothing written
        auto check = inv.writeOutput(inv.params["out"].asString(), std::string(), "json");
        inv.dryRun = dry;
        if (!check.ok()) return check;
    }
    auto merged = readMerged(inv.params["merge"], r);
    if (!merged.ok()) return Result<Json>(merged.error());

    r["host"] = hostJson();
    const bool comparable = r["build"]["build_type"].asString() == "Release";
    r["comparable"] = comparable;
    Json warnings = Json::array();
    if (!comparable) {
        const std::string w = "this is a " + r["build"]["build_type"].asString() +
                              " build: its timings are not comparable with Release timings (comparable=false)";
        warnings.push(w);
        inv.warnings.push_back(w);
    }
    Json load = Json::object();
    load["recorded"] = false;
    load["note"] = "no load figure is recorded (Windows has no load average); the bench never refuses to run on load";
    r["load"] = std::move(load);

    // MG-3805: one part alone, so that a check or an operator need not wait for the others. large_only is part "large".
    const std::string part = inv.params["part"].isString() ? inv.params["part"].asString() : std::string("all");
    const bool largeOnly = inv.params["large_only"].asBool(false);
    if (largeOnly && part != "all" && part != "large")
        return Result<Json>::fail("studio.usage.params", "large_only and part \"" + part + "\" exclude each other");
    const auto wants = [&](const char* p) { return largeOnly ? std::string(p) == "large" : part == "all" || part == p; };
    Json cells = Json::array();
    Json failed = Json::array();
    const std::vector<int> cellBars = wants("grid") ? grid.bars : std::vector<int>{};
    for (int b : cellBars)
        for (int t : grid.tracks) {
            Json cell = cellJson(b, t, warmup, iterations);
            for (const auto& s : kStages)
                if (!cell["stages"][s]["ok"].asBool())
                    failed.push(std::to_string(b) + "x" + std::to_string(t) + "/" + s);
            cells.push(std::move(cell));
        }
    r["cells"] = std::move(cells);
    r["engines"] = wants("grid") ? enginesJson(warmup, iterations) : Json::array();
    r["large_only"] = largeOnly;
    r["part"] = largeOnly ? std::string("large") : part;
    if (wants("large")) {
        r["edit_latency"] = editLatencyJson(warmup, iterations, inv.params["active_track_edit"].asBool(true), comparable);
        for (const char* k : {"completion", "edit", "first_playable"})
            if (!r["edit_latency"][k]["ok"].asBool()) failed.push(std::string("edit_latency/") + k);
        if (r["edit_latency"].contains("active_track_edit") && r["edit_latency"]["active_track_edit"].contains("error"))
            failed.push(std::string("edit_latency/active_track_edit"));  // MG-2500
    }
    if (wants("fixtures")) {
        r["fixture_latency"] = fixtureLatencyJson(grid, warmup, iterations);
        for (const auto& f : r["fixture_latency"]["fixtures"].asArray())
            for (const char* k : {"edit", "export"})
                if (!f[k]["ok"].asBool()) failed.push("fixture_latency/" + f["fixture"].asString() + "/" + k);
    }
    if (wants("render")) {
        r["render_latency"] = renderLatencyJson(iterations);
        for (const char* k : {"tail", "preemption"})
            if (!r["render_latency"][k]["ok"].asBool()) failed.push(std::string("render_latency/") + k);
    }
    for (const auto& e : r["engines"].asArray())
        if (!e["ok"].asBool()) failed.push("engine/" + e["id"].asString());
    r["peak_working_set_bytes"] = Json(peakWorkingSet());
    r["invocation"] = Json(static_cast<std::int64_t>(merged->size() + 1));
    r["invocations"] = Json(static_cast<std::int64_t>(merged->size() + 1));
    if (!merged->empty()) {
        std::vector<const Json*> all;
        for (const auto& m : merged.value()) all.push_back(&m);
        all.push_back(&r);
        r["summary"] = summaryJson(all);
    }
    r["outcome"] = failed.size() == 0 ? "ok" : "stage_failed";
    r["failed_stages"] = std::move(failed);
    r["warnings"] = std::move(warnings);

    if (inv.params["out"].isString()) {
        auto written = inv.writeOutput(inv.params["out"].asString(), r.dump(2) + "\n", "json");
        if (!written.ok()) return written;
        r["output"] = written.value();
    }
    return r;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo benchCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "grid": {"type": "string", "enum": ["smoke", "full"], "description": "smoke: bars 8,16 x tracks 1,2; full: bars 8..512 x tracks 1..16"},
        "warmup": {"type": "integer", "minimum": 0, "maximum": 10, "description": "untimed runs before the measured ones (default 2)"},
        "iterations": {"type": "integer", "minimum": 2, "maximum": 100, "description": "measured runs per timing (default 10; never one)"},
        "merge": {"type": "array", "minItems": 1, "maxItems": 9, "items": {"type": "string", "minLength": 1, "maxLength": 4096},
                  "description": "report files of earlier invocations (same grid, counts and build) for invocation-level medians"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "write the report (JSON) to this file"},
        "overwrite": {"type": "boolean", "description": "replace an existing output file"},
        "large_only": {"type": "boolean", "description": "MG-1814: skip the grid cells and engines; time only the large project's edit_latency block"},
        "active_track_edit": {"type": "boolean", "description": "MG-2500: time one-note edits of the notes1m song's active track against full scene rebuilds in edit_latency.active_track_edit (default true)"},
        "part": {"type": "string", "enum": ["all", "grid", "large", "fixtures", "render"], "description": "MG-3805: measure one part only: the grid cells and engines, the large project's edit_latency, fixture_latency or render_latency (default all)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "grid", "bars", "tracks", "warmup", "iterations", "seed", "build",
        "host", "comparable", "load", "cells", "engines", "peak_working_set_bytes", "invocation", "invocations", "outcome",
        "failed_stages", "warnings"], "properties": {
        "schema": {"type": "string", "enum": ["mg.bench.v1"]},
        "grid": {"type": "string", "enum": ["smoke", "full"]},
        "bars": {"type": "array", "items": {"type": "integer"}}, "tracks": {"type": "array", "items": {"type": "integer"}},
        "warmup": {"type": "integer"}, "iterations": {"type": "integer"}, "seed": {"type": "integer"},
        "build": {"type": "object", "description": "compiler, build_type, preset, fp_mode, engine_version, source_commit"},
        "host": {"type": "object", "description": "cpu, logical_processors, ram_bytes, os (no user or machine name)"},
        "comparable": {"type": "boolean"}, "load": {"type": "object"},
        "cells": {"type": "array", "items": {"type": "object", "description": "bars, tracks, notes, stages {name: timing}"}},
        "engines": {"type": "array", "items": {"type": "object", "description": "id plus a timing"}},
        "peak_working_set_bytes": {"type": "integer", "minimum": 0},
        "invocation": {"type": "integer", "minimum": 1}, "invocations": {"type": "integer", "minimum": 1},
        "summary": {"type": "object", "description": "invocation-level medians (with merge)"},
        "large_only": {"type": "boolean"},
        "edit_latency": {"type": "object", "description": "MG-1814: project (128 bars x 8 tracks), completion, edit (p50/p90/p95/p99, edits) and first_playable, each with what, statistic, budget_ms and within_budget; rule; budget_note; MG-2500 active_track_edit (notes1m active-track rebuilds against full rebuilds) unless the params set active_track_edit false"},
        "part": {"type": "string", "enum": ["all", "grid", "large", "fixtures", "render"]},
        "fixture_latency": {"type": "object", "description": "MG-3805: fixtures, one row for each grid cell and the large project, each with its own edit and export timing; rule"},
        "render_latency": {"type": "object", "description": "MG-3805: tail (audible_ms after the last note's end, rendered_ms) and preemption (old_silent and new_audible, each p50/p95/max from the claim); rule; device"},
        "outcome": {"type": "string", "enum": ["ok", "stage_failed"]},
        "failed_stages": {"type": "array", "items": {"type": "string"}},
        "warnings": {"type": "array", "items": {"type": "string"}},
        "output": {"type": "object", "description": "format, bytes, sha256, written (with --out)"}}})js");
    c.outcomes = {"ok", "stage_failed"};
    c.sideEffect = "read";  // times core calls; --out writes a new report file
    c.baseRevision = "none";
    // Fast examples only (the catalog sufficiency test runs them): the documented refusals.
    c.examples = {{{"studio", "bench", "run", "--out", "{song}", "--json"}, 7,
                   "an output file that already exists is refused (studio.output.exists) before anything is timed"},
                  {{"studio", "bench", "run", "--out", "{outdir}/missing-folder/report.json", "--json"}, 3,
                   "an output folder that does not exist is refused (studio.io.output) before anything is timed"},
                  {{"studio", "bench", "run", "smoke", "--json"}, 2,
                   "positional words are refused (studio.usage.params); the grid, warm-ups, iterations and merge files go in --params"}};
    return c;
}

}  // namespace

void addBenchCommand(Registry& r) {
    CommandRow row{"bench run",
                   "headless benchmark of engines, MGL compile, analyze-all, critic, exports and the song pipeline (no song needed)",
                   nullptr,
                   false,
                   {0, 1, 2, 3, 5, 7},
                   cmdBenchRun};
    row.catalog = benchCatalog();
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
