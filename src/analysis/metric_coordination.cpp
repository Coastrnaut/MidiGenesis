// MG-2051 coordination family: four catalogue descriptors with the formulas of research's ruling (2026-12-19):
// onset alignment beyond a whole-bar circular-shift reference, pitch-range overlap of part pairs, late-song surprise
// (a variable-order PPM model trained online on the same song) and hierarchy depth (levels of non-adjacent block
// repetition). Surprise and hierarchy depth are "doubt" descriptors until a relations result settles them. None of the
// four is read by a CHART family, a lock rule or a composite weight profile.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "metric_families.h"
#include "metric_details_parts.h"
#include "metric_research.h"
#include "midigenesis/analysis/metric_details.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {

const char* kSource = "original implementation; formula from research ruling MG-2051 (2026-12-19)";

MetricSpec coSpec(std::string id, MetricCategory cat, std::string formula, std::string units, std::string direction, double lo, double hi,
                  std::string scope, std::string confidence, std::string unknownWhen, std::string overlap, std::string source = kSource) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = cat;
    s.family = "coordination";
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
    s.fixture = "tests/analysis/research_metrics_check.cpp cases onset_alignment, range_overlap, late_surprise, hierarchy_depth";
    s.source = std::move(source);
    return s;
}

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.4g", v);
    return buf;
}

constexpr int kMaxParts = 16;
constexpr int kMaxBars = 512;

// Bars of the song: from bar 0 to the bar holding the end of the last note of any track (positive duration).
int songBars(const Composition& c) {
    Tick last = -1;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) last = std::max(last, n.end());
    if (last <= 0) return 0;
    return c.timeMap.tickToBar(last - 1).bar + 1;
}

// ---- onset alignment ----
struct PartOnsets {
    std::size_t track = 0;  // MG-2997: index of the part's track in the song (details only)
    bool pitched = false;
    std::vector<Tick> ticks;                       // sorted distinct onsets
    std::vector<std::pair<int, Tick>> barOffsets;  // (bar, tick in bar) per onset
};

// Share of a's onsets with an onset of b within +-w. Both lists are sorted, so one forward walk over b gives the same hits
// as a lower_bound search per onset of a.
double share(const std::vector<Tick>& a, const std::vector<Tick>& b, Tick w) {
    std::size_t hit = 0, j = 0;
    for (Tick t : a) {
        while (j < b.size() && b[j] < t - w) ++j;
        if (j < b.size() && b[j] <= t + w) ++hit;
    }
    return double(hit) / double(a.size());
}

// MG-2997: one ordered pair (A pitched, B any other part) as onsetAlignment averages it.
struct AlignmentPair {
    std::size_t lead = 0;   // track index of A
    std::size_t other = 0;  // track index of B
    double share = 0;       // value
    double reference = 0;
};

