// MG-266 form and recurrence metrics on a transposition-normalized bar self-similarity matrix: bar material is
// the set of (sixteenth slot, pitch above the bar's lowest onset pitch) of pitched onsets, bars are compared by
// Jaccard similarity. Novelty uses a checkerboard kernel along the diagonal (Foote 2000, register S028; method
// as described in Muller's FMP, S029, re-derived for symbolic bars, no code or text reused). Pairwise work is
// capped at the first kFormMaxBars bars. Neutral descriptors: more repetition is not better. Qt-free.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <utility>

#include "metric_families.h"
#include "metric_details_parts.h"
#include "midigenesis/analysis/metric_details.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {
using Material = std::set<std::pair<int, int>>;

MetricSpec formSpec(std::string id, std::string formula, std::string units, std::string direction, double lo, double hi, std::string scope,
                    std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::LongForm;
    s.family = "form";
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
    s.fixture = "tests/unit/test_metric_form.cpp AABA, transposed AABA, shuffled control, phrase and cap fixtures; reference fixtures; oracle tests/oracles/metric_family";
    return s;
}
const std::string kSsm =
    "bars 0..B-1, B = min(256, bar of the last pitched onset + 1); material M_b = set of (floor((start - bar start) / (ppq / 4) + 0.5), pitch - lowest pitch starting in bar b) over pitched notes (not drums/percussion, duration > 0) starting in bar b; "
    "S(i, j) = |M_i and M_j| / |M_i or M_j| (Jaccard), 0 when either is empty; E = non-empty bars";
std::string fmt(double v) { return std::to_string(v).substr(0, 6); }

struct FormData {
    int B = 0;           // analysed bars
    int totalBars = 0;   // bars up to the last pitched onset (before the cap)
    std::vector<Material> mat;
    std::vector<std::vector<double>> S;
    std::vector<int> nonEmpty;
};

FormData build(const Composition& c) {
    FormData f;
    Tick last = -1;
    for (const auto& t : c.tracks)
        if (detail::isPitched(t))
            for (const auto& n : t.notes)
                if (n.duration > 0 && n.start >= 0) last = std::max(last, n.start);
    if (last < 0) return f;
    f.totalBars = c.timeMap.tickToBar(last).bar + 1;
    f.B = std::min(f.totalBars, kFormMaxBars);
    std::vector<std::vector<std::pair<Tick, int>>> onsets(std::size_t(f.B));  // (offset in bar, pitch)
    for (const auto& t : c.tracks) {
        if (!detail::isPitched(t)) continue;
        for (const auto& n : t.notes) {
            if (n.duration <= 0 || n.start < 0) continue;
            const auto pos = c.timeMap.tickToBar(n.start);
            if (pos.bar >= f.B) continue;
            onsets[std::size_t(pos.bar)].push_back({pos.tickInBar, n.pitch});
        }
    }
    const double unit = double(c.timeMap.ppq()) / 4.0;
    f.mat.resize(std::size_t(f.B));
    for (int b = 0; b < f.B; ++b) {
        const auto& on = onsets[std::size_t(b)];
        if (on.empty()) continue;
        int low = on.front().second;
        for (auto& [x, p] : on) low = std::min(low, p);
        for (auto& [x, p] : on) f.mat[std::size_t(b)].insert({int(std::floor(double(x) / unit + 0.5)), p - low});
        f.nonEmpty.push_back(b);
    }
    f.S.assign(std::size_t(f.B), std::vector<double>(std::size_t(f.B), 0.0));
    for (int i = 0; i < f.B; ++i)
        for (int j = i; j < f.B; ++j) {
            const auto& a = f.mat[std::size_t(i)];
            const auto& b = f.mat[std::size_t(j)];
            double s = 0.0;
            if (!a.empty() && !b.empty()) {
                std::size_t inter = 0;
                for (const auto& e : a) inter += b.count(e);
                s = double(inter) / double(a.size() + b.size() - inter);
            }
            f.S[std::size_t(i)][std::size_t(j)] = f.S[std::size_t(j)][std::size_t(i)] = s;
        }
    return f;
}
std::string capNote(const FormData& f) {
    return f.totalBars > f.B ? "; analysed the first " + std::to_string(f.B) + " bars of " + std::to_string(f.totalBars) : std::string();
}
// MG-2997: one maximal run of form.repeated_block_coverage with min(R, k) >= 2: bars start..start+R-1 repeat at
// start+k..start+k+R-1.
struct RepeatRun {
    int start = 0;
    int lag = 0;
    int length = 0;
};

