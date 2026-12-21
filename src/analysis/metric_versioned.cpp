// versioned family (MG-2063, MG-2074): fixes of measured defects under new _v2 ids beside the unchanged old ids, and the
// additive duration-weighted chromaticism. Research ruling g019 (2026-12-19): the old ids, their values, fixture hashes
// and captures stay byte-identical, and the CHART, the lock statistics and the composite weight profiles keep reading
// the old ids; these ids are catalogue descriptors only.
//   voice.parallel_perfect_rate_v2  voices paired by part (track), not by register rank
//   harmony.cadence_strength_v2, longform.final_resolution_v2  tonic of the key in force, not the song key
//   melody.*_v2 (eight)  every lead track scored alone, interval-weighted mean
//   harmony.chromaticism_weighted  non-scale pitch classes weighted by how long they sound (MG-2063 AC-5)
//   rhythm.accent_alignment_v2  strong positions from the bar's beat grouping (MG-2074)
//   groove.kick_bass_alignment_v2  kicks from the declared kit: kick-named drum tracks, analysis.kick_keys, else GM 35/36 (MG-1687)
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "metric_families.h"
#include "metric_research.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/rhythm_relationship.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

std::string fixSource(const std::string& oldId, const char* mg) {
    return std::string("original implementation; versioned fix of ") + oldId + " (" + mg + ", research ruling g019, 2026-12-19: the old id is unchanged and the CHART reads the old id)";
}

MetricSpec vSpec(std::string id, int version, MetricCategory cat, MetricKind kind, std::string formula, std::string units, std::string direction, double lo,
                 double hi, std::string scope, std::string confidence, std::string unknownWhen, std::string overlap, std::string source) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = cat;
    s.family = "versioned";
    s.version = version;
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
    s.fixture = "tests/analysis/research_metrics_check.cpp cases voice_pairs_tracks, closing_tonic_section, all_lead_tracks, chromaticism_weighted, accent_grouping";
    s.source = std::move(source);
    return s;
}

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.4g", v);
    return buf;
}

constexpr const char* kRatio = "ratio 0..1 (normalized; raw = value)";  // the baseline units text

const char* kMelodyIds[] = {"melody.stepwise_ratio", "melody.leap_recovery", "melody.motif_recurrence", "melody.contour_variety",
                            "melody.range_usage",    "melody.pitch_entropy", "melody.interval_entropy", "melody.phrase_development"};

const KeySignature& keyInForce(const Composition& c, int bar) {
    const KeyChange* best = nullptr;
    for (const auto& k : c.keyChanges)
        if (k.bar <= bar && (!best || k.bar >= best->bar)) best = &k;
    return best ? best->key : c.key;
}

MetricValue fromResult(const MetricSpec& spec, const MetricResult& r, const std::string& prefix) {
    MetricValue v;
    v.id = spec.id;
    v.raw = r.value;
    v.units = spec.units;
    v.value = r.value;
    v.confidence = r.confidence;
    v.unknown = r.unknown;
    v.explanation = prefix + r.explanation;
    return v;
}

const MetricResult* findResult(const std::vector<MetricResult>& rs, const std::string& id) {
    for (const auto& r : rs) if (r.id == id) return &r;
    return nullptr;
}

