// MG-257 versioned metric registry: inventory of the 39 frozen round-1 metrics (formula, units, direction,
// advisory target range, scope, confidence, unknown conditions, kind, overlap), the canonical baseline
// snapshot used as a regression fixture, and generated exports. The baseline computation itself lives
// unchanged in analysis.cpp; this file only describes and snapshots it. Later families append specs.
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/metric_catalog.h"
#include "midigenesis/core/call_guard.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>

#include "metric_families.h"
#include "metric_literature.h"
#include "metric_research.h"

namespace mg::analysis {

namespace detail {
double clamp01(double x) { return std::isfinite(x) ? std::clamp(x, 0.0, 1.0) : 0.0; }
double confidenceFor(std::size_t n, double full) { return clamp01(double(n) / full); }
MetricValue knownValue(const MetricSpec& s, double raw, double normalized, double confidence, std::string explanation) {
    return {s.id, std::isfinite(raw) ? raw : 0.0, s.units, clamp01(normalized), clamp01(confidence), false, std::move(explanation)};
}
MetricValue unknownValue(const MetricSpec& s, const std::string& why) { return {s.id, 0.0, s.units, 0.0, 0.0, true, "unknown: " + why}; }
}  // namespace detail

std::string kindName(MetricKind k) { return k == MetricKind::Descriptor ? "descriptor" : k == MetricKind::Guard ? "guard" : "conformance"; }
std::string evidenceStatusName(EvidenceStatus s) {
    return s == EvidenceStatus::Checked ? "checked" : s == EvidenceStatus::LiteratureOnly ? "literature-only" : "unchecked";
}
// MG-730 (R6-199): the one card text and card object every surface shows (fields verbatim, no trimming or clipping).
std::string metricCardText(const MetricCard& c) {
    return "Validity: " + evidenceStatusName(c.status) + ". " + c.interpretation + ". Construct: " + c.construct + ". Evidence: " +
           c.reference + ". Known failure modes: " + c.failureModes + ".";
}
Json metricCardJson(const MetricCard& c) {
    Json card = Json::object();
    card[std::string("construct")] = c.construct;
    card[std::string("evidence_status")] = evidenceStatusName(c.status);
    card[std::string("reference")] = c.reference;
    card[std::string("known_failure_modes")] = c.failureModes;
    card[std::string("interpretation")] = c.interpretation;
    card[std::string("text")] = metricCardText(c);
    return card;
}
std::vector<std::string> metricCardProblems(const MetricSpec& s) {
    std::vector<std::string> out;
    const MetricCard& c = s.card;
    if (c.construct.empty()) out.push_back(s.id + ": card missing construct");
    if (c.reference.empty()) out.push_back(s.id + ": card missing reference");
    if (c.failureModes.empty()) out.push_back(s.id + ": card missing known failure modes");
    if (c.interpretation.empty()) out.push_back(s.id + ": card missing interpretation");
    else if (c.interpretation != kMetricInterpretation) out.push_back(s.id + ": card bad interpretation");
    if (c.status != EvidenceStatus::Unchecked && c.reference.find(kMetricCheckCitation) == std::string::npos)
        out.push_back(s.id + ": card " + evidenceStatusName(c.status) + " without a cited docs/lab/paper check");
    return out;
}

namespace {
using K = MetricKind;
constexpr const char* kRatio = "ratio 0..1 (normalized; raw = value)";
constexpr const char* kMelodyLine =
    "whole-song melody line (MG-617: all Lead-role tracks merged, else all non-bass tracks playing a theme, else the pitched track with the highest mean pitch; top note per onset)";

MetricSpec baselineSpec(const std::string& id, K kind, std::string formula, std::string direction, double lo, double hi, std::string scope,
                        std::string confidence, std::string unknownWhen, std::string overlap, std::string fixture) {
    MetricSpec s;
    s.id = id;
    for (const auto& mi : metricCatalog()) if (mi.id == id) s.category = mi.category;
    s.family = "baseline." + categoryName(s.category);
    // MG-3527 (mg.metrics.v2): the four metrics whose missing-input fallback became unknown are at version 2.
    s.version = (id == "harmony.dissonance_rate" || id == "melody.leap_recovery" || id == "rhythm.accent_alignment" ||
                 id == "arrangement.role_separation") ? 2 : 1;
    s.baseline = true;
    s.kind = kind;
    s.formula = std::move(formula);
    s.units = kRatio;
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = std::move(scope);
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = std::move(fixture);
    return s;
}

std::vector<MetricSpec> baselineSpecs() {
    const std::string ml = kMelodyLine;
    const std::string melUnknown = "melody line shorter than five notes";
    return {
        baselineSpec("harmony.scale_alignment", K::Conformance, "sum(duration of pitched notes whose pitch is in the key scale) / sum(duration of all pitched notes); scale = Composition.key (fallback major)",
                     "more note time inside the declared scale", 0.85, 1.0, "song (all pitched tracks)", "min(1, pitched notes / 64)", "no pitched notes",
                     "high-overlap: harmony.chromaticism", "c_major_song, dissonant_cluster"),
        baselineSpec("harmony.chord_tone_ratio", K::Conformance, "on-beat pitched notes (start % beat == 0) inside a chord span whose pitch class belongs to that chord / on-beat pitched notes inside chord spans",
                     "more on-beat notes are chord tones", 0.6, 0.95, "song (all pitched tracks)", "min(1, counted on-beat notes / 64)", "no pitched notes, no chord map, or no on-beat note inside a chord span",
                     "shared-input: harmony.scale_alignment", "c_major_song, dissonant_cluster"),
        baselineSpec("harmony.dissonance_rate", K::Descriptor, "at every distinct pitched onset t, pairs of distinct pitches sounding at t; dissonant if |a-b| mod 12 in {1,2,6,10,11}; dissonant pairs / pairs (v2, MG-3527: unknown when there are no pairs; the legacy 0 with confidence 0.2 stays stored)",
                     "more dissonant simultaneities (may be intentional)", 0.05, 0.35, "song (all pitched tracks)", "min(1, pairs / 64); 0.2 when no pairs", "no pitched notes, or no two different pitches sound together",
                     "independent", "dissonant_cluster, c_major_song"),
        baselineSpec("harmony.cadence_strength", K::Conformance, "sections whose chord sounding at the section's last tick has root == key tonic / sections ending inside a chord span",
                     "more sections end on a tonic-rooted chord", 0.3, 0.8, "section", "min(1, counted sections / 6)", "no chord map, or no section ends inside a chord span",
                     "shared-input: longform.final_resolution, longform.tension_resolution", "c_major_song, reference_trance"),
        baselineSpec("harmony.harmonic_rhythm_regularity", K::Descriptor, "1 - min(1, CV of chord-event durations), CV = population standard deviation / mean",
                     "more uniform chord durations", 0.5, 1.0, "song (chord map)", "min(1, chord events / 16)", "no chord map",
                     "independent", "c_major_song, reference_trance"),
        baselineSpec("harmony.voice_leading_smoothness", K::Conformance, "in Pad/Strings/Piano/Chords tracks, onsets with >= 2 notes sorted ascending; for consecutive such chords mean |p_i - q_i| over the first min(n,m) voices; 1 - min(1, mean over transitions / 12)",
                     "smaller average voice movement between successive chords", 0.6, 0.95, "track (chordal roles)", "min(1, chord transitions / 32)", "no pitched notes or no chord transition in a chordal track",
                     "independent", "c_major_song, reference_trance"),
        baselineSpec("harmony.chromaticism", K::Descriptor, "number of distinct pitch classes outside the key scale among pitched notes / 5 (clamped to 1)",
                     "more distinct non-scale pitch classes", 0.0, 0.4, "song (all pitched tracks)", "min(1, pitched notes / 64)", "no pitched notes",
                     "high-overlap: harmony.scale_alignment", "dissonant_cluster, c_major_song"),
        baselineSpec("melody.stepwise_ratio", K::Descriptor, "intervals iv of the " + ml + "; count(|iv| in 1..2) / count(iv != 0)",
                     "more stepwise motion among moving intervals", 0.4, 0.8, "melody line", "min(1, intervals / 64)", melUnknown,
                     "shared-input: melody.interval_entropy, melody.leap_recovery, melody.contour_variety", "c_major_song, syncopated_expressive"),
        baselineSpec("melody.leap_recovery", K::Conformance, "leaps |iv| > 4 on the melody line; recovered when the next interval has |iv'| <= 2 and opposite sign; recovered / leaps (v2, MG-3527: unknown when there are no leaps; the legacy 1.0 with confidence 0.3 stays stored)",
                     "more leaps immediately answered by a contrary step", 0.5, 1.0, "melody line", "min(1, leaps / 16); 0.3 when no leaps", melUnknown + ", or no leaps larger than a major third",
                     "shared-input: melody.stepwise_ratio", "c_major_song"),
        baselineSpec("melody.motif_recurrence", K::Descriptor, "transposition-invariant interval 4-grams of the melody line; sum of occurrences of grams that occur more than once / all 4-gram occurrences",
                     "more recurring four-interval figures", 0.3, 0.8, "melody line", "min(1, 4-grams / 64)", melUnknown,
                     "shared-input: longform.repetition_balance, melody.phrase_development", "c_major_song"),
        baselineSpec("melody.contour_variety", K::Descriptor, "turns = count of i >= 1 with iv[i] * iv[i-1] < 0 (strict sign change of adjacent intervals; a repeated note breaks adjacency); turns / intervals",
                     "more frequent direction changes", 0.2, 0.6, "melody line", "min(1, intervals / 64)", melUnknown,
                     "shared-input: melody.stepwise_ratio", "c_major_song, syncopated_expressive"),
        baselineSpec("melody.range_usage", K::Descriptor, "(max pitch - min pitch of the melody line) / 24, clamped", "wider melodic range", 0.4, 0.9, "melody line",
                     "min(1, melody notes / 64)", melUnknown, "independent", "c_major_song"),
        baselineSpec("melody.pitch_entropy", K::Descriptor, "H(pitch-class counts of the melody line) / log2(12), H = -sum p log2 p",
                     "more even use of pitch classes in the melody", 0.5, 0.85, "melody line", "min(1, melody notes / 64)", melUnknown,
                     "shared-input: melody.interval_entropy", "c_major_song, syncopated_expressive"),
        baselineSpec("melody.interval_entropy", K::Descriptor, "H(counts of min(12, |iv|)) / log2(13) over melody-line intervals",
                     "more even spread of interval sizes", 0.4, 0.8, "melody line", "min(1, intervals / 64)", melUnknown,
                     "shared-input: melody.stepwise_ratio, melody.pitch_entropy", "c_major_song, syncopated_expressive"),
        baselineSpec("melody.phrase_development", K::Conformance, "melody intervals grouped by two-bar segment of the later note; consecutive non-empty segments: sim = positional equal intervals / max length; related if 0.25 <= sim < 0.95; related / comparisons",
                     "more consecutive two-bar phrases related but not identical", 0.3, 0.8, "phrase (two bars)", "min(1, comparisons / 16)", melUnknown + ", or fewer than two segments",
                     "shared-input: melody.motif_recurrence", "c_major_song"),
        baselineSpec("rhythm.syncopation", K::Descriptor, "for every note (drums included) metric weight w = 1 downbeat, 0.75 beat, 0.5 eighth, 0.25 sixteenth, 0.1 other; mean(1 - w)",
                     "more onsets on weak metric positions", 0.2, 0.5, "song (all tracks)", "min(1, notes / 64)", "fewer than four notes",
                     "high-overlap: rhythm.meter_coherence", "syncopated_expressive, drums_only"),
        baselineSpec("rhythm.meter_coherence", K::Descriptor, "notes whose tick-in-bar is a multiple of the beat / all notes", "more onsets on beat positions", 0.4, 0.9,
                     "song (all tracks)", "min(1, notes / 64)", "fewer than four notes", "high-overlap: rhythm.syncopation", "syncopated_expressive, drums_only"),
        baselineSpec("rhythm.diversity", K::Descriptor, "per-track inter-onset intervals binned as floor(min(IOI, 4 beats) / (beat/4)); H(bins) / log2(max(2, #bins)) * min(1, #bins / 6); 0 with a single bin",
                     "more varied inter-onset intervals", 0.3, 0.8, "song (per track, pooled)", "min(1, notes / 64)", "fewer than four notes",
                     "independent", "syncopated_expressive, c_major_song"),
        baselineSpec("rhythm.density_consistency", K::Descriptor, "onsets per bar for bars 0..totalBars-1; 1 - min(1, CV)", "more even onset count per bar", 0.5, 1.0,
                     "song (bars)", "min(1, bars / 16)", "fewer than four notes", "shared-input: rhythm.groove_consistency", "c_major_song, drums_only"),
        baselineSpec("rhythm.groove_consistency", K::Descriptor, "per bar, set of sixteenth-grid positions with onsets; mean Jaccard similarity of consecutive bars (pairs where both bars are empty skipped)",
                     "more similar onset patterns in consecutive bars", 0.4, 0.9, "song (bars)", "min(1, bar pairs / 16)", "fewer than four notes, or no comparable bar pair",
                     "shared-input: rhythm.density_consistency, longform.repetition_balance", "drums_only, c_major_song"),
        baselineSpec("rhythm.accent_alignment", K::Conformance, "0.5 + (mean velocity of on-beat notes - mean velocity of off-beat notes) / 64, clamped (v2, MG-3527: unknown if all notes are on or all off the beat; the legacy 0.5 with confidence 0.2 stays stored)",
                     "beats louder than off-beats", 0.5, 0.75, "song (all tracks)", "min(1, notes / 64); 0.2 when one side is empty", "fewer than four notes, or onsets only on or only off beats",
                     "shared-input: rhythm.meter_coherence", "c_major_song, drums_only"),
        baselineSpec("arrangement.register_collisions", K::Descriptor, "pitched notes overlapping in time a note of another pitched track within 2 semitones / pitched notes",
                     "more cross-track register collisions", 0.0, 0.2, "song (pitched track pairs)", "min(1, pitched notes / 64)", "no pitched notes",
                     "shared-input: arrangement.role_separation", "c_major_song"),
        baselineSpec("arrangement.role_separation", K::Conformance, "median pitch of each non-empty pitched track; mean pairwise |difference| / 24 (v2, MG-3527: unknown for fewer than two such tracks; the legacy 1.0 with confidence 0.2 stays stored)",
                     "tracks further apart in register", 0.4, 1.0, "song (pitched tracks)", "min(1, tracks / 6); 0.2 for a single track", "no pitched notes, or fewer than two pitched tracks with notes",
                     "shared-input: arrangement.register_collisions", "c_major_song"),
        baselineSpec("arrangement.density_balance", K::Conformance, "1 - min(1, CV of note counts across pitched tracks)", "more even note counts across tracks", 0.4, 1.0,
                     "song (pitched tracks)", "min(1, pitched tracks / 6)", "no pitched notes", "independent", "c_major_song, reference_trance"),
        baselineSpec("arrangement.instrumentation_coverage", K::Conformance, "tracks containing notes / all tracks", "more declared tracks actually play", 0.8, 1.0,
                     "song (tracks)", "min(1, tracks / 6)", "no tracks", "independent", "reference_trance"),
        baselineSpec("arrangement.section_contrast", K::Descriptor, "min(1, CV of section note density), density = notes starting in the section / section bars",
                     "stronger density contrast between sections", 0.2, 0.6, "section", "min(1, sections / 6)", "fewer than two sections, or no notes",
                     "shared-input: longform.energy_arc_fit, longform.transition_smoothness", "c_major_song, reference_trance"),
        baselineSpec("arrangement.polyphony", K::Descriptor, "every beat from tick 0 to the end (at most 4096 samples) count pitched notes sounding; mean / 8",
                     "more simultaneously sounding notes", 0.2, 0.6, "song (beat samples)", "min(1, samples / 64)", "no pitched notes", "independent", "c_major_song, reference_trance"),
        baselineSpec("longform.energy_arc_fit", K::Conformance, "(pearson(section planned energy, section note density) + 1) / 2",
                     "measured density follows the planned energy arc more closely", 0.6, 1.0, "section", "min(1, sections / 6)", "fewer than three sections, or no notes",
                     "shared-input: arrangement.section_contrast, expression.dynamic_arc_fit", "reference_trance"),
        baselineSpec("longform.theme_recurrence", K::Conformance, "max over recorded motifs (ties: first recorded) of sections containing a note tagged with the motif's id / sections (MG-615)", "main theme present in more sections", 0.4, 1.0,
                     "section", "min(1, sections / 6)", "no motifs, no sections, or no note tagged with a recorded motif", "independent", "c_major_song, reference_trance"),
        baselineSpec("longform.final_resolution", K::Conformance, "1 if the root of the last chord event equals the key tonic, else 0", "the song ends on a tonic-rooted chord", 1.0, 1.0,
                     "song (last chord)", "1.0", "no chord map", "high-overlap: harmony.cadence_strength", "c_major_song, reference_trance"),
        baselineSpec("longform.repetition_balance", K::Descriptor, "per track and bar the pattern string of (tick-in-bar, pitch) pairs; occurrences of patterns that appear more than once / all track-bar patterns",
                     "more exactly repeated one-bar track patterns", 0.3, 0.8, "track x bar", "min(1, track-bar patterns / 64)", "fewer than four track-bar patterns",
                     "shared-input: melody.motif_recurrence, rhythm.groove_consistency", "drums_only, reference_trance"),
        baselineSpec("longform.transition_smoothness", K::Conformance, "1 - mean |density_i - density_(i-1)| / max section density", "smaller density jumps between consecutive sections", 0.5, 0.9,
                     "section", "min(1, sections / 6)", "fewer than three sections, or no notes", "shared-input: arrangement.section_contrast", "reference_trance"),
        baselineSpec("longform.tension_resolution", K::Conformance, "per section with chords: chord tension (theory::chordTension) of chords starting in it; resolved if last < peak or last <= 0.15; resolved / sections with chords",
                     "more sections release harmonic tension at their end", 0.5, 1.0, "section", "min(1, sections with chords / 6)", "no chord map, or no section contains a chord start",
                     "shared-input: harmony.cadence_strength", "c_major_song, reference_trance"),
        baselineSpec("longform.form_balance", K::Conformance, "1 - longest section bars / total section bars (0 for a single section)", "the longest section takes a smaller share of the song", 0.6, 0.9,
                     "song (sections)", "min(1, sections / 6)", "no sections", "independent", "c_major_song, reference_trance"),
        baselineSpec("expression.velocity_range", K::Descriptor, "sorted pitched velocities v; (v[floor(0.95n)] - v[floor(0.05n)]) / 127", "wider dynamic spread", 0.15, 0.5,
                     "song (pitched notes)", "min(1, pitched notes / 64)", "fewer than four pitched notes", "independent", "syncopated_expressive, c_major_song"),
        baselineSpec("expression.velocity_arc", K::Descriptor, "|pearson(velocity, sin(pi * (start mod 4 bars) / 4 bars))| over pitched notes", "stronger phrase-level dynamic shaping", 0.1, 0.6,
                     "phrase (four bars)", "min(1, pitched notes / 64)", "fewer than four pitched notes", "shared-input: expression.dynamic_arc_fit", "syncopated_expressive"),
        baselineSpec("expression.microtiming", K::Descriptor, "min(1, 2 * pitched onsets off the sixteenth grid / pitched notes)", "more onsets displaced from the sixteenth grid", 0.0, 0.4,
                     "song (pitched notes)", "min(1, pitched notes / 64)", "fewer than four pitched notes", "independent", "syncopated_expressive"),
        baselineSpec("expression.articulation_variety", K::Descriptor, "per pitched track sorted by start, gate ratio = min(2, duration / gap to next onset) for gap > 0; min(1, 2 * CV(ratios))",
                     "more varied note length relative to spacing", 0.1, 0.6, "track (pitched)", "min(1, ratios / 64)", "fewer than four pitched notes", "independent", "syncopated_expressive"),
        baselineSpec("expression.dynamic_arc_fit", K::Conformance, "(pearson(section planned energy, mean velocity of notes starting in the section) + 1) / 2",
                     "mean section velocity follows the planned energy arc more closely", 0.6, 1.0, "section", "min(1, sections / 6)", "fewer than three sections, or no notes",
                     "shared-input: longform.energy_arc_fit, expression.velocity_arc", "reference_trance"),
    };
}

// MG-275: per-metric source statement, assigned per family from that family's research (register ids from
// tools/repo_check/data/research/source-register.md; no new claims). Implementations are original project code.
std::string familySource(const std::string& family) {
    if (family.rfind("baseline.", 0) == 0)
        return "round-1 original formula audited by MG-257; field vocabulary MusPy S030 and jSymbolic 2.2 S031";
    static const std::map<std::string, std::string> table = {
        {"pitch", "MusPy S030 and jSymbolic 2.2 S031 feature vocabulary (MG-258); original implementation"},
        {"interval", "melodic expectation literature (register map for MG-259: S004, S005); MusPy S030 and jSymbolic S031 vocabulary; original implementation"},
        {"harmony.ext", "tonal-harmony cadence and chord-tone conventions (register map for MG-260: S008, S012, S015, S016); MusPy S030 and jSymbolic S031 vocabulary; original implementation"},
        {"voice", "Huron 2001 S002, Tymoczko 2006 S014, Pearce 2018 S006, Krumhansl and Toiviainen 2000 S018 (MG-261); original implementation"},
        {"tension", "Lerdahl and Krumhansl 2007 S007, Lerdahl 2001 S008, Farbood 2012 S009, Herremans and Chew 2016 S010, Chew 2014 S012 (MG-262); original proxy, no perception claim"},
        {"rhythm.ext", "Longuet-Higgins and Lee 1984 S019, Witek et al. 2014 S020, Gomez et al. 2005 S022, Fitch and Rosenfeld 2007 S023 (MG-263); original implementation"},
        {"groove", "Witek et al. 2014 S020, Janata et al. 2012 S025 (MG-264); original implementation, no groove or pleasure claim"},
        {"texture", "MusPy S030, jSymbolic 2.2 S031, Huron 1989 S061 (MG-265); original implementation"},
        {"form", "Herremans and Chew 2019 S011, Caplin 1998 S017, Foote 2000 S028, Muller 2021 S029 (MG-266); original symbolic adaptation"},
        {"development", "Herremans and Chew 2019 S011, Caplin 1998 S017 (MG-267); original implementation"},
        {"expressive", "Friberg et al. 2006 S026, Todd 1992 S027 (MG-268); original implementation"},
        {"song", "Hooked S1114, Van Balen et al. S1115, Margulis S1116, Temperley S1120, Temperley and de Clercq S1121, lab prototype 598407af0:docs/lab/songs/fit.py (MG-623); original implementation; descriptors and guards, not quality scores"},
        {"seam", "boundary conventions cited for paper reason C02-R3 (docs/lab/paper/assertionoutline.md: Dai, Zhang and Dannenberg 2020; Dai, Yu and Dannenberg 2022; van Kranenburg and Karsdorp 2020; not in the engineering register); cadence from the MG-753 realised-notes checker (frozen theory definitions section 11); original implementation (MG-756); descriptors, not quality scores"},
        {"literature", "published symbolic-music measures, one source per metric (MG-1248..MG-1252); original implementations"},
        {"relative_register", "original implementation; octave bands counted from the song's lowest pitched note (research ruling MG-1485, 2026-12-19)"},
        {"coordination", "original implementation; formulas from research ruling MG-2051 (2026-12-19)"},
        {"versioned", "original implementation; versioned fixes beside unchanged old ids (MG-2063, MG-2074, research ruling g019, 2026-12-19)"},
        {"audio", "Foote 2000 S028 and Muller 2021 S029 (register map for MG-269); Timbre Toolbox (Peeters et al. 2011) and onset-detection tutorial (Bello et al. 2005) cited in the MG-269 research, not in the shared register; original implementation"},
    };
    auto it = table.find(family);
    return it == table.end() ? std::string() : it->second;
}

// MG-646 (R6-006): validity cards. Status sources are only docs/lab/paper/experiments.md X6 and
// docs/lab/paper/deviations.md (items 5 and 10); everything else is `unchecked` (no invented status, no new search).
struct CardOverride {
    const char* id;
    EvidenceStatus status;
    const char* reference;
    const char* failureModes;
};
constexpr const char* kX6Scope = "construct check only: 24 prose-arm pieces at seed 1, 19 of them progressive_trance";
const std::vector<CardOverride>& cardOverrides() {
    static const std::vector<CardOverride> t = {
        {"melody.phrase_development", EvidenceStatus::Checked,
         "docs/lab/paper/experiments.md X6 (known-groups pass: invariant to tempo, velocity and transposition; pitch shuffle lowered it in 19/24, 5 unchanged)",
         "narrowly failed the earlier MG-287 known-groups test (69% lower), as X6 reports; cause of the disagreement unknown"},
        {"melody.leap_recovery", EvidenceStatus::Checked,
         "docs/lab/paper/experiments.md X6 (known-groups pass: invariant to tempo, velocity and transposition; pitch shuffle lowered it in 22/24)",
         "failed the earlier MG-287 known-groups test (19% lower), as X6 reports; cause of the disagreement unknown"},
        {"harmony.chord_tone_ratio", EvidenceStatus::Checked,
         "docs/lab/paper/experiments.md X6 (known-groups pass: invariant to tempo, velocity and transposition; pitch shuffle lowered it in 24/24)",
         ""},
        {"melody.stepwise_ratio", EvidenceStatus::Checked,
         "docs/lab/paper/experiments.md X6 (known-groups pass: invariant to tempo, velocity and transposition; pitch shuffle lowered it in 24/24)",
         ""},
        {"melody.motif_recurrence", EvidenceStatus::Checked,
         "docs/lab/paper/experiments.md X6 (known-groups pass: invariant to tempo, velocity and transposition; pitch shuffle lowered it in 24/24)",
         ""},
        {"melody.interval_entropy", EvidenceStatus::Unchecked, "",
         "X6 misassigned it to the should-drop list (it rises under a pitch shuffle, as an entropy should; docs/lab/paper/experiments.md X6); no known-groups pass recorded"},
        {"rhythm.accent_alignment", EvidenceStatus::Unchecked, "",
         "X6 misassigned it to the should-drop list (a rhythm metric; docs/lab/paper/deviations.md item 10); not invariant to velocity scaling x0.82 in X6 (13 of 24 pieces moved more than 0.05): velocity scaling moves the value toward 0.5 and changes it by more than 0.05 whenever the on-beat minus off-beat mean velocity gap exceeds 17.8 (MG-1058 relation: does not move away from 0.5); the clamp hides changes once the gap reaches 32; drum tracks are included in both means; in 6/8 the eighth grid has no off-beat notes and gives 0.5 with confidence 0.2"},
        {"interval.gap_fill", EvidenceStatus::Unchecked, "",
         "not measurable through the CLI in X6 (39 of 110 metrics reported; docs/lab/paper/deviations.md item 5); no check recorded"},
    };
    return t;
}
void fillMetricCard(MetricSpec& s) {
    MetricCard c;
    c.construct = "estimates: " + s.direction;
    c.status = EvidenceStatus::Unchecked;
    c.reference = "no validity check recorded; registry source: " + s.source;
    c.failureModes = "none recorded (no validity check)";
    c.interpretation = kMetricInterpretation;
    for (const auto& o : cardOverrides()) {
        if (s.id != o.id) continue;
        c.status = o.status;
        if (*o.reference) c.reference = o.reference;
        c.failureModes = *o.failureModes ? std::string(o.failureModes) + "; " + kX6Scope : std::string(kX6Scope);
        if (o.status == EvidenceStatus::Unchecked) c.failureModes = o.failureModes;
    }
    s.card = std::move(c);
}

std::vector<MetricSpec> buildRegistry() {
    std::vector<MetricSpec> r = baselineSpecs();
    for (auto& s : detail::pitchSpecs()) r.push_back(std::move(s));      // MG-258
    for (auto& s : detail::intervalSpecs()) r.push_back(std::move(s));   // MG-259
    for (auto& s : detail::harmonicSpecs()) r.push_back(std::move(s));   // MG-260
    for (auto& s : detail::voiceSpecs()) r.push_back(std::move(s));      // MG-261
    for (auto& s : detail::tensionSpecs()) r.push_back(std::move(s));    // MG-262
    for (auto& s : detail::rhythmSpecs()) r.push_back(std::move(s));     // MG-263
    for (auto& s : detail::grooveSpecs()) r.push_back(std::move(s));     // MG-264
    for (auto& s : detail::textureSpecs()) r.push_back(std::move(s));    // MG-265
    for (auto& s : detail::formSpecs()) r.push_back(std::move(s));       // MG-266
    for (auto& s : detail::developmentSpecs()) r.push_back(std::move(s));  // MG-267
    for (auto& s : detail::expressiveSpecs()) r.push_back(std::move(s));   // MG-268
    for (auto& s : detail::audioSpecs()) r.push_back(std::move(s));        // MG-269
    for (auto& s : detail::songSpecs()) r.push_back(std::move(s));         // MG-623
    for (auto& s : detail::seamSpecs()) r.push_back(std::move(s));         // MG-756
    for (auto& s : detail::literatureSpecs()) r.push_back(std::move(s));   // MG-1248..MG-1252
    for (auto& s : detail::relativeRegisterSpecs()) r.push_back(std::move(s));  // MG-1485
    for (auto& s : detail::coordinationSpecs()) r.push_back(std::move(s));      // MG-2051
    for (auto& s : detail::versionedSpecs()) r.push_back(std::move(s));         // MG-2063, MG-2074
    for (auto& s : r) if (s.source.empty()) s.source = familySource(s.family);  // MG-275
    for (auto& s : r) fillMetricCard(s);  // MG-646
    for (auto& s : r) detail::applyResearchCard(s);  // MG-1485, MG-2051, MG-2063, MG-2074 (research families only)
    for (auto& s : r) s.card.relations = detail::metricRelationsFor(s.id);  // MG-712
    return r;
}

std::string fmt17(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", v);
    return buf;
}
std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == '\r') continue;
        if (c == '\n') { out.push_back(cur); cur.clear(); } else cur += c;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}
