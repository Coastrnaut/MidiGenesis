// MG-258 pitch statistics family. Scope is the whole pitched texture (every non-drum track), unlike the
// baseline melody metrics, which only read one skyline melody line. Raw values are in physical units
// (semitones, bits, pitches, share, JS divergence); unknown when the input is insufficient.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace detail {

bool isPitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

std::vector<Note> skylineLine(const Track& t) {
    std::map<Tick, Note> top;
    for (const auto& n : t.notes) {
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> out;
    out.reserve(top.size());
    for (auto& [k, n] : top) out.push_back(n);
    return out;
}

double entropyBits(const std::map<int, double>& h) {
    double tot = 0;
    for (auto& [k, v] : h) tot += v;
    if (tot <= 0) return 0;
    double e = 0;
    for (auto& [k, v] : h) if (v > 0) { double p = v / tot; e -= p * std::log2(p); }
    return e;
}

double conditionalEntropyBits(const std::vector<std::pair<int, int>>& pairs) {
    std::map<int, double> joint, prev;
    for (auto& [a, b] : pairs) { joint[a * 1000 + b] += 1; prev[a] += 1; }
    return std::max(0.0, entropyBits(joint) - entropyBits(prev));
}

double jensenShannonBits(const std::map<int, double>& p, const std::map<int, double>& q) {
    double sp = 0, sq = 0;
    for (auto& [k, v] : p) sp += v;
    for (auto& [k, v] : q) sq += v;
    if (sp <= 0 || sq <= 0) return 0;
    std::set<int> keys;
    for (auto& [k, v] : p) keys.insert(k);
    for (auto& [k, v] : q) keys.insert(k);
    double d = 0;
    for (int k : keys) {
        auto ip = p.find(k), iq = q.find(k);
        double a = ip == p.end() ? 0 : ip->second / sp, b = iq == q.end() ? 0 : iq->second / sq, m = (a + b) / 2;
        if (a > 0) d += 0.5 * a * std::log2(a / m);
        if (b > 0) d += 0.5 * b * std::log2(b / m);
    }
    return std::clamp(d, 0.0, 1.0);
}

}  // namespace detail

namespace {
MetricSpec pitchSpec(std::string id, MetricKind kind, std::string formula, std::string units, std::string direction, double lo, double hi, std::string scope,
                     std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Melody;
    s.family = "pitch";
    s.version = 1;
    s.baseline = false;
    s.kind = kind;
    s.formula = std::move(formula);
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = std::move(scope);
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = "tests/unit/test_metric_pitch.cpp analytic fixtures; reference fixtures; oracle tests/oracles/metric_family_oracle.py";
    return s;
}
const std::string kPitched = "all pitched notes (every non-drum track)";
const std::string kLines = "per-track skyline lines (each pitched track, top note per onset), transitions pooled";
}  // namespace