// `pairs`, when given, receives every pair the metric averages, in the metric's order (MG-2997 details).
MetricValue onsetAlignment(const Composition& c, const MetricSpec& spec, int bars, std::vector<AlignmentPair>* pairsOut = nullptr) {
    if (bars < 2) return detail::unknownValue(spec, "song shorter than 2 bars");
    std::vector<PartOnsets> parts;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const auto& t = c.tracks[ti];
        std::set<Tick> os;
        for (const auto& n : t.notes) if (n.duration > 0) os.insert(n.start);
        if (os.size() < 8) continue;
        PartOnsets p;
        p.track = ti;
        p.pitched = detail::isPitched(t);
        p.ticks.assign(os.begin(), os.end());
        for (Tick o : p.ticks) {
            const auto pos = c.timeMap.tickToBar(o);
            p.barOffsets.push_back({pos.bar, pos.tickInBar});
        }
        parts.push_back(std::move(p));
    }
    if (int(parts.size()) > kMaxParts || bars > kMaxBars) return detail::unknownValue(spec, "too large for the shift reference (more than 16 parts or 512 bars)");
    const Tick w = std::max<Tick>(1, c.timeMap.ppq() / 8);
    std::vector<Tick> barStart(static_cast<std::size_t>(bars)), barLen(static_cast<std::size_t>(bars));
    for (int b = 0; b < bars; ++b) {
        barStart[std::size_t(b)] = c.timeMap.barToTick(b);
        barLen[std::size_t(b)] = c.timeMap.ticksPerBar(b);
    }
    // refSum[a][b]: sum over the whole-bar shifts k = 1..bars-1 (in that order) of the share of A's onsets near B shifted by
    // k bars. Each shifted copy of B is built once and used for every A. B's onsets are in bar order, and the shift keeps
    // that order inside each of the two runs (bars that wrap past the end first, then the others), so the copy is built
    // already sorted.
    const std::size_t np = parts.size();
    std::vector<double> refSum(np * np, 0.0);
    std::vector<Tick> shifted;
    for (std::size_t bi = 0; bi < np; ++bi) {
        const auto& B = parts[bi];
        shifted.reserve(B.barOffsets.size());
        for (int k = 1; k < bars; ++k) {
            shifted.clear();
            const auto split = std::find_if(B.barOffsets.begin(), B.barOffsets.end(),
                                            [&](const std::pair<int, Tick>& bo) { return bo.first >= bars - k; });
            auto put = [&](const std::pair<int, Tick>& bo) {
                const int nb = (bo.first + k) % bars;
                const Tick len = barLen[std::size_t(nb)];
                shifted.push_back(barStart[std::size_t(nb)] + std::min<Tick>(bo.second, std::max<Tick>(0, len - 1)));
            };
            std::for_each(split, B.barOffsets.end(), put);
            std::for_each(B.barOffsets.begin(), split, put);
            for (std::size_t ai = 0; ai < np; ++ai)
                if (ai != bi && parts[ai].pitched) refSum[ai * np + bi] += share(parts[ai].ticks, shifted, w);
        }
    }
    double sumV = 0, sumR = 0;
    std::size_t pairs = 0;
    for (std::size_t ai = 0; ai < np; ++ai) {
        if (!parts[ai].pitched) continue;
        for (std::size_t bi = 0; bi < np; ++bi) {
            if (bi == ai) continue;
            const double v = share(parts[ai].ticks, parts[bi].ticks, w);
            const double ref = refSum[ai * np + bi] / double(bars - 1);
            sumV += v;
            sumR += ref;
            ++pairs;
            if (pairsOut) pairsOut->push_back({parts[ai].track, parts[bi].track, v, ref});
        }
    }
    if (pairs == 0) return detail::unknownValue(spec, "no part pair qualifies (a pitched part and another part with at least 8 onsets each)");
    const double mv = sumV / double(pairs), mr = sumR / double(pairs), ex = mv - mr;
    return detail::knownValue(spec, ex, detail::clamp01((ex + 1.0) / 2.0), detail::confidenceFor(pairs, 6),
                              "value " + num(mv) + ", reference " + num(mr) + ", excess " + num(ex) + " over " + std::to_string(pairs) + " part pairs");
}

// ---- pitch-range overlap ----
MetricValue rangeOverlap(const Composition& c, const MetricSpec& spec) {
    std::vector<std::pair<int, int>> ranges;
    for (const auto& t : c.tracks) {
        if (!detail::isPitched(t)) continue;
        int lo = 128, hi = -1;
        for (const auto& n : t.notes) if (n.duration > 0) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        if (hi >= 0) ranges.push_back({lo, hi});
    }
    if (ranges.size() < 2) return detail::unknownValue(spec, "fewer than two pitched parts with notes");
    double sum = 0;
    std::size_t pairs = 0;
    for (std::size_t i = 0; i < ranges.size(); ++i)
        for (std::size_t j = i + 1; j < ranges.size(); ++j) {
            const auto [la, ha] = ranges[i];
            const auto [lb, hb] = ranges[j];
            const int joint = std::max(ha, hb) - std::min(la, lb);
            sum += joint == 0 ? 1.0 : double(std::max(0, std::min(ha, hb) - std::max(la, lb))) / double(joint);
            ++pairs;
        }
    const double m = sum / double(pairs);
    return detail::knownValue(spec, m, m, detail::confidenceFor(pairs, 6), "mean overlap " + num(m) + " over " + std::to_string(pairs) + " pitched pairs");
}