// form.repeated_block_coverage over the analysed bars (body moved unchanged from computeFormMetrics, MG-266; called when
// E >= 2); `runs`, when given, receives every counted run in the order the metric finds them (MG-2997 details).
MetricValue repeatedBlockCoverage(const FormData& f, const MetricSpec& spec, std::vector<RepeatRun>* runs) {
    auto S = [&](int a, int b) { return f.S[std::size_t(a)][std::size_t(b)]; };
    const std::size_t E = f.nonEmpty.size();
    std::vector<char> covered(std::size_t(f.B), 0);
    for (int k = 1; k < f.B; ++k) {
        int i = 0;
        while (i + k < f.B) {
            if (S(i, i + k) < 1.0 || f.mat[std::size_t(i)].empty()) { ++i; continue; }
            int r = 0;
            while (i + r + k < f.B && S(i + r, i + r + k) >= 1.0 && !f.mat[std::size_t(i + r)].empty()) ++r;
            if (std::min(r, k) >= 2) {
                for (int q = 0; q < r; ++q) covered[std::size_t(i + q)] = covered[std::size_t(i + k + q)] = 1;
                if (runs) runs->push_back({i, k, r});
            }
            i += r;
        }
    }
    std::size_t cov = 0;
    for (int b : f.nonEmpty) cov += covered[std::size_t(b)] != 0;
    const double r = double(cov) / double(E);
    return detail::knownValue(spec, r, r, detail::confidenceFor(E, 32), std::to_string(cov) + " of " + std::to_string(E) + " bars inside repeated blocks" + capNote(f));
}

double novelty(const FormData& f, int i) {
    auto S = [&](int a, int b) { return f.S[std::size_t(a)][std::size_t(b)]; };
    const double within = (S(i - 2, i - 1) + S(i, i + 1)) / 2.0;
    const double cross = (S(i - 2, i) + S(i - 2, i + 1) + S(i - 1, i) + S(i - 1, i + 1)) / 4.0;
    return within - cross;
}
}  // namespace

