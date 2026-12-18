// MG-265 texture descriptors: how thick the texture is while something sounds (distinct sounding pitches and
// octave bands, weighted exactly by time), whether notes enter over held notes, how much of the timeline is
// silent, how the number of sounding tracks changes from beat to beat, and the shape of note density over the
// bars. Concepts follow the MusPy metric documentation (polyphony, empty-beat rate; register S030) with own
// definitions in exact ticks; jSymbolic (S031) served only as a coverage checklist. Neutral descriptors: no
// texture value is better than another, and polyphony is a count of sounding pitches, not of perceived voices
// (Huron 1989, S061). Independent implementation; Qt-free.
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <map>
#include <optional>
#include <set>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {
constexpr std::size_t kMaxBeats = 65536;

MetricSpec textureSpec(std::string id, std::string formula, std::string units, std::string direction, double lo, double hi, std::string scope,
                       std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Arrangement;
    s.family = "texture";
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
    s.fixture = "tests/unit/test_metric_texture.cpp empty, monophonic, polyphonic, block-chord, layering and arch fixtures; reference fixtures; oracle tests/oracles/metric_family_oracle.py";
    return s;
}
const std::string kSweep =
    "pitched notes (role not drums/percussion, duration > 0, pitch 0..127) sound on [start, start + duration); segments between consecutive note boundaries; "
    "d = distinct sounding pitches, o = distinct octave bands (pitch div 12); active time T = total length of segments with d > 0";
const std::string kBeats =
    "beats from the meter map (beat = denominator note, ticksPerBar / ticksPerBeat beats per bar) starting before the end of the last note of any track (duration > 0), at most the first 65536";
std::string fmt(double v) { return std::to_string(v).substr(0, 6); }

struct Interval { Tick start; Tick end; };

// Sorted, merged sounding intervals of one track.
std::vector<Interval> merged(const Track& t) {
    std::vector<Interval> v;
    for (const auto& n : t.notes) if (n.duration > 0) v.push_back({n.start, n.start + n.duration});
    std::sort(v.begin(), v.end(), [](const Interval& a, const Interval& b) { return a.start < b.start; });
    std::vector<Interval> out;
    for (const auto& x : v) {
        if (!out.empty() && x.start <= out.back().end) out.back().end = std::max(out.back().end, x.end);
        else out.push_back(x);
    }
    return out;
}
bool overlaps(const std::vector<Interval>& iv, Tick s, Tick e) {
    // last interval starting before e; merged intervals are disjoint and sorted
    auto it = std::lower_bound(iv.begin(), iv.end(), e, [](const Interval& a, Tick x) { return a.start < x; });
    if (it == iv.begin()) return false;
    return std::prev(it)->end > s;
}
// MG-3527: total counts the beats past the cap too (up to kMaxCountedBeats, a bound for corrupt tick values), so a
// capped detail can state its measured scope.
constexpr std::size_t kMaxCountedBeats = 16 * kMaxBeats;
std::vector<Interval> beatsOf(const Composition& c, Tick lastEnd, std::size_t& total) {
    std::vector<Interval> beats;
    total = 0;
    for (int b = 0; total < kMaxCountedBeats; ++b) {
        const Tick bs = c.timeMap.barToTick(b);
        if (bs >= lastEnd) break;
        const Tick tpb = c.timeMap.ticksPerBeat(b);
        const Tick n = tpb > 0 ? c.timeMap.ticksPerBar(b) / tpb : 0;
        if (n <= 0) break;
        for (Tick k = 0; k < n && total < kMaxCountedBeats; ++k) {
            const Tick s = bs + k * tpb;
            if (s >= lastEnd) break;
            ++total;
            if (beats.size() < kMaxBeats) beats.push_back({s, s + tpb});
        }
    }
    return beats;
}
}  // namespace