std::string mdCell(std::string s) {
    for (auto& c : s) if (c == '|' || c == '\n') c = '/';
    return s;
}
}  // namespace

const std::vector<MetricSpec>& metricRegistry() {
    static const std::vector<MetricSpec> r = buildRegistry();
    return r;
}

std::size_t metricCount() {
    std::set<std::string> ids;
    for (const auto& s : metricRegistry()) ids.insert(s.id);
    return ids.size();
}

const MetricSpec* findMetricSpec(const std::string& id) {
    for (const auto& s : metricRegistry()) if (s.id == id) return &s;
    return nullptr;
}

namespace detail {
// MG-272: the values of one round-2 family, computed exactly as computeExtendedMetrics computes it (same
// settings read from the composition). The audio family is not dispatched (it renders the whole piece).
std::vector<MetricValue> computeFamilyMetrics(const Composition& c, const std::string& family) {
    // MG-1146: the seam-frozen families are guarded at their callers (see computeExtendedMetrics).
    if ((family == "pitch" || family == "interval" || family == "seam") && core::guardMetricFamily(family)) return {};
    if (family == "pitch") return computePitchMetrics(c);
    if (family == "interval") return computeIntervalMetrics(c);
    if (family == "harmony.ext") return computeHarmonicMetrics(c, harmonicSettingsFrom(c));
    if (family == "voice") return computeVoiceMetrics(c);
    if (family == "tension") return computeTensionMetrics(c);
    if (family == "rhythm.ext") return computeRhythmMetrics(c, rhythmSettingsFrom(c));
    if (family == "groove") return computeGrooveMetrics(c, rhythmSettingsFrom(c));
    if (family == "texture") return computeTextureMetrics(c);
    if (family == "form") return computeFormMetrics(c);
    if (family == "development") return computeDevelopmentMetrics(c);
    if (family == "expressive") return computeExpressiveMetrics(c);
    if (family == "song") return computeSongMetrics(c);  // MG-623
    if (family == "seam") return computeSeamMetrics(c);  // MG-756
    if (family == "literature") return computeLiteratureMetrics(c);  // MG-1248..MG-1252
    if (family == "relative_register") return computeRelativeRegisterMetrics(c);  // MG-1485
    if (family == "coordination") return computeCoordinationMetrics(c);  // MG-2051
    if (family == "versioned") return computeVersionedMetrics(c);  // MG-2063, MG-2074
    return {};
}
}  // namespace detail

