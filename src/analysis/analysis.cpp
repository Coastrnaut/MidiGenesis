// MG-077..MG-086 evaluation: hard gate, 39 explained metrics, key estimation, prompt adherence, originality
// screening and composite scores. Values are heuristics in [0,1]; "unknown" means not enough material.
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/core/hash.h"
#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/profile_calibration.h"
#include "midigenesis/analysis/range_profile.h"

#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/preset_alias.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <numeric>
#include <set>
#include <sstream>

namespace mg::analysis {

using theory::pc;

// ---------------- MG-077 ----------------
namespace {
std::string pitchLabel(int p) { return theory::midiPitchName(p) + " (" + std::to_string(p) + ")"; }

// MG-618: every out-of-range note of one track (up to the cap, then a summary), naming the instrument range used, where it
// came from (the track's PROGRAM or the role default) and any REGISTER the plan declared.
// MG-4139: the range comes from instrumentForRangeCheck (version 2) and is returned for the result's list of ranges.
RangeUse rangeReasons(const Composition& c, const Track& t, const GateConfig& cfg, std::vector<Diagnostic>& out) {
    const theory::ResolvedInstrument ri = theory::instrumentForRangeCheck(c, t.role, t.program);
    const theory::InstrumentProfile& inst = *ri.profile;
    const std::string prog = "PROGRAM " + std::to_string(t.program);
    std::string range = inst.name + " range " + theory::midiPitchName(inst.low) + ".." + theory::midiPitchName(inst.high) + " (" +
                        std::to_string(inst.low) + ".." + std::to_string(inst.high) + ", " +
                        (ri.source == theory::RangeSource::Program ? "from " + prog
                         : ri.source == theory::RangeSource::Tuning ? std::string("from the tuning of the song")
                             : "role default for " + roleName(t.role) + "; " + prog + " is not a catalogued " + roleName(t.role) + " instrument") +
                        ")";
    if (auto it = cfg.declaredRegisters.find(t.name); it != cfg.declaredRegisters.end() && it->second.low <= it->second.high)
        range += "; REGISTER " + it->second.text;
    const std::string label = "track " + (t.name.empty() ? roleName(t.role) : t.name);
    const int cap = std::max(1, cfg.maxRangeReasonsPerTrack);
    int count = 0, listed = 0, lo = 128, hi = -1;
    Tick firstOmitted = -1;
    for (const auto& n : t.notes) {
        if (n.pitch >= inst.low && n.pitch <= inst.high) continue;
        ++count;
        lo = std::min(lo, n.pitch);
        hi = std::max(hi, n.pitch);
        if (listed < cap) {
            const int bar = c.timeMap.tickToBar(n.start).bar + 1;
            out.push_back({Severity::Error, "gate.range",
                           label + ": note " + pitchLabel(n.pitch) + " at bar " + std::to_string(bar) + " is " + (n.pitch < inst.low ? "below " : "above ") + range,
                           t.id, n.id, n.start});
            ++listed;
        } else if (firstOmitted < 0) {
            firstOmitted = n.start;
        }
    }
    if (count > listed)
        out.push_back({Severity::Error, "gate.range",
                       label + ": " + std::to_string(count) + " notes outside " + range + "; " + std::to_string(count - listed) +
                           " not listed; lowest " + pitchLabel(lo) + ", highest " + pitchLabel(hi),
                       t.id, 0, firstOmitted});
    return {t.name, inst.name, inst.low, inst.high,
            ri.source == theory::RangeSource::Program ? "program" : ri.source == theory::RangeSource::Tuning ? "tuning" : "role_default"};
}
}  // namespace

Json gateReasonsJson(const Composition& c, const GateResult& g) {
    Json out = Json::array();
    for (const auto& d : g.diagnostics) {
        if (d.severity != Severity::Error) continue;
        std::string track;
        if (d.trackId != 0)
            for (const auto& t : c.tracks)
                if (t.id == d.trackId) { track = t.name; break; }
        Json e = Json::object();
        e["code"] = d.code;
        e["message"] = d.message;
        e["track"] = track;
        e["tick"] = static_cast<std::int64_t>(d.tick);
        out.push(e);
    }
    return out;
}

Json gateRangesJson(const GateResult& g) {  // MG-4139
    Json tracks = Json::array();
    for (const auto& u : g.ranges) {
        Json e = Json::object();
        e["track"] = u.track;
        e["instrument"] = u.instrument;
        e["low"] = u.low;
        e["high"] = u.high;
        e["source"] = u.source;
        tracks.push(e);
    }
    Json out = Json::object();
    out["tracks"] = tracks;
    out["version"] = g.rangeCheckVersion;
    return out;
}

GateResult hardGate(const Composition& c, const GateConfig& cfg) {
    GateResult r;
    r.diagnostics = validateComposition(c, cfg.validation);
    for (TrackRole role : cfg.requiredRoles) {
        bool ok = std::any_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.role == role && !t.notes.empty(); });
        if (!ok) r.diagnostics.push_back({Severity::Error, "gate.missing_role", "required role '" + roleName(role) + "' missing or empty"});
    }
    if (cfg.exactBars && c.totalBars() != *cfg.exactBars)
        r.diagnostics.push_back({Severity::Error, "gate.duration", "song has " + std::to_string(c.totalBars()) + " bars, required " + std::to_string(*cfg.exactBars)});
    if (cfg.enforceInstrumentRanges)
        for (const auto& t : c.tracks) {
            if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
            if (std::find(cfg.rangeExceptions.begin(), cfg.rangeExceptions.end(), t.role) != cfg.rangeExceptions.end()) continue;
            r.ranges.push_back(rangeReasons(c, t, cfg, r.diagnostics));
        }
    if (cfg.lockReference) {
        for (const auto& rt : cfg.lockReference->tracks) {
            const Track* ct = nullptr;
            for (const auto& t : c.tracks) if (t.id == rt.id) ct = &t;
            if (rt.locked && (!ct || ct->notes != rt.notes)) r.diagnostics.push_back({Severity::Error, "gate.lock_violated", "locked track changed", rt.id});
            for (const auto& n : rt.notes)
                if (n.locked && (!ct || std::find(ct->notes.begin(), ct->notes.end(), n) == ct->notes.end()))
                    r.diagnostics.push_back({Severity::Error, "gate.lock_violated", "locked note changed", rt.id, n.id, n.start});
        }
        for (const auto& ch : cfg.lockReference->chords)
            if (ch.locked && std::find(c.chords.begin(), c.chords.end(), ch) == c.chords.end())
                r.diagnostics.push_back({Severity::Error, "gate.lock_violated", "locked chord changed", 0, 0, ch.start});
    }
    r.passed = !hasErrors(r.diagnostics);
    return r;
}

// ---------------- helpers ----------------
namespace {
bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }
double clamp01(double x) { return std::isfinite(x) ? std::clamp(x, 0.0, 1.0) : 0.0; }
double conf(std::size_t n, double full = 64.0) { return clamp01(double(n) / full); }
double entropy(const std::map<int, double>& h) {
    double tot = 0; for (auto& [k, v] : h) tot += v;
    if (tot <= 0) return 0;
    double e = 0; for (auto& [k, v] : h) if (v > 0) { double p = v / tot; e -= p * std::log2(p); }
    return e;
}
double cv(const std::vector<double>& v) {
    if (v.size() < 2) return 0;
    double m = std::accumulate(v.begin(), v.end(), 0.0) / double(v.size());
    if (m <= 0) return 0;
    double s = 0; for (double x : v) s += (x - m) * (x - m);
    return std::sqrt(s / double(v.size())) / m;
}
double pearson(const std::vector<double>& a, const std::vector<double>& b) {
    std::size_t n = std::min(a.size(), b.size());
    if (n < 2) return 0;
    double ma = 0, mb = 0; for (std::size_t i = 0; i < n; ++i) { ma += a[i]; mb += b[i]; } ma /= double(n); mb /= double(n);
    double c = 0, va = 0, vb = 0;
    for (std::size_t i = 0; i < n; ++i) { c += (a[i] - ma) * (b[i] - mb); va += (a[i] - ma) * (a[i] - ma); vb += (b[i] - mb) * (b[i] - mb); }
    return (va <= 0 || vb <= 0) ? 0 : c / std::sqrt(va * vb);
}
const ChordEvent* chordAt(const Composition& c, Tick t) {
    const ChordEvent* best = nullptr;
    for (const auto& ch : c.chords) if (ch.start <= t && t < ch.start + ch.duration) best = &ch;
    return best;
}
// Melody line (MG-617): the whole-song line of analysis::melodyNotes (all Lead tracks merged, top note per onset).
std::vector<Note> melodyLine(const Composition& c) { return melodyNotes(c); }
std::vector<int> intervalsOf(const std::vector<Note>& line) {
    std::vector<int> iv;
    for (std::size_t i = 1; i < line.size(); ++i) iv.push_back(line[i].pitch - line[i - 1].pitch);
    return iv;
}
MetricResult unknownMetric(const MetricInfo& mi, const std::string& why) { return {mi.id, mi.category, 0.0, 0.0, true, "unknown: " + why}; }
// Sorted pitched velocities v; P5 = v[floor(0.05n)], P95 = v[min(n-1, floor(0.95n))].
std::pair<int, int> velocityP5P95(const std::vector<const Note*>& notes) {
    std::vector<int> vel; for (auto* n : notes) vel.push_back(n->velocity);
    std::sort(vel.begin(), vel.end());
    return {vel[vel.size() * 5 / 100], vel[std::min(vel.size() - 1, vel.size() * 95 / 100)]};
}
}  // namespace