namespace detail {

std::vector<MetricSpec> formSpecs() {
    return {
        formSpec("form.self_similarity_mean", kSsm + "; raw = mean S(i, j) over pairs i < j of E (matrix: formSelfSimilarityMatrix)", "similarity 0..1",
                 "bars resemble each other more on average (order-free)", 0.1, 0.6, "song (bars)", "min(1, |E| / 32)", "fewer than two non-empty bars",
                 "shared-input: longform.repetition_balance"),
        formSpec("form.repeated_block_coverage",
                 kSsm + "; for every lag k >= 1, maximal runs of S(i + r, i + k + r) = 1 for r = 0..R-1; a run with min(R, k) >= 2 is a repeated block covering bars i..i+R-1 and i+k..i+k+R-1; raw = covered bars of E / |E|",
                 "share of bars", "more of the piece lies inside repeated multi-bar blocks (transpositions included)", 0.2, 0.9, "song (bars)",
                 "min(1, |E| / 32)", "fewer than two non-empty bars", "shared-input: interval.longest_repeat"),
        formSpec("form.section_contrast",
                 kSsm + "; sections ordered by start bar, each restricted to its non-empty analysed bars (sections without any are skipped); raw = mean over consecutive pairs (X, Y) of 1 - mean S(a, b) for a in X, b in Y",
                 "dissimilarity 0..1", "consecutive sections use more different material", 0.2, 0.9, "section", "min(1, section pairs / 6)",
                 "fewer than two sections with non-empty analysed bars", "shared-input: arrangement.section_contrast"),
        formSpec("form.motif_recurrence", kSsm + "; raw = bars b of E with S(b, j) >= 0.75 for some other bar j / |E|", "share of bars",
                 "more bars recur elsewhere (exactly, transposed or with small changes)", 0.3, 0.9, "song (bars)", "min(1, |E| / 32)",
                 "fewer than two non-empty bars", "shared-input: melody.motif_recurrence"),
        formSpec("form.boundary_novelty",
                 kSsm + "; N(i) = (S(i-2, i-1) + S(i, i+1)) / 2 - (S(i-2, i) + S(i-2, i+1) + S(i-1, i) + S(i-1, i+1)) / 4 for 2 <= i <= B-2 (curve: formNoveltyCurve); raw = mean N(s) over distinct section start bars s in that range; normalized = (raw + 1) / 2",
                 "novelty -1..1", "declared section boundaries coincide more with changes of material", 0.5, 1.0, "section boundaries",
                 "min(1, boundaries / 6)", "no section start bar with 2 <= s <= B-2", "independent"),
        formSpec("form.phrase_length_entropy",
                 "melody line (MG-617: all Lead-role tracks merged, else all non-bass theme tracks, else the highest-mean pitched track; top note per onset); a phrase ends before an onset that starts at least ticksPerBeat(bar of the onset) after the latest note end so far; length = (latest end - first onset) / ppq quarter notes (phraseLengths); raw = H(bits) of floor(length + 0.5); normalized = raw / 3",
                 "bits", "phrase lengths are more varied", 0.0, 0.7, "phrase", "min(1, phrases / 16)", "fewer than two phrases",
                 "shared-input: melody.phrase_development"),
    };
}

std::vector<MetricValue> computeFormMetrics(const Composition& c) {
    if (core::guardMetricFamily("form")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = formSpecs();
    const FormData f = build(c);
    const std::size_t E = f.nonEmpty.size();
    const double confE = confidenceFor(E, 32);
    const std::string cap = capNote(f);
    auto S = [&](int a, int b) { return f.S[std::size_t(a)][std::size_t(b)]; };

    // 1 mean similarity
    if (E < 2) out.push_back(unknownValue(specs[0], "fewer than two non-empty bars"));
    else {
        double sum = 0;
        std::size_t n = 0;
        for (std::size_t x = 0; x < E; ++x)
            for (std::size_t y = x + 1; y < E; ++y) { sum += S(f.nonEmpty[x], f.nonEmpty[y]); ++n; }
        out.push_back(knownValue(specs[0], sum / double(n), sum / double(n), confE, "mean bar similarity " + fmt(sum / double(n)) + " over " + std::to_string(n) + " bar pairs" + cap));
    }
    // 2 repeated block coverage
    if (E < 2) out.push_back(unknownValue(specs[1], "fewer than two non-empty bars"));
    else {
        out.push_back(repeatedBlockCoverage(f, specs[1], nullptr));
    }
    // 3 section contrast
    {
        std::vector<std::pair<int, std::size_t>> order;  // (start bar, declaration index)
        for (std::size_t i = 0; i < c.sections.size(); ++i) order.push_back({c.sections[i].startBar, i});
        std::stable_sort(order.begin(), order.end(), [](auto& a, auto& b) { return a.first < b.first; });
        std::vector<std::vector<int>> secs;
        for (auto& [start, idx] : order) {
            std::vector<int> bars;
            const auto& s = c.sections[idx];
            for (int b = std::max(0, s.startBar); b < std::min(f.B, s.startBar + s.bars); ++b)
                if (!f.mat[std::size_t(b)].empty()) bars.push_back(b);
            if (!bars.empty()) secs.push_back(std::move(bars));
        }
        if (secs.size() < 2) out.push_back(unknownValue(specs[2], "fewer than two sections with non-empty analysed bars"));
        else {
            double sum = 0;
            for (std::size_t p = 0; p + 1 < secs.size(); ++p) {
                double m = 0;
                for (int a : secs[p])
                    for (int b : secs[p + 1]) m += S(a, b);
                sum += 1.0 - m / double(secs[p].size() * secs[p + 1].size());
            }
            const std::size_t pairs = secs.size() - 1;
            out.push_back(knownValue(specs[2], sum / double(pairs), sum / double(pairs), confidenceFor(pairs, 6),
                                     "mean material contrast " + fmt(sum / double(pairs)) + " over " + std::to_string(pairs) + " consecutive section pairs" + cap));
        }
    }
    // 4 recurrence
    if (E < 2) out.push_back(unknownValue(specs[3], "fewer than two non-empty bars"));
    else {
        std::size_t rec = 0;
        for (int a : f.nonEmpty)
            for (int b : f.nonEmpty)
                if (a != b && S(a, b) >= 0.75) { ++rec; break; }
        const double r = double(rec) / double(E);
        out.push_back(knownValue(specs[3], r, r, confE, std::to_string(rec) + " of " + std::to_string(E) + " bars recur with similarity >= 0.75" + cap));
    }
    // 5 boundary novelty
    {
        std::set<int> starts;
        for (const auto& s : c.sections)
            if (s.startBar >= 2 && s.startBar <= f.B - 2) starts.insert(s.startBar);
        if (starts.empty()) out.push_back(unknownValue(specs[4], "no section start bar s with 2 <= s <= B-2"));
        else {
            double sum = 0;
            for (int s : starts) sum += novelty(f, s);
            const double r = sum / double(starts.size());
            out.push_back(knownValue(specs[4], r, (r + 1.0) / 2.0, confidenceFor(starts.size(), 6),
                                     "mean checkerboard novelty " + fmt(r) + " at " + std::to_string(starts.size()) + " declared boundaries" + cap));
        }
    }
    // 6 phrase-length entropy
    {
        const auto lengths = phraseLengths(c);
        if (lengths.size() < 2) out.push_back(unknownValue(specs[5], "fewer than two phrases"));
        else {
            std::map<int, double> h;
            for (double x : lengths) h[int(std::floor(x + 0.5))] += 1.0;
            const double e = entropyBits(h);
            out.push_back(knownValue(specs[5], e, e / 3.0, confidenceFor(lengths.size(), 16),
                                     "phrase-length entropy " + fmt(e) + " bits over " + std::to_string(lengths.size()) + " phrases"));
        }
    }
    return out;
}

// MG-2997: the repeated blocks form.repeated_block_coverage counts, the tracks with a note starting in each statement
// (any track, drums included), covered and compared bars and the 256-bar cap.
MetricDetailsPart formDetails(const Composition& c) {
    MetricDetailsPart d;
    const auto specs = formSpecs();
    const FormData f = build(c);
    const std::size_t E = f.nonEmpty.size();
    std::vector<RepeatRun> runs;
    if (E < 2) d.value = unknownValue(specs[1], "fewer than two non-empty bars");
    else d.value = repeatedBlockCoverage(f, specs[1], &runs);
    // bars (0-based) in which each track has a note starting
    std::vector<std::set<int>> onsetBars(c.tracks.size());
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
        for (const auto& n : c.tracks[ti].notes)
            if (n.duration > 0 && n.start >= 0) onsetBars[ti].insert(c.timeMap.tickToBar(n.start).bar);
    auto soundingIn = [&](int first, int length) {
        Json names = Json::array();
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
            auto it = onsetBars[ti].lower_bound(first);
            if (it != onsetBars[ti].end() && *it < first + length) names.push(detailsTrackName(c, ti));
        }
        return names;
    };
    std::vector<char> covered(std::size_t(f.B), 0);
    Json blocks = Json::array();
    for (const auto& r : runs) {
        for (int q = 0; q < r.length; ++q) covered[std::size_t(r.start + q)] = covered[std::size_t(r.start + r.lag + q)] = 1;
        Json b = Json::object();
        b["statement_start_bar"] = r.start + 1;
        b["repeat_start_bar"] = r.start + r.lag + 1;
        b["length_bars"] = r.length;
        b["lag_bars"] = r.lag;
        b["tracks_statement"] = soundingIn(r.start, r.length);
        b["tracks_repeat"] = soundingIn(r.start + r.lag, r.length);
        blocks.push(std::move(b));
    }
    std::size_t cov = 0;
    for (int b : f.nonEmpty) cov += covered[std::size_t(b)] != 0;
    d.section["blocks"] = std::move(blocks);
    d.section["covered_bars"] = Json(static_cast<std::uint64_t>(cov));
    d.section["nonempty_bars"] = Json(static_cast<std::uint64_t>(E));
    d.section["compared_bars"] = f.B;
    d.section["song_bars"] = f.totalBars;
    d.section["cap_reached"] = f.totalBars > f.B;
    Json compared = Json::array();
    if (f.B > 0) {
        compared.push(1);
        compared.push(f.B);
    }
    d.section["compared"] = std::move(compared);
    return d;
}

}  // namespace detail