// MG-1146: the pitch, interval and seam families are guarded here, at their callers, because their sources are under
// the seam-contract freeze (tests/r6/seams/seam_contract_frozen.cmake); every other family guards its own entry.
namespace {
bool deniedInGenCall(const char* family) { return core::guardMetricFamily(family); }
}  // namespace

std::vector<MetricValue> computeExtendedMetrics(const Composition& c) {
    std::vector<MetricValue> out = deniedInGenCall("pitch") ? std::vector<MetricValue>{} : detail::computePitchMetrics(c);  // MG-258
    if (!deniedInGenCall("interval"))
        for (auto& v : detail::computeIntervalMetrics(c)) out.push_back(std::move(v));  // MG-259
    for (auto& v : detail::computeHarmonicMetrics(c, harmonicSettingsFrom(c))) out.push_back(std::move(v));  // MG-260
    for (auto& v : detail::computeVoiceMetrics(c)) out.push_back(std::move(v));  // MG-261
    for (auto& v : detail::computeTensionMetrics(c)) out.push_back(std::move(v));  // MG-262
    for (auto& v : detail::computeRhythmMetrics(c, rhythmSettingsFrom(c))) out.push_back(std::move(v));  // MG-263
    for (auto& v : detail::computeGrooveMetrics(c, rhythmSettingsFrom(c))) out.push_back(std::move(v));  // MG-264
    for (auto& v : detail::computeTextureMetrics(c)) out.push_back(std::move(v));  // MG-265
    for (auto& v : detail::computeFormMetrics(c)) out.push_back(std::move(v));  // MG-266
    for (auto& v : detail::computeDevelopmentMetrics(c)) out.push_back(std::move(v));  // MG-267
    for (auto& v : detail::computeExpressiveMetrics(c)) out.push_back(std::move(v));  // MG-268
    for (auto& v : detail::computeAudioMetrics(c)) out.push_back(std::move(v));  // MG-269
    for (auto& v : detail::computeSongMetrics(c)) out.push_back(std::move(v));   // MG-623
    if (!deniedInGenCall("seam"))
        for (auto& v : detail::computeSeamMetrics(c)) out.push_back(std::move(v));   // MG-756
    for (auto& v : detail::computeLiteratureMetrics(c)) out.push_back(std::move(v));  // MG-1248..MG-1252
    for (auto& v : detail::computeRelativeRegisterMetrics(c)) out.push_back(std::move(v));  // MG-1485
    for (auto& v : detail::computeCoordinationMetrics(c)) out.push_back(std::move(v));  // MG-2051
    for (auto& v : detail::computeVersionedMetrics(c)) out.push_back(std::move(v));  // MG-2063, MG-2074
    return out;
}

