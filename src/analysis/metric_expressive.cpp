// MG-268 expressive descriptors: dynamics tied to the melodic contour, bar-level (macro) dynamic range,
// articulation level, tempo-map deviation, phrase-final lengthening and the consistency of accent patterns.
// Vocabulary from the KTH performance rule system (Friberg, Bresin & Sundberg 2006, register S026: phrasing,
// articulation, final lengthening, accents) and Todd 1992 (S027, phrase-level dynamics); these descriptors
// only measure existing notes and the tempo map. MIDI velocity is a control value, not perceived loudness.
// Missing data: when every velocity a velocity-based descriptor considers is identical (no dynamics
// recorded), it reports unknown rather than 0. Independent implementation; Qt-free.
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iterator>
#include <map>
#include <set>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {
const char* kConstant = "constant velocity: no dynamics recorded";

MetricSpec exprSpec(std::string id, std::string formula, std::string units, std::string direction, double lo, double hi, std::string scope,
                    std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Expression;
    s.family = "expressive";
    s.version = 1;
    s.baseline = false;
    s.kind = MetricKind::Descriptor;
    s.formula = std::move(formula);
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = std::move(scope);
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = "tests/unit/test_metric_expressive.cpp dynamics, articulation, tempo, phrase-end and missing-data fixtures; reference fixtures; oracle tests/oracles/metric_family";
    return s;
}
std::string fmt(double v) { return std::to_string(v).substr(0, 6); }
bool allEqual(const std::vector<int>& v) { return std::adjacent_find(v.begin(), v.end(), std::not_equal_to<>()) == v.end(); }
}  // namespace

