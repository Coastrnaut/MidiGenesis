// MG-261 voice-leading descriptors: hand-built sonority fixtures (arithmetic shown), brute-force check of the
// minimal assignment cost, disagreement with the baseline smoothness metric, style-aware interpretation and
// unknown handling. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/metric_registry.h"

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

namespace {
const MetricValue* get(const std::vector<MetricValue>& v, const std::string& id) {
    for (auto& m : v) if (m.id == id) return &m;
    return nullptr;
}
double raw(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && !m->unknown ? m->raw : -1.0; }
double val(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && !m->unknown ? m->value : -1.0; }
bool unknown(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && m->unknown; }
const char* kIds[] = {"voice.assignment_cost", "voice.outer_contrary_motion", "voice.crossing_rate", "voice.spacing_wide_rate",
                      "voice.unresolved_tendency", "voice.parallel_perfect_rate"};

Composition blank() {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    return c;
}
// One track; each sonority lasts 480 ticks, sonority k starts at k * 480.
Composition chordsTrack(std::initializer_list<std::initializer_list<int>> sonorities, TrackRole role = TrackRole::Piano) {
    auto c = blank();
    Track t = fxTrack(c, role, 0);
    int k = 0;
    for (auto s : sonorities) {
        for (int p : s) fxNote(c, t, k * 480, 480, p);
        ++k;
    }
    c.tracks.push_back(t);
    return c;
}
// Exhaustive search over every ordered choice of distinct images (independent of the implementation).
double bruteForceCost(std::vector<int> a, std::vector<int> b) {
    auto norm = [](std::vector<int>& v) {
        for (auto& x : v) x = ((x % 12) + 12) % 12;
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
    };
    norm(a);
    norm(b);
    if (a.size() > b.size()) std::swap(a, b);
    auto d = [](int x, int y) { int k = std::abs(x - y) % 12; return std::min(k, 12 - k); };
    double best = 1e9;
    std::vector<int> perm = b;  // sorted -> next_permutation enumerates all orderings
    do {
        double cost = 0;
        for (std::size_t i = 0; i < a.size(); ++i) cost += d(a[i], perm[i]);
        for (std::size_t j = a.size(); j < perm.size(); ++j) {
            int nearest = 12;
            for (int x : a) nearest = std::min(nearest, d(x, perm[j]));
            cost += nearest;
        }
        best = std::min(best, cost);
    } while (std::next_permutation(perm.begin(), perm.end()));
    return best;
}
}  // namespace