std::vector<MetricValue> computeAllMetrics(const Composition& c) {
    std::vector<MetricValue> out;
    const auto& reg = metricRegistry();
    for (const auto& m : computeMetrics(c)) out.push_back({m.id, m.value, findMetricSpec(m.id) ? findMetricSpec(m.id)->units : kRatio, m.value, m.confidence, m.unknown, m.explanation});
    auto ext = computeExtendedMetrics(c);
    out.insert(out.end(), ext.begin(), ext.end());
    // registry order (extended families are computed in registry order already; guard anyway)
    std::vector<MetricValue> ordered;
    ordered.reserve(reg.size());
    for (const auto& s : reg)
        for (const auto& v : out) if (v.id == s.id) { ordered.push_back(v); break; }
    return ordered;
}

std::string baselineSnapshot(const std::vector<NamedComposition>& fixtures) {
    std::string s = "# mg.metrics baseline snapshot schema=" + std::string(kMetricSchemaVersion) + " baseline_metrics=" + std::to_string(kBaselineMetricCount) +
                    " fixtures=" + std::to_string(fixtures.size()) + "\n";
    for (const auto& [name, c] : fixtures)
        for (const auto& m : computeMetrics(c))
            s += "fixture=" + name + " id=" + m.id + " unknown=" + (m.unknown ? "1" : "0") + " value=" + fmt17(m.value) + " confidence=" + fmt17(m.confidence) + "\n";
    return s;
}