// ---- voice pairs by part ----
MetricValue parallelByPart(const Composition& c, const MetricSpec& spec) {
    const auto onsets = detail::pitchedOnsets(c);
    std::vector<std::vector<int>> top;  // per part, top sounding pitch per onset (-1 = silent)
    for (const auto& t : c.tracks) {
        if (!detail::isPitched(t)) continue;
        auto notes = detail::pitchedNotes(t);
        if (notes.empty()) continue;
        const auto sets = detail::soundingAt(onsets, notes);
        std::vector<int> v;
        v.reserve(sets.size());
        for (const auto& s : sets) v.push_back(s.empty() ? -1 : s.back());
        top.push_back(std::move(v));
    }
    std::size_t pairs = 0, par = 0;
    for (std::size_t i = 1; i < onsets.size(); ++i)
        for (std::size_t p = 0; p < top.size(); ++p)
            for (std::size_t q = p + 1; q < top.size(); ++q) {
                const int p0 = top[p][i - 1], p1 = top[p][i], q0 = top[q][i - 1], q1 = top[q][i];
                if (p0 < 0 || p1 < 0 || q0 < 0 || q1 < 0) continue;
                const int mp = p1 - p0, mq = q1 - q0;
                if (mp == 0 || mq == 0) continue;
                ++pairs;
                const int ia = theory::pc(q0 - p0), ib = theory::pc(q1 - p1);
                if ((mp > 0) == (mq > 0) && ia == ib && (ia == 0 || ia == 7)) ++par;
            }
    if (pairs == 0) return detail::unknownValue(spec, "no pair of parts in which both parts move between consecutive onsets");
    const double r = double(par) / double(pairs);
    return detail::knownValue(spec, r, r, detail::confidenceFor(pairs, 32),
                              std::to_string(par) + " parallel perfect intervals in " + std::to_string(pairs) + " moving part pairs");
}

// ---- closing tonic ----
MetricValue cadenceByKey(const Composition& c, const MetricSpec& spec) {
    if (c.chords.empty()) return detail::unknownValue(spec, "no chord map");
    int secs = 0, tonic = 0;
    for (const auto& s : c.sections) {
        const Tick end = c.timeMap.barToTick(s.startBar + s.bars);
        const ChordEvent* last = detail::chordSoundingAt(c, end - 1);
        if (!last) continue;
        ++secs;
        const int lastBar = std::max(s.startBar, s.startBar + s.bars - 1);
        if (theory::pc(last->root - keyInForce(c, lastBar).tonic) == 0) ++tonic;
    }
    if (secs == 0) return detail::unknownValue(spec, "no sections");
    const double r = double(tonic) / double(secs);
    return detail::knownValue(spec, r, r, detail::confidenceFor(std::size_t(secs), 6),
                              std::to_string(tonic) + " of " + std::to_string(secs) + " sections end on the tonic of their key");
}

MetricValue finalByKey(const Composition& c, const MetricSpec& spec) {
    if (c.chords.empty()) return detail::unknownValue(spec, "no chord map");
    const auto& last = c.chords.back();
    const auto& key = keyInForce(c, c.timeMap.tickToBar(last.start).bar);
    const bool home = theory::pc(last.root - key.tonic) == 0;
    return detail::knownValue(spec, home ? 1.0 : 0.0, home ? 1.0 : 0.0, 1.0,
                              home ? "ends on the tonic of the key in force" : "ends away from the tonic of the key in force");
}

// ---- all lead tracks ----
void allLeads(const Composition& c, const std::vector<MetricSpec>& specs, std::size_t first, std::vector<MetricValue>& out) {
    std::vector<const Track*> leads;
    for (const auto& t : c.tracks)
        if (detail::isPitched(t) && t.role == TrackRole::Lead && t.notes.size() >= 5) leads.push_back(&t);
    if (leads.size() < 2) {
        const auto old = computeMetrics(c);
        for (std::size_t m = 0; m < 8; ++m) {
            const auto& spec = specs[first + m];
            const MetricResult* r = findResult(old, kMelodyIds[m]);
            if (!r) out.push_back(detail::unknownValue(spec, "the baseline melody metrics were not computed"));
            else out.push_back(fromResult(spec, *r, "single lead: "));
        }
        return;
    }
    struct Scored {
        std::string name;
        double weight;
        std::vector<MetricResult> results;
    };
    std::vector<Scored> scored;
    for (const Track* t : leads) {
        Composition one = c;
        one.tracks = {*t};
        const auto line = melodyNotes(one);
        scored.push_back({t->name, line.size() > 1 ? double(line.size() - 1) : 0.0, computeMetrics(one)});
    }
    for (std::size_t m = 0; m < 8; ++m) {
        const auto& spec = specs[first + m];
        double w = 0, v = 0, cf = 0;
        std::string parts, firstWhy;
        std::size_t known = 0;
        for (const auto& s : scored) {
            const MetricResult* r = findResult(s.results, kMelodyIds[m]);
            if (!r) continue;
            if (r->unknown) {
                if (firstWhy.empty()) firstWhy = r->explanation;
                continue;
            }
            if (s.weight <= 0) continue;
            w += s.weight;
            v += s.weight * r->value;
            cf += s.weight * r->confidence;
            ++known;
            parts += (parts.empty() ? "" : ", ") + s.name + " " + num(r->value);
        }
        if (known == 0 || w <= 0) {
            out.push_back(detail::unknownValue(spec, firstWhy.empty() ? "unknown on every lead track" : firstWhy));
            continue;
        }
        const double val = v / w;
        out.push_back(detail::knownValue(spec, val, val, cf / w,
                                         "interval-weighted mean over " + std::to_string(known) + " of " + std::to_string(scored.size()) + " lead tracks: " + parts));
    }
}

