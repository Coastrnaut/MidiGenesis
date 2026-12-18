// MG-259 interval descriptors. Monophonic policy (documented, identical to the baseline melody metrics; MG-617):
// the melody line merges all Lead-role tracks, else all non-bass theme tracks, else the non-empty pitched track with
// the highest mean pitch; it is monophonized by keeping the highest note per onset. Intervals iv[k] = pitch[k+1] - pitch[k] in semitones.
// Each metric is distinct from the baseline melody metrics (see docs/lab/engineering/metrics-studies/round2-families.md).
#include <algorithm>
#include <cmath>
#include <map>

#include "metric_families.h"
#include "midigenesis/analysis/analysis.h"

namespace mg::analysis {

// ---------------- MG-617 whole-song melody line ----------------
namespace {
std::vector<const Track*> melodyTracks(const Composition& c, MelodySourceKind& kind) {
    std::vector<const Track*> out;
    for (const auto& t : c.tracks)
        if (detail::isPitched(t) && !t.notes.empty() && t.role == TrackRole::Lead) out.push_back(&t);
    if (!out.empty()) { kind = MelodySourceKind::Lead; return out; }
    for (const auto& t : c.tracks)
        if (detail::isPitched(t) && !t.notes.empty() && t.role != TrackRole::Bass &&
            std::any_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return !n.motifId.empty(); }))
            out.push_back(&t);
    if (!out.empty()) { kind = MelodySourceKind::Theme; return out; }
    const Track* best = nullptr;
    double bestMean = -1;
    for (const auto& t : c.tracks) {
        if (!detail::isPitched(t) || t.notes.empty()) continue;
        double m = 0;
        for (auto& n : t.notes) m += n.pitch;
        m /= double(t.notes.size());
        if (m > bestMean) { bestMean = m; best = &t; }
    }
    if (best) { kind = MelodySourceKind::Fallback; out.push_back(best); }
    else kind = MelodySourceKind::None;
    return out;
}
std::string joinNames(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
    return s;
}
}  // namespace

std::string melodySourceKindName(MelodySourceKind k) {
    switch (k) {
        case MelodySourceKind::Lead: return "lead";
        case MelodySourceKind::Theme: return "theme";
        case MelodySourceKind::Fallback: return "fallback";
        default: return "none";
    }
}

MelodySource melodySource(const Composition& c) {
    MelodySource s;
    for (const Track* t : melodyTracks(c, s.kind)) s.tracks.push_back(t->name);
    switch (s.kind) {
        case MelodySourceKind::Lead: s.note = "lead tracks " + joinNames(s.tracks); break;
        case MelodySourceKind::Theme: s.note = "no Lead-role track; theme tracks " + joinNames(s.tracks); break;
        case MelodySourceKind::Fallback: s.note = "no Lead-role track and no theme track; highest track " + joinNames(s.tracks); break;
        default: s.note = "no Lead-role track and no pitched track"; break;
    }
    return s;
}

std::vector<Note> melodyNotes(const Composition& c) {
    MelodySourceKind kind = MelodySourceKind::None;
    std::map<Tick, Note> top;
    for (const Track* t : melodyTracks(c, kind))
        for (const auto& n : t->notes) {
            auto it = top.find(n.start);
            if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
        }
    std::vector<Note> out;
    out.reserve(top.size());
    for (auto& [k, n] : top) out.push_back(n);
    return out;
}

namespace detail {

std::vector<Note> melodyLineOf(const Composition& c) { return melodyNotes(c); }

std::size_t longestNonOverlappingRepeat(const std::vector<int>& s) {
    // L[i][j] (i < j, 1-based) = length of the longest common suffix of s[..i] and s[..j] that does not overlap
    // (length <= j - i). Rolling rows keep memory O(n).
    const std::size_t n = s.size();
    std::vector<std::size_t> prev(n + 1, 0), cur(n + 1, 0);
    std::size_t best = 0;
    for (std::size_t i = 1; i <= n; ++i) {
        std::fill(cur.begin(), cur.end(), 0);
        for (std::size_t j = i + 1; j <= n; ++j) {
            if (s[i - 1] == s[j - 1] && prev[j - 1] < j - i) {
                cur[j] = prev[j - 1] + 1;
                best = std::max(best, cur[j]);
            }
        }
        std::swap(prev, cur);
    }
    return best;
}

}  // namespace detail

