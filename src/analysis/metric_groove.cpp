// MG-264 cross-track groove descriptors: how the parts (tracks with notes) relate in time. Following the
// research-register decision for Janata et al. 2012 (S025), the family describes shared-pulse coherence
// between tracks (onset alignment, coverage, collisions, accent agreement, timing offsets) rather than raw
// density. Values are descriptors, never a groove or pleasure prediction (Witek et al. 2014, S020; Madison
// 2006, S024); genre-conditioned advisory ranges live in metric_style.cpp. Independent implementation; Qt-free.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <map>
#include <set>

#include "metric_families.h"
#include "metric_details_parts.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {
bool isDrumTrack(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }
bool hasNotes(const Track& t) { return std::any_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.duration > 0; }); }

MetricSpec grooveSpec(std::string id, std::string formula, std::string units, std::string direction, double lo, double hi, std::string scope,
                      std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Rhythm;
    s.family = "groove";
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
    s.fixture = "tests/unit/test_metric_groove.cpp synthetic multitrack fixtures and genre interpretation; reference fixtures; oracle tests/oracles/metric_family";
    return s;
}
const std::string kParts = "parts = tracks with notes of positive duration (track order); tol = ppq / 8 ticks (a thirty-second note, inclusive)";
const std::string kGrid = "MG-263 sixteenth grid (meter map, declared swing, floor(x + 0.5))";
std::string fmt(double v) { return std::to_string(v).substr(0, 6); }
}  // namespace

