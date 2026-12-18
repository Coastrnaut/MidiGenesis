// MG-3527 Qt-free check: four baseline metrics report unknown, with a reason, when their input is missing
// (mg.metrics.v2), keep their legacy value and confidence stored, and composites leave them out.
//  - US1: one planted song per metric (the reference fixtures and small planted songs): unknown, the fixed reason, the
//    stored legacy value and confidence; a song with the input measured is unchanged (not unknown).
//  - US2: composites list the unknown ids in `excluded` and renormalise; an all-unknown composite has coverage 0. The
//    migration table prints, per weight profile and planted song, the v1 composite (the four flags read as known, as
//    under mg.metrics.v1) beside the v2 composite.
//  - US3: a metric limited by a cap states the measured scope in its detail ("(first N of M <unit>)"), value unchanged.
// Usage: metric_unknown_inputs_check ; prints "metric_unknown_inputs_check: OK" on success.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/metric_registry.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

struct Case {
    const char* song;
    Composition c;
    const char* id;
    double legacy;
    double confidence;
    const char* reason;
};

const MetricResult* metric(const std::vector<MetricResult>& r, const std::string& id) {
    for (const auto& m : r) if (m.id == id) return &m;
    return nullptr;
}

// Two pitched tracks, one note each, never sounding together: no two different pitches sound together.
Composition apart() {
    Composition c = testfx::fxBase(2);
    Track a = testfx::fxTrack(c, TrackRole::Lead, 0), b = testfx::fxTrack(c, TrackRole::Bass, 1);
    for (int i = 0; i < 4; ++i) testfx::fxNote(c, a, Tick(i) * 960, 480, 72 + i);
    for (int i = 0; i < 4; ++i) testfx::fxNote(c, b, Tick(i) * 960 + 480, 480, 40 + i);
    c.tracks.push_back(a);
    c.tracks.push_back(b);
    return c;
}

// US3 planted songs past a cap. Every bar has one lead note, and a held pad note spans the whole song.
Composition longSong(int bars, int notesPerBar) {
    Composition c = testfx::fxBase(bars);
    Track lead = testfx::fxTrack(c, TrackRole::Lead, 0), pad = testfx::fxTrack(c, TrackRole::Pad, 1);
    const Tick step = Tick(1920 / notesPerBar);
    for (int b = 0; b < bars; ++b)
        for (int k = 0; k < notesPerBar; ++k) testfx::fxNote(c, lead, Tick(b) * 1920 + Tick(k) * step, step / 2, 60 + ((b * notesPerBar + k) % 7) * 2);
    testfx::fxNote(c, pad, 0, Tick(bars) * 1920, 48);
    c.tracks.push_back(lead);
    c.tracks.push_back(pad);
    return c;
}
const MetricValue* value(const std::vector<MetricValue>& r, const std::string& id) {
    for (const auto& m : r) if (m.id == id) return &m;
    return nullptr;
}