std::optional<std::pair<int, int>> velocityPercentiles(const Composition& c) {
    std::vector<const Note*> notes;
    for (const auto& t : c.tracks) if (pitched(t)) for (const auto& n : t.notes) notes.push_back(&n);
    if (notes.size() < 4) return std::nullopt;
    return velocityP5P95(notes);
}

std::string categoryName(MetricCategory c) {
    switch (c) {
        case MetricCategory::Harmony: return "harmony";
        case MetricCategory::Melody: return "melody";
        case MetricCategory::Rhythm: return "rhythm";
        case MetricCategory::Arrangement: return "arrangement";
        case MetricCategory::LongForm: return "longform";
        default: return "expression";
    }
}

const std::vector<MetricInfo>& metricCatalog() {
    using M = MetricCategory;
    static const std::vector<MetricInfo> m = {
        {"harmony.scale_alignment", M::Harmony, "Duration-weighted share of pitched notes inside the key's scale."},
        {"harmony.chord_tone_ratio", M::Harmony, "Share of on-beat notes that belong to the sounding chord."},
        {"harmony.dissonance_rate", M::Harmony, "Share of simultaneous note pairs forming seconds, tritones or sevenths."},
        {"harmony.cadence_strength", M::Harmony, "Share of sections whose final chord is the tonic."},
        {"harmony.harmonic_rhythm_regularity", M::Harmony, "Regularity of chord durations (1 - coefficient of variation)."},
        {"harmony.voice_leading_smoothness", M::Harmony, "Small average voice movement between successive chords in chordal tracks."},
        {"harmony.chromaticism", M::Harmony, "Number of distinct non-scale pitch classes used (of five possible)."},
        {"melody.stepwise_ratio", M::Melody, "Share of melodic intervals that are steps (1-2 semitones)."},
        {"melody.leap_recovery", M::Melody, "Share of leaps larger than a third followed by contrary stepwise motion."},
        {"melody.motif_recurrence", M::Melody, "Share of transposition-invariant interval 4-grams that recur in the melody."},
        {"melody.contour_variety", M::Melody, "Rate of melodic direction changes."},
        {"melody.range_usage", M::Melody, "Melodic range relative to two octaves."},
        {"melody.pitch_entropy", M::Melody, "Normalized entropy of melody pitch classes."},
        {"melody.interval_entropy", M::Melody, "Normalized entropy of melodic interval sizes."},
        {"melody.phrase_development", M::Melody, "Share of consecutive two-bar phrases that are related but not identical."},
        {"rhythm.syncopation", M::Rhythm, "Mean weakness of onset metric positions (higher = more syncopated)."},
        {"rhythm.meter_coherence", M::Rhythm, "Share of onsets on beat positions."},
        {"rhythm.diversity", M::Rhythm, "Normalized entropy of inter-onset intervals."},
        {"rhythm.density_consistency", M::Rhythm, "Consistency of onsets per bar (1 - coefficient of variation)."},
        {"rhythm.groove_consistency", M::Rhythm, "Mean similarity of 16-step onset patterns in consecutive bars."},
        {"rhythm.accent_alignment", M::Rhythm, "Velocity accents on beats relative to off-beats."},
        {"arrangement.register_collisions", M::Arrangement, "Share of notes overlapping a note of another track within a whole tone (collision)."},
        {"arrangement.role_separation", M::Arrangement, "Mean pairwise distance between tracks' median pitches relative to two octaves."},
        {"arrangement.density_balance", M::Arrangement, "Balance of note counts across tracks (1 - coefficient of variation)."},
        {"arrangement.instrumentation_coverage", M::Arrangement, "Share of tracks that contain notes."},
        {"arrangement.section_contrast", M::Arrangement, "Variation of overall density between sections."},
        {"arrangement.polyphony", M::Arrangement, "Mean number of simultaneously sounding notes relative to eight."},
        {"longform.energy_arc_fit", M::LongForm, "Correlation between planned section energy and measured section density."},
        {"longform.theme_recurrence", M::LongForm, "Share of sections containing the main theme motif."},
        {"longform.final_resolution", M::LongForm, "1 if the final chord is the tonic, else 0."},
        {"longform.repetition_balance", M::LongForm, "Share of one-bar track patterns that repeat somewhere in the song."},
        {"longform.transition_smoothness", M::LongForm, "1 - mean relative density jump between consecutive sections."},
        {"longform.tension_resolution", M::LongForm, "Share of sections whose final chord is less tense than the section's peak."},
        {"longform.form_balance", M::LongForm, "1 - share of the song taken by its longest section."},
        {"expression.velocity_range", M::Expression, "Spread between the 5th and 95th percentile velocities."},
        {"expression.velocity_arc", M::Expression, "Strength of phrase-level dynamic shaping (|correlation| with a 4-bar arc)."},
        {"expression.microtiming", M::Expression, "Share of onsets deliberately off the sixteenth-note grid."},
        {"expression.articulation_variety", M::Expression, "Variation of note length relative to the gap to the next note."},
        {"expression.dynamic_arc_fit", M::Expression, "Correlation between planned section energy and mean section velocity."},
    };
    return m;
}

std::optional<MetricResult> findMetric(const std::vector<MetricResult>& r, const std::string& id) {
    for (const auto& m : r) if (m.id == id) return m;
    return std::nullopt;
}

KeyEstimate estimateKey(const Composition& c, KeyEvidence evidence) {
    // MG-736: wrapper over the single key-estimate module (legacy fields, bit-identical to the estimator before it).
    KeyOptions o;
    o.mode = evidence == KeyEvidence::NotesOnly ? KeyMode::NotesOnly : KeyMode::Shipped;
    const auto r = estimateKeyWith(c, o);  // default options are valid, so this never refuses
    return KeyEstimate{r.value().legacyKey, r.value().legacyScore};
}