std::vector<std::vector<double>> formSelfSimilarityMatrix(const Composition& c) { return build(c).S; }

std::vector<std::pair<int, double>> formNoveltyCurve(const Composition& c) {
    const FormData f = build(c);
    std::vector<std::pair<int, double>> out;
    for (int i = 2; i <= f.B - 2; ++i) out.push_back({i, novelty(f, i)});
    return out;
}

namespace detail {
// MG-266 phrase rule, shared with MG-268: melody-line notes (duration > 0) split before an onset that starts at
// least ticksPerBeat(bar of the onset) after the latest note end so far.
std::vector<std::vector<Note>> melodyPhrases(const Composition& c) {
    std::vector<std::vector<Note>> out;
    Tick maxEnd = 0;
    for (const auto& n : melodyLineOf(c)) {
        if (n.duration <= 0) continue;
        if (!out.empty() && n.start - maxEnd >= c.timeMap.ticksPerBeat(c.timeMap.tickToBar(std::max<Tick>(0, n.start)).bar)) out.emplace_back();
        if (out.empty()) out.emplace_back();
        if (out.back().empty()) maxEnd = n.start + n.duration;
        else maxEnd = std::max(maxEnd, n.start + n.duration);
        out.back().push_back(n);
    }
    return out;
}
}  // namespace detail

std::vector<double> phraseLengths(const Composition& c) {
    std::vector<double> out;
    const double ppq = double(c.timeMap.ppq());
    for (const auto& ph : detail::melodyPhrases(c)) {
        Tick end = 0;
        for (const auto& n : ph) end = std::max(end, n.start + n.duration);
        out.push_back(double(end - ph.front().start) / ppq);
    }
    return out;
}

std::vector<MetricValue> computeFormDescriptors(const Composition& c) { return detail::computeFormMetrics(c); }

}  // namespace mg::analysis