namespace detail {

std::vector<MetricSpec> pitchSpecs() {
    using K = MetricKind;
    return {
        pitchSpec("pitch.range_semitones", K::Descriptor, "raw = max(pitch) - min(pitch) over " + kPitched + "; normalized = min(1, raw / 60)",
                  "semitones", "wider total register span of the texture", 0.4, 0.8, "song (" + kPitched + ")", "min(1, pitched notes / 64)", "no pitched notes",
                  "shared-input: melody.range_usage, pitch.unique_count"),
        pitchSpec("pitch.class_entropy_weighted", K::Descriptor, "raw = H(p) bits, p = duration-weighted pitch-class histogram (12 bins) of " + kPitched + "; normalized = raw / log2(12)",
                  "bits", "more even duration share across pitch classes", 0.55, 0.9, "song (" + kPitched + ")", "min(1, pitched notes / 64)", "no pitched notes",
                  "shared-input: melody.pitch_entropy"),
        pitchSpec("pitch.class_transition_entropy", K::Descriptor, "raw = H(PC_next | PC_prev) = H(prev, next) - H(prev) bits over consecutive notes of " + kLines + "; normalized = raw / log2(12)",
                  "bits", "less predictable next pitch class given the current one", 0.3, 0.75, "track lines (pooled)", "min(1, transitions / 64)",
                  "no pitched track has two onsets (no transitions)", "independent"),
        pitchSpec("pitch.unique_count", K::Descriptor, "raw = number of distinct MIDI pitches among " + kPitched + "; normalized = min(1, raw / 48)",
                  "pitches", "more distinct pitches in use", 0.25, 0.75, "song (" + kPitched + ")", "min(1, pitched notes / 64)", "no pitched notes",
                  "shared-input: pitch.range_semitones"),
        pitchSpec("pitch.repeated_ratio", K::Descriptor, "raw = transitions with identical MIDI pitch / all transitions over " + kLines + "; normalized = raw",
                  "share of transitions", "more immediate pitch repetition within lines", 0.05, 0.4, "track lines (pooled)", "min(1, transitions / 64)",
                  "no pitched track has two onsets (no transitions)", "shared-input: pitch.class_transition_entropy"),
        pitchSpec("pitch.register_shift_jsd", K::Descriptor,
                  "per section, duration-weighted octave-band histogram (band = pitch div 12) of pitched notes starting in it; raw = mean Jensen-Shannon divergence (log2, 0..1) between consecutive sections that contain pitched notes; normalized = raw",
                  "JS divergence (bits, 0..1)", "larger register change between consecutive sections", 0.0, 0.3, "section", "min(1, compared section pairs / 6)",
                  "fewer than two sections containing pitched notes", "independent"),
    };
}

std::vector<MetricValue> computePitchMetrics(const Composition& c) {
    if (core::guardMetricFamily("pitch")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = pitchSpecs();
    auto spec = [&](std::size_t i) -> const MetricSpec& { return specs[i]; };
    std::vector<const Note*> notes;
    for (const auto& t : c.tracks) if (isPitched(t)) for (const auto& n : t.notes) notes.push_back(&n);
    std::vector<std::pair<int, int>> pairs;
    for (const auto& t : c.tracks) {
        if (!isPitched(t)) continue;
        auto line = skylineLine(t);
        for (std::size_t i = 1; i < line.size(); ++i) pairs.push_back({line[i - 1].pitch, line[i].pitch});
    }
    const double cn = confidenceFor(notes.size(), 64), ct = confidenceFor(pairs.size(), 64);
    if (notes.empty()) {
        out.push_back(unknownValue(spec(0), "no pitched notes"));
        out.push_back(unknownValue(spec(1), "no pitched notes"));
    } else {
        int lo = 127, hi = 0;
        std::map<int, double> w;
        for (auto* n : notes) { lo = std::min(lo, n->pitch); hi = std::max(hi, n->pitch); w[theory::pc(n->pitch)] += double(n->duration); }
        double range = double(hi - lo);
        out.push_back(knownValue(spec(0), range, range / 60.0, cn, "pitch span " + std::to_string(hi - lo) + " semitones (" + std::to_string(lo) + ".." + std::to_string(hi) + ")"));
        double h = entropyBits(w);
        out.push_back(knownValue(spec(1), h, h / std::log2(12.0), cn, "duration-weighted pitch-class entropy " + std::to_string(h).substr(0, 5) + " bits over " + std::to_string(w.size()) + " classes"));
    }
    if (pairs.empty()) out.push_back(unknownValue(spec(2), "no transitions in any pitched track"));
    else {
        std::vector<std::pair<int, int>> pcs;
        for (auto& [a, b] : pairs) pcs.push_back({theory::pc(a), theory::pc(b)});
        double h = conditionalEntropyBits(pcs);
        out.push_back(knownValue(spec(2), h, h / std::log2(12.0), ct, "H(next pitch class | current) " + std::to_string(h).substr(0, 5) + " bits over " + std::to_string(pairs.size()) + " transitions"));
    }
    if (notes.empty()) out.push_back(unknownValue(spec(3), "no pitched notes"));
    else {
        std::set<int> uniq;
        for (auto* n : notes) uniq.insert(n->pitch);
        out.push_back(knownValue(spec(3), double(uniq.size()), double(uniq.size()) / 48.0, cn, std::to_string(uniq.size()) + " distinct pitches"));
    }
    if (pairs.empty()) out.push_back(unknownValue(spec(4), "no transitions in any pitched track"));
    else {
        std::size_t rep = 0;
        for (auto& [a, b] : pairs) if (a == b) ++rep;
        double r = double(rep) / double(pairs.size());
        out.push_back(knownValue(spec(4), r, r, ct, std::to_string(rep) + " of " + std::to_string(pairs.size()) + " transitions repeat the pitch"));
    }
    std::vector<std::map<int, double>> hists;
    for (const auto& s : c.sections) {
        Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
        std::map<int, double> h;
        for (auto* n : notes) if (n->start >= a && n->start < b && n->duration > 0) h[n->pitch / 12] += double(n->duration);
        if (!h.empty()) hists.push_back(std::move(h));
    }
    if (hists.size() < 2) out.push_back(unknownValue(spec(5), "fewer than two sections contain pitched notes"));
    else {
        double s = 0;
        for (std::size_t i = 1; i < hists.size(); ++i) s += jensenShannonBits(hists[i - 1], hists[i]);
        double m = s / double(hists.size() - 1);
        out.push_back(knownValue(spec(5), m, m, confidenceFor(hists.size() - 1, 6), "mean register JS divergence " + std::to_string(m).substr(0, 5) + " over " + std::to_string(hists.size() - 1) + " section pairs"));
    }
    return out;
}

}  // namespace detail

std::optional<double> registerHistogramDistance(const Composition& a, const Composition& b) {
    auto hist = [](const Composition& c) {
        std::map<int, double> h;
        for (const auto& t : c.tracks) if (detail::isPitched(t)) for (const auto& n : t.notes) if (n.duration > 0) h[n.pitch / 12] += double(n.duration);
        return h;
    };
    auto ha = hist(a), hb = hist(b);
    if (ha.empty() || hb.empty()) return std::nullopt;
    return detail::jensenShannonBits(ha, hb);
}

}  // namespace mg::analysis