// ---- weighted chromaticism ----
MetricValue chromaticismWeighted(const Composition& c, const MetricSpec& spec) {
    auto scaleR = theory::findScale(c.key.scale);
    const theory::Scale scale = scaleR ? scaleR.value() : theory::findScale("major").value();
    std::size_t notes = 0;
    double total = 0;
    std::map<int, double> outside;
    for (const auto& t : c.tracks) {
        if (!detail::isPitched(t)) continue;
        for (const auto& n : t.notes) {
            ++notes;
            total += double(n.duration);
            if (!theory::inScale(n.pitch, c.key.tonic, scale)) outside[theory::pc(n.pitch)] += double(n.duration);
        }
    }
    if (notes == 0) return detail::unknownValue(spec, "no pitched notes");
    if (total <= 0) return detail::unknownValue(spec, "no pitched note time");
    double raw = 0;
    for (auto& [p, d] : outside) raw += std::min(1.0, 12.0 * d / total);
    return detail::knownValue(spec, raw, detail::clamp01(raw / 5.0), detail::confidenceFor(notes, 64),
                              "weighted " + num(raw) + " (count " + std::to_string(outside.size()) + " distinct non-scale pitch classes)");
}

// ---- accent alignment by grouping ----
std::vector<int> parseGrouping(const std::string& text) {
    std::vector<int> g;
    std::size_t i = 0;
    while (i < text.size()) {
        std::size_t j = i;
        while (j < text.size() && text[j] >= '0' && text[j] <= '9') ++j;
        if (j == i || j - i > 3) return {};
        g.push_back(std::atoi(text.substr(i, j - i).c_str()));
        if (g.back() <= 0) return {};
        if (j == text.size()) break;
        if (text[j] != '+') return {};
        i = j + 1;
        if (i == text.size()) return {};
    }
    return g;
}

std::vector<int> defaultGrouping(int num, int den) {
    std::vector<int> g;
    if (den == 8 && num % 3 == 0) g.assign(std::size_t(num / 3), 3);
    else if (den == 8 && num >= 4) {
        int left = num;
        while (left > 0) {
            if (left == 3) { g.push_back(3); left = 0; }
            else { g.push_back(2); left -= 2; }
        }
    } else if (den == 8) g.push_back(num);
    else g.assign(std::size_t(std::max(1, num)), 1);
    return g;
}

// The grouping in force in `bar`: the declared analysis.grouping when its sum equals the bar's numerator, else the default.
std::vector<int> groupingOf(const Composition& c, int bar) {
    const auto m = c.timeMap.meterAtBar(bar);
    const int numr = std::max(1, m.numerator);
    std::vector<int> g;
    auto it = c.metadata.find("analysis.grouping");
    if (it != c.metadata.end()) {
        g = parseGrouping(it->second);
        int sum = 0;
        for (int x : g) sum += x;
        if (sum != numr) g.clear();
    }
    if (g.empty()) g = defaultGrouping(numr, m.denominator);
    return g;
}