std::vector<std::string> diffSnapshots(const std::string& expected, const std::string& actual) {
    auto e = splitLines(expected), a = splitLines(actual);
    std::vector<std::string> d;
    std::size_t n = std::max(e.size(), a.size());
    for (std::size_t i = 0; i < n; ++i) {
        const std::string* x = i < e.size() ? &e[i] : nullptr;
        const std::string* y = i < a.size() ? &a[i] : nullptr;
        if (x && y && *x == *y) continue;
        d.push_back("line " + std::to_string(i + 1) + ": expected [" + (x ? *x : "<missing>") + "] actual [" + (y ? *y : "<missing>") + "]");
    }
    return d;
}

std::string registryJson() {
    Json root = Json::object();
    root[std::string("schema")] = kMetricSchemaVersion;
    root[std::string("count")] = static_cast<std::int64_t>(metricCount());
    root[std::string("baseline_count")] = static_cast<std::int64_t>(kBaselineMetricCount);
    root[std::string("distinct_after_dedup")] = static_cast<std::int64_t>(metricCatalogSummary().distinctAfterDedup);  // MG-275 (additive)
    root[std::string("note")] = "Metric values are explained estimates of measurable properties, not measures of musical taste or quality.";
    JsonArray arr;
    for (const auto& s : metricRegistry()) {
        Json e = Json::object();
        e[std::string("id")] = s.id;
        e[std::string("category")] = categoryName(s.category);
        e[std::string("family")] = s.family;
        e[std::string("version")] = s.version;
        e[std::string("baseline")] = s.baseline;
        e[std::string("kind")] = kindName(s.kind);
        e[std::string("formula")] = s.formula;
        e[std::string("units")] = s.units;
        e[std::string("direction")] = s.direction;
        Json tr = Json::array();
        tr.mutArray().push_back(s.targetLow);
        tr.mutArray().push_back(s.targetHigh);
        e[std::string("target_range")] = tr;
        e[std::string("scope")] = s.scope;
        e[std::string("confidence")] = s.confidence;
        e[std::string("unknown_when")] = s.unknownWhen;
        e[std::string("overlap")] = s.overlap;
        e[std::string("fixture")] = s.fixture;
        e[std::string("source")] = s.source;  // MG-275 (additive)
        Json card = Json::object();  // MG-646 (additive)
        card[std::string("construct")] = s.card.construct;
        card[std::string("evidence_status")] = evidenceStatusName(s.card.status);
        card[std::string("reference")] = s.card.reference;
        card[std::string("known_failure_modes")] = s.card.failureModes;
        card[std::string("interpretation")] = s.card.interpretation;
        e[std::string("card")] = card;
        arr.push_back(e);
    }
    root[std::string("metrics")] = Json(std::move(arr));
    return root.dump(2) + "\n";
}

