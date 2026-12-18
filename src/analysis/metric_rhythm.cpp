// MG-263 rhythmic descriptors on a meter-aware sixteenth grid. All notes with positive duration take part
// (drums included: rhythm is texture-wide). Optional deswing (declared swing ratio) maps the swing point of
// each quarter note onto the straight off-beat before quantization. The syncopation estimate follows the
// relational idea attributed to Longuet-Higgins & Lee 1984 (register S019, known via secondary summaries
// such as Fitch & Rosenfeld 2007, S023; see also Gomez et al. 2005, S022): a note on a weak position followed
// by silence or a held note over a stronger position is syncopated by the strength difference.
// Syncopation is a descriptor, never to be maximized (inverted-U findings, Witek et al. 2014, S020).
// Independent implementation; Qt-free.
#include <algorithm>
#include <array>
#include <cmath>
#include <set>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

RhythmSettings rhythmSettingsFrom(const Composition& c) {
    RhythmSettings s;
    auto it = c.metadata.find("analysis.swing");
    if (it == c.metadata.end()) return s;
    try {
        std::size_t used = 0;
        double v = std::stod(it->second, &used);
        if (used == it->second.size() && std::isfinite(v) && v > 0.0 && v < 1.0) s.swing = v;
    } catch (...) {
        // malformed values are ignored (documented): metrics never fail on metadata
    }
    return s;
}

int metricLevel(int numerator, int denominator, int slot) {
    if (numerator < 1 || numerator > 64) return -1;
    if (denominator != 1 && denominator != 2 && denominator != 4 && denominator != 8 && denominator != 16) return -1;
    const int n = numerator * 16 / denominator;
    if (slot < 0 || slot >= n) return -1;
    std::vector<int> splits;
    if (denominator == 8 && (numerator == 6 || numerator == 9 || numerator == 12)) {
        splits = {numerator / 3, 3, 2};  // compound: dotted beats, eighths, sixteenths
    } else {
        if (numerator == 4) splits = {2, 2};
        else if (numerator > 1) splits = {numerator};
        for (int perBeat = 16 / denominator; perBeat > 1; perBeat /= 2) splits.push_back(2);
    }
    int unit = n;
    if (slot % unit == 0) return 0;
    int level = 0;
    for (int sp : splits) {
        unit /= sp;
        ++level;
        if (unit > 0 && slot % unit == 0) return level;
    }
    return level;  // unreachable for valid meters (finest unit is one sixteenth)
}

namespace detail {
std::size_t SixteenthGrid::barIndex(Tick t) const {
    auto it = std::upper_bound(bars.begin(), bars.end(), t, [](Tick x, const GridBar& b) { return x < b.start; });
    return it == bars.begin() ? 0 : std::size_t(it - bars.begin()) - 1;
}
long long SixteenthGrid::slotOf(Tick tick) const {
    const GridBar& b = bars[barIndex(tick)];
    double t2 = double(tick);
    if (swing != 0.5) {
        Tick tib = tick - b.start;
        Tick q = (tib / ppq) * ppq;
        double x = double(tib - q);
        double sp = swing * double(ppq), half = double(ppq) / 2.0;
        double xd = x < sp ? x * half / sp : half + (x - sp) * half / (double(ppq) - sp);
        t2 = double(b.start) + double(q) + xd;
    }
    return static_cast<long long>(std::floor(t2 / unit + 0.5));
}
std::pair<std::size_t, int> SixteenthGrid::where(long long g) const {
    double gt = double(g) * unit;
    std::size_t bi = barIndex(static_cast<Tick>(gt));
    return {bi, static_cast<int>(std::floor((gt - double(bars[bi].start)) / unit))};
}
int SixteenthGrid::slotsIn(std::size_t bi) const { return bars[bi].num * 16 / bars[bi].den; }
int SixteenthGrid::level(long long g) const {
    auto [bi, s] = where(g);
    return metricLevel(bars[bi].num, bars[bi].den, s);
}
}  // namespace detail