namespace detail {

namespace {
// Occupied grid slots per part and how many parts strike each slot (moved unchanged from computeGrooveMetrics, MG-264).
struct GrooveSlots {
    std::map<long long, int> count;
    std::size_t busiest = 0;
};

GrooveSlots grooveSlots(const std::vector<const Track*>& parts, const SixteenthGrid& g) {
    std::vector<std::set<long long>> slots;
    for (auto* t : parts) {
        std::set<long long> st;
        for (const auto& n : t->notes) if (n.duration > 0) st.insert(g.slotOf(n.start));
        slots.push_back(std::move(st));
    }
    GrooveSlots gs;
    for (const auto& st : slots) {
        gs.busiest = std::max(gs.busiest, st.size());
        for (long long x : st) ++gs.count[x];
    }
    return gs;
}

// MG-2997: the sampled span of groove.complementary_coverage: bars 0..last onset bar of the grid and their slots.
struct SampledSpan {
    std::size_t bars = 0;
    long long slots = 0;
};

// groove.complementary_coverage (body moved unchanged from computeGrooveMetrics, MG-264); `span`, when given, receives
// the sampled bars and slots U (MG-2997 details).
MetricValue complementaryCoverage(const SixteenthGrid& g, const GrooveSlots& gs, const MetricSpec& spec, SampledSpan* span) {
    const auto& count = gs.count;
    const std::size_t busiest = gs.busiest;
    std::size_t lastBar = 0;
    for (auto& [x, n] : count) lastBar = std::max(lastBar, g.where(x).first);
    long long universe = 0;
    std::size_t sampled = 0;
    for (std::size_t bi = 0; bi <= lastBar && bi < g.bars.size(); ++bi) {
        universe += g.slotsIn(bi);
        ++sampled;
    }
    if (span) *span = {sampled, universe};
    long long denom = universe - static_cast<long long>(busiest);
    if (denom <= 0) return unknownValue(spec, "the busiest part occupies every grid slot");
    double r = double(static_cast<long long>(count.size()) - static_cast<long long>(busiest)) / double(denom);
    return knownValue(spec, r, r, confidenceFor(count.size(), 64),
                      std::to_string(count.size() - busiest) + " of " + std::to_string(denom) + " slots left by the busiest part are filled by other parts");
}
}  // namespace

std::vector<MetricSpec> grooveSpecs() {
    return {
        grooveSpec("groove.kick_bass_alignment",
                   kParts + "; K = distinct onset ticks of kick notes (pitch 35 or 36 on drum tracks: role drums/percussion or channel 10), B = distinct onset ticks of Bass-role tracks; raw = (K onsets with a B onset within tol + B onsets with a K onset within tol) / (|K| + |B|)",
                   "share of kick and bass onsets", "kick and bass onsets coincide more often", 0.4, 0.9, "kick x bass tracks", "min(1, (|K| + |B|) / 64)",
                   "no kick onset or no bass onset", "independent"),
        grooveSpec("groove.complementary_coverage",
                   kParts + "; " + kGrid + "; S_p = occupied slots of part p; U = all slots of bars 0..last onset bar; raw = (|union S_p| - max |S_p|) / (U - max |S_p|)",
                   "share of the busiest part's empty slots", "other parts fill more of the gaps left by the busiest part", 0.2, 0.8, "parts x bars",
                   "min(1, union slots / 64)", "fewer than two parts, or the busiest part occupies every slot", "shared-input: rhythm.onset_entropy"),
        grooveSpec("groove.accent_agreement",
                   kParts + "; " + kGrid + "; per part and (meter, slot in bar) key: mean over grid onsets of the loudest velocity starting there; raw = mean over part pairs sharing >= 3 keys with variance on both sides of Pearson(profile_a, profile_b); normalized = (raw + 1) / 2",
                   "correlation -1..1", "parts accent the same bar positions more consistently", 0.55, 0.95, "part pairs", "min(1, qualifying pairs / 6)",
                   "no pair of parts with >= 3 shared positions and accent variance", "shared-input: rhythm.metric_accent_alignment"),
        grooveSpec("groove.onset_collision_density",
                   kParts + "; " + kGrid + "; raw = slots holding onsets of >= 2 parts / slots holding any onset", "share of occupied slots",
                   "more grid positions are struck by several parts together", 0.15, 0.6, "parts x bars", "min(1, union slots / 64)", "fewer than two parts",
                   "shared-input: arrangement.register_collisions"),
        grooveSpec("groove.timing_deviation",
                   kParts + "; for part pairs i < j, each distinct onset of i is paired with the nearest onset of j within tol (earlier on ties); raw = mean abs(time(a) - time(b)) in milliseconds from the tempo map; normalized = min(1, raw / 30)",
                   "milliseconds", "near-simultaneous onsets of different parts are further apart in time (looser or laid-back feel)", 0.0, 0.5, "part pairs",
                   "min(1, matched pairs / 64)", "no pair of near-coincident onsets in different parts", "shared-input: expression.microtiming"),
    };
}

std::vector<MetricValue> computeGrooveMetrics(const Composition& c, const RhythmSettings& s) {
    if (core::guardMetricFamily("groove")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = grooveSpecs();
    std::vector<const Track*> parts;
    for (const auto& t : c.tracks) if (hasNotes(t)) parts.push_back(&t);
    const Tick tol = Tick(c.timeMap.ppq()) / 8;

    // 1 kick-bass alignment
    {
        std::set<Tick> k, b;
        for (auto* t : parts)
            for (const auto& n : t->notes) {
                if (n.duration <= 0) continue;
                if (isDrumTrack(*t) && (n.pitch == 35 || n.pitch == 36)) k.insert(n.start);
                if (t->role == TrackRole::Bass) b.insert(n.start);
            }
        auto near = [tol](const std::set<Tick>& set, Tick x) {
            auto it = set.lower_bound(x - tol);
            return it != set.end() && *it <= x + tol;
        };
        if (k.empty() || b.empty()) out.push_back(unknownValue(specs[0], k.empty() ? "no kick (GM 35/36) onset on a drum track" : "no Bass-role track onset"));
        else {
            std::size_t mk = 0, mb = 0;
            for (Tick x : k) mk += near(b, x);
            for (Tick x : b) mb += near(k, x);
            double r = double(mk + mb) / double(k.size() + b.size());
            out.push_back(knownValue(specs[0], r, r, confidenceFor(k.size() + b.size(), 64),
                                     std::to_string(mk) + " of " + std::to_string(k.size()) + " kicks and " + std::to_string(mb) + " of " + std::to_string(b.size()) + " bass onsets coincide within " + std::to_string(tol) + " ticks"));
        }
    }
    if (parts.size() < 2) {
        for (std::size_t i = 1; i < specs.size(); ++i) out.push_back(unknownValue(specs[i], "fewer than two parts with notes"));
        return out;
    }
    const SixteenthGrid g = makeSixteenthGrid(c, s);
    const GrooveSlots gs = grooveSlots(parts, g);
    const std::map<long long, int>& count = gs.count;
    // 2 complementary coverage
    out.push_back(complementaryCoverage(g, gs, specs[1], nullptr));
    // 3 accent agreement
    {
        using Key = std::array<int, 3>;
        std::vector<std::map<Key, double>> profiles;
        for (auto* t : parts) {
            std::map<long long, int> loud;
            for (const auto& n : t->notes)
                if (n.duration > 0) {
                    long long x = g.slotOf(n.start);
                    loud[x] = std::max(loud[x], n.velocity);
                }
            std::map<Key, std::pair<double, int>> acc;
            for (auto& [x, v] : loud) {
                auto [bi, sl] = g.where(x);
                auto& e = acc[Key{g.bars[bi].num, g.bars[bi].den, sl}];
                e.first += double(v);
                e.second += 1;
            }
            std::map<Key, double> prof;
            for (auto& [key, e] : acc) prof[key] = e.first / double(e.second);
            profiles.push_back(std::move(prof));
        }
        double sum = 0;
        std::size_t pairs = 0;
        for (std::size_t i = 0; i < profiles.size(); ++i)
            for (std::size_t j = i + 1; j < profiles.size(); ++j) {
                std::vector<double> a, b;
                for (auto& [key, v] : profiles[i]) {
                    auto it = profiles[j].find(key);
                    if (it != profiles[j].end()) { a.push_back(v); b.push_back(it->second); }
                }
                if (a.size() < 3) continue;
                double ma = 0, mb = 0;
                for (std::size_t q = 0; q < a.size(); ++q) { ma += a[q]; mb += b[q]; }
                ma /= double(a.size());
                mb /= double(a.size());
                double sxy = 0, sxx = 0, syy = 0;
                for (std::size_t q = 0; q < a.size(); ++q) {
                    sxy += (a[q] - ma) * (b[q] - mb);
                    sxx += (a[q] - ma) * (a[q] - ma);
                    syy += (b[q] - mb) * (b[q] - mb);
                }
                if (sxx <= 1e-12 || syy <= 1e-12) continue;
                sum += sxy / std::sqrt(sxx * syy);
                ++pairs;
            }
        if (pairs == 0) out.push_back(unknownValue(specs[2], "no pair of parts with >= 3 shared positions and accent variance"));
        else out.push_back(knownValue(specs[2], sum / double(pairs), (sum / double(pairs) + 1.0) / 2.0, confidenceFor(pairs, 6),
                                      "mean accent-profile correlation " + fmt(sum / double(pairs)) + " over " + std::to_string(pairs) + " part pairs"));
    }
    // 4 collision density
    {
        std::size_t coll = 0;
        for (auto& [x, n] : count) coll += n >= 2;
        double r = double(coll) / double(count.size());
        out.push_back(knownValue(specs[3], r, r, confidenceFor(count.size(), 64),
                                 std::to_string(coll) + " of " + std::to_string(count.size()) + " occupied slots struck by several parts"));
    }
    // 5 timing deviation (physical milliseconds)
    {
        std::vector<std::vector<Tick>> ons;
        for (auto* t : parts) {
            std::set<Tick> st;
            for (const auto& n : t->notes) if (n.duration > 0) st.insert(n.start);
            ons.emplace_back(st.begin(), st.end());
        }
        double sum = 0;
        std::size_t matches = 0;
        for (std::size_t i = 0; i < ons.size(); ++i)
            for (std::size_t j = i + 1; j < ons.size(); ++j)
                for (Tick a : ons[i]) {
                    auto it = std::lower_bound(ons[j].begin(), ons[j].end(), a);
                    const Tick* best = nullptr;
                    if (it != ons[j].begin() && a - *std::prev(it) <= tol) best = &*std::prev(it);  // earlier candidate first: wins ties
                    if (it != ons[j].end() && *it - a <= tol && (!best || *it - a < a - *best)) best = &*it;
                    if (!best) continue;
                    sum += std::abs(c.timeMap.tickToSeconds(a) - c.timeMap.tickToSeconds(*best)) * 1000.0;
                    ++matches;
                }
        if (matches == 0) out.push_back(unknownValue(specs[4], "no pair of near-coincident onsets in different parts"));
        else out.push_back(knownValue(specs[4], sum / double(matches), sum / double(matches) / 30.0, confidenceFor(matches, 64),
                                      "mean inter-part offset " + fmt(sum / double(matches)) + " ms over " + std::to_string(matches) + " near-coincident onset pairs"));
    }
    return out;
}

// MG-2997: how much of the song groove.complementary_coverage sampled: its grid bars 0..last onset bar and their slots,
// the song's bars to the last note end, and the share (3 decimals). Null sampled fields when the metric samples nothing
// (fewer than two parts).
MetricDetailsPart gridDetails(const Composition& c, const RhythmSettings& s) {
    MetricDetailsPart d;
    const auto specs = grooveSpecs();
    std::vector<const Track*> parts;
    for (const auto& t : c.tracks) if (hasNotes(t)) parts.push_back(&t);
    Tick lastEnd = -1;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) lastEnd = std::max(lastEnd, n.end());
    const int fullBars = lastEnd > 0 ? c.timeMap.tickToBar(lastEnd - 1).bar + 1 : 0;
    d.section["full_bars"] = fullBars;
    if (parts.size() < 2) {
        d.value = unknownValue(specs[1], "fewer than two parts with notes");
        d.section["sampled_bars"] = Json();
        d.section["sampled_slots"] = Json();
        d.section["coverage_share"] = Json();
        return d;
    }
    const SixteenthGrid g = makeSixteenthGrid(c, s);
    SampledSpan span;
    d.value = complementaryCoverage(g, grooveSlots(parts, g), specs[1], &span);
    d.section["sampled_bars"] = Json(static_cast<std::uint64_t>(span.bars));
    d.section["sampled_slots"] = Json(static_cast<std::int64_t>(span.slots));
    d.section["coverage_share"] = fullBars > 0 ? Json(std::round(double(span.bars) / double(fullBars) * 1000.0) / 1000.0) : Json();
    return d;
}

}  // namespace detail

std::vector<MetricValue> computeGrooveDescriptors(const Composition& c, const RhythmSettings& s) { return detail::computeGrooveMetrics(c, s); }

}  // namespace mg::analysis