namespace detail {

std::vector<MetricSpec> textureSpecs() {
    return {
        textureSpec("texture.polyphony_mean", kSweep + "; raw = sum(d x length) / T; normalized = (raw - 1) / 7",
                    "pitches", "more distinct pitches sound together while music is playing", 0.0, 0.6, "song (pitched tracks, sounding time)",
                    "min(1, pitched notes / 64)", "no pitched note", "shared-input: arrangement.polyphony"),
        textureSpec("texture.polyphony_variance", kSweep + "; raw = sum(length x (d - mean)^2) / T (population); normalized = raw / 4",
                    "pitches squared", "the number of sounding pitches changes more over time", 0.0, 0.4, "song (pitched tracks, sounding time)",
                    "min(1, pitched notes / 64)", "no pitched note", "shared-input: texture.polyphony_mean"),
        textureSpec("texture.empty_beat_rate", kBeats + "; raw = beats overlapped by no note of any track (drums included) / beats",
                    "share of beats", "more of the timeline is silent", 0.0, 0.25, "song (beats)", "min(1, beats / 64)", "no note",
                    "independent"),
        textureSpec("texture.sustained_overlap",
                    "distinct onset ticks t of pitched notes (duration > 0); raw = onset ticks at which a pitched note with start < t < start + duration sounds / onset ticks",
                    "share of onset times", "more notes enter while an earlier note is still held (pad or pedal under moving parts)", 0.1, 0.9,
                    "song (pitched onset times)", "min(1, onset ticks / 64)", "fewer than two distinct pitched onset ticks", "independent"),
        textureSpec("texture.register_occupancy", kSweep + "; raw = sum(o x length) / T; normalized = (raw - 1) / 4",
                    "octave bands", "more octave registers sound at the same time", 0.0, 0.75, "song (pitched tracks, sounding time)",
                    "min(1, pitched notes / 64)", "no pitched note", "shared-input: pitch.range_semitones"),
        textureSpec("texture.active_track_variance", kBeats + "; a_k = tracks with a note overlapping beat k; raw = population variance of a_k; normalized = raw / 4",
                    "tracks squared", "the number of sounding tracks changes more between beats (layering, entries and exits)", 0.0, 0.5,
                    "song (beats x tracks)", "min(1, beats / 64)", "no note, or fewer than two beats", "shared-input: arrangement.density_balance"),
        textureSpec("texture.density_arc",
                    "density_i = onsets (all tracks, duration > 0) in bar i / (ticksPerBar(i) / ppq) for bars 0..B-1, B = bar of the last onset + 1 (curve: textureDensityCurve); raw = Pearson(density_i, sin(pi (i + 0.5) / B)); normalized = (raw + 1) / 2",
                    "correlation -1..1", "note density peaks in the middle of the piece (negative: dips in the middle)", 0.0, 1.0, "song (bars)",
                    "min(1, B / 16)", "fewer than three bars, or no density variation", "shared-input: arrangement.section_contrast"),
    };
}

std::vector<MetricValue> computeTextureMetrics(const Composition& c) {
    if (core::guardMetricFamily("texture")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = textureSpecs();

    // pitched sweep
    std::map<Tick, std::vector<std::pair<int, int>>> events;  // tick -> (pitch, +1 / -1)
    std::size_t pitched = 0;
    std::vector<Interval> pitchedNotes;
    for (const auto& t : c.tracks) {
        if (!isPitched(t)) continue;
        for (const auto& n : t.notes) {
            if (n.duration <= 0 || n.pitch < 0 || n.pitch > 127) continue;
            ++pitched;
            events[n.start].push_back({n.pitch, +1});
            events[n.start + n.duration].push_back({n.pitch, -1});
            pitchedNotes.push_back({n.start, n.start + n.duration});
        }
    }
    std::optional<double> occupancy;  // pushed later, in registry order
    if (pitched == 0) {
        out.push_back(unknownValue(specs[0], "no pitched note"));
        out.push_back(unknownValue(specs[1], "no pitched note"));
    } else {
        std::array<int, 128> cnt{};
        std::array<int, 11> band{};
        int d = 0, o = 0;
        struct Seg { double len; int d; int o; };
        std::vector<Seg> segs;
        Tick prev = events.begin()->first;
        for (const auto& [tick, ev] : events) {
            if (tick > prev && d > 0) segs.push_back({double(tick - prev), d, o});
            prev = tick;
            for (auto [p, delta] : ev) {
                const int before = cnt[std::size_t(p)];
                cnt[std::size_t(p)] += delta;
                const int after = cnt[std::size_t(p)];
                if (before == 0 && after > 0) { ++d; if (band[std::size_t(p / 12)]++ == 0) ++o; }
                if (before > 0 && after == 0) { --d; if (--band[std::size_t(p / 12)] == 0) --o; }
            }
        }
        double total = 0, sd = 0, so = 0;
        for (const auto& s : segs) { total += s.len; sd += s.len * s.d; so += s.len * s.o; }
        const double mean = sd / total;
        double var = 0;
        for (const auto& s : segs) var += s.len * (s.d - mean) * (s.d - mean);
        var /= total;
        const double conf = confidenceFor(pitched, 64);
        out.push_back(knownValue(specs[0], mean, (mean - 1.0) / 7.0, conf, "time-weighted mean " + fmt(mean) + " distinct pitches over " + fmt(total) + " sounding ticks"));
        out.push_back(knownValue(specs[1], var, var / 4.0, conf, "time-weighted variance " + fmt(var) + " of the sounding pitch count"));
        occupancy = so / total;
    }

    // beats (all tracks)
    Tick lastEnd = 0;
    bool anyNote = false;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) { anyNote = true; lastEnd = std::max(lastEnd, n.start + n.duration); }
    std::vector<Interval> beats;
    std::size_t totalBeats = 0;
    std::vector<std::vector<Interval>> trackIv;
    if (anyNote) {
        beats = beatsOf(c, lastEnd, totalBeats);
        for (const auto& t : c.tracks) trackIv.push_back(merged(t));
    }
    const std::string beatScope = totalBeats <= beats.size() ? std::string()
                                  : " (first " + std::to_string(beats.size()) + " of " + (totalBeats >= kMaxCountedBeats ? "more than " : "") +
                                        std::to_string(totalBeats) + " beats)";
    std::vector<int> active;
    for (const auto& b : beats) {
        int a = 0;
        for (const auto& iv : trackIv) a += overlaps(iv, b.start, b.end);
        active.push_back(a);
    }
    if (!anyNote || beats.empty()) out.push_back(unknownValue(specs[2], "no note"));
    else {
        const auto empty = std::size_t(std::count(active.begin(), active.end(), 0));
        const double r = double(empty) / double(beats.size());
        out.push_back(knownValue(specs[2], r, r, confidenceFor(beats.size(), 64), std::to_string(empty) + " of " + std::to_string(beats.size()) + " beats silent" + beatScope));
    }

    // sustained overlap
    {
        std::set<Tick> onsets;
        for (const auto& iv : pitchedNotes) onsets.insert(iv.start);
        if (onsets.size() < 2) out.push_back(unknownValue(specs[3], "fewer than two distinct pitched onset ticks"));
        else {
            auto byStart = pitchedNotes;
            std::sort(byStart.begin(), byStart.end(), [](const Interval& a, const Interval& b) { return a.start < b.start; });
            std::size_t i = 0, held = 0;
            Tick maxEnd = 0;
            for (Tick t : onsets) {
                while (i < byStart.size() && byStart[i].start < t) maxEnd = std::max(maxEnd, byStart[i++].end);
                held += maxEnd > t;
            }
            const double r = double(held) / double(onsets.size());
            out.push_back(knownValue(specs[3], r, r, confidenceFor(onsets.size(), 64),
                                     std::to_string(held) + " of " + std::to_string(onsets.size()) + " pitched onset times enter over a held note"));
        }
    }

    // register occupancy
    if (!occupancy) out.push_back(unknownValue(specs[4], "no pitched note"));
    else out.push_back(knownValue(specs[4], *occupancy, (*occupancy - 1.0) / 4.0, confidenceFor(pitched, 64), "time-weighted mean " + fmt(*occupancy) + " octave bands sounding together"));
    // active track variance
    if (!anyNote || beats.size() < 2) out.push_back(unknownValue(specs[5], anyNote ? "fewer than two beats" : "no note"));
    else {
        double m = 0;
        for (int a : active) m += a;
        m /= double(active.size());
        double v = 0;
        for (int a : active) v += (a - m) * (a - m);
        v /= double(active.size());
        out.push_back(knownValue(specs[5], v, v / 4.0, confidenceFor(beats.size(), 64),
                                 "variance " + fmt(v) + " of sounding tracks per beat (mean " + fmt(m) + ") over " + std::to_string(beats.size()) + " beats" + beatScope));
    }

    // density arc
    {
        const auto curve = textureDensityCurve(c);
        const std::size_t B = curve.size();
        bool done = false;
        if (B >= 3) {
            const double pi = 3.14159265358979323846;
            std::vector<double> tmpl(B);
            for (std::size_t i = 0; i < B; ++i) tmpl[i] = std::sin(pi * (double(i) + 0.5) / double(B));
            double mx = 0, my = 0;
            for (std::size_t i = 0; i < B; ++i) { mx += curve[i]; my += tmpl[i]; }
            mx /= double(B);
            my /= double(B);
            double sxy = 0, sxx = 0, syy = 0;
            for (std::size_t i = 0; i < B; ++i) {
                sxy += (curve[i] - mx) * (tmpl[i] - my);
                sxx += (curve[i] - mx) * (curve[i] - mx);
                syy += (tmpl[i] - my) * (tmpl[i] - my);
            }
            if (sxx > 1e-12 && syy > 1e-12) {
                const double r = sxy / std::sqrt(sxx * syy);
                out.push_back(knownValue(specs[6], r, (r + 1.0) / 2.0, confidenceFor(B, 16), "density-arch correlation " + fmt(r) + " over " + std::to_string(B) + " bars"));
                done = true;
            }
        }
        if (!done) out.push_back(unknownValue(specs[6], B < 3 ? "fewer than three bars with onsets up to the last onset" : "no density variation across bars"));
    }
    return out;
}

}  // namespace detail

std::vector<double> textureDensityCurve(const Composition& c) {
    std::vector<int> bars;
    bool any = false;
    Tick last = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0 && n.start >= 0) { any = true; last = std::max(last, n.start); }
    if (!any) return {};
    const int B = c.timeMap.tickToBar(last).bar + 1;
    std::vector<double> d(std::size_t(B), 0.0);
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0 && n.start >= 0) d[std::size_t(c.timeMap.tickToBar(n.start).bar)] += 1.0;
    const double ppq = double(c.timeMap.ppq());
    for (int i = 0; i < B; ++i) d[std::size_t(i)] /= double(c.timeMap.ticksPerBar(i)) / ppq;
    return d;
}

std::vector<MetricValue> computeTextureDescriptors(const Composition& c) { return detail::computeTextureMetrics(c); }

}  // namespace mg::analysis