namespace detail {

std::vector<MetricSpec> expressiveSpecs() {
    const std::string cv = "; unknown with constant velocity (no dynamics recorded)";
    return {
        exprSpec("expressive.velocity_contour_correlation", "Pearson(pitch, velocity) over the melody-line notes; normalized = (r + 1) / 2", "correlation -1..1",
                 "loudness rises more with the melodic line (negative: louder when lower)", 0.4, 0.9,
                 "melody line (MG-617: all Lead-role tracks merged, else all non-bass theme tracks, else the highest-mean pitched track; top note per onset)", "min(1, notes / 64)",
                 "fewer than 3 melody notes, constant pitch" + cv, "shared-input: expression.velocity_arc"),
        exprSpec("expressive.dynamic_range",
                 "per bar (bar of the onset) mean velocity of pitched notes (not drums/percussion, duration > 0) starting in it; raw = max - min over bars with such notes; normalized = raw / 127",
                 "velocity steps", "the bar-to-bar dynamic level moves over a wider range (terraced or swelling dynamics)", 0.05, 0.4, "bars (pitched notes)",
                 "min(1, bars / 16)", "fewer than 2 bars with pitched notes" + cv, "shared-input: expression.velocity_range"),
        exprSpec("expressive.articulation_ratio",
                 "per pitched track, each note with a later distinct onset in its track: min(1, duration / (next onset - start)); raw = mean", "gate ratio 0..1",
                 "notes are held for more of the time to the next onset (legato; lower = staccato)", 0.5, 1.0, "track (pitched)", "min(1, ratios / 64)",
                 "no pitched note with a later onset in its track", "shared-input: expression.articulation_variety"),
        exprSpec("expressive.tempo_deviation",
                 "E = end of the last note (duration > 0); tempo segments of the tempo map clipped to [0, E), BPM at each segment start; mean = tick-weighted mean BPM; raw = tick-weighted mean |BPM - mean| / mean; normalized = min(1, raw / 0.2)",
                 "relative deviation", "the tempo map departs further from its average tempo", 0.0, 0.25, "song (tempo map)", "1.0 (the tempo map is complete; a single tempo is a steady declared tempo)",
                 "no note", "independent"),
        exprSpec("expressive.phrase_end_lengthening",
                 "melody phrases (MG-266 rule: rests of at least one beat); per phrase with >= 3 notes: last duration / mean duration of the other notes; raw = mean; normalized = min(1, raw / 4)",
                 "ratio", "phrase-final notes are held longer relative to the rest of the phrase", 0.25, 0.75, "phrase (melody line)", "min(1, phrases / 16)",
                 "no phrase with at least 3 notes", "shared-input: form.phrase_length_entropy"),
        exprSpec("expressive.accent_consistency",
                 "positions (numerator, denominator, sixteenth slot) on the MG-263 grid (declared swing); notes of all tracks (duration > 0) at positions with >= 2 notes; raw = 1 - SS_within(velocity by position) / SS_total",
                 "share of velocity variance", "accent patterns repeat more consistently at the same bar positions (whatever the meter)", 0.3, 0.9,
                 "song (all tracks)", "min(1, notes / 64)", "no position with 2 or more notes" + cv, "shared-input: rhythm.metric_accent_alignment"),
    };
}

std::vector<MetricValue> computeExpressiveMetrics(const Composition& c) {
    if (core::guardMetricFamily("expressive")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = expressiveSpecs();

    // 1 velocity contour correlation (melody line)
    {
        std::vector<Note> line;
        for (const auto& n : melodyLineOf(c)) if (n.duration > 0) line.push_back(n);
        std::vector<int> vel, pit;
        for (const auto& n : line) { vel.push_back(n.velocity); pit.push_back(n.pitch); }
        if (line.size() < 3) out.push_back(unknownValue(specs[0], "fewer than 3 melody notes"));
        else if (allEqual(vel)) out.push_back(unknownValue(specs[0], kConstant));
        else if (allEqual(pit)) out.push_back(unknownValue(specs[0], "constant pitch: no melodic contour"));
        else {
            double mx = 0, my = 0;
            for (std::size_t i = 0; i < line.size(); ++i) { mx += pit[i]; my += vel[i]; }
            mx /= double(line.size());
            my /= double(line.size());
            double sxy = 0, sxx = 0, syy = 0;
            for (std::size_t i = 0; i < line.size(); ++i) {
                sxy += (pit[i] - mx) * (vel[i] - my);
                sxx += (pit[i] - mx) * (pit[i] - mx);
                syy += (vel[i] - my) * (vel[i] - my);
            }
            const double r = sxy / std::sqrt(sxx * syy);
            out.push_back(knownValue(specs[0], r, (r + 1.0) / 2.0, confidenceFor(line.size(), 64), "pitch-velocity correlation " + fmt(r) + " over " + std::to_string(line.size()) + " melody notes"));
        }
    }
    // 2 dynamic range (bar means of pitched notes)
    {
        std::map<int, std::pair<double, int>> bars;
        std::vector<int> vel;
        for (const auto& t : c.tracks) {
            if (!isPitched(t)) continue;
            for (const auto& n : t.notes) {
                if (n.duration <= 0) continue;
                auto& b = bars[c.timeMap.tickToBar(std::max<Tick>(0, n.start)).bar];
                b.first += n.velocity;
                b.second += 1;
                vel.push_back(n.velocity);
            }
        }
        if (bars.size() < 2) out.push_back(unknownValue(specs[1], "fewer than 2 bars with pitched notes"));
        else if (allEqual(vel)) out.push_back(unknownValue(specs[1], kConstant));
        else {
            double lo = 1e9, hi = -1e9;
            for (auto& [bar, e] : bars) { const double m = e.first / e.second; lo = std::min(lo, m); hi = std::max(hi, m); }
            out.push_back(knownValue(specs[1], hi - lo, (hi - lo) / 127.0, confidenceFor(bars.size(), 16),
                                     "bar mean velocity from " + fmt(lo) + " to " + fmt(hi) + " over " + std::to_string(bars.size()) + " bars"));
        }
    }
    // 3 articulation ratio
    {
        double sum = 0;
        std::size_t n = 0;
        for (const auto& t : c.tracks) {
            if (!isPitched(t)) continue;
            std::set<Tick> onsets;
            for (const auto& x : t.notes) if (x.duration > 0) onsets.insert(x.start);
            for (const auto& x : t.notes) {
                if (x.duration <= 0) continue;
                auto it = onsets.upper_bound(x.start);
                if (it == onsets.end()) continue;
                sum += std::min(1.0, double(x.duration) / double(*it - x.start));
                ++n;
            }
        }
        if (n == 0) out.push_back(unknownValue(specs[2], "no pitched note with a later onset in its track"));
        else out.push_back(knownValue(specs[2], sum / double(n), sum / double(n), confidenceFor(n, 64), "mean gate ratio " + fmt(sum / double(n)) + " over " + std::to_string(n) + " notes"));
    }
    // 4 tempo deviation (tick-weighted over [0, end of last note))
    {
        Tick end = 0;
        bool any = false;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (n.duration > 0) { any = true; end = std::max(end, n.start + n.duration); }
        if (!any || end <= 0) out.push_back(unknownValue(specs[3], "no note"));
        else {
            std::set<Tick> cuts = {0, end};
            for (const auto& tc : c.timeMap.tempos()) if (tc.tick > 0 && tc.tick < end) cuts.insert(tc.tick);
            std::vector<std::pair<double, double>> seg;  // (length, bpm)
            for (auto it = cuts.begin(); std::next(it) != cuts.end(); ++it) seg.push_back({double(*std::next(it) - *it), c.timeMap.bpmAt(*it)});
            double mean = 0;
            for (auto& [len, bpm] : seg) mean += len * bpm;
            mean /= double(end);
            double dev = 0;
            for (auto& [len, bpm] : seg) dev += len * std::abs(bpm - mean);
            const double r = dev / double(end) / mean;
            out.push_back(knownValue(specs[3], r, r / 0.2, 1.0,
                                     seg.size() == 1 ? "single tempo " + fmt(mean) + " BPM (steady)" : "mean tempo " + fmt(mean) + " BPM, relative deviation " + fmt(r) + " over " + std::to_string(seg.size()) + " segments"));
        }
    }
    // 5 phrase-end lengthening
    {
        double sum = 0;
        std::size_t n = 0;
        for (const auto& ph : melodyPhrases(c)) {
            if (ph.size() < 3) continue;
            double others = 0;
            for (std::size_t i = 0; i + 1 < ph.size(); ++i) others += double(ph[i].duration);
            others /= double(ph.size() - 1);
            sum += double(ph.back().duration) / others;
            ++n;
        }
        if (n == 0) out.push_back(unknownValue(specs[4], "no melody phrase with at least 3 notes"));
        else out.push_back(knownValue(specs[4], sum / double(n), sum / double(n) / 4.0, confidenceFor(n, 16),
                                      "phrase-final notes " + fmt(sum / double(n)) + " x the other notes over " + std::to_string(n) + " phrases"));
    }
    // 6 accent consistency (eta squared of velocity by grid position)
    {
        const SixteenthGrid g = makeSixteenthGrid(c, rhythmSettingsFrom(c));
        std::map<std::array<int, 3>, std::vector<int>> pos;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) {
                if (n.duration <= 0) continue;
                auto [bi, slot] = g.where(g.slotOf(n.start));
                pos[{g.bars[bi].num, g.bars[bi].den, slot}].push_back(n.velocity);
            }
        std::vector<int> all;
        double within = 0;
        for (auto& [k, v] : pos) {
            if (v.size() < 2) continue;
            double m = 0;
            for (int x : v) m += x;
            m /= double(v.size());
            for (int x : v) within += (x - m) * (x - m);
            all.insert(all.end(), v.begin(), v.end());
        }
        if (all.empty()) out.push_back(unknownValue(specs[5], "no bar position with 2 or more notes"));
        else if (allEqual(all)) out.push_back(unknownValue(specs[5], kConstant));
        else {
            double m = 0;
            for (int x : all) m += x;
            m /= double(all.size());
            double total = 0;
            for (int x : all) total += (x - m) * (x - m);
            const double r = 1.0 - within / total;
            out.push_back(knownValue(specs[5], r, r, confidenceFor(all.size(), 64), "bar position explains " + fmt(r) + " of the velocity variance of " + std::to_string(all.size()) + " notes"));
        }
    }
    return out;
}

}  // namespace detail

std::vector<MetricValue> computeExpressiveDescriptors(const Composition& c) { return detail::computeExpressiveMetrics(c); }

}  // namespace mg::analysis