class TestMetricVoice : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("voice"));
            QCOMPARE(int(s->category), int(MetricCategory::Harmony));
            QCOMPARE(int(s->kind), int(MetricKind::Descriptor));
            QVERIFY(!s->baseline);
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "voice"; }), std::ptrdiff_t(6));
        QVERIFY(metricCount() >= kBaselineMetricCount + 24);
    }
    void assignmentCostMatchesBruteForce() {
        // C E G -> C F A: C->C 0, E->F 1, G->A 2 = 3
        QCOMPARE(voiceLeadingAssignmentCost({0, 4, 7}, {0, 5, 9}).value(), 3.0);
        // same pitch classes in another register/order: 0 (octave and permutation invariant)
        QCOMPARE(voiceLeadingAssignmentCost({60, 64, 67, 72}, {76, 67, 48}).value(), 0.0);
        // C E G -> G B D F: best injective C->B 1, E->F 1, G->G 0 = 2; unmatched D is 2 from C and from E -> 4
        QCOMPARE(voiceLeadingAssignmentCost({0, 4, 7}, {7, 11, 2, 5}).value(), 4.0);
        QCOMPARE(voiceLeadingAssignmentCost({7, 11, 2, 5}, {0, 4, 7}).value(), 4.0);  // symmetric
        // tritone is the largest single displacement (6)
        QCOMPARE(voiceLeadingAssignmentCost({0}, {6}).value(), 6.0);
        QVERIFY(!voiceLeadingAssignmentCost({}, {0, 4, 7}).has_value());
        QVERIFY(!voiceLeadingAssignmentCost({1}, {}).has_value());
        // deterministic generated pairs, sizes 1..5: implementation == exhaustive search
        std::uint64_t s = 0x9e3779b97f4a7c15ULL;
        auto next = [&s]() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; };
        int checked = 0;
        for (int i = 0; i < 300; ++i) {
            std::vector<int> a, b;
            int na = 1 + int(next() % 5), nb = 1 + int(next() % 5);
            for (int k = 0; k < na; ++k) a.push_back(int(next() % 48) + 36);
            for (int k = 0; k < nb; ++k) b.push_back(int(next() % 48) + 36);
            auto got = voiceLeadingAssignmentCost(a, b);
            QVERIFY(got.has_value());
            QCOMPARE(got.value(), bruteForceCost(a, b));
            ++checked;
        }
        QCOMPARE(checked, 300);
    }
    void assignmentCostVsBaselineSmoothness() {
        // C4 E4 G4 -> E4 G4 C5 (first inversion, same chord) -> C4 F4 A4.
        // Baseline smoothness pairs sorted voices: |60-64|,|64-67|,|67-72| = 4,3,5 and |64-60|,|67-65|,|72-69| = 4,2,3;
        // mean 21/6 = 3.5 -> 1 - 3.5/12. Assignment cost: 0 (same pitch classes) and 3 -> raw 1.5, normalized 1.5/12.
        auto c = chordsTrack({{60, 64, 67}, {64, 67, 72}, {60, 65, 69}});
        auto all = computeAllMetrics(c);
        QVERIFY(std::abs(val(all, "harmony.voice_leading_smoothness") - (1.0 - 3.5 / 12)) < 1e-12);
        QVERIFY(std::abs(raw(all, "voice.assignment_cost") - 1.5) < 1e-12);
        QVERIFY(std::abs(val(all, "voice.assignment_cost") - 1.5 / 12) < 1e-12);
        QVERIFY(std::abs(get(all, "voice.assignment_cost")->confidence - 2.0 / 32) < 1e-15);
        // the inversion alone: baseline sees 4 semitones of motion, the assignment cost 0
        auto inv = computeAllMetrics(chordsTrack({{60, 64, 67}, {64, 67, 72}}));
        QVERIFY(std::abs(val(inv, "harmony.voice_leading_smoothness") - (1.0 - 4.0 / 12)) < 1e-12);
        QCOMPARE(raw(inv, "voice.assignment_cost"), 0.0);
    }
    void outerContraryAndParallels() {
        // two voices (bass, soprano):
        // S0 48/76 -> S1 50/74  +2/-2 contrary       ; interval 28%12=4 -> 24%12=0, both move: counted, not parallel
        // S1 -> S2 52/79        +2/+5 similar        ; 0 -> 3: counted, not parallel
        // S2 -> S3 55/74        +3/-5 contrary       ; 3 -> 7: counted, not parallel
        // S3 -> S4 57/76        +2/+2 similar        ; 7 -> 7 same direction: parallel (compound) fifth
        // S4 -> S5 57/77        bass static          ; outer not counted, voice pair not counted
        // outer contrary = 2/4; parallel perfect = 1/4
        auto m = computeExtendedMetrics(chordsTrack({{48, 76}, {50, 74}, {52, 79}, {55, 74}, {57, 76}, {57, 77}}));
        QVERIFY(std::abs(raw(m, "voice.outer_contrary_motion") - 0.5) < 1e-12);
        QVERIFY(std::abs(raw(m, "voice.parallel_perfect_rate") - 0.25) < 1e-12);
        QVERIFY(std::abs(get(m, "voice.outer_contrary_motion")->confidence - 4.0 / 32) < 1e-15);
        // three voices C E G -> D F A all rising: pairs (0,1) 4->3, (0,2) 7->7 parallel fifth, (1,2) 3->4 -> 1/3
        auto three = computeExtendedMetrics(chordsTrack({{60, 64, 67}, {62, 65, 69}}));
        QVERIFY(std::abs(raw(three, "voice.parallel_perfect_rate") - 1.0 / 3) < 1e-12);
        // parallel octave
        QCOMPARE(raw(computeExtendedMetrics(chordsTrack({{48, 60}, {50, 62}})), "voice.parallel_perfect_rate"), 1.0);
        // contrary octaves are not parallel: 48/72 -> 50/62 (0 -> 0 but opposite directions)
        QCOMPARE(raw(computeExtendedMetrics(chordsTrack({{48, 72}, {50, 62}})), "voice.parallel_perfect_rate"), 0.0);
        // unequal sonority sizes are not compared for parallels -> unknown
        QVERIFY(unknown(computeExtendedMetrics(chordsTrack({{60, 67}, {62, 66, 69}})), "voice.parallel_perfect_rate"));
    }
    void crossingRate() {
        // Piano C4 E4 G4 at onsets 0, 480, 960, 1440 (median 64); Lead 72 74 65 76 (median 72).
        // At 960 the piano top (67) is above the lead (65): 1 crossing of 4 observations.
        auto c = blank();
        Track piano = fxTrack(c, TrackRole::Piano, 1), lead = fxTrack(c, TrackRole::Lead, 0);
        const int mel[] = {72, 74, 65, 76};
        for (int k = 0; k < 4; ++k) {
            for (int p : {60, 64, 67}) fxNote(c, piano, k * 480, 480, p);
            fxNote(c, lead, k * 480, 480, mel[k]);
        }
        c.tracks.push_back(piano);
        c.tracks.push_back(lead);
        QVERIFY(std::abs(raw(computeExtendedMetrics(c), "voice.crossing_rate") - 0.25) < 1e-12);
        // add a bass (median 36) sounding throughout: 8 more observations, no crossing -> 1/12
        Track bass = fxTrack(c, TrackRole::Bass, 2);
        fxNote(c, bass, 0, 1920, 36);
        c.tracks.push_back(bass);
        auto m = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(m, "voice.crossing_rate") - 1.0 / 12) < 1e-12);
        QVERIFY(std::abs(get(m, "voice.crossing_rate")->confidence - 12.0 / 64) < 1e-15);
        // close but ordered parts: lead G#4 a semitone above the piano top -> register collision, but no crossing
        auto near = blank();
        Track p2 = fxTrack(near, TrackRole::Piano, 1), l2 = fxTrack(near, TrackRole::Lead, 0);
        for (int p : {60, 64, 67}) fxNote(near, p2, 0, 480, p);
        fxNote(near, l2, 0, 480, 68);
        near.tracks.push_back(p2);
        near.tracks.push_back(l2);
        auto n = computeAllMetrics(near);
        QVERIFY(val(n, "arrangement.register_collisions") > 0.0);
        QCOMPARE(raw(n, "voice.crossing_rate"), 0.0);
    }
    void spacingWideRate() {
        // A 48 60 64 67: upper gaps 4,3            -> close (bass gap 12 is not an upper gap)
        // B 36 60 64 67: bass gap 24 ignored       -> close
        // C 48 60 76 79: upper gaps 16,3           -> wide
        // D 48 52 55 72: upper gaps 3,17           -> wide
        // E 60 64: fewer than three pitches        -> not counted
        auto m = computeExtendedMetrics(chordsTrack({{48, 60, 64, 67}, {36, 60, 64, 67}, {48, 60, 76, 79}, {48, 52, 55, 72}, {60, 64}}));
        QVERIFY(std::abs(raw(m, "voice.spacing_wide_rate") - 0.5) < 1e-12);
        QVERIFY(std::abs(get(m, "voice.spacing_wide_rate")->confidence - 4.0 / 32) < 1e-15);
    }
    void unresolvedTendencyTones() {
        // C major; chords I (bar 0), G7 (bar 1), I (bar 2). Lead quarters:
        // t0 B4 leading tone -> C5 (+1) resolved     t480 C5
        // t960 B4 leading tone -> A4 (-2) unresolved t1440 A4
        // t1920 F5 = seventh of G7 -> E5 (-1) resolved t2400 E5
        // t2880 B5 leading tone -> C6 resolved       t3360 C6
        // t3840 B4 final note: excluded
        // -> 1 unresolved of 4
        auto c = blank();
        for (int b = 0; b < 3; ++b) {
            const char* r = b == 1 ? "V7" : "I";
            auto ch = theory::romanToChord(r, c.key).value();
            c.chords.push_back({c.timeMap.barToTick(b), 1920, ch.symbol(), r, ch.root, ch.pitchClasses(), -1, false});
        }
        QCOMPARE(c.chords[1].pitchClasses.size(), std::size_t(4));
        Track t = fxTrack(c, TrackRole::Lead, 0);
        const int p[] = {71, 72, 71, 69, 77, 76, 83, 84, 71};
        for (int i = 0; i < 9; ++i) fxNote(c, t, i * 480, 480, p[i]);
        c.tracks.push_back(t);
        auto m = computeExtendedMetrics(c);
        QVERIFY(std::abs(raw(m, "voice.unresolved_tendency") - 0.25) < 1e-12);
        QVERIFY(std::abs(get(m, "voice.unresolved_tendency")->confidence - 4.0 / 16) < 1e-15);
        // without a chord map only the leading-tone rule applies: 1 unresolved of 3
        c.chords.clear();
        QVERIFY(std::abs(raw(computeExtendedMetrics(c), "voice.unresolved_tendency") - 1.0 / 3) < 1e-12);
        // A minor: G#4 -> A4 resolved; G4 (subtonic) is not a tendency tone; G#4 -> F#4 unresolved -> 1/2
        auto mi = blank();
        mi.key = {9, "minor"};
        Track u = fxTrack(mi, TrackRole::Lead, 0);
        const int q[] = {68, 69, 67, 65, 68, 66};
        for (int i = 0; i < 6; ++i) fxNote(mi, u, i * 480, 480, q[i]);
        mi.tracks.push_back(u);
        QVERIFY(std::abs(raw(computeExtendedMetrics(mi), "voice.unresolved_tendency") - 0.5) < 1e-12);
    }
    void transpositionInvariance() {
        auto c = fxCMajorSong();
        auto d = c;
        d.key.tonic = 3;
        for (auto& ch : d.chords) { ch.root = theory::pc(ch.root + 3); for (auto& x : ch.pitchClasses) x = theory::pc(x + 3); }
        for (auto& t : d.tracks) for (auto& n : t.notes) n.pitch += 3;
        auto a = computeExtendedMetrics(c), b = computeExtendedMetrics(d);
        for (const char* id : kIds) {
            QCOMPARE(unknown(a, id), unknown(b, id));
            QVERIFY2(std::abs(raw(a, id) - raw(b, id)) < 1e-12, id);
        }
        QVERIFY(!unknown(a, "voice.assignment_cost"));
        QVERIFY(!unknown(a, "voice.crossing_rate"));
    }
    void styleAwareInterpretation() {
        auto names = styleNames();
        for (const char* s : {"common_practice", "pop_rock", "electronic"}) QVERIFY2(std::find(names.begin(), names.end(), s) != names.end(), s);
        QVERIFY(std::is_sorted(names.begin(), names.end()));
        QVERIFY(std::adjacent_find(names.begin(), names.end()) == names.end());
        for (const auto& t : styleTargets()) {
            QVERIFY2(findMetricSpec(t.metricId) != nullptr, t.metricId.c_str());
            QVERIFY(t.low >= 0.0 && t.low <= t.high && t.high <= 1.0);
            QVERIFY(!t.rationale.empty());
        }
        for (const char* id : kIds)
            for (const char* s : {"common_practice", "pop_rock", "electronic"}) QVERIFY2(findStyleTarget(s, id).has_value(), id);
        MetricValue par{"voice.parallel_perfect_rate", 0.5, "share", 0.5, 1.0, false, ""};
        QCOMPARE(int(interpretMetric(par, "common_practice")), int(TargetFit::Above));
        QCOMPARE(int(interpretMetric(par, "pop_rock")), int(TargetFit::Within));
        // unregistered style -> registry advisory range
        auto* spec = findMetricSpec("voice.parallel_perfect_rate");
        QCOMPARE(int(interpretMetric(par, "no_such_style")), int(par.value > spec->targetHigh ? TargetFit::Above : par.value < spec->targetLow ? TargetFit::Below : TargetFit::Within));
        QCOMPARE(int(interpretMetric(par, "no_such_style")), int(TargetFit::Above));
        MetricValue contrary{"voice.outer_contrary_motion", 0.1, "share", 0.1, 1.0, false, ""};
        QCOMPARE(int(interpretMetric(contrary, "common_practice")), int(TargetFit::Below));
        MetricValue unk{"voice.parallel_perfect_rate", 0.0, "share", 0.0, 0.0, true, "unknown: x"};
        QCOMPARE(int(interpretMetric(unk, "pop_rock")), int(TargetFit::Unknown));
        MetricValue bogus{"no.such_metric", 0.5, "", 0.5, 1.0, false, ""};
        QCOMPARE(int(interpretMetric(bogus, "pop_rock")), int(TargetFit::Unknown));
        QCOMPARE(targetFitName(TargetFit::Within), std::string("within"));
        // style source and value independence
        auto c = fxCMajorSong();
        QCOMPARE(styleFrom(c), std::string());
        auto before = computeAllMetrics(c);
        c.metadata["analysis.style"] = "pop_rock";
        QCOMPARE(styleFrom(c), std::string("pop_rock"));
        auto after = computeAllMetrics(c);
        QCOMPARE(before.size(), after.size());
        for (std::size_t i = 0; i < before.size(); ++i) {
            QCOMPARE(before[i].raw, after[i].raw);
            QCOMPARE(before[i].value, after[i].value);
        }
    }
    void unknownHandling() {
        for (const char* id : kIds) {
            QVERIFY2(unknown(computeExtendedMetrics(fxEmpty()), id), id);
            QVERIFY2(unknown(computeExtendedMetrics(fxDrumsOnly()), id), id);
        }
        // a monophonic line without tendency tones: everything unknown
        auto mono = chordsTrack({{72}, {74}, {76}, {77}}, TrackRole::Lead);
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(mono), id), id);
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(fxSingleNote()), id), id);
        // one chordal track: no pair of parts -> crossing unknown, chord descriptors known
        auto one = computeExtendedMetrics(chordsTrack({{60, 64, 67}, {62, 65, 69}, {60, 64, 67}}));
        QVERIFY(unknown(one, "voice.crossing_rate"));
        QVERIFY(!unknown(one, "voice.assignment_cost"));
        QVERIFY(get(one, "voice.crossing_rate")->explanation.rfind("unknown:", 0) == 0);
        // identical repeated sonorities are not transitions
        QVERIFY(unknown(computeExtendedMetrics(chordsTrack({{60, 64, 67}, {60, 64, 67}})), "voice.assignment_cost"));
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_voice, TestMetricVoice)
#include "test_metric_voice.moc"