std::string registryMarkdown() {
    std::ostringstream o;
    o << "# Metric catalog (" << kMetricSchemaVersion << ")\n\n"
      << "Generated by `metric_tool write-docs docs/metrics tests/resources/generated/reference/metrics` from `src/analysis/metric_registry.cpp`; `core.metric_baseline` fails when this file is stale.\n\n"
      << "Metric values are explained estimates of measurable properties, not measures of musical taste or quality. "
      << "`descriptor` = neutral measurement (higher means more of the property); `conformance` = high values encode a conventional stylistic preference; "
      << "`guard` = a check against the plan or a harmonic convention that flags a likely problem (a low value warns; not a quality score). "
      << "Target ranges are advisory, genre-neutral documentation defaults; genre-conditioned targets live in the weight profiles.\n\n"
      << "Registered metrics: **" << metricCount() << "** (baseline: " << kBaselineMetricCount << ", frozen values in `tests/fixtures/metrics/baseline_v1.txt`).\n\n"
      << "| # | id | family | v | kind | formula | units | higher means | target | scope | confidence | unknown when | overlap | source |\n"
      << "|---|---|---|---|---|---|---|---|---|---|---|---|---|---|\n";
    int i = 0;
    for (const auto& s : metricRegistry()) {
        char tr[64];
        std::snprintf(tr, sizeof tr, "%.2f-%.2f", s.targetLow, s.targetHigh);
        o << "| " << ++i << " | `" << s.id << "` | " << s.family << " | " << s.version << " | " << kindName(s.kind) << " | " << mdCell(s.formula) << " | " << mdCell(s.units)
          << " | " << mdCell(s.direction) << " | " << tr << " | " << mdCell(s.scope) << " | " << mdCell(s.confidence) << " | " << mdCell(s.unknownWhen) << " | "
          << mdCell(s.overlap) << " | " << mdCell(s.source) << " |\n";
    }
    // MG-275 catalog target
    const auto cs = metricCatalogSummary();
    o << "\n## Catalog target (MG-275)\n\n"
      << "Target: at least " << kMetricCatalogTarget << " distinct metrics after deduplication. Registered: " << cs.registered
      << ", unique IDs: " << cs.uniqueIds << ", distinct after deduplication: " << cs.distinctAfterDedup
      << " (metrics declared `high-overlap` are merged transitively into one group; `shared-input` does not merge). "
      << "Field gaps: " << cs.incomplete.size() << ". Enforced by CTest `core.metric_catalog_target` (`metric_tool catalog-check`).\n\n"
      << "Metric values are estimates of measurable properties, not claims of quality; counting them is not a quality claim either.\n\n"
      << "Merged groups:\n\n";
    for (const auto& g : cs.mergedClusters) {
        o << "-";
        for (std::size_t k = 0; k < g.size(); ++k) o << (k ? ", " : " ") << "`" << g[k] << "`";
        o << "\n";
    }
    o << "\n| family | metrics |\n|---|---|\n";
    for (const auto& [fam, n] : cs.perFamily) o << "| " << fam << " | " << n << " |\n";
    o << "\n| kind | metrics |\n|---|---|\n";
    for (const auto& [k, n] : cs.perKind) o << "| " << k << " | " << n << " |\n";
    return o.str();
}

}  // namespace mg::analysis