// ---------------- metrics ----------------
namespace {
std::vector<MetricResult> computeMetricsAs(const Composition& c, bool legacyV1);
}
std::vector<MetricResult> computeMetrics(const Composition& c) { return computeMetricsAs(c, false); }
std::vector<MetricResult> computeMetricsLegacyV1(const Composition& c) { return computeMetricsAs(c, true); }
namespace {
std::vector<MetricResult> computeMetricsAs(const Composition& c, bool legacyV1) {
    // MG-1146: inside a GEN tool call no denied baseline family is computed; each denied family is named once.
    if (core::guardActive()) {
        bool denied = false;
        for (MetricCategory k : {MetricCategory::Harmony, MetricCategory::Melody, MetricCategory::Rhythm, MetricCategory::Arrangement,
                                 MetricCategory::LongForm, MetricCategory::Expression})
            denied = core::guardMetricFamily("baseline." + categoryName(k)) || denied;
        if (denied) return {};
    }
    std::vector<MetricResult> out;
    const auto& cat = metricCatalog();
    auto info = [&](const std::string& id) -> const MetricInfo& { for (auto& m : cat) if (m.id == id) return m; return cat.front(); };
    auto put = [&](const std::string& id, double v, double cf, std::string expl) { out.push_back({id, info(id).category, clamp01(v), clamp01(cf), false, std::move(expl)}); };
    auto unk = [&](const std::string& id, const std::string& why) { out.push_back(unknownMetric(info(id), why)); };
    // MG-3527 (mg.metrics.v2): a missing input reads as unknown with its reason. The legacy fallback value and confidence
    // stay stored so that readers which ignore the unknown flag (version-1 diversity descriptors, metrics.json) see the
    // numbers they saw before; composites, the evaluation view and the metric card honour the flag. Under legacyV1
    // (computeMetricsLegacyV1, lead 2026-12-18 option a) the four are reported exactly as mg.metrics.v1 did: known, with
    // the v1 detail.
    auto unkLegacy = [&](const std::string& id, double legacy, double cf, const std::string& why, const std::string& v1Detail) {
        if (legacyV1) put(id, legacy, cf, v1Detail);
        else out.push_back({id, info(id).category, clamp01(legacy), clamp01(cf), true, "unknown: " + why});
    };

    std::vector<const Note*> notes;
    for (const auto& t : c.tracks) if (pitched(t)) for (const auto& n : t.notes) notes.push_back(&n);
    auto scaleR = theory::findScale(c.key.scale);
    theory::Scale scale = scaleR ? scaleR.value() : theory::findScale("major").value();
    Tick beat = c.timeMap.ticksPerBeat(0);
    Tick bar = c.timeMap.ticksPerBar(0);

    // ---- harmony ----
    if (notes.empty()) {
        for (const char* id : {"harmony.scale_alignment", "harmony.chord_tone_ratio", "harmony.dissonance_rate", "harmony.voice_leading_smoothness", "harmony.chromaticism"}) unk(id, "no pitched notes");
    } else {
        double in = 0, tot = 0;
        std::set<int> outside;
        for (auto* n : notes) { tot += double(n->duration); if (theory::inScale(n->pitch, c.key.tonic, scale)) in += double(n->duration); else outside.insert(pc(n->pitch)); }
        put("harmony.scale_alignment", in / tot, conf(notes.size()), "share of note time inside " + c.key.scale + " scale");
        if (c.chords.empty()) unk("harmony.chord_tone_ratio", "no chord map");
        else {
            int on = 0, hit = 0;
            for (auto* n : notes) {
                if (n->start % beat != 0) continue;
                const ChordEvent* ch = chordAt(c, n->start);
                if (!ch) continue;
                ++on;
                if (std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc(n->pitch)) != ch->pitchClasses.end()) ++hit;
            }
            if (on == 0) unk("harmony.chord_tone_ratio", "no on-beat notes");
            else put("harmony.chord_tone_ratio", double(hit) / on, conf(static_cast<std::size_t>(on)), std::to_string(hit) + " of " + std::to_string(on) + " on-beat notes are chord tones");
        }
        std::map<Tick, std::vector<int>> sounding;
        std::set<Tick> onsets;
        for (auto* n : notes) onsets.insert(n->start);
        int pairs = 0, dis = 0;
        for (Tick t : onsets) {
            std::vector<int> ps;
            for (auto* n : notes) if (n->start <= t && n->end() > t) ps.push_back(n->pitch);
            for (std::size_t i = 0; i < ps.size(); ++i)
                for (std::size_t j = i + 1; j < ps.size(); ++j) {
                    int ic = std::abs(ps[i] - ps[j]) % 12;
                    if (ps[i] == ps[j]) continue;
                    ++pairs;
                    if (ic == 1 || ic == 2 || ic == 6 || ic == 10 || ic == 11) ++dis;
                }
        }
        if (pairs == 0) unkLegacy("harmony.dissonance_rate", 0.0, 0.2, "no two different pitches sound together", "no simultaneous pitch pairs");
        else put("harmony.dissonance_rate", double(dis) / pairs, conf(static_cast<std::size_t>(pairs)), std::to_string(dis) + " of " + std::to_string(pairs) + " simultaneous pairs are dissonant (2nds, tritones, 7ths)");
        double moveSum = 0; int moves = 0;
        for (const auto& t : c.tracks) {
            if (!(t.role == TrackRole::Pad || t.role == TrackRole::Strings || t.role == TrackRole::Piano || t.role == TrackRole::Chords)) continue;
            std::map<Tick, std::vector<int>> chordsByOnset;
            for (const auto& n : t.notes) chordsByOnset[n.start].push_back(n.pitch);
            std::vector<int> prev;
            for (auto& [tk, ps] : chordsByOnset) {
                if (ps.size() < 2) continue;
                std::sort(ps.begin(), ps.end());
                if (!prev.empty()) { std::size_t k = std::min(prev.size(), ps.size()); double m = 0; for (std::size_t i = 0; i < k; ++i) m += std::abs(ps[i] - prev[i]); moveSum += m / double(k); ++moves; }
                prev = ps;
            }
        }
        if (moves == 0) unk("harmony.voice_leading_smoothness", "no chordal tracks");
        else put("harmony.voice_leading_smoothness", 1.0 - std::min(1.0, moveSum / moves / 12.0), conf(static_cast<std::size_t>(moves), 32), "mean voice movement " + std::to_string(moveSum / moves).substr(0, 4) + " semitones");
        put("harmony.chromaticism", double(outside.size()) / 5.0, conf(notes.size()), std::to_string(outside.size()) + " distinct non-scale pitch classes");
    }
    if (c.chords.empty()) { unk("harmony.cadence_strength", "no chord map"); unk("harmony.harmonic_rhythm_regularity", "no chord map"); }
    else {
        int secs = 0, tonic = 0;
        for (const auto& s : c.sections) {
            Tick end = c.timeMap.barToTick(s.startBar + s.bars);
            const ChordEvent* last = chordAt(c, end - 1);
            if (!last) continue;
            ++secs;
            if (pc(last->root - c.key.tonic) == 0) ++tonic;
        }
        if (secs == 0) unk("harmony.cadence_strength", "no sections");
        else put("harmony.cadence_strength", double(tonic) / secs, conf(static_cast<std::size_t>(secs), 6), std::to_string(tonic) + " of " + std::to_string(secs) + " sections end on the tonic");
        std::vector<double> d; for (auto& ch : c.chords) d.push_back(double(ch.duration));
        put("harmony.harmonic_rhythm_regularity", 1.0 - std::min(1.0, cv(d)), conf(d.size(), 16), "chord duration coefficient of variation " + std::to_string(cv(d)).substr(0, 4));
    }
    // ---- melody ---- (MG-617: whole-song line; every explanation names the melody source)
    auto line = melodyLine(c);
    auto iv = intervalsOf(line);
    const MelodySource msrc = melodySource(c);
    const std::string msuffix = " [melody: " + msrc.note + "]";
    const auto mput = [&](const std::string& id, double v, double cf, const std::string& expl) { put(id, v, cf, expl + msuffix); };
    if (iv.size() < 4) {
        const std::string why = msrc.kind == MelodySourceKind::None ? "no melody track (" + msrc.note + ")" : "melody shorter than five notes" + msuffix;
        for (const char* id : {"melody.stepwise_ratio", "melody.leap_recovery", "melody.motif_recurrence", "melody.contour_variety", "melody.range_usage", "melody.pitch_entropy",
                               "melody.interval_entropy", "melody.phrase_development"}) unk(id, why);
    } else {
        int nonzero = 0, steps = 0, leaps = 0, recovered = 0, turns = 0;
        for (std::size_t i = 0; i < iv.size(); ++i) {
            int a = std::abs(iv[i]);
            if (a) ++nonzero;
            if (a >= 1 && a <= 2) ++steps;
            if (a > 4) { ++leaps; if (i + 1 < iv.size() && std::abs(iv[i + 1]) <= 2 && iv[i + 1] * iv[i] < 0) ++recovered; }
            if (i && iv[i] * iv[i - 1] < 0) ++turns;
        }
        mput("melody.stepwise_ratio", nonzero ? double(steps) / nonzero : 0.0, conf(iv.size()), std::to_string(steps) + " steps of " + std::to_string(nonzero) + " moves");
        if (leaps == 0) unkLegacy("melody.leap_recovery", 1.0, 0.3, "no leaps larger than a major third" + msuffix, "no leaps larger than a major third" + msuffix);
        else mput("melody.leap_recovery", double(recovered) / leaps, conf(static_cast<std::size_t>(leaps), 16), std::to_string(recovered) + " of " + std::to_string(leaps) + " leaps recovered by contrary step");
        std::map<std::vector<int>, int> grams;
        for (std::size_t i = 0; i + 4 <= iv.size(); ++i) grams[{iv[i], iv[i + 1], iv[i + 2], iv[i + 3]}]++;
        int total = 0, rec = 0; for (auto& [g, n] : grams) { total += n; if (n > 1) rec += n; }
        mput("melody.motif_recurrence", total ? double(rec) / total : 0.0, conf(static_cast<std::size_t>(total)), std::to_string(rec) + " of " + std::to_string(total) + " interval 4-grams recur");
        mput("melody.contour_variety", double(turns) / double(iv.size()), conf(iv.size()), std::to_string(turns) + " direction changes");
        int lo = 127, hi = 0; std::map<int, double> pch, ivh;
        for (auto& n : line) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); pch[pc(n.pitch)] += 1; }
        for (int x : iv) ivh[std::min(12, std::abs(x))] += 1;
        mput("melody.range_usage", double(hi - lo) / 24.0, conf(line.size()), "range " + std::to_string(hi - lo) + " semitones");
        mput("melody.pitch_entropy", entropy(pch) / std::log2(12.0), conf(line.size()), "pitch-class entropy " + std::to_string(entropy(pch)).substr(0, 4) + " bits");
        mput("melody.interval_entropy", entropy(ivh) / std::log2(13.0), conf(iv.size()), "interval entropy " + std::to_string(entropy(ivh)).substr(0, 4) + " bits");
        std::map<int, std::vector<int>> seg;
        for (std::size_t i = 1; i < line.size(); ++i) seg[static_cast<int>(line[i].start / (2 * bar))].push_back(line[i].pitch - line[i - 1].pitch);
        int related = 0, comparisons = 0;
        std::vector<int> prev; bool have = false;
        for (auto& [k, v] : seg) {
            if (have && !prev.empty() && !v.empty()) {
                std::size_t n = std::min(prev.size(), v.size()); int same = 0;
                for (std::size_t i = 0; i < n; ++i) if (prev[i] == v[i]) ++same;
                double sim = double(same) / double(std::max(prev.size(), v.size()));
                ++comparisons;
                if (sim >= 0.25 && sim < 0.95) ++related;
            }
            prev = v; have = true;
        }
        if (comparisons == 0) unk("melody.phrase_development", "fewer than two phrases" + msuffix);
        else mput("melody.phrase_development", double(related) / comparisons, conf(static_cast<std::size_t>(comparisons), 16), std::to_string(related) + " of " + std::to_string(comparisons) + " phrase pairs related but varied");
    }
    // ---- rhythm ----
    std::vector<const Note*> all;
    for (const auto& t : c.tracks) for (const auto& n : t.notes) all.push_back(&n);
    if (all.size() < 4) {
        for (const char* id : {"rhythm.syncopation", "rhythm.meter_coherence", "rhythm.diversity", "rhythm.density_consistency", "rhythm.groove_consistency", "rhythm.accent_alignment"}) unk(id, "fewer than four onsets");
    } else {
        double weak = 0; int onBeat = 0; double vOn = 0, vOff = 0; int nOn = 0, nOff = 0;
        for (auto* n : all) {
            auto pos = c.timeMap.tickToBar(n->start);
            double w;
            if (pos.tickInBar == 0) w = 1.0;
            else if (pos.tickInBar % beat == 0) w = 0.75;
            else if (pos.tickInBar % (beat / 2) == 0) w = 0.5;
            else if (pos.tickInBar % (beat / 4) == 0) w = 0.25;
            else w = 0.1;
            weak += 1.0 - w;
            if (pos.tickInBar % beat == 0) { ++onBeat; vOn += n->velocity; ++nOn; } else { vOff += n->velocity; ++nOff; }
        }
        put("rhythm.syncopation", weak / double(all.size()), conf(all.size()), "mean onset weakness " + std::to_string(weak / double(all.size())).substr(0, 4));
        put("rhythm.meter_coherence", double(onBeat) / double(all.size()), conf(all.size()), std::to_string(onBeat) + " of " + std::to_string(all.size()) + " onsets on beats");
        std::map<int, double> ioi;
        for (const auto& t : c.tracks) {
            std::set<Tick> os; for (auto& n : t.notes) os.insert(n.start);
            Tick prev = -1; for (Tick o : os) { if (prev >= 0) ioi[static_cast<int>(std::min<Tick>(o - prev, 4 * beat) / std::max<Tick>(1, beat / 4))] += 1; prev = o; }
        }
        put("rhythm.diversity", ioi.size() > 1 ? entropy(ioi) / std::log2(double(std::max<std::size_t>(2, ioi.size()))) * std::min(1.0, double(ioi.size()) / 6.0) : 0.0, conf(all.size()), std::to_string(ioi.size()) + " distinct inter-onset classes");
        int bars = std::max(1, c.totalBars());
        std::vector<double> perBar(static_cast<std::size_t>(bars), 0.0);
        std::vector<std::set<int>> pattern(static_cast<std::size_t>(bars));
        for (auto* n : all) {
            auto pos = c.timeMap.tickToBar(n->start);
            if (pos.bar >= bars) continue;
            perBar[static_cast<std::size_t>(pos.bar)] += 1;
            pattern[static_cast<std::size_t>(pos.bar)].insert(static_cast<int>(pos.tickInBar / std::max<Tick>(1, beat / 4)));
        }
        put("rhythm.density_consistency", 1.0 - std::min(1.0, cv(perBar)), conf(static_cast<std::size_t>(bars), 16), "onsets-per-bar coefficient of variation " + std::to_string(cv(perBar)).substr(0, 4));
        double simSum = 0; int sims = 0;
        for (std::size_t b = 1; b < pattern.size(); ++b) {
            if (pattern[b].empty() && pattern[b - 1].empty()) continue;
            std::vector<int> inter;
            std::set_intersection(pattern[b].begin(), pattern[b].end(), pattern[b - 1].begin(), pattern[b - 1].end(), std::back_inserter(inter));
            std::set<int> uni = pattern[b]; uni.insert(pattern[b - 1].begin(), pattern[b - 1].end());
            simSum += double(inter.size()) / double(uni.size()); ++sims;
        }
        if (sims == 0) unk("rhythm.groove_consistency", "single bar");
        else put("rhythm.groove_consistency", simSum / sims, conf(static_cast<std::size_t>(sims), 16), "mean bar-to-bar onset pattern similarity " + std::to_string(simSum / sims).substr(0, 4));
        if (nOn == 0 || nOff == 0) unkLegacy("rhythm.accent_alignment", 0.5, 0.2, "onsets only on or only off beats", "onsets only on or only off beats");
        else put("rhythm.accent_alignment", 0.5 + (vOn / nOn - vOff / nOff) / 64.0, conf(all.size()), "mean on-beat velocity minus off-beat velocity " + std::to_string(vOn / nOn - vOff / nOff).substr(0, 5));
    }
    // ---- arrangement ----
    std::vector<const Track*> ptracks;
    for (const auto& t : c.tracks) if (pitched(t)) ptracks.push_back(&t);
    if (ptracks.empty() || notes.empty()) {
        for (const char* id : {"arrangement.register_collisions", "arrangement.role_separation", "arrangement.density_balance", "arrangement.polyphony"}) unk(id, "no pitched tracks");
    } else {
        std::size_t involved = 0, totalN = 0;
        for (std::size_t a = 0; a < ptracks.size(); ++a)
            for (const auto& x : ptracks[a]->notes) {
                ++totalN;
                bool hit = false;
                for (std::size_t b = 0; b < ptracks.size() && !hit; ++b) {
                    if (a == b) continue;
                    for (const auto& y : ptracks[b]->notes)
                        if (std::abs(x.pitch - y.pitch) <= 2 && x.start < y.end() && y.start < x.end()) { hit = true; break; }
                }
                if (hit) ++involved;
            }
        put("arrangement.register_collisions", double(involved) / double(totalN), conf(totalN), std::to_string(involved) + " of " + std::to_string(totalN) + " notes in register collision with another track");
        std::vector<double> med;
        for (auto* t : ptracks) { if (t->notes.empty()) continue; std::vector<int> p; for (auto& n : t->notes) p.push_back(n.pitch); std::nth_element(p.begin(), p.begin() + static_cast<std::ptrdiff_t>(p.size() / 2), p.end()); med.push_back(p[p.size() / 2]); }
        if (med.size() < 2) unkLegacy("arrangement.role_separation", 1.0, 0.2, "fewer than two pitched tracks with notes", "single pitched track");
        else { double s = 0; int k = 0; for (std::size_t i = 0; i < med.size(); ++i) for (std::size_t j = i + 1; j < med.size(); ++j) { s += std::abs(med[i] - med[j]); ++k; }
               put("arrangement.role_separation", s / k / 24.0, conf(med.size(), 6), "mean median-pitch distance " + std::to_string(s / k).substr(0, 4) + " semitones"); }
        std::vector<double> counts; for (auto* t : ptracks) counts.push_back(double(t->notes.size()));
        put("arrangement.density_balance", 1.0 - std::min(1.0, cv(counts)), conf(ptracks.size(), 6), "note-count coefficient of variation across tracks " + std::to_string(cv(counts)).substr(0, 4));
        double polySum = 0; std::size_t samples = 0;
        Tick end = std::max<Tick>(1, c.endTick());
        for (Tick t = 0; t < end && samples < 4096; t += beat, ++samples) { int s = 0; for (auto* n : notes) if (n->start <= t && n->end() > t) ++s; polySum += s; }
        // MG-3527: the measured scope when the 4096-sample cap applied (value unchanged)
        const std::size_t allSamples = static_cast<std::size_t>((end + beat - 1) / beat);
        put("arrangement.polyphony", polySum / double(std::max<std::size_t>(1, samples)) / 8.0, conf(samples), "mean simultaneous notes " + std::to_string(polySum / double(std::max<std::size_t>(1, samples))).substr(0, 4) +
            (allSamples > samples ? " (first " + std::to_string(samples) + " of " + std::to_string(allSamples) + " samples)" : std::string()));
    }
    if (c.tracks.empty()) unk("arrangement.instrumentation_coverage", "no tracks");
    else { int nonEmpty = static_cast<int>(std::count_if(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return !t.notes.empty(); }));
           put("arrangement.instrumentation_coverage", double(nonEmpty) / double(c.tracks.size()), conf(c.tracks.size(), 6), std::to_string(nonEmpty) + " of " + std::to_string(c.tracks.size()) + " tracks contain notes"); }
    std::vector<double> secDensity, secEnergy, secVelocity;
    for (const auto& s : c.sections) {
        Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
        double n = 0, v = 0, vn = 0;
        for (auto* x : all) if (x->start >= a && x->start < b) { n += 1; v += x->velocity; vn += 1; }
        secDensity.push_back(s.bars ? n / s.bars : 0);
        secEnergy.push_back(s.energy);
        secVelocity.push_back(vn ? v / vn : 0);
    }
    if (secDensity.size() < 2 || all.empty()) unk("arrangement.section_contrast", "fewer than two sections");
    else put("arrangement.section_contrast", std::min(1.0, cv(secDensity)), conf(secDensity.size(), 6), "section density coefficient of variation " + std::to_string(cv(secDensity)).substr(0, 4));
    // ---- long form ----
    if (secDensity.size() < 3 || all.empty()) { unk("longform.energy_arc_fit", "fewer than three sections"); unk("longform.transition_smoothness", "fewer than three sections"); unk("expression.dynamic_arc_fit", "fewer than three sections"); }
    else {
        double r = pearson(secEnergy, secDensity);
        put("longform.energy_arc_fit", (r + 1.0) / 2.0, conf(secDensity.size(), 6), "energy/density correlation " + std::to_string(r).substr(0, 5));
        double maxD = *std::max_element(secDensity.begin(), secDensity.end()), jump = 0;
        for (std::size_t i = 1; i < secDensity.size(); ++i) jump += std::abs(secDensity[i] - secDensity[i - 1]);
        put("longform.transition_smoothness", 1.0 - (maxD > 0 ? jump / double(secDensity.size() - 1) / maxD : 0.0), conf(secDensity.size(), 6), "mean relative density jump " + std::to_string(maxD > 0 ? jump / double(secDensity.size() - 1) / maxD : 0.0).substr(0, 4));
        double rv = pearson(secEnergy, secVelocity);
        put("expression.dynamic_arc_fit", (rv + 1.0) / 2.0, conf(secDensity.size(), 6), "energy/velocity correlation " + std::to_string(rv).substr(0, 5));
    }
    // MG-615: the main theme is the recorded motif heard in the most sections (ties: first recorded); with no note tagged
    // by any recorded motif the value is unknown, never 0 (imported MIDI and engine-only plans carry no theme evidence).
    if (c.motifs.empty() || c.sections.empty()) unk("longform.theme_recurrence", "no motif or sections");
    else if (std::none_of(all.begin(), all.end(), [&](const Note* n) {
                 return !n->motifId.empty() && std::any_of(c.motifs.begin(), c.motifs.end(), [&](const MotifDef& m) { return m.id == n->motifId; });
             }))
        unk("longform.theme_recurrence", "no notes tagged with a motif");
    else {
        const std::string* best = nullptr;
        int bestWith = -1;
        for (const auto& m : c.motifs) {
            int with = 0;
            for (const auto& s : c.sections) {
                Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
                if (std::any_of(all.begin(), all.end(), [&](const Note* n) { return n->motifId == m.id && n->start >= a && n->start < b; })) ++with;
            }
            if (with > bestWith) { bestWith = with; best = &m.id; }
        }
        put("longform.theme_recurrence", double(bestWith) / double(c.sections.size()), conf(c.sections.size(), 6),
            "theme " + *best + " present in " + std::to_string(bestWith) + " of " + std::to_string(c.sections.size()) + " sections");
    }
    if (c.chords.empty()) { unk("longform.final_resolution", "no chord map"); unk("longform.tension_resolution", "no chord map"); }
    else {
        put("longform.final_resolution", pc(c.chords.back().root - c.key.tonic) == 0 ? 1.0 : 0.0, 1.0, pc(c.chords.back().root - c.key.tonic) == 0 ? "ends on the tonic" : "ends away from the tonic");
        int ok = 0, n = 0;
        for (const auto& s : c.sections) {
            Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
            double peak = 0, last = -1;
            for (const auto& ch : c.chords) if (ch.start >= a && ch.start < b) {
                auto chord = theory::makeChord(ch.root, "");
                theory::Chord x = chord ? chord.value() : theory::Chord{};
                x.root = ch.root; x.quality.intervals.clear();
                for (int p : ch.pitchClasses) x.quality.intervals.push_back(pc(p - ch.root));
                double tn = theory::chordTension(x, c.key);
                peak = std::max(peak, tn); last = tn;
            }
            if (last < 0) continue;
            ++n; if (last < peak || last <= 0.15) ++ok;
        }
        if (n == 0) unk("longform.tension_resolution", "no sections with chords");
        else put("longform.tension_resolution", double(ok) / n, conf(static_cast<std::size_t>(n), 6), std::to_string(ok) + " of " + std::to_string(n) + " sections release tension at their end");
    }
    {
        std::map<std::string, int> pats; int totalPats = 0;
        for (const auto& t : c.tracks) {
            std::map<int, std::string> perBar;
            for (const auto& n : t.notes) { auto pos = c.timeMap.tickToBar(n.start); perBar[pos.bar] += std::to_string(pos.tickInBar) + ":" + std::to_string(n.pitch) + ","; }
            for (auto& [b, p] : perBar) { pats[std::to_string(t.id) + "|" + p]++; ++totalPats; }
        }
        if (totalPats < 4) unk("longform.repetition_balance", "too little material");
        else { int rep = 0; for (auto& [p, n] : pats) if (n > 1) rep += n; put("longform.repetition_balance", double(rep) / totalPats, conf(static_cast<std::size_t>(totalPats)), std::to_string(rep) + " of " + std::to_string(totalPats) + " one-bar track patterns repeat"); }
    }
    if (c.sections.empty()) unk("longform.form_balance", "no sections");
    else { int total = 0, longest = 0; for (auto& s : c.sections) { total += s.bars; longest = std::max(longest, s.bars); }
           put("longform.form_balance", c.sections.size() < 2 ? 0.0 : 1.0 - double(longest) / total, conf(c.sections.size(), 6), "longest section is " + std::to_string(longest) + " of " + std::to_string(total) + " bars"); }
    // ---- expression ----
    if (notes.size() < 4) {
        for (const char* id : {"expression.velocity_range", "expression.velocity_arc", "expression.microtiming", "expression.articulation_variety"}) unk(id, "fewer than four pitched notes");
    } else {
        const auto [p5, p95] = velocityP5P95(notes);
        put("expression.velocity_range", double(p95 - p5) / 127.0, conf(notes.size()), "velocity p5-p95 span " + std::to_string(p95 - p5));
        std::vector<double> v, arc;
        Tick phrase = 4 * bar;
        for (auto* n : notes) { v.push_back(n->velocity); arc.push_back(std::sin(3.141592653589793 * double(n->start % phrase) / double(phrase))); }
        put("expression.velocity_arc", std::abs(pearson(v, arc)), conf(notes.size()), "|velocity vs phrase-arc correlation| " + std::to_string(std::abs(pearson(v, arc))).substr(0, 4));
        int off = 0; for (auto* n : notes) if (n->start % std::max<Tick>(1, beat / 4) != 0) ++off;
        put("expression.microtiming", std::min(1.0, 2.0 * double(off) / double(notes.size())), conf(notes.size()), std::to_string(off) + " of " + std::to_string(notes.size()) + " onsets off the sixteenth grid");
        std::vector<double> ratios;
        for (const auto& t : c.tracks) {
            if (!pitched(t)) continue;
            std::vector<const Note*> s; for (auto& n : t.notes) s.push_back(&n);
            std::stable_sort(s.begin(), s.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
            for (std::size_t i = 0; i + 1 < s.size(); ++i) { Tick gap = s[i + 1]->start - s[i]->start; if (gap > 0) ratios.push_back(std::min(2.0, double(s[i]->duration) / double(gap))); }
        }
        put("expression.articulation_variety", std::min(1.0, 2.0 * cv(ratios)), conf(ratios.size()), "gate-ratio coefficient of variation " + std::to_string(cv(ratios)).substr(0, 4));
    }
    // order exactly as the catalog
    std::vector<MetricResult> ordered;
    for (const auto& mi : cat) { auto r = findMetric(out, mi.id); ordered.push_back(r ? *r : unknownMetric(mi, "not computed")); }
    return ordered;
}
}  // namespace