namespace {
struct Grid : detail::SixteenthGrid {
    std::vector<std::vector<const Note*>> trackNotes;  // per track, duration > 0
    std::vector<const Note*> all;
};

Grid makeGrid(const Composition& c, const RhythmSettings& s) {
    Grid g;
    g.ppq = c.timeMap.ppq();
    g.unit = double(g.ppq) / 4.0;
    g.swing = s.swing;
    Tick last = 0;
    for (const auto& t : c.tracks) {
        std::vector<const Note*> v;
        for (const auto& n : t.notes)
            if (n.duration > 0) { v.push_back(&n); g.all.push_back(&n); last = std::max(last, n.end()); }
        g.trackNotes.push_back(std::move(v));
    }
    // bars up to well past the last note end (rounding may move an onset into the next bar)
    Tick start = 0;
    for (int b = 0; start <= last + Tick(16) * g.ppq; ++b) {
        auto m = c.timeMap.meterAtBar(b);
        g.bars.push_back({start, m.numerator, m.denominator});
        Tick len = c.timeMap.ticksPerBar(b);
        if (len <= 0) break;
        start += len;
    }
    if (g.bars.empty()) g.bars.push_back({0, 4, 4});
    return g;
}

}  // namespace

detail::SixteenthGrid detail::makeSixteenthGrid(const Composition& c, const RhythmSettings& s) { return makeGrid(c, s); }

namespace {
std::map<long long, double> onsetAccents(const Grid& g) {
    std::map<long long, double> m;
    for (auto* n : g.all) m[g.slotOf(n->start)] += double(n->velocity);
    return m;
}

MetricSpec rhythmSpec(std::string id, std::string formula, std::string units, std::string direction, double lo, double hi, std::string scope,
                      std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Rhythm;
    s.family = "rhythm.ext";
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
    s.fixture = "tests/unit/test_metric_rhythm.cpp 4/4, 3/4, 6/8 and swing fixtures; reference fixtures; oracle tests/oracles/metric_family_oracle.py";
    return s;
}
const std::string kGrid =
    "grid = sixteenth notes; onsets of all notes (drums included, duration > 0) after optional deswing (metadata analysis.swing) quantized with floor(x + 0.5); levels from the bar's metrical hierarchy (0 = bar start)";
std::string fmt(double v) { return std::to_string(v).substr(0, 6); }
double entropyOf(const std::map<long long, double>& h) {
    double tot = 0, e = 0;
    for (auto& [k, v] : h) tot += v;
    if (tot <= 0) return 0.0;
    for (auto& [k, v] : h)
        if (v > 0) e -= (v / tot) * std::log2(v / tot);
    return e;
}
}  // namespace

std::map<int, int> interOnsetHistogram(const Composition& c, const RhythmSettings& s) {
    auto g = makeGrid(c, s);
    auto acc = onsetAccents(g);
    std::map<int, int> h;
    long long prev = 0;
    bool first = true;
    for (auto& [slot, v] : acc) {
        if (!first) ++h[int(slot - prev)];
        prev = slot;
        first = false;
    }
    return h;
}

