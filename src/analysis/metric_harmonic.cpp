// MG-260 harmonic descriptors over the chord map. Chord-tone tests honour declared intentional tensions
// (HarmonicSettings::tensions, intervals above the chord root treated as chord tones; from Composition
// metadata "analysis.tensions", e.g. "2,9"), so planned extensions or dissonance are not misread as errors.
// Consecutive identical chord events (same root and pitch-class set) are merged before progression metrics.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <map>
#include <set>
#include <sstream>

#include "metric_families.h"
#include "metric_details_parts.h"
#include "midigenesis/analysis/metric_details.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

HarmonicSettings harmonicSettingsFrom(const Composition& c) {
    HarmonicSettings s;
    auto it = c.metadata.find("analysis.tensions");
    if (it == c.metadata.end()) return s;
    std::stringstream ss(it->second);
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        try {
            std::size_t used = 0;
            int v = std::stoi(tok, &used);
            if (v >= 0 && v <= 11 && std::find(s.tensions.begin(), s.tensions.end(), v) == s.tensions.end()) s.tensions.push_back(v);
        } catch (...) {
            // malformed entries are ignored (documented): metrics never fail on metadata
        }
    }
    std::sort(s.tensions.begin(), s.tensions.end());
    return s;
}

namespace {
struct MergedChord { Tick start; Tick end; int root; std::vector<int> pcs; };

std::vector<int> pcSet(const ChordEvent& ch) {
    std::vector<int> v;
    for (int p : ch.pitchClasses) v.push_back(theory::pc(p));
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}
std::vector<MergedChord> mergedChords(const Composition& c) {
    std::vector<const ChordEvent*> evs;
    for (const auto& ch : c.chords) if (ch.duration > 0) evs.push_back(&ch);
    std::stable_sort(evs.begin(), evs.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    std::vector<MergedChord> out;
    for (auto* ch : evs) {
        auto s = pcSet(*ch);
        int root = theory::pc(ch->root);
        if (!out.empty() && out.back().root == root && out.back().pcs == s) { out.back().end = std::max(out.back().end, ch->start + ch->duration); continue; }
        out.push_back({ch->start, ch->start + ch->duration, root, s});
    }
    return out;
}
const ChordEvent* chordAtTick(const Composition& c, Tick t) {
    const ChordEvent* best = nullptr;
    for (const auto& ch : c.chords) if (ch.start <= t && t < ch.start + ch.duration) best = &ch;
    return best;
}
bool isChordTone(int pitch, const ChordEvent& ch, const HarmonicSettings& s) {
    int p = theory::pc(pitch);
    for (int x : ch.pitchClasses) if (theory::pc(x) == p) return true;
    int rel = theory::pc(p - ch.root);
    return std::find(s.tensions.begin(), s.tensions.end(), rel) != s.tensions.end();
}

MetricSpec harmonicSpec(std::string id, MetricKind kind, std::string formula, std::string units, std::string direction, double lo, double hi, std::string scope,
                        std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Harmony;
    s.family = "harmony.ext";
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
    s.fixture = "tests/unit/test_metric_harmonic.cpp synthetic harmony comparisons; reference fixtures; oracle tests/oracles/metric_family";
    return s;
}
const std::string kTension = " (chord tone = pitch class in the chord, or interval above the root listed in metadata analysis.tensions)";
}  // namespace

namespace detail {

namespace {
// MG-2997: overlap and chord-tone time of one pitched track (track index in the song), summed as the metric sums them.
struct ChordToneTrack {
    std::size_t index = 0;
    double overlap = 0;
    double chordTone = 0;
};

// harmony.chord_tone_duration (body moved unchanged from computeHarmonicMetrics, MG-260); `perTrack`, when given,
// receives every pitched track with overlap time, in track order (MG-2997 details).
MetricValue chordToneDuration(const Composition& c, const MetricSpec& spec, const HarmonicSettings& hs, const std::string& tens,
                              std::vector<ChordToneTrack>* perTrack) {
    if (c.chords.empty()) return unknownValue(spec, "no chord map");
    double tot = 0, ct = 0;
    std::size_t n = 0;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const auto& t = c.tracks[ti];
        if (!isPitched(t)) continue;
        ChordToneTrack row{ti, 0, 0};
        for (const auto& note : t.notes) {
            bool any = false;
            for (const auto& ch : c.chords) {
                Tick a = std::max(note.start, ch.start), b = std::min(note.end(), ch.start + ch.duration);
                if (b <= a) continue;
                any = true;
                tot += double(b - a);
                row.overlap += double(b - a);
                if (isChordTone(note.pitch, ch, hs)) {
                    ct += double(b - a);
                    row.chordTone += double(b - a);
                }
            }
            if (any) ++n;
        }
        if (perTrack && row.overlap > 0) perTrack->push_back(row);
    }
    if (tot <= 0) return unknownValue(spec, "no pitched note overlaps a chord");
    return knownValue(spec, ct / tot, ct / tot, confidenceFor(n, 64), "chord tones cover " + std::to_string(100.0 * ct / tot).substr(0, 5) + "% of note-chord overlap time" + tens);
}
}  // namespace

std::vector<MetricSpec> harmonicSpecs() {
    using K = MetricKind;
    return {
        harmonicSpec("harmony.chord_tone_duration", K::Conformance,
                     "raw = sum over pitched notes and chord events of overlap time where the note is a chord tone / total note-chord overlap time" + kTension,
                     "share of sounding time", "more sounding time on chord tones (all metric positions)", 0.65, 0.95, "song (all pitched tracks x chord map)",
                     "min(1, overlapping notes / 64)", "no chord map, or no pitched note overlaps a chord", "shared-input: harmony.chord_tone_ratio"),
        harmonicSpec("harmony.accented_nct_resolution", K::Conformance,
                     "melody-line notes starting on a beat that are not chord tones of the chord sounding at their onset and have a following note; resolved when the next note moves by 1-2 semitones to a chord tone of the chord at its own onset; raw = resolved / such notes" + kTension,
                     "share of accented non-chord tones", "more accented non-chord tones resolve by step", 0.5, 1.0, "melody line x chord map",
                     "min(1, accented non-chord tones / 16)", "no chord map, or no accented non-chord tone followed by another note", "shared-input: harmony.chord_tone_ratio"),
        harmonicSpec("harmony.change_rate", K::Descriptor,
                     "merge consecutive chord events with equal root and pitch-class set; raw = (merged chords - 1) / chord-map span in bars (bar length at bar 0); normalized = min(1, raw / 4)",
                     "chord changes per bar", "faster harmonic rhythm", 0.1, 0.5, "song (chord map)", "min(1, chord events / 16)", "no chord map",
                     "independent"),
        harmonicSpec("harmony.common_tone_retention", K::Descriptor,
                     "consecutive merged chords A, B: |pcs(A) intersect pcs(B)| / min(|A|, |B|); raw = mean over changes",
                     "share of pitch classes kept", "more pitch classes held across chord changes", 0.2, 0.7, "song (chord map)", "min(1, changes / 16)",
                     "fewer than two distinct consecutive chords", "independent"),
        harmonicSpec("harmony.progression_entropy", K::Descriptor,
                     "root motions (root(B) - root(A)) mod 12 between consecutive merged chords; raw = H(root-motion histogram) bits; normalized = raw / log2(12)",
                     "bits", "more varied root motion", 0.3, 0.75, "song (chord map)", "min(1, changes / 16)", "fewer than two distinct consecutive chords",
                     "independent"),
        harmonicSpec("harmony.cadence_coverage", K::Conformance,
                     "phrase ends every 4 bars across the chord-map span; at each, last two merged chords (degrees relative to the key tonic): authentic V->I (7->0), plagal IV->I (5->0), deceptive V->vi/VI (7->9|8) or half (ends on 7); raw = phrase ends with any cadence / phrase ends with two chords",
                     "share of phrase ends", "more four-bar phrase ends articulated by a cadence formula (any type)", 0.3, 0.8, "phrase (4 bars)",
                     "min(1, phrase ends / 8)", "no chord map, or no phrase end preceded by two distinct chords", "shared-input: harmony.cadence_strength"),
    };
}

std::vector<MetricValue> computeHarmonicMetrics(const Composition& c, const HarmonicSettings& hs) {
    if (core::guardMetricFamily("harmony.ext")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = harmonicSpecs();
    const std::string tens = hs.tensions.empty() ? "" : " (declared tensions honoured)";
    // 1 chord-tone duration
    out.push_back(chordToneDuration(c, specs[0], hs, tens, nullptr));
    // 2 accented non-chord-tone resolution
    if (c.chords.empty()) out.push_back(unknownValue(specs[1], "no chord map"));
    else {
        auto line = melodyLineOf(c);
        Tick beat = c.timeMap.ticksPerBeat(0);
        std::size_t ncts = 0, resolved = 0;
        for (std::size_t i = 0; i + 1 < line.size(); ++i) {
            if (beat <= 0 || line[i].start % beat != 0) continue;
            const ChordEvent* ch = chordAtTick(c, line[i].start);
            if (!ch || isChordTone(line[i].pitch, *ch, hs)) continue;
            ++ncts;
            int step = std::abs(line[i + 1].pitch - line[i].pitch);
            const ChordEvent* nx = chordAtTick(c, line[i + 1].start);
            if (step >= 1 && step <= 2 && nx && isChordTone(line[i + 1].pitch, *nx, hs)) ++resolved;
        }
        if (ncts == 0) out.push_back(unknownValue(specs[1], "no accented non-chord tone followed by another note"));
        else out.push_back(knownValue(specs[1], double(resolved) / double(ncts), double(resolved) / double(ncts), confidenceFor(ncts, 16),
                                      std::to_string(resolved) + " of " + std::to_string(ncts) + " accented non-chord tones resolve by step to a chord tone" + tens));
    }
    auto merged = mergedChords(c);
    // 3 change rate
    if (merged.empty()) out.push_back(unknownValue(specs[2], "no chord map"));
    else {
        Tick bar = c.timeMap.ticksPerBar(0);
        Tick first = merged.front().start, last = first;
        for (auto& m : merged) last = std::max(last, m.end);
        double bars = bar > 0 ? double(last - first) / double(bar) : 0.0;
        if (bars <= 0) out.push_back(unknownValue(specs[2], "empty chord-map span"));
        else {
            double r = double(merged.size() - 1) / bars;
            out.push_back(knownValue(specs[2], r, r / 4.0, confidenceFor(c.chords.size(), 16), std::to_string(merged.size() - 1) + " chord changes over " + std::to_string(bars).substr(0, 6) + " bars"));
        }
    }
    // 4 common tones, 5 progression entropy
    if (merged.size() < 2) {
        out.push_back(unknownValue(specs[3], "fewer than two distinct consecutive chords"));
        out.push_back(unknownValue(specs[4], "fewer than two distinct consecutive chords"));
    } else {
        double sum = 0;
        std::size_t k = 0;
        std::map<int, double> motion;
        for (std::size_t i = 1; i < merged.size(); ++i) {
            const auto& a = merged[i - 1].pcs;
            const auto& b = merged[i].pcs;
            std::vector<int> inter;
            std::set_intersection(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(inter));
            std::size_t mn = std::min(a.size(), b.size());
            if (mn > 0) { sum += double(inter.size()) / double(mn); ++k; }
            motion[theory::pc(merged[i].root - merged[i - 1].root)] += 1;
        }
        if (k == 0) out.push_back(unknownValue(specs[3], "chords without pitch classes"));
        else out.push_back(knownValue(specs[3], sum / double(k), sum / double(k), confidenceFor(k, 16), "mean common-tone share " + std::to_string(sum / double(k)).substr(0, 5) + " over " + std::to_string(k) + " changes"));
        double h = entropyBits(motion);
        out.push_back(knownValue(specs[4], h, h / std::log2(12.0), confidenceFor(merged.size() - 1, 16), "root-motion entropy " + std::to_string(h).substr(0, 5) + " bits over " + std::to_string(merged.size() - 1) + " changes, " + std::to_string(motion.size()) + " motion types"));
    }
    // 6 cadence coverage
    if (merged.size() < 2) out.push_back(unknownValue(specs[5], merged.empty() ? "no chord map" : "a single chord"));
    else {
        Tick bar = c.timeMap.ticksPerBar(0);
        Tick first = merged.front().start, last = first;
        for (auto& m : merged) last = std::max(last, m.end);
        std::size_t ends = 0, cad = 0, aut = 0, pla = 0, dec = 0, half = 0;
        for (Tick t = first + 4 * bar; bar > 0 && t <= last; t += 4 * bar) {
            // last merged chord starting before t, and its predecessor
            std::size_t idx = merged.size();
            for (std::size_t i = 0; i < merged.size(); ++i) if (merged[i].start < t) idx = i;
            if (idx == merged.size() || idx == 0) continue;
            ++ends;
            int d1 = theory::pc(merged[idx - 1].root - c.key.tonic), d2 = theory::pc(merged[idx].root - c.key.tonic);
            if (d1 == 7 && d2 == 0) { ++aut; ++cad; }
            else if (d1 == 5 && d2 == 0) { ++pla; ++cad; }
            else if (d1 == 7 && (d2 == 9 || d2 == 8)) { ++dec; ++cad; }
            else if (d2 == 7) { ++half; ++cad; }
        }
        if (ends == 0) out.push_back(unknownValue(specs[5], "no four-bar phrase end preceded by two distinct chords"));
        else out.push_back(knownValue(specs[5], double(cad) / double(ends), double(cad) / double(ends), confidenceFor(ends, 8),
                                      std::to_string(cad) + " of " + std::to_string(ends) + " phrase ends cadential (authentic " + std::to_string(aut) + ", plagal " + std::to_string(pla) +
                                          ", deceptive " + std::to_string(dec) + ", half " + std::to_string(half) + ")"));
    }
    return out;
}

// MG-2997: the tracks harmony.chord_tone_duration rests on and the chord source (the song's chord events; the song
// records no origin for them, so none is guessed).
MetricDetailsPart harmonicDetails(const Composition& c, const HarmonicSettings& hs) {
    MetricDetailsPart d;
    const auto specs = harmonicSpecs();
    std::vector<ChordToneTrack> rows;
    d.value = chordToneDuration(c, specs[0], hs, hs.tensions.empty() ? "" : " (declared tensions honoured)", &rows);
    Json tracks = Json::array();
    for (const auto& r : rows) {
        Json t = Json::object();
        t["name"] = detailsTrackName(c, r.index);
        t["role"] = roleName(c.tracks[r.index].role);
        t["overlap_ticks"] = Json(static_cast<std::int64_t>(r.overlap));
        t["chord_tone_ticks"] = Json(static_cast<std::int64_t>(r.chordTone));
        t["chord_tone_share"] = r.chordTone / r.overlap;
        tracks.push(std::move(t));
    }
    d.section["tracks"] = std::move(tracks);
    Json source = Json::object();
    if (c.chords.empty()) {
        source["kind"] = "none";
    } else {
        std::vector<const ChordEvent*> evs;
        for (const auto& ch : c.chords) evs.push_back(&ch);
        std::stable_sort(evs.begin(), evs.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
        Tick end = evs.front()->start;
        for (const auto* ch : evs) end = std::max(end, ch->start + ch->duration);
        const int firstBar = c.timeMap.tickToBar(std::max<Tick>(0, evs.front()->start)).bar;
        const int lastBar = c.timeMap.tickToBar(std::max<Tick>(0, end - 1)).bar;
        source["kind"] = "song chord events";
        source["count"] = Json(static_cast<std::uint64_t>(evs.size()));
        source["first"] = evs.front()->symbol;
        source["last"] = evs.back()->symbol;
        source["span_bars"] = std::max(1, lastBar - firstBar + 1);
    }
    d.section["chord_source"] = std::move(source);
    return d;
}

}  // namespace detail

std::vector<MetricValue> computeHarmonicDescriptors(const Composition& c, const HarmonicSettings& s) { return detail::computeHarmonicMetrics(c, s); }

}  // namespace mg::analysis