// ---------------- MG-084 ----------------
AdherenceReport promptAdherence(const ai::ConstraintSet& q, const Composition& c) {
    AdherenceReport rep;
    auto addItem = [&](std::string name, std::string req, std::string act, bool hard, bool ok) { rep.items.push_back({std::move(name), std::move(req), std::move(act), hard, ok, {}}); };
    double bpm = c.timeMap.bpmAt(0);
    if (q.tempo) addItem("tempo", std::to_string(*q.tempo).substr(0, 6), std::to_string(bpm).substr(0, 6), true, std::abs(*q.tempo - bpm) <= 0.5);
    if (q.key) {
        // MG-2040: the verdict reads the notes only (the shared MG-1054 rule; met only on a defined, untied estimate with
        // the requested tonic and mode family or pitch-class set). The declared key is shown for reference and decides
        // nothing; with no estimate the item is not satisfied (MG-3519), whatever the song declares.
        const std::string requested = theory::spellPitchClass(q.key->tonic, false) + " " + q.key->scale;
        const KeyVerdict v = keyVerdictNotesOnly(*q.key, c);
        const std::string declared = c.keyDeclared ? "declared " + theory::spellPitchClass(c.key.tonic, false) + " " + c.key.scale + ", not used" : std::string();
        std::string actual;
        if (v.reason == kKeyModeNotJudged) {  // MG-4920
            actual = "not run: " + keyModeNotJudgedText(v.realisedText) + (declared.empty() ? std::string() : "; " + declared);
        } else if (v.status == "not_estimable") {
            actual = "not run: the key " + keyNotEstimableText(v.reason) + (declared.empty() ? std::string() : "; " + declared);
        } else {
            std::string why;
            if (v.reason == "tie") {
                why = ": tied with";
                for (const auto& k : v.tiedKeys) why += " " + adherenceKeyText(k) + ",";
                why.pop_back();
            } else if (v.reason == "third_poor") {
                why = ": no clear third";
            }
            actual = v.realisedText + " (estimated from the notes" + why + (declared.empty() ? std::string() : "; " + declared) + ")";
        }
        addItem("key", requested, actual, true, v.status == "met");
        rep.items.back().judged = v.reason != kKeyModeNotJudged;
    }
    if (q.meter) { auto m = c.timeMap.meterAtBar(0); addItem("meter", std::to_string(q.meter->first) + "/" + std::to_string(q.meter->second), std::to_string(m.numerator) + "/" + std::to_string(m.denominator), true, m.numerator == q.meter->first && m.denominator == q.meter->second); }
    if (q.durationSeconds) {
        double secs = c.timeMap.tickToSeconds(c.endTick());
        double barSecs = c.timeMap.tickToSeconds(c.timeMap.ticksPerBar(0));
        addItem("duration", std::to_string(static_cast<int>(*q.durationSeconds)) + " s", std::to_string(static_cast<int>(std::lround(secs))) + " s", true, std::abs(secs - *q.durationSeconds) <= barSecs + 1e-6);
    }
    if (q.genre) { auto it = c.metadata.find("preset"); std::string act = it == c.metadata.end() ? "unknown" : it->second; addItem("genre", *q.genre, act, false, act == *q.genre); }
    // MG-3743: a genre word the prompt named that no preset matches: the default preset was used, so the genre is unmet
    // (soft) and the item says why. Prompts without such a word get no item (scores unchanged).
    if (!q.genre && q.presetResolution.fallback && !q.presetResolution.unmatchedGenre.empty()) {
        const auto& res = q.presetResolution;
        std::string why = "no preset matches \"" + res.unmatchedGenre + "\"; the default preset " + res.preset + " was used";
        if (!res.suggestions.empty()) {
            why += "; did you mean ";
            for (std::size_t i = 0; i < res.suggestions.size(); ++i) why += (i ? (i + 1 == res.suggestions.size() ? " or " : ", ") : "") + res.suggestions[i];
            why += "?";
        }
        rep.items.push_back({"genre", res.unmatchedGenre + " (no preset)", res.preset + " (default)", false, false, std::move(why)});
    }
    for (TrackRole r : q.instruments) {
        bool present = std::any_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.role == r && !t.notes.empty(); });
        addItem("instrument:" + roleName(r), "present", present ? "present" : "missing", true, present);
    }
    double w = 0, s = 0;
    for (auto& i : rep.items) { if (!i.judged) continue; double wi = i.hard ? 2.0 : 1.0; w += wi; if (i.satisfied) s += wi; if (i.hard && !i.satisfied) rep.hardViolations = true; }
    rep.score = w > 0 ? s / w : 1.0;
    return rep;
}