// ---- late-song surprise: PPM orders 0..3, interpolated escape method C, order -1 uniform over 128 pitches ----
struct Ppm {
    std::map<std::vector<int>, std::map<int, int>> counts;  // context (most recent last) -> next symbol counts
    double prob(const std::vector<int>& hist, int x) const {
        double p = 1.0 / 128.0;  // order -1
        const std::size_t maxK = std::min<std::size_t>(3, hist.size());
        for (std::size_t k = 0; k <= maxK; ++k) {
            const std::vector<int> ctx(hist.end() - std::ptrdiff_t(k), hist.end());
            auto it = counts.find(ctx);
            if (it == counts.end()) continue;  // unseen context: P_k = P_{k-1}
            double t = 0;
            for (auto& [s, n] : it->second) t += n;
            const double d = double(it->second.size());
            auto cx = it->second.find(x);
            const double cxv = cx == it->second.end() ? 0.0 : double(cx->second);
            p = (cxv + d * p) / (t + d);
        }
        return p;
    }
    void update(const std::vector<int>& hist, int x) {
        const std::size_t maxK = std::min<std::size_t>(3, hist.size());
        for (std::size_t k = 0; k <= maxK; ++k) counts[std::vector<int>(hist.end() - std::ptrdiff_t(k), hist.end())][x]++;
    }
};

MetricValue lateSurprise(const Composition& c, const MetricSpec& spec, int bars) {
    const auto line = detail::melodyLineOf(c);
    if (line.size() < 32) return detail::unknownValue(spec, "fewer than 32 lead notes");
    const int q = (bars + 3) / 4;  // ceil(bars / 4)
    Ppm model;
    std::vector<int> hist;
    double early = 0, late = 0;
    std::size_t ne = 0, nl = 0;
    for (const auto& n : line) {
        const double ic = -std::log2(model.prob(hist, n.pitch));
        const int b = c.timeMap.tickToBar(n.start).bar;
        if (b < q) { early += ic; ++ne; }
        if (b >= bars - q) { late += ic; ++nl; }
        model.update(hist, n.pitch);
        hist.push_back(n.pitch);
        if (hist.size() > 3) hist.erase(hist.begin());
    }
    if (ne == 0 || nl == 0) return detail::unknownValue(spec, "no lead event in the first or the last quarter of the bars");
    const double l = late / double(nl), e = early / double(ne);
    return detail::knownValue(spec, l, std::min(1.0, l / 7.0), detail::confidenceFor(line.size(), 128),
                              "late " + num(l) + " bits, early " + num(e) + " bits, late - early " + num(l - e) + ", predictability " + num(-l) + " (" +
                                  std::to_string(line.size()) + " lead notes)");
}

// ---- hierarchy depth ----
using Content = std::vector<std::pair<Tick, int>>;  // sorted (offset in block, pitch)

double jaccard(const Content& a, const Content& b) {
    std::size_t i = 0, j = 0, inter = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) { ++inter; ++i; ++j; }
        else if (a[i] < b[j]) ++i;
        else ++j;
    }
    const std::size_t uni = a.size() + b.size() - inter;
    return uni == 0 ? 0.0 : double(inter) / double(uni);
}