bool contains(const std::vector<std::string>& v, const std::string& s) {
    for (const auto& x : v) if (x == s) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN(metric_unknown_inputs_check) {
    const std::set<std::string> four = {"harmony.dissonance_rate", "melody.leap_recovery", "rhythm.accent_alignment", "arrangement.role_separation"};
    CHECK(std::string(kMetricSchemaVersion) == "mg.metrics.v2");
    for (const auto& id : four) {
        const auto* spec = findMetricSpec(id);
        CHECK_MSG(spec && spec->version == 2, id);
    }

    // ---- US1: one planted song per metric ----
    std::vector<Case> cases = {
        {"single_note", testfx::fxSingleNote(), "harmony.dissonance_rate", 0.0, 0.2, "unknown: no two different pitches sound together"},
        {"apart", apart(), "harmony.dissonance_rate", 0.0, 0.2, "unknown: no two different pitches sound together"},
        {"dissonant_cluster", testfx::fxDissonantCluster(), "melody.leap_recovery", 1.0, 0.3, "unknown: no leaps larger than a major third"},
        {"drums_only", testfx::fxDrumsOnly(), "rhythm.accent_alignment", 0.5, 0.2, "unknown: onsets only on or only off beats"},
        {"single_note", testfx::fxSingleNote(), "arrangement.role_separation", 1.0, 0.2, "unknown: fewer than two pitched tracks with notes"},
    };
    std::set<std::string> covered;
    for (const auto& k : cases) {
        const auto r = computeMetrics(k.c);
        const auto* m = metric(r, k.id);
        const std::string what = std::string(k.song) + " " + k.id;
        CHECK_MSG(m && m->unknown, what);
        CHECK_MSG(m->value == k.legacy && std::fabs(m->confidence - k.confidence) < 1e-12, what);
        CHECK_MSG(m->explanation.rfind(k.reason, 0) == 0, what + ": " + m->explanation);
        covered.insert(k.id);
    }
    CHECK(covered == four);
    // A song where every input is present: none of the four is unknown, and nothing reads "unknown:".
    {
        const auto r = computeMetrics(testfx::fxReferenceTrance());
        for (const auto& id : four) {
            const auto* m = metric(r, id);
            CHECK_MSG(m && !m->unknown && m->explanation.rfind("unknown:", 0) != 0, id);
        }
    }

    // ---- Legacy readers (lead option a): computeMetricsLegacyV1 reports the four as v1 did ----
    {
        const std::pair<const char*, const char*> v1Detail[] = {
            {"harmony.dissonance_rate", "no simultaneous pitch pairs"}, {"arrangement.role_separation", "single pitched track"}};
        const auto song = testfx::fxSingleNote();
        const auto v2 = computeMetrics(song), v1 = computeMetricsLegacyV1(song);
        CHECK(v1.size() == v2.size());
        for (std::size_t i = 0; i < v1.size(); ++i) {
            CHECK(v1[i].id == v2[i].id && v1[i].value == v2[i].value && v1[i].confidence == v2[i].confidence);
            if (v2[i].unknown && four.count(v2[i].id) && v2[i].confidence > 0) {
                CHECK_MSG(!v1[i].unknown, v1[i].id);
                bool named = false;
                for (const auto& [id, detail] : v1Detail) if (v1[i].id == id) { CHECK_MSG(v1[i].explanation == detail, v1[i].explanation); named = true; }
                CHECK_MSG(named, v1[i].id);
            } else {
                CHECK_MSG(v1[i].unknown == v2[i].unknown && v1[i].explanation == v2[i].explanation, v1[i].id);
            }
        }
    }

    // ---- US2: composites leave the unknown metrics out; the v1 -> v2 migration table ----
    std::vector<std::pair<std::string, Composition>> songs = {
        {"single_note", testfx::fxSingleNote()}, {"drums_only", testfx::fxDrumsOnly()},
        {"c_major_song", testfx::fxCMajorSong()}, {"dissonant_cluster", testfx::fxDissonantCluster()},
        {"syncopated_expressive", testfx::fxSyncopatedExpressive()}, {"apart", apart()}};
    std::vector<WeightProfile> profiles = genreWeightProfiles();
    for (const auto& p : extraWeightProfiles()) profiles.push_back(p);
    std::printf("migration (mg.metrics.v1 -> v2): profile song v1_score v1_coverage v2_score v2_coverage newly_excluded\n");
    int moved = 0, rows = 0;
    for (const auto& p : profiles) {
        for (const auto& [name, c] : songs) {
            const auto v2 = computeMetrics(c);
            auto v1 = v2;  // under v1 the four fallbacks were known values; the stored legacy values are those values
            std::vector<std::string> flipped;
            for (auto& m : v1)
                if (four.count(m.id) && m.unknown && m.explanation.find("unknown: ") == 0 && m.confidence > 0) {
                    m.unknown = false;
                    flipped.push_back(m.id);
                }
            const auto a = compositeScore(v1, p), b = compositeScore(v2, p);
            std::string newly;
            for (const auto& id : flipped) {
                if (!p.weights.count(id) || p.weights.at(id) <= 0) continue;
                CHECK_MSG(contains(b.excluded, id) && !contains(a.excluded, id), p.name + " " + name + " " + id);
                newly += (newly.empty() ? "" : ",") + id;
            }
            if (newly.empty()) {
                CHECK_MSG(a.score == b.score && a.coverage == b.coverage, p.name + " " + name);
            } else {
                CHECK_MSG(b.coverage < a.coverage, p.name + " " + name);
                ++moved;
                std::printf("migration %s %s %.17g %.17g %.17g %.17g %s\n", p.name.c_str(), name.c_str(), a.score, a.coverage, b.score, b.coverage, newly.c_str());
            }
            ++rows;
        }
    }
    CHECK(moved > 0);
    std::printf("migration: %d of %d (profile, song) composites moved; every other one is unchanged\n", moved, rows);
    // Two unknown weighted metrics: both listed, the rest renormalised over the known weight.
    {
        WeightProfile p{"two", {{"harmony.dissonance_rate", 1.0}, {"arrangement.role_separation", 1.0}, {"harmony.scale_alignment", 2.0}}, {}, "authored"};
        const auto r = computeMetrics(testfx::fxSingleNote());
        const auto s = compositeScore(r, p);
        CHECK(contains(s.excluded, "harmony.dissonance_rate") && contains(s.excluded, "arrangement.role_separation"));
        const auto* sa = metric(r, "harmony.scale_alignment");
        CHECK(sa && !sa->unknown);
        CHECK(std::fabs(s.coverage - 0.5) < 1e-12 && std::fabs(s.score - sa->value) < 1e-12);
    }
    // Every weighted metric unknown: coverage 0 and all ids excluded.
    {
        WeightProfile p{"all", {{"harmony.dissonance_rate", 1.0}, {"arrangement.role_separation", 1.0}}, {}, "authored"};
        const auto s = compositeScore(computeMetrics(testfx::fxSingleNote()), p);
        CHECK(s.coverage == 0.0 && s.excluded.size() == 2);
    }
    // ---- US3: caps state their measured scope ----
    {
        const auto shortR = computeAllMetrics(longSong(8, 4));
        for (const char* id : {"rhythm.pattern_similarity", "interval.longest_repeat", "texture.empty_beat_rate", "texture.active_track_variance", "arrangement.polyphony"}) {
            const auto* m = value(shortR, id);
            CHECK_MSG(m && !m->unknown && m->explanation.find("(first ") == std::string::npos, id);
        }
        // 1100 bars x 4 notes: 1100 bars with onsets (cap 256), 4399 intervals (cap 4096), 4400 beat samples (cap 4096).
        const auto longR = computeAllMetrics(longSong(1100, 4));
        const std::pair<const char*, const char*> notes[] = {
            {"rhythm.pattern_similarity", "(first 256 of 1100 bars)"}, {"interval.longest_repeat", "(first 4096 of 4399 intervals)"},
            {"arrangement.polyphony", "(first 4096 of 4400 samples)"}};
        for (const auto& [id, note] : notes) {
            const auto* m = value(longR, id);
            CHECK_MSG(m && m->explanation.find(note) != std::string::npos, std::string(id) + ": " + (m ? m->explanation : "missing"));
        }
        // 16500 bars of 4/4 = 66000 beats (cap 65536), one held note.
        Composition held = testfx::fxBase(16500);
        Track pad = testfx::fxTrack(held, TrackRole::Pad, 0);
        testfx::fxNote(held, pad, 0, Tick(16500) * 1920, 48);
        held.tracks.push_back(pad);
        const auto tex = computeTextureDescriptors(held);
        for (const char* id : {"texture.empty_beat_rate", "texture.active_track_variance"}) {
            const auto* m = value(tex, id);
            CHECK_MSG(m && m->explanation.find("(first 65536 of 66000 beats)") != std::string::npos, std::string(id) + ": " + (m ? m->explanation : "missing"));
        }
    }
    std::printf("metric_unknown_inputs_check: OK\n");
    return 0;
}