// ---------------- MG-085 ----------------
namespace {
int ratioClass(Tick a, Tick b) {
    if (a <= 0 || b <= 0) return 0;
    double r = std::log2(double(b) / double(a));
    return std::clamp(static_cast<int>(std::lround(r)), -2, 2);
}
}  // namespace

Fingerprint fingerprint(const std::vector<Note>& melody, int n, const std::string& source) {
    Fingerprint f;
    f.source = source;
    std::vector<Note> m = melody;
    std::stable_sort(m.begin(), m.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    std::vector<std::pair<int, int>> sym;
    for (std::size_t i = 1; i < m.size(); ++i) sym.push_back({std::clamp(m[i].pitch - m[i - 1].pitch, -12, 12), ratioClass(m[i - 1].duration, m[i].duration)});
    for (std::size_t i = 0; i + static_cast<std::size_t>(n) <= sym.size(); ++i) {
        std::string bytes;  // two for each step: 52..76 for the interval, 6..10 for the length ratio (MG-1026: the shared routine)
        for (std::size_t k = i; k < i + static_cast<std::size_t>(n); ++k) {
            bytes += static_cast<char>(sym[k].first + 64);
            bytes += static_cast<char>(sym[k].second + 8);
        }
        f.grams.push_back(fnv1a64(bytes, kMgFnvBasis));
    }
    std::sort(f.grams.begin(), f.grams.end());
    f.grams.erase(std::unique(f.grams.begin(), f.grams.end()), f.grams.end());
    return f;
}

Status ReferenceCorpus::add(const std::string& source, const std::string& provenance, const std::vector<Note>& melody) {
    if (!(provenance == "original" || provenance.rfind("approved:", 0) == 0))
        return Status::fail("originality.unapproved", "reference material must be original or approved (got '" + provenance + "')");
    items.push_back(fingerprint(melody, 6, source));
    return okStatus();
}

OriginalityReport screenOriginality(const Composition& c, const ReferenceCorpus& corpus, double threshold) {
    OriginalityReport rep;
    rep.disclaimer = "Similarity screening against the approved reference corpus only; not a legal determination of originality or noninfringement.";
    for (const auto& t : c.tracks) {
        if (!pitched(t)) continue;
        std::map<Tick, Note> top;
        for (const auto& n : t.notes) { auto it = top.find(n.start); if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n; }
        std::vector<Note> line; for (auto& [k, n] : top) line.push_back(n);
        auto fp = fingerprint(line, 6);
        for (const auto& ref : corpus.items) {
            if (ref.grams.empty()) continue;
            std::vector<std::uint64_t> inter;
            std::set_intersection(fp.grams.begin(), fp.grams.end(), ref.grams.begin(), ref.grams.end(), std::back_inserter(inter));
            double overlap = double(inter.size()) / double(ref.grams.size());
            if (overlap > 0) rep.matches.push_back({ref.source, t.name, overlap});
            rep.maxOverlap = std::max(rep.maxOverlap, overlap);
        }
    }
    rep.flagged = rep.maxOverlap >= threshold;
    return rep;
}

// ---------------- MG-086 ----------------
namespace {
// The weights every authored profile starts from (unnormalised); a neutral MG-634 profile uses exactly these.
std::map<std::string, double> commonWeights() {
    return {{"harmony.scale_alignment", 2}, {"harmony.chord_tone_ratio", 2}, {"harmony.cadence_strength", 1}, {"melody.motif_recurrence", 2},
            {"melody.stepwise_ratio", 1}, {"rhythm.meter_coherence", 1}, {"arrangement.role_separation", 1}, {"longform.energy_arc_fit", 2},
            {"longform.theme_recurrence", 1}, {"longform.final_resolution", 1}, {"expression.velocity_range", 1}};
}
}  // namespace

const std::vector<WeightProfile>& genreWeightProfiles() {
    static const std::vector<WeightProfile> profiles = [] {
        std::vector<WeightProfile> v;
        auto make = [&](std::string name, std::map<std::string, double> w, std::map<std::string, double> targets) {
            double s = 0; for (auto& [k, x] : w) s += x;
            for (auto& [k, x] : w) x /= s;
            v.push_back({std::move(name), std::move(w), std::move(targets)});
        };
        const std::map<std::string, double> common = commonWeights();
        auto with = [&](std::map<std::string, double> extra) { auto w = common; for (auto& [k, x] : extra) w[k] = x; return w; };
        make("progressive_trance", with({{"rhythm.groove_consistency", 2}, {"arrangement.section_contrast", 1}}), {});  // MG-1058: the syncopation target had no weight and never contributed
        make("techno", with({{"rhythm.groove_consistency", 3}, {"longform.repetition_balance", 2}, {"melody.pitch_entropy", 1}}), {{"melody.pitch_entropy", 0.3}});
        make("ambient", with({{"harmony.dissonance_rate", 1}, {"arrangement.polyphony", 1}, {"rhythm.meter_coherence", 0.5}}), {{"harmony.dissonance_rate", 0.05}});
        make("synthwave", with({{"rhythm.groove_consistency", 1}, {"melody.contour_variety", 1}}), {});
        make("classical", with({{"harmony.voice_leading_smoothness", 2}, {"melody.leap_recovery", 2}, {"melody.phrase_development", 1}}), {});
        make("cinematic", with({{"arrangement.section_contrast", 2}, {"expression.dynamic_arc_fit", 2}}), {});
        make("jazz", with({{"expression.microtiming", 2}, {"rhythm.syncopation", 2}, {"harmony.chromaticism", 1}}), {{"harmony.chromaticism", 0.4}});
        make("progressive_rock", with({{"rhythm.diversity", 2}, {"rhythm.syncopation", 1}}), {});
        make("piano_solo", with({{"expression.velocity_arc", 2}, {"expression.articulation_variety", 1}, {"harmony.voice_leading_smoothness", 1}}), {});
        make("experimental", with({{"melody.interval_entropy", 2}, {"harmony.chromaticism", 1}, {"rhythm.diversity", 1}}), {});
        // MG-635 popular-song profiles (appended; the ten above are unchanged). Emphases follow the conventions cited in
        // docs/lab/engineering/research/studio-research-notes.md; no point targets (the calibrated bands live in the genre profile).
        make("pop", with({{"melody.motif_recurrence", 3}, {"arrangement.section_contrast", 2}, {"rhythm.groove_consistency", 1}}), {});
        make("rock", with({{"rhythm.groove_consistency", 2}, {"rhythm.accent_alignment", 1}, {"arrangement.section_contrast", 1}}), {});
        make("lofi_hiphop", with({{"expression.microtiming", 2}, {"rhythm.syncopation", 1}, {"harmony.chromaticism", 1}, {"longform.repetition_balance", 1}}), {});
        make("rnb", with({{"expression.microtiming", 2}, {"rhythm.syncopation", 2}, {"harmony.chromaticism", 1}}), {});
        make("trap", with({{"rhythm.groove_consistency", 2}, {"longform.repetition_balance", 2}, {"rhythm.syncopation", 1}}), {});
        return v;
    }();
    return profiles;
}

// MG-634: one weight profile per catalogued preset. Authored profiles are used as they are; every other preset copies
// the weights and targets of a related authored profile (explicit override first, then by family), or uses the common
// weights only (neutral) when no authored profile fits. Derived and neutral weights are uncalibrated guards, not
// quality judgements; the table and its rationale are in docs/guides/engines.md.
const std::vector<WeightProfile>& presetWeightProfiles() {
    static const std::vector<WeightProfile> profiles = [] {
        static const std::map<std::string, std::string> overrides = {{"chiptune", "synthwave"}, {"funk", "rnb"}, {"boom_bap", "lofi_hiphop"},
                                                                          {"industrial_metal", "rock"}, {"metal", "rock"}};  // MG-3743
        static const std::map<std::string, std::string> byFamily = {
            {"electronic", "techno"}, {"ambient", "ambient"}, {"classical", "classical"}, {"jazz", "jazz"}, {"experimental", "experimental"}};
        const auto& authored = genreWeightProfiles();
        auto findAuthored = [&](const std::string& n) -> const WeightProfile* {
            for (const auto& p : authored) if (p.name == n) return &p;
            return nullptr;
        };
        std::vector<WeightProfile> v;
        for (const auto& g : gen::genreProfiles()) {
            const std::string& id = g.preset.id;
            if (const auto* own = findAuthored(id)) { v.push_back(*own); continue; }
            std::string base;
            if (auto o = overrides.find(id); o != overrides.end()) base = o->second;
            else if (auto f = byFamily.find(g.family); f != byFamily.end()) base = f->second;
            if (const auto* b = base.empty() ? nullptr : findAuthored(base)) {
                WeightProfile p = *b;
                p.name = id;
                p.basis = "derived:" + base;
                v.push_back(std::move(p));
            } else {
                WeightProfile p;
                p.name = id;
                p.weights = commonWeights();
                double s = 0;
                for (auto& [k, x] : p.weights) s += x;
                for (auto& [k, x] : p.weights) x /= s;
                p.basis = "neutral";
                v.push_back(std::move(p));
            }
        }
        return v;
    }();
    return profiles;
}

// MG-3636 (owner decision 125): profiles that belong to no catalogued preset. Kept apart so the 15 authored and the
// per-preset profiles stay byte-identical. industrial: research proposal industrial-profile-proposal.md 1.4 (option A).
// Zero weights are computed and reported but never enter the composite (compositeScore skips w <= 0). No syncopation
// target band: the band is an open option, so syncopation stays report-only (lead decision, reported default).
const std::vector<WeightProfile>& extraWeightProfiles() {
    static const std::vector<WeightProfile> profiles = [] {
        std::map<std::string, double> w = commonWeights();
        for (auto& [k, x] : std::map<std::string, double>{{"harmony.scale_alignment", 1}, {"harmony.chord_tone_ratio", 1},
                 {"harmony.cadence_strength", 0}, {"longform.final_resolution", 0}, {"expression.velocity_range", 0},
                 {"arrangement.section_contrast", 1}, {"rhythm.accent_alignment", 0}, {"rhythm.groove_consistency", 0},
                 {"rhythm.meter_coherence", 0}, {"rhythm.syncopation", 0}, {"expression.microtiming", 0},
                 {"harmony.chromaticism", 0}, {"longform.repetition_balance", 0}})
            w[k] = x;
        double s = 0;
        for (auto& [k, x] : w) s += x;
        for (auto& [k, x] : w) x /= s;
        return std::vector<WeightProfile>{{"industrial", std::move(w), {},
            "authored:industrial-v1 (research proposal 2026-12-16; genre sources open)"}};
    }();
    return profiles;
}

bool unpitchedSoundLane(const std::string& weights, const std::string& trackName) {
    // MG-3636: under the industrial profile the metal-hit and impact lanes select samples, not notes in the key. A
    // fixed lane list (never data-driven), analysis only: channels and exported bytes are unchanged.
    return (weights == "industrial" || weights == kIndustrialV2Profile) && (trackName == "07 Metal hits" || trackName == "08 Big impacts");
}

Result<WeightProfile> weightProfileFor(const std::string& genre) {
    for (const auto& p : genreWeightProfiles()) if (p.name == genre) return p;
    for (const auto& p : presetWeightProfiles()) if (p.name == genre) return p;  // MG-634: every catalogued preset
    for (const auto& p : extraWeightProfiles()) if (p.name == genre) return p;  // MG-3636: industrial
    if (genre == kIndustrialV2Profile) return industrialV2Profile();  // MG-3683: the calibrated resource profile
    if (rangeProfileName(genre)) {  // MG-3706: a target only after MG-3707's gate passes (no override)
        return rangeLatestLocked(genre);  // amendment 14: the latest lock (its own section 9 pass), never an unlocked file
    }
    return Result<WeightProfile>::fail("score.unknown_profile", "no weight profile for '" + genre + "'");
}

Result<WeightProfile> scoringProfileFor(const std::string& genre) {
    if (rangeProfileName(genre)) return rangeReportProfile(genre);  // MG-3706: reporting only
    return weightProfileFor(genre);
}

namespace {
// MG-2159: a declaration selects only a catalogue profile (authored genre, preset or extra catalogue profile), never a
// range-... profile or industrial-v2 (CHART work, decision 325). Exact match after trimming surrounding spaces.
bool catalogueProfile(const std::string& name) {
    for (const auto* list : {&genreWeightProfiles(), &presetWeightProfiles(), &extraWeightProfiles()})
        for (const auto& p : *list) if (p.name == name) return true;
    return false;
}
std::string trimmedMeta(const Composition& c, const char* key) {
    const auto it = c.metadata.find(key);
    if (it == c.metadata.end()) return {};
    const auto b = it->second.find_first_not_of(" \t");
    if (b == std::string::npos) return {};
    return it->second.substr(b, it->second.find_last_not_of(" \t") - b + 1);
}
}  // namespace

CompositeChoice chooseCompositeProfile(const Composition& c, const std::optional<std::string>& explicitWeights) {
    if (explicitWeights) return {*explicitWeights, "explicit", {}};
    const auto p = c.metadata.find("preset");
    if (p != c.metadata.end() && weightProfileFor(p->second)) return {p->second, "project", {}};
    // MG-2159: the declared style (mgl.style, MG-1959), then the declared genre (mgl.genre, MG-1396).
    const std::string style = trimmedMeta(c, "mgl.style"), genre = trimmedMeta(c, "mgl.genre");
    const std::string styleMiss = style.empty() ? std::string() : "the declared style '" + style + "' has no weight profile";
    if (!style.empty() && catalogueProfile(style))
        return {style, "declared_style", "profile chosen from the declared style '" + style + "' (mgl.style)"};
    if (!genre.empty() && catalogueProfile(genre))
        return {genre, "declared_style",
                "profile chosen from the declared genre '" + genre + "' (mgl.genre)" + (styleMiss.empty() ? "" : "; " + styleMiss)};
    std::string note = p == c.metadata.end()
                           ? std::string("no preset recorded in the file; scored with the default profile ") + gen::kPromptFallbackPreset
                           : "the recorded preset '" + p->second + "' has no weight profile; scored with the default profile " + gen::kPromptFallbackPreset;
    if (!styleMiss.empty()) note += "; " + styleMiss;
    if (!genre.empty()) note += "; the declared genre '" + genre + "' has no weight profile";
    return {gen::kPromptFallbackPreset, "default", std::move(note)};
}

double termFit(const WeightProfile& profile, const std::string& id, double value) {
    if (const auto side = profile.sides.find(id); side != profile.sides.end()) {  // MG-3706: one-sided range term
        const double b = profile.bounds.at(id), w = profile.widths.at(id);
        const double outside = side->second == "lower" ? b - value : value - b;
        return outside <= 0 ? 1.0 : std::max(0.0, 1.0 - outside / w);
    }
    const auto t = profile.targets.find(id);
    if (t == profile.targets.end()) return value;
    const auto tol = profile.tolerances.find(id);
    if (tol == profile.tolerances.end()) return 1.0 - std::abs(value - t->second);
    const auto sc = profile.scales.find(id);
    const double scale = sc == profile.scales.end() ? 1.0 : sc->second;
    const double outside = std::max(0.0, std::abs(value - t->second) - tol->second);
    return std::clamp(1.0 - outside / scale, 0.0, 1.0);
}

std::string profileVersion(const WeightProfile& profile) {
    return profile.version.empty() ? profile.name + "-v1" : profile.version;
}

CompositeScore compositeScore(const std::vector<MetricResult>& metrics, const WeightProfile& profile) {
    CompositeScore s;
    if (rangeProfile(profile)) {  // MG-3706: mean over all terms; an unknown term scores 0 and is listed
        double known = 0, acc = 0;
        for (const auto& [id, side] : profile.sides) {
            auto m = findMetric(metrics, id);
            if (!m || m->unknown) { s.excluded.push_back(id); s.contributions.push_back({id, 0.0}); continue; }
            const double v = termFit(profile, id, m->value);
            known += 1;
            acc += v;
            s.contributions.push_back({id, v});
        }
        const double n = static_cast<double>(profile.sides.size());
        s.score = acc / n;
        s.coverage = known / n;
        return s;
    }
    double totalW = 0, knownW = 0, acc = 0;
    for (const auto& [id, w] : profile.weights) {
        if (w <= 0) continue;
        totalW += w;
        auto m = findMetric(metrics, id);
        if (!m || m->unknown) { s.excluded.push_back(id); continue; }
        const double v = termFit(profile, id, m->value);
        knownW += w;
        acc += w * v;
        s.contributions.push_back({id, w * v});
    }
    s.score = knownW > 0 ? acc / knownW : 0.0;
    s.coverage = totalW > 0 ? knownW / totalW : 0.0;
    return s;
}

AnchoredComposite anchoredComposite(const std::vector<MetricResult>& candidate, const std::vector<MetricResult>& original,
                                    const WeightProfile& profile) {
    AnchoredComposite a;
    a.original = compositeScore(original, profile);
    CompositeScore& s = a.candidate;
    double totalW = 0, knownW = 0, acc = 0;
    for (const auto& [id, w] : profile.weights) {  // std::map: ids in order, so capped and lost are sorted
        if (w <= 0) continue;
        totalW += w;
        const auto o = findMetric(original, id);
        if (!o || o->unknown) { s.excluded.push_back(id); continue; }
        const double of = termFit(profile, id, o->value);
        const auto c = findMetric(candidate, id);
        double v = 0.0;
        if (!c || c->unknown) {
            a.lost.push_back(id);
        } else {
            const double cf = termFit(profile, id, c->value);
            if (cf > of) a.capped.push_back(id);
            v = std::min(cf, of);
        }
        knownW += w;
        acc += w * v;
        s.contributions.push_back({id, w * v});
    }
    s.score = knownW > 0 ? acc / knownW : 0.0;
    s.coverage = totalW > 0 ? knownW / totalW : 0.0;
    return a;
}

}  // namespace mg::analysis