MetricValue hierarchyDepth(const Composition& c, const MetricSpec& spec, int bars) {
    if (bars < 8) return detail::unknownValue(spec, "fewer than 8 bars");
    std::vector<const Note*> notes;
    std::vector<int> noteBar;  // bar of each note's start, looked up once
    for (const auto& t : c.tracks)
        if (detail::isPitched(t))
            for (const auto& n : t.notes)
                if (n.duration > 0) {
                    notes.push_back(&n);
                    noteBar.push_back(c.timeMap.tickToBar(n.start).bar);
                }
    int levels = 0;
    std::string sizes;
    for (int s : {1, 2, 4, 8, 16}) {
        const int blocks = bars / s;
        if (blocks < 3) continue;  // a non-adjacent pair needs three blocks
        std::vector<Content> content(static_cast<std::size_t>(blocks));
        for (std::size_t k = 0; k < notes.size(); ++k) {
            const Note* n = notes[k];
            const int j = noteBar[k] / s;
            if (j >= blocks) continue;
            content[std::size_t(j)].push_back({n->start - c.timeMap.barToTick(j * s), n->pitch});
        }
        for (auto& x : content) {
            std::stable_sort(x.begin(), x.end());
            x.erase(std::unique(x.begin(), x.end()), x.end());
        }
        bool found = false;
        for (int j = 2; j < blocks && !found; ++j)
            for (int i = 0; i < j - 1 && !found; ++i)
                if (const auto& ci = content[std::size_t(i)], &cj = content[std::size_t(j)]; !ci.empty() && !cj.empty()) {
                    // Jaccard <= min size / max size, so a pair below 0.9 by size alone cannot match (exact integer test)
                    const std::size_t lo = std::min(ci.size(), cj.size()), hi = std::max(ci.size(), cj.size());
                    if (10 * lo >= 9 * hi && jaccard(ci, cj) >= 0.9) found = true;
                }
        if (found) {
            ++levels;
            sizes += (sizes.empty() ? "" : ", ") + std::to_string(s);
        }
    }
    return detail::knownValue(spec, double(levels), double(levels) / 5.0, detail::confidenceFor(std::size_t(bars), 32),
                              "levels " + std::to_string(levels) + " of 5" + (sizes.empty() ? std::string() : ": " + sizes + " bars"));
}

}  // namespace