std::string groupingText(const std::vector<int>& g) {
    std::string t;
    for (int x : g) t += (t.empty() ? "" : "+") + std::to_string(x);
    return t;
}

MetricValue accentByGrouping(const Composition& c, const MetricSpec& spec) {
    std::vector<const Note*> all;
    for (const auto& t : c.tracks) for (const auto& n : t.notes) all.push_back(&n);
    if (all.size() < 4) return detail::unknownValue(spec, "fewer than four onsets");
    std::map<int, std::vector<Tick>> starts;  // per bar
    std::vector<std::string> used;            // groupings in force, first-use order
    double vOn = 0, vOff = 0;
    std::size_t nOn = 0, nOff = 0;
    for (auto* n : all) {
        const auto pos = c.timeMap.tickToBar(n->start);
        auto it = starts.find(pos.bar);
        if (it == starts.end()) {
            it = starts.emplace(pos.bar, detail::barGroupStarts(c, pos.bar)).first;
            const std::string g = groupingText(groupingOf(c, pos.bar));
            if (std::find(used.begin(), used.end(), g) == used.end()) used.push_back(g);
        }
        if (std::find(it->second.begin(), it->second.end(), pos.tickInBar) != it->second.end()) { vOn += n->velocity; ++nOn; }
        else { vOff += n->velocity; ++nOff; }
    }
    if (nOn == 0 || nOff == 0) return detail::unknownValue(spec, "onsets only on or only off group starts");
    const double d = vOn / double(nOn) - vOff / double(nOff);
    const double r = detail::clamp01(0.5 + d / 64.0);
    std::string groupings;
    for (const auto& g : used) groupings += (groupings.empty() ? "" : "; ") + g;
    return detail::knownValue(spec, r, r, detail::confidenceFor(all.size(), 64), "strong minus weak velocity " + num(d) + " (grouping " + groupings + ")");
}

// MG-1687: groove.kick_bass_alignment (metric_groove.cpp) with the kick set from the kick rule; the rest is the v1 formula.
MetricValue kickBassByRule(const Composition& c, const MetricSpec& spec) {
    const KickRule rule = kickRuleOf(c);
    const Tick tol = Tick(c.timeMap.ppq()) / 8;
    std::set<Tick> k, b;
    bool named = false;
    for (const auto& t : c.tracks) {
        const bool drum = t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel;
        const bool kickNamed = drum && isKickNamedTrack(t);
        for (const auto& n : t.notes) {
            if (n.duration <= 0) continue;
            if (drum && isKickNote(t, n, rule)) {
                k.insert(n.start);
                named = named || kickNamed;
            }
            if (t.role == TrackRole::Bass) b.insert(n.start);
        }
    }
    const std::string how = std::string("kicks: ") + (named ? "kick-named tracks + " : "") + kickRuleText(rule);
    auto near = [tol](const std::set<Tick>& set, Tick x) {
        auto it = set.lower_bound(x - tol);
        return it != set.end() && *it <= x + tol;
    };
    if (k.empty()) return detail::unknownValue(spec, "no kick onset on a drum track (" + how + ")");
    if (b.empty()) return detail::unknownValue(spec, "no Bass-role track onset");
    std::size_t mk = 0, mb = 0;
    for (Tick x : k) mk += near(b, x);
    for (Tick x : b) mb += near(k, x);
    const double r = double(mk + mb) / double(k.size() + b.size());
    return detail::knownValue(spec, r, r, detail::confidenceFor(k.size() + b.size(), 64),
                              std::to_string(mk) + " of " + std::to_string(k.size()) + " kicks and " + std::to_string(mb) + " of " +
                                  std::to_string(b.size()) + " bass onsets coincide within " + std::to_string(tol) + " ticks (" + how + ")");
}

}  // namespace