namespace detail {

std::vector<MetricSpec> rhythmSpecs() {
    return {
        rhythmSpec("rhythm.onset_entropy", kGrid + "; histogram of (meter, slot in bar) over distinct grid onsets; raw = H bits; normalized = raw / log2(slots per bar of the longest onset bar)",
                   "bits", "onsets spread over more bar positions", 0.3, 0.8, "song (all tracks)", "min(1, distinct onsets / 64)", "no notes",
                   "shared-input: rhythm.meter_coherence"),
        rhythmSpec("rhythm.ioi_median", kGrid + "; inter-onset intervals between consecutive distinct grid onsets (sixteenths; histogram via interOnsetHistogram); raw = median / 4 (mean of the two middle values for even counts); normalized = min(1, raw / 4)",
                   "quarter notes", "longer typical gap between onsets", 0.05, 0.25, "song (all tracks)", "min(1, intervals / 64)", "fewer than two distinct onsets",
                   "shared-input: rhythm.diversity"),
        rhythmSpec("rhythm.duration_entropy", "note durations of all notes (duration > 0) in sixteenths, floor(d / sixteenth + 0.5) clamped to 1..64; raw = H bits; normalized = raw / log2(64)",
                   "bits", "more varied note durations", 0.15, 0.6, "song (all tracks)", "min(1, notes / 64)", "no notes", "shared-input: expression.articulation_variety"),
        rhythmSpec("rhythm.lhl_syncopation", kGrid + "; per track, consecutive distinct onsets N, M: R = strongest slot strictly between (strength = -level); add strength(R) - strength(N) when positive (a silent bar start counts); raw = sum / onset pairs; normalized = min(1, raw / 4)",
                   "metrical levels per onset pair", "more weak-position onsets followed by silence or a held note over a stronger position", 0.05, 0.4,
                   "track (pooled)", "min(1, onset pairs / 64)", "no track with two distinct onsets", "shared-input: rhythm.syncopation"),
        rhythmSpec("rhythm.pattern_similarity", kGrid + "; per bar with onsets (first 256 such bars) the set of onset slots; raw = mean over all pairs of bars with equal slot count of 1 - |symmetric difference| / slots",
                   "share", "bar onset patterns more alike across the whole piece", 0.5, 0.95, "bar pairs (all tracks)", "min(1, bars / 16)",
                   "fewer than two bars of equal length with onsets", "shared-input: rhythm.groove_consistency"),
        rhythmSpec("rhythm.metric_accent_alignment", kGrid + "; per distinct grid onset: accent = summed velocity of notes starting there, strength = -level; raw = Pearson(accent, strength); normalized = (raw + 1) / 2",
                   "correlation -1..1", "accumulated onset accents fall more on metrically strong positions", 0.55, 0.95, "song (all tracks)",
                   "min(1, distinct onsets / 64)", "fewer than three distinct onsets, or no variance in accent or strength", "shared-input: rhythm.accent_alignment"),
    };
}

std::vector<MetricValue> computeRhythmMetrics(const Composition& c, const RhythmSettings& s) {
    if (core::guardMetricFamily("rhythm.ext")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = rhythmSpecs();
    if (std::none_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return std::any_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.duration > 0; }); })) {
        for (const auto& sp : specs) out.push_back(unknownValue(sp, "no notes"));
        return out;
    }
    const Grid g = makeGrid(c, s);
    const auto acc = onsetAccents(g);
    const std::string sw = s.swing != 0.5 ? " (deswung, swing " + fmt(s.swing) + ")" : "";
    // 1 onset entropy
    {
        std::map<long long, double> h;
        int maxSlots = 1;
        for (auto& [slot, v] : acc) {
            auto [bi, sl] = g.where(slot);
            long long key = (static_cast<long long>(g.bars[bi].num) * 100 + g.bars[bi].den) * 1000 + sl;
            h[key] += 1;
            maxSlots = std::max(maxSlots, g.slotsIn(bi));
        }
        double e = entropyOf(h);
        out.push_back(knownValue(specs[0], e, maxSlots > 1 ? e / std::log2(double(maxSlots)) : 0.0, confidenceFor(acc.size(), 64),
                                 "onset-position entropy " + fmt(e) + " bits over " + std::to_string(acc.size()) + " onsets, " + std::to_string(h.size()) + " positions" + sw));
    }
    // 2 IOI median
    {
        std::vector<long long> iv;
        long long prev = 0;
        bool first = true;
        for (auto& [slot, v] : acc) {
            if (!first) iv.push_back(slot - prev);
            prev = slot;
            first = false;
        }
        if (iv.empty()) out.push_back(unknownValue(specs[1], "fewer than two distinct onsets"));
        else {
            std::sort(iv.begin(), iv.end());
            std::size_t k = iv.size();
            double med = k % 2 ? double(iv[k / 2]) : (double(iv[k / 2 - 1]) + double(iv[k / 2])) / 2.0;
            double q = med / 4.0;
            out.push_back(knownValue(specs[1], q, q / 4.0, confidenceFor(k, 64), "median inter-onset interval " + fmt(med) + " sixteenths over " + std::to_string(k) + " intervals" + sw));
        }
    }
    // 3 duration entropy
    {
        std::map<long long, double> h;
        for (auto* n : g.all) {
            long long q = static_cast<long long>(std::floor(double(n->duration) / g.unit + 0.5));
            h[std::clamp(q, 1LL, 64LL)] += 1;
        }
        double e = entropyOf(h);
        out.push_back(knownValue(specs[2], e, e / 6.0, confidenceFor(g.all.size(), 64), "duration entropy " + fmt(e) + " bits over " + std::to_string(g.all.size()) + " notes, " + std::to_string(h.size()) + " duration classes"));
    }
    // 4 LHL-style syncopation
    {
        double total = 0;
        std::size_t pairs = 0;
        for (const auto& tn : g.trackNotes) {
            std::set<long long> on;
            for (auto* n : tn) on.insert(g.slotOf(n->start));
            std::vector<long long> v(on.begin(), on.end());
            for (std::size_t i = 1; i < v.size(); ++i) {
                ++pairs;
                const long long a = v[i - 1], b = v[i];
                if (b - a < 2) continue;
                const int sa = -g.level(a);
                auto [bi, sl] = g.where(a);
                int best;
                const long long nextBar = bi + 1 < g.bars.size() ? static_cast<long long>(std::llround(double(g.bars[bi + 1].start) / g.unit)) : b;
                if (nextBar < b) best = 0;  // a bar start lies strictly between (strongest possible)
                else {
                    best = -1000;
                    for (long long x = a + 1; x < b; ++x) best = std::max(best, -g.level(x));
                }
                if (best > sa) total += double(best - sa);
            }
        }
        if (pairs == 0) out.push_back(unknownValue(specs[3], "no track with two distinct onsets"));
        else out.push_back(knownValue(specs[3], total / double(pairs), total / double(pairs) / 4.0, confidenceFor(pairs, 64),
                                      "syncopation " + fmt(total) + " level units over " + std::to_string(pairs) + " onset pairs" + sw));
    }
    // 5 pattern similarity
    {
        std::map<std::size_t, std::vector<char>> perBar;
        for (auto& [slot, v] : acc) {
            auto [bi, sl] = g.where(slot);
            auto& vec = perBar[bi];
            if (vec.empty()) vec.assign(std::size_t(g.slotsIn(bi)), 0);
            if (sl >= 0 && sl < int(vec.size())) vec[std::size_t(sl)] = 1;
        }
        std::vector<const std::vector<char>*> keep;
        for (auto& [bi, vec] : perBar) {
            if (keep.size() >= 256) break;
            keep.push_back(&vec);
        }
        double sum = 0;
        std::size_t n = 0;
        for (std::size_t i = 0; i < keep.size(); ++i)
            for (std::size_t j = i + 1; j < keep.size(); ++j) {
                if (keep[i]->size() != keep[j]->size()) continue;
                std::size_t diff = 0;
                for (std::size_t k = 0; k < keep[i]->size(); ++k) diff += (*keep[i])[k] != (*keep[j])[k];
                sum += 1.0 - double(diff) / double(keep[i]->size());
                ++n;
            }
        if (n == 0) out.push_back(unknownValue(specs[4], "fewer than two bars of equal length with onsets"));
        else out.push_back(knownValue(specs[4], sum / double(n), sum / double(n), confidenceFor(keep.size(), 16),
                                      "mean onset-pattern similarity " + fmt(sum / double(n)) + " over " + std::to_string(n) + " bar pairs (" + std::to_string(keep.size()) + " bars)" + sw +
                                          // MG-3527: the measured scope when the 256-bar cap applied (value unchanged)
                                          (perBar.size() > keep.size() ? " (first " + std::to_string(keep.size()) + " of " + std::to_string(perBar.size()) + " bars)" : std::string())));
    }
    // 6 metric accent alignment
    {
        if (acc.size() < 3) out.push_back(unknownValue(specs[5], "fewer than three distinct onsets"));
        else {
            std::vector<double> a, st;
            for (auto& [slot, v] : acc) { a.push_back(v); st.push_back(-double(g.level(slot))); }
            double ma = 0, ms = 0;
            for (std::size_t i = 0; i < a.size(); ++i) { ma += a[i]; ms += st[i]; }
            ma /= double(a.size());
            ms /= double(a.size());
            double sxy = 0, sxx = 0, syy = 0;
            for (std::size_t i = 0; i < a.size(); ++i) {
                sxy += (a[i] - ma) * (st[i] - ms);
                sxx += (a[i] - ma) * (a[i] - ma);
                syy += (st[i] - ms) * (st[i] - ms);
            }
            if (sxx <= 1e-12 || syy <= 1e-12) out.push_back(unknownValue(specs[5], sxx <= 1e-12 ? "no accent variance across onsets" : "all onsets on equally strong positions"));
            else {
                double r = sxy / std::sqrt(sxx * syy);
                out.push_back(knownValue(specs[5], r, (r + 1.0) / 2.0, confidenceFor(a.size(), 64),
                                         "Pearson " + fmt(r) + " between summed onset velocity and metrical strength over " + std::to_string(a.size()) + " onsets" + sw));
            }
        }
    }
    return out;
}

}  // namespace detail

std::vector<MetricValue> computeRhythmDescriptors(const Composition& c, const RhythmSettings& s) { return detail::computeRhythmMetrics(c, s); }

}  // namespace mg::analysis