namespace detail {

std::vector<MetricSpec> coordinationSpecs() {
    const std::string doubt = " (doubt descriptor until a relations result settles it, research ruling MG-2051 item 5)";
    return {
        coSpec("texture.onset_alignment_excess", MetricCategory::Arrangement,
               "parts = tracks with at least 8 distinct onsets of notes of positive duration; for an ordered pair (A pitched, B any other part) value = share of A's onsets with a B onset within +-w ticks, w = PPQ / 8; reference = mean of that share over the whole-bar circular shifts of B by k = 1..n-1 bars (n = bars to the last note end; an onset at bar b, offset o moves to bar (b + k) mod n, offset min(o, that bar's length - 1)); excess = value - reference; raw = mean excess over pairs; normalized = (raw + 1) / 2",
               "share (-1..1)", "parts start notes together more often than the same parts shifted by whole bars", 0.5, 0.8, "part pairs", "min(1, pairs / 6)",
               "song shorter than 2 bars; no pair of a pitched part and another part with at least 8 onsets each; more than 16 such parts or 512 bars",
               "shared-input: rhythm.cross_track_beat_sync, groove.onset_collision_density"),
        coSpec("texture.pitch_range_overlap", MetricCategory::Arrangement,
               "pitched parts (role not drums/percussion) with notes of positive duration; per unordered pair overlap = max(0, min(maxA, maxB) - max(minA, minB)) / (max(maxA, maxB) - min(minA, minB)), 1 when that joint span is 0; raw = mean over pairs; normalized = raw",
               "semitones / semitones (0..1)", "parts share more of the same pitch range", 0.0, 0.5, "pitched part pairs", "min(1, pairs / 6)",
               "fewer than two pitched parts with notes", "shared-input: arrangement.role_separation, arrangement.register_collisions"),
        coSpec("melody.late_song_surprise", MetricCategory::Melody,
               "lead line = the melody line of the melody metrics (MG-617: top note per onset of the melody tracks); each pitch event's information content IC = -log2 P from a PPM model over orders 0..3 (interpolated escape method C, P_k(x) = (c(x) + d P_{k-1}(x)) / (t + d), order -1 uniform 1/128, unseen contexts skipped) trained online on the song's earlier events only; n = bars to the last note end, q = ceil(n / 4); early IC = mean over events starting in bars < q, late IC = mean over bars >= n - q; raw = late IC; normalized = min(1, raw / 7); the explanation gives early IC, late - early and predictability = -late IC" + doubt,
               "bits", "the last quarter of the song is less predictable from what came before", 0.14, 0.57, "lead line", "min(1, lead notes / 128)",
               "fewer than 32 lead notes, or no lead event in the first or the last quarter of the bars", "shared-input: melody.pitch_entropy, melody.motif_recurrence",
               "original implementation; formula from research ruling MG-2051 (2026-12-19); PPM after Pearce 2005 and Pearce and Wiggins 2012 (concept only)"),
        coSpec("form.hierarchy_depth", MetricCategory::LongForm,
               "n = bars to the last note end; for block sizes s in {1, 2, 4, 8, 16} bars, full blocks of s bars from bar 0; block content = set of (onset tick - block start tick, pitch) of pitched notes of positive duration starting in the block; a size counts when some block j repeats an earlier non-adjacent block i < j - 1 with Jaccard >= 0.9 (both non-empty); raw = counted sizes (0..5); normalized = raw / 5" + doubt,
               "block sizes (0..5)", "repetition happens at more levels of the bar hierarchy", 0.2, 0.8, "bars", "min(1, bars / 32)", "fewer than 8 bars",
               "shared-input: form.repeated_block_coverage, form.structureness_short"),
    };
}

std::vector<MetricValue> computeCoordinationMetrics(const Composition& c) {
    if (core::guardMetricFamily("coordination")) return {};  // MG-1146: a denied family is never computed in a GEN tool call
    const auto specs = coordinationSpecs();
    const int bars = songBars(c);
    std::vector<MetricValue> out;
    out.push_back(onsetAlignment(c, specs[0], bars));
    out.push_back(rangeOverlap(c, specs[1]));
    out.push_back(lateSurprise(c, specs[2], bars));
    out.push_back(hierarchyDepth(c, specs[3], bars));
    return out;
}

// MG-2997: the signed excess of every part pair texture.onset_alignment_excess averages, over bars 1..n (n = bars to the
// last note end); with a track, only the pairs that track leads and their mean.
MetricDetailsPart alignmentDetails(const Composition& c, const std::optional<std::size_t>& track) {
    MetricDetailsPart d;
    const auto specs = coordinationSpecs();
    const int bars = songBars(c);
    std::vector<AlignmentPair> all;
    d.value = onsetAlignment(c, specs[0], bars, &all);
    Json pairs = Json::array();
    double sum = 0;
    std::size_t kept = 0;
    for (const auto& p : all) {
        if (track && p.lead != *track) continue;
        Json j = Json::object();
        j["lead"] = detailsTrackName(c, p.lead);
        j["other"] = detailsTrackName(c, p.other);
        j["share"] = p.share;
        j["reference"] = p.reference;
        j["excess"] = p.share - p.reference;
        pairs.push(std::move(j));
        sum += p.share - p.reference;
        ++kept;
    }
    d.section["pairs"] = std::move(pairs);
    Json span = Json::array();
    if (bars >= 1) {
        span.push(1);
        span.push(bars);
    }
    d.section["span"] = std::move(span);
    d.section["track"] = track ? Json(detailsTrackName(c, *track)) : Json();
    d.section["track_mean"] = track && kept > 0 ? Json(sum / double(kept)) : Json();
    return d;
}

}  // namespace detail

}  // namespace mg::analysis