namespace detail {

std::vector<Tick> barGroupStarts(const Composition& c, int bar) {
    const int numr = std::max(1, c.timeMap.meterAtBar(bar).numerator);
    const Tick unit = c.timeMap.ticksPerBar(bar) / numr;
    const std::vector<int> g = groupingOf(c, bar);
    std::vector<Tick> out;
    Tick at = 0;
    for (int x : g) {
        out.push_back(at);
        at += Tick(x) * unit;
    }
    return out;
}

std::vector<MetricSpec> versionedSpecs() {
    using K = MetricKind;
    using M = MetricCategory;
    std::vector<MetricSpec> v = {
        vSpec("voice.parallel_perfect_rate_v2", 2, M::Harmony, K::Descriptor,
              "as voice.parallel_perfect_rate, except voices are paired by part: parts = pitched tracks with notes of positive duration; at each distinct pitched onset a sounding part contributes its highest sounding pitch; for consecutive onsets every pair of parts sounding at both and both moving (the top pitch differs) is counted; parallel when both move in the same direction and the interval mod 12 is 0 or 7 at both onsets; raw = parallel / counted",
              "share of moving part pairs", "more parallel unisons/octaves/fifths between parts", 0.0, 0.3, "song (pitched parts)", "min(1, counted part pairs / 32)",
              "no pair of parts in which both parts move between consecutive onsets", "shared-input: voice.parallel_perfect_rate", fixSource("voice.parallel_perfect_rate", "MG-2063")),
        vSpec("harmony.cadence_strength_v2", 2, M::Harmony, K::Conformance,
              "as harmony.cadence_strength, except each section's tonic is the tonic of the key in force at the section's last bar (the latest key change at or before it, else the song key)",
              "share of sections", "more sections end on the tonic of their own key", 0.5, 1.0, "section", "min(1, sections / 6)", "no chord map, or no section with a chord at its end",
              "shared-input: harmony.cadence_strength", fixSource("harmony.cadence_strength", "MG-2063")),
        vSpec("longform.final_resolution_v2", 2, M::LongForm, K::Conformance,
              "1 when the last chord's root is the tonic of the key in force at that chord's bar (the latest key change at or before it, else the song key), else 0",
              "0 or 1", "the song ends on the tonic of its closing key", 0.5, 1.0, "song end", "1", "no chord map", "shared-input: longform.final_resolution",
              fixSource("longform.final_resolution", "MG-2063")),
    };
    // The old ids' kind, direction and target range (baselineSpecs in metric_registry.cpp; the registry cannot be read
    // here because this function builds part of it).
    struct Old { const char* id; MetricKind kind; const char* direction; double lo, hi; };
    const Old melody[] = {
        {"melody.stepwise_ratio", K::Descriptor, "more stepwise motion among moving intervals", 0.4, 0.8},
        {"melody.leap_recovery", K::Conformance, "more leaps immediately answered by a contrary step", 0.5, 1.0},
        {"melody.motif_recurrence", K::Descriptor, "more recurring four-interval figures", 0.3, 0.8},
        {"melody.contour_variety", K::Descriptor, "more frequent direction changes", 0.2, 0.6},
        {"melody.range_usage", K::Descriptor, "wider melodic range", 0.4, 0.9},
        {"melody.pitch_entropy", K::Descriptor, "more even use of pitch classes in the melody", 0.5, 0.85},
        {"melody.interval_entropy", K::Descriptor, "more even spread of interval sizes", 0.4, 0.8},
        {"melody.phrase_development", K::Conformance, "more consecutive two-bar phrases related but not identical", 0.3, 0.8},
    };
    for (const auto& o : melody)
        v.push_back(vSpec(std::string(o.id) + "_v2", 2, M::Melody, o.kind,
                          std::string("as ") + o.id + ", except every lead track (pitched, role Lead, at least five notes) is scored alone with that formula and the value is the mean weighted by each lead's interval count over the leads where it is known (confidence weighted the same way); with fewer than two such leads the value, confidence, unknown flag and explanation of " + o.id + " are copied (explanation prefixed \"single lead:\")",
                          kRatio, o.direction, o.lo, o.hi, "lead tracks", "interval-weighted mean of the per-lead confidences",
                          "at least two leads and the metric is unknown on every one of them", std::string("shared-input: ") + o.id, fixSource(o.id, "MG-2063")));
    v.push_back(vSpec("harmony.chromaticism_weighted", 1, M::Harmony, K::Descriptor,
                      "pitched notes (role not drums/percussion); non-scale = outside the scale of the song key, as harmony.chromaticism decides it; T = summed duration of pitched notes, T_pc = summed duration of non-scale pitch class pc; raw = sum over non-scale pitch classes of min(1, 12 x T_pc / T); normalized = raw / 5 clamped",
                      "weighted pitch classes (0..5)", "more non-scale pitch classes, each counted by how long it sounds", 0.0, 0.4, "song (pitched tracks)", "min(1, pitched notes / 64)",
                      "no pitched notes, or no pitched note time", "shared-input: harmony.chromaticism, harmony.scale_alignment",
                      "original implementation; additive weighted form of harmony.chromaticism (MG-2063 AC-5, research ruling g019, 2026-12-19)"));
    v.push_back(vSpec("rhythm.accent_alignment_v2", 2, M::Rhythm, K::Conformance,
                      "as rhythm.accent_alignment, except an onset is strong when it starts exactly on a group start of its own bar's beat grouping: the song metadata analysis.grouping (\"3+3+2\", positive integers in units of the metre's denominator) when its sum equals the bar's numerator, else the default (x/8 with x divisible by 3: threes; other x/8 with x >= 4: twos with a final three when x is odd; x/8 below 4: one group; every other metre: one group per beat); unit = bar length / numerator; raw = clamp01(0.5 + (mean strong velocity - mean weak velocity) / 64)",
                      "velocity balance (0.5 = none)", "notes on group starts are played louder than other notes", 0.5, 0.8, "song (all tracks)", "min(1, notes / 64)",
                      "fewer than four onsets, or onsets only on or only off group starts", "shared-input: rhythm.accent_alignment",
                      fixSource("rhythm.accent_alignment", "MG-2074")));
    v.push_back(vSpec("groove.kick_bass_alignment_v2", 2, M::Rhythm, K::Descriptor,
                      "as groove.kick_bass_alignment, except K = distinct onset ticks of kick notes found by the kick rule on drum tracks (role drums/percussion or channel 10): every note of a drum track whose name or group has the word kick or kicks; else notes on the keys declared in the song metadata analysis.kick_keys (comma-separated whole numbers 0..127; an invalid list is ignored); else GM 35 and 36; raw = (K onsets with a B onset within tol + B onsets with a K onset within tol) / (|K| + |B|), tol = ppq / 8",
                      "share of kick and bass onsets", "kick and bass onsets coincide more often", 0.4, 0.9, "kick x bass tracks", "min(1, (|K| + |B|) / 64)",
                      "no kick onset under the kick rule or no bass onset", "shared-input: groove.kick_bass_alignment",
                      "original implementation; versioned fix of groove.kick_bass_alignment (MG-1687, owner decision 325: the old id is unchanged and the CHART reads the old id)"));
    return v;
}

std::vector<MetricValue> computeVersionedMetrics(const Composition& c) {
    if (core::guardMetricFamily("versioned")) return {};  // MG-1146: a denied family is never computed in a GEN tool call
    const auto specs = versionedSpecs();
    std::vector<MetricValue> out;
    out.push_back(parallelByPart(c, specs[0]));
    out.push_back(cadenceByKey(c, specs[1]));
    out.push_back(finalByKey(c, specs[2]));
    allLeads(c, specs, 3, out);
    out.push_back(chromaticismWeighted(c, specs[11]));
    out.push_back(accentByGrouping(c, specs[12]));
    out.push_back(kickBassByRule(c, specs[13]));
    return out;
}

}  // namespace detail

}  // namespace mg::analysis