namespace {
constexpr std::size_t kMaxIntervals = 4096;  // bound for the O(n^2) repeat search (documented)
const std::string kLine = "whole-song melody line (MG-617: all Lead-role tracks merged, else all non-bass theme tracks, else the highest-mean pitched track; top note per onset)";

MetricSpec intervalSpec(std::string id, MetricKind kind, std::string formula, std::string units, std::string direction, double lo, double hi,
                        std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Melody;
    s.family = "interval";
    s.version = 1;
    s.baseline = false;
    s.kind = kind;
    s.formula = std::move(formula);
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = kLine;
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = "tests/unit/test_metric_interval.cpp toy melodies; reference fixtures; oracle tests/oracles/metric_family_oracle.py";
    return s;
}
}  // namespace

namespace detail {

std::vector<MetricSpec> intervalSpecs() {
    using K = MetricKind;
    return {
        intervalSpec("interval.mean_abs", K::Descriptor, "raw = mean |iv| over all melody intervals (repeated notes count as 0); normalized = min(1, raw / 12)",
                     "semitones", "larger average melodic motion", 0.1, 0.35, "min(1, intervals / 64)", "melody line has fewer than two notes",
                     "shared-input: melody.stepwise_ratio, interval.leap_ratio"),
        intervalSpec("interval.leap_ratio", K::Descriptor, "raw = count(|iv| >= 5) / count(iv) (perfect fourth or larger, repeats in the denominator); normalized = raw",
                     "share of intervals", "more leaps among all melodic intervals", 0.05, 0.3, "min(1, intervals / 64)", "melody line has fewer than two notes",
                     "shared-input: melody.stepwise_ratio, interval.mean_abs"),
        intervalSpec("interval.contour_reversal_rate", K::Descriptor,
                     "drop zero intervals; d = sign of each remaining interval; raw = count(d[k] != d[k-1]) / (moves - 1); normalized = raw",
                     "reversals per contour step", "more frequent changes of melodic direction, ignoring repeated notes", 0.25, 0.65,
                     "min(1, moving intervals / 64)", "fewer than two non-zero intervals", "high-overlap: melody.contour_variety"),
        intervalSpec("interval.longest_repeat", K::Descriptor,
                     "raw = length of the longest contiguous interval sequence occurring twice without overlap (first 4096 intervals); normalized = raw / floor(intervals / 2)",
                     "intervals", "longer exactly recurring melodic figure (transposition invariant)", 0.02, 0.5, "min(1, intervals / 64)",
                     "melody line has fewer than three notes", "shared-input: melody.motif_recurrence"),
        intervalSpec("interval.gap_fill", K::Conformance,
                     "leaps |iv[k]| >= 5 followed by at least one interval; filled when the cumulative motion opposite to the leap over the next 1..3 intervals reaches |iv[k]| / 2; raw = filled / such leaps",
                     "share of leaps", "more leaps followed by contrary motion filling at least half the gap", 0.4, 0.9, "min(1, leaps / 16)",
                     "no leap of a fourth or more followed by another interval", "shared-input: melody.leap_recovery"),
        intervalSpec("interval.transition_entropy", K::Descriptor,
                     "directed intervals clamped to [-12, 12]; raw = H(iv[k+1] | iv[k]) = H(pair) - H(prev) bits; normalized = raw / log2(25)",
                     "bits", "less predictable next interval given the current one", 0.2, 0.6, "min(1, interval pairs / 64)", "melody line has fewer than three notes",
                     "shared-input: melody.interval_entropy"),
    };
}

std::vector<MetricValue> computeIntervalMetrics(const Composition& c) {
    std::vector<MetricValue> out;
    const auto specs = intervalSpecs();
    auto line = melodyLineOf(c);
    std::vector<int> iv;
    for (std::size_t i = 1; i < line.size(); ++i) iv.push_back(line[i].pitch - line[i - 1].pitch);
    const double ci = confidenceFor(iv.size(), 64);
    const std::string few = line.empty() ? "no pitched melody line" : "melody line has " + std::to_string(line.size()) + " note(s)";
    // mean |iv| and leap ratio
    if (iv.empty()) {
        out.push_back(unknownValue(specs[0], few));
        out.push_back(unknownValue(specs[1], few));
    } else {
        double sum = 0;
        std::size_t leaps = 0;
        for (int x : iv) { sum += std::abs(x); if (std::abs(x) >= 5) ++leaps; }
        double mean = sum / double(iv.size());
        out.push_back(knownValue(specs[0], mean, mean / 12.0, ci, "mean |interval| " + std::to_string(mean).substr(0, 5) + " semitones over " + std::to_string(iv.size()) + " intervals"));
        double r = double(leaps) / double(iv.size());
        out.push_back(knownValue(specs[1], r, r, ci, std::to_string(leaps) + " of " + std::to_string(iv.size()) + " intervals are a fourth or larger"));
    }
    // contour reversal rate (repeated notes ignored)
    std::vector<int> dir;
    for (int x : iv) if (x != 0) dir.push_back(x > 0 ? 1 : -1);
    if (dir.size() < 2) out.push_back(unknownValue(specs[2], "fewer than two non-zero intervals"));
    else {
        std::size_t rev = 0;
        for (std::size_t k = 1; k < dir.size(); ++k) if (dir[k] != dir[k - 1]) ++rev;
        double r = double(rev) / double(dir.size() - 1);
        out.push_back(knownValue(specs[2], r, r, confidenceFor(dir.size(), 64), std::to_string(rev) + " reversals over " + std::to_string(dir.size() - 1) + " contour steps"));
    }
    // longest non-overlapping repeated interval sequence
    if (iv.size() < 2) out.push_back(unknownValue(specs[3], few));
    else {
        std::vector<int> s(iv.begin(), iv.begin() + static_cast<std::ptrdiff_t>(std::min(iv.size(), kMaxIntervals)));
        std::size_t L = longestNonOverlappingRepeat(s);
        double maxL = double(s.size() / 2);
        out.push_back(knownValue(specs[3], double(L), double(L) / maxL, ci, "longest repeated interval figure " + std::to_string(L) + " intervals (max possible " + std::to_string(s.size() / 2) + ")" +
                                     // MG-3527: the measured scope when the cap applied (value unchanged)
                                     (iv.size() > s.size() ? " (first " + std::to_string(s.size()) + " of " + std::to_string(iv.size()) + " intervals)" : std::string())));
    }
    // gap fill
    std::size_t leaps = 0, filled = 0;
    for (std::size_t k = 0; k + 1 < iv.size(); ++k) {
        if (std::abs(iv[k]) < 5) continue;
        ++leaps;
        int sgn = iv[k] > 0 ? 1 : -1;
        int cum = 0;
        for (std::size_t m = k + 1; m <= k + 3 && m < iv.size(); ++m) {
            cum += -sgn * iv[m];
            if (2 * cum >= std::abs(iv[k])) { ++filled; break; }
        }
    }
    if (leaps == 0) out.push_back(unknownValue(specs[4], "no leap of a fourth or more followed by another interval"));
    else {
        double r = double(filled) / double(leaps);
        out.push_back(knownValue(specs[4], r, r, confidenceFor(leaps, 16), std::to_string(filled) + " of " + std::to_string(leaps) + " leaps half-filled by contrary motion within three intervals"));
    }
    // interval transition entropy
    if (iv.size() < 2) out.push_back(unknownValue(specs[5], few));
    else {
        std::vector<std::pair<int, int>> pairs;
        for (std::size_t k = 1; k < iv.size(); ++k) pairs.push_back({std::clamp(iv[k - 1], -12, 12), std::clamp(iv[k], -12, 12)});
        double h = conditionalEntropyBits(pairs);
        out.push_back(knownValue(specs[5], h, h / std::log2(25.0), confidenceFor(pairs.size(), 64), "H(next interval | current) " + std::to_string(h).substr(0, 5) + " bits over " + std::to_string(pairs.size()) + " pairs"));
    }
    return out;
}

}  // namespace detail
}  // namespace mg::analysis
