#pragma once
// Versioned metric registry (MG-257+). Describes every registered metric (formula, units, direction,
// advisory target range, scope, confidence rule, unknown conditions, kind, overlap) and computes the
// full metric vector. The 39 round-1 metrics (metricCatalog/computeMetrics) are frozen baseline entries:
// their IDs, order and values never change; later families only append. Metric values are explained
// estimates of measurable properties, never measures of musical taste or quality. Qt-free.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/export/audio.h"

namespace mg::analysis {

// MG-3527: v2 turned the missing-input fallbacks of four baseline metrics into unknown (values kept as stored legacy
// values). tests/fixtures/metrics/baseline_v1.txt stays frozen as the v1 record; baseline_v2.txt is the current oracle.
inline constexpr const char* kMetricSchemaVersion = "mg.metrics.v2";
inline constexpr std::size_t kBaselineMetricCount = 39;

// Descriptor: neutral measurement ("more of X", not better). Conformance: high values encode a
// conventional stylistic preference (fit, smoothness, balance). Guard (MG-623): a check against the plan or a
// harmonic convention that flags a likely problem; a low value warns, a high value is not a quality score.
// All three are estimates, none is taste.
enum class MetricKind { Descriptor, Conformance, Guard };
std::string kindName(MetricKind k);

// MG-646 (R6-006): per-metric validity record. Evidence status is `checked` only for a check stated in docs/lab/paper
// (the reference must cite it), `literature-only` for a cited literature backing (unused so far), otherwise
// `unchecked`. Every card reads "diagnostic, not quality". This is the only metric validity metadata layer: later
// features (R6-138 relation declarations, R6-147 documentation cards) add fields here instead of a separate table.
enum class EvidenceStatus { Checked, LiteratureOnly, Unchecked };
std::string evidenceStatusName(EvidenceStatus s);  // "checked" | "literature-only" | "unchecked"
inline constexpr const char* kMetricInterpretation = "diagnostic, not quality";
inline constexpr const char* kMetricCheckCitation = "docs/lab/paper/";  // a cited check names a docs/lab/paper document

// MG-712 (R6-138): the metric's declared behaviour under one metamorphic relation, stated before any test runs.
// Contract: specs/712-mg-712-relation-declarations-for-every-registered-metri/contracts/metric-relations.md.
// Declarations are on the raw value in the metric's units. kind: "invariant" (unchanged within `tolerance`, absolute),
// "equivariant" (moves by `map`), "known-change" (changes; `map` holds the direction) or "undeclared" (no claim; the
// reason states the doubt).
struct MetricRelation {
    std::string relation;  // one of metricRelationKeys()
    std::string kind;
    std::string map;
    double tolerance = 0.0;
    std::string reason;
};
inline constexpr const char* kMetricRelationsSchema = "midigenesis.r6.metric_relations.v1";
inline constexpr double kDefaultInvariantTolerance = 1e-9;

struct MetricCard {
    std::string construct;     // the property the metric estimates (from the registry's own direction statement)
    EvidenceStatus status = EvidenceStatus::Unchecked;
    std::string reference;     // where the status is backed; checked/literature-only must cite docs/lab/paper/
    std::string failureModes;  // known failure modes ("none recorded (no validity check)" when nothing is stated)
    std::string interpretation;  // always kMetricInterpretation
    std::vector<MetricRelation> relations;  // MG-712: one per metricRelationKeys() entry, key order
};

// MG-712: the nine declared relation keys in order: the MG-707 catalogue with time_shift split by variant
// (transpose, tempo_scale, time_shift:bars, time_shift:ticks, track_reorder, channel_remap, enharmonic_respell,
// section_reorder) plus velocity_scale (the MG-287 velocity perturbation).
const std::vector<std::string>& metricRelationKeys();
struct MetricRelationRow {
    std::string id;
    MetricRelation decl;
};
// Every declaration of the compiled data table, registry order then key order.
std::vector<MetricRelationRow> metricRelationRows();
// One message per defect ("<id>/<relation>: unknown metric id", "... unknown relation", "... unknown kind <k>",
// "... equivariant without map", "... known-change without direction", "... missing reason", "... negative tolerance", "... duplicate
// declaration", "<id>/<relation>: missing declaration"); empty = complete and valid against the registry.
std::vector<std::string> validateMetricRelationRows(const std::vector<MetricRelationRow>& rows);
std::string metricRelationsCanonical(const std::vector<MetricRelationRow>& rows);  // id|relation|kind|map|tol|reason LF
std::string metricRelationsSha256();    // sha256 hex of the canonical text of metricRelationRows()
std::string metricRelationsMarkdown();  // tests/resources/generated/engineering/rounds/round6/metric-relations.md
Json metricRelationsJson(const MetricCard& card);  // [{relation, kind, map, tolerance, reason}]

struct MetricSpec {
    std::string id;
    MetricCategory category = MetricCategory::Melody;
    std::string family;        // e.g. "baseline.harmony", "pitch", "interval", "harmony.ext"
    int version = 1;
    bool baseline = false;     // true only for the 39 round-1 metrics
    MetricKind kind = MetricKind::Descriptor;
    std::string formula;       // exact computation
    std::string units;         // units of the raw value
    std::string direction;     // what a higher value means (never "better")
    double targetLow = 0.0;    // advisory, genre-neutral range of the normalized value
    double targetHigh = 1.0;
    std::string scope;         // note / melody-line / track / section / song
    std::string confidence;    // how confidence is derived
    std::string unknownWhen;   // conditions that yield unknown
    std::string overlap;       // "independent" | "shared-input: ids" | "high-overlap: ids"
    std::string fixture;       // reference fixtures exercising the metric
    std::string source;        // MG-275: research register ids and/or "original" statement (assigned per family)
    MetricCard card;           // MG-646: validity record (filled for every registered metric)
};

// MG-730 (R6-199): the one card text of a metric, shown verbatim by the studio (`studio metrics card`), the MCP
// `metrics.catalog` items and the Compare metrics tooltip:
// "Validity: <status>. <interpretation>. Construct: <construct>. Evidence: <reference>. Known failure modes: <modes>."
// Fields are inserted verbatim (no trimming or clipping).
std::string metricCardText(const MetricCard& card);
// {construct, evidence_status, reference, known_failure_modes, interpretation, text}: registryJson()'s card plus text.
Json metricCardJson(const MetricCard& card);

// MG-646: one message per card defect ("<id>: card missing construct", "<id>: card bad interpretation",
// "<id>: card checked without a cited docs/lab/paper check", ...); empty when the card is complete.
std::vector<std::string> metricCardProblems(const MetricSpec& s);

const std::vector<MetricSpec>& metricRegistry();  // baseline (catalog order) first, then later families
std::size_t metricCount();                         // number of unique registered IDs
const MetricSpec* findMetricSpec(const std::string& id);

struct MetricValue {
    std::string id;
    double raw = 0.0;          // raw value in spec units (baseline: equals the normalized value)
    std::string units;
    double value = 0.0;        // normalized 0..1
    double confidence = 0.0;   // 0..1
    bool unknown = false;      // insufficient input: never scored as zero
    std::string explanation;
};

// All registered metrics in registry order; baseline values are exactly computeMetrics(c).
std::vector<MetricValue> computeAllMetrics(const Composition& c);

// Non-baseline families registered by later features (pitch, interval, harmony.ext ...), registry order.
std::vector<MetricValue> computeExtendedMetrics(const Composition& c);

// MG-258: Jensen-Shannon divergence (log2, 0..1) between the duration-weighted octave-band (pitch div 12)
// histograms of all pitched notes of two compositions; nullopt when either has no pitched note.
std::optional<double> registerHistogramDistance(const Composition& a, const Composition& b);

// MG-260: intentional-dissonance settings for the harmony.ext descriptors. Tensions are intervals above the
// chord root (0..11, sorted, unique) treated as chord tones, e.g. {2, 9} for planned ninths and thirteenths.
// harmonicSettingsFrom reads Composition metadata "analysis.tensions" ("2,9"); malformed entries are ignored.
// The frozen baseline metrics never use these settings.
struct HarmonicSettings {
    std::vector<int> tensions;
};
HarmonicSettings harmonicSettingsFrom(const Composition& c);
std::vector<MetricValue> computeHarmonicDescriptors(const Composition& c, const HarmonicSettings& s);

// MG-261: minimal voice-leading assignment cost between two pitch-class sets (values taken mod 12, duplicates
// removed): every pitch class of the smaller set moves to a distinct pitch class of the larger set, every
// remaining pitch class of the larger set adds its distance to the nearest pitch class of the smaller set;
// distance = shortest way round the pitch-class circle (0..6). Returns the minimal total in semitones;
// nullopt when either set is empty. Octave, permutation and transposition invariant.
std::optional<double> voiceLeadingAssignmentCost(const std::vector<int>& a, const std::vector<int>& b);

// MG-261 (extended by MG-264): style-aware interpretation. A documented, uncalibrated table of advisory
// ranges on the normalized value per style and metric. Styles change only the interpretation, never values.
struct StyleTarget {
    std::string style;
    std::string metricId;
    double low = 0.0;
    double high = 1.0;
    std::string rationale;
};
const std::vector<StyleTarget>& styleTargets();
std::vector<std::string> styleNames();  // sorted, unique
std::optional<StyleTarget> findStyleTarget(const std::string& style, const std::string& metricId);
enum class TargetFit { Unknown, Below, Within, Above };
std::string targetFitName(TargetFit f);
// Unknown for unknown values or unregistered metric ids; otherwise compares the normalized value with the
// style's range, falling back to the registry's genre-neutral advisory range when the style has no entry.
TargetFit interpretMetric(const MetricValue& v, const std::string& style);
std::string styleFrom(const Composition& c);  // Composition metadata "analysis.style", "" when absent

// MG-661 (R6-049): human-referenced style bands. A band exists only when it cites a source of the frozen
// reference list (docs/lab/engineering/rounds/round6/style-bands-sources.json, schema mg.style_bands_sources.v1)
// and the source's own measure maps to the registry metric through a mapping row whose definition matches
// (same numerator, denominator and note population). Bands are soft references, never quality targets.
inline constexpr const char* kStyleBandSchema = "mg.style_bands_sources.v1";
inline constexpr const char* kStyleBandSoftLabel = "soft reference, not quality";
inline constexpr const char* kStyleBandLoopLabel = "loop-vs-form discrimination: unvalidated";
struct StyleBandMapping {
    std::string sourceKey, measure, metricId;  // metricId "" = no registry metric
    bool definitionMatch = false;
    std::string reason;
};
struct StyleBand {
    std::string style, metricId;
    double low = 0.0, high = 1.0;  // the metric's normalized 0..1 scale (quoted percentages / 100)
    std::string sourceKey, measure, quotedLow, quotedHigh, locator, quote;
    double scale = 1.0;
};
struct StyleBandRefusal {
    StyleBand band;
    std::string code;  // style_band.missing_citation | .source_not_listed | .unmapped_measure | .measure_mismatch | .bad_range | .duplicate
    std::string message;
};
struct StyleBandSet {
    std::vector<std::string> sourceKeys;  // the frozen reference list, file order
    std::vector<StyleBandMapping> mapping;
    std::vector<StyleBand> bands;          // accepted only
    std::vector<StyleBandRefusal> refusals;
};
// Parses and validates a band file. Error code style_band.bad_file (no partial set) for invalid JSON, a wrong
// schema or missing arrays; each band is then checked in the fixed order missing_citation, source_not_listed,
// unmapped_measure, measure_mismatch, bad_range, duplicate and refused on the first failure.
Result<StyleBandSet> parseStyleBandSources(std::string_view json);
// Compiled copy of the frozen file (core.r6_style_bands asserts equality with the file).
const StyleBandSet& builtinStyleBands();
std::optional<StyleBand> findStyleBand(const StyleBandSet& set, const std::string& style, const std::string& metricId);

struct StyleBandDiagnosisEntry {
    std::string metricId;
    bool known = false;
    double value = 0.0;
    double low = 0.0, high = 1.0;
    TargetFit status = TargetFit::Unknown;
    double deviation = 0.0;  // relative distance outside the band (0 inside or unknown)
    double penalty = 0.0;    // min(1, deviation / 0.25)
    std::string sourceKey, measure, locator;
};
struct StyleBandDiagnosis {
    std::string style;
    std::vector<StyleBandDiagnosisEntry> entries;  // accepted bands of the style, by metric id
    std::vector<std::string> labels;               // kStyleBandSoftLabel, kStyleBandLoopLabel
    std::string note;                              // set when the style has no band
};
StyleBandDiagnosis diagnoseStyleBands(const std::vector<MetricValue>& values, const std::string& style, const StyleBandSet& set);
Json styleBandDiagnosisToJson(const StyleBandDiagnosis& d);

// MG-262: per-bar tonal tension proxy. Windows are bars of the meter map with sounding pitched material;
// each pitch class is weighted by the time pitched notes overlap the bar and placed on the unit circle of
// fifths (angle 2*pi*((7*pc) mod 12)/12). A proxy for tonal tension, not perceived tension or emotion.
struct TensionWindow {
    int bar = 0;
    Tick start = 0;
    Tick end = 0;
    double soundingTicks = 0.0;  // overlap time of pitched notes with the bar
    double cx = 0.0;             // duration-weighted circle-of-fifths centroid
    double cy = 0.0;
    double dispersion = 0.0;     // 1 - |centroid|, 0..1
    double keyDistance = 0.0;    // |centroid - tonic-triad centroid of the key in effect at the bar|, 0..2
    double tension = 0.0;        // (keyDistance / 2 + dispersion) / 2, 0..1
};
std::vector<TensionWindow> tonalTensionCurve(const Composition& c);  // non-empty bars, bar order

// MG-263: rhythm settings. swing = position of the off-beat eighth as a fraction of the quarter note
// (0.5 = straight, 2/3 = triplet swing); valid when 0 < swing < 1. Before quantization to the sixteenth grid,
// positions inside each quarter note (counted from the bar start) are mapped piecewise-linearly so that the
// swing point becomes the straight off-beat. rhythmSettingsFrom reads Composition metadata "analysis.swing";
// invalid values are ignored. The frozen baseline never uses these settings.
struct RhythmSettings {
    double swing = 0.5;
};
RhythmSettings rhythmSettingsFrom(const Composition& c);
std::vector<MetricValue> computeRhythmDescriptors(const Composition& c, const RhythmSettings& s);
// Metrical level of sixteenth slot `slot` in a bar of numerator/denominator: 0 = bar start, larger = weaker;
// -1 when the slot lies outside the bar or the meter is unsupported (denominator not 1..16 power of two).
int metricLevel(int numerator, int denominator, int slot);
// Inter-onset intervals (sixteenths) between consecutive distinct grid onsets of all notes -> count.
std::map<int, int> interOnsetHistogram(const Composition& c, const RhythmSettings& s);

// MG-264: cross-track groove descriptors (five, registry order). Parts = tracks with notes; near-coincidence
// tolerance = ppq / 8 ticks; grid-based descriptors use the MG-263 sixteenth grid and the given swing.
std::vector<MetricValue> computeGrooveDescriptors(const Composition& c, const RhythmSettings& s);

// MG-265: texture descriptors (seven, registry order). Pitched statistics use distinct sounding pitches weighted
// by time while at least one pitched note sounds; beats follow the meter map up to the end of the last note.
std::vector<MetricValue> computeTextureDescriptors(const Composition& c);
// Note onsets (all tracks, duration > 0) per quarter note of bar length for bars 0..bar of the last onset;
// empty when there is no note.
std::vector<double> textureDensityCurve(const Composition& c);

// MG-266: form and recurrence on a transposition-normalized bar self-similarity matrix. Bar material = set of
// (sixteenth slot, pitch above the bar's lowest onset pitch) of pitched onsets; bars compared by Jaccard
// similarity (0 when either bar is empty). Pairwise work covers at most the first kFormMaxBars bars.
inline constexpr int kFormMaxBars = 256;
std::vector<std::vector<double>> formSelfSimilarityMatrix(const Composition& c);  // B x B; empty without pitched onsets
// Checkerboard novelty (2 bars per side) at boundary bar i, 2 <= i <= B-2: (bar i, N(i)), N in -1..1.
std::vector<std::pair<int, double>> formNoveltyCurve(const Composition& c);
// Melody-line phrases split by rests of at least one beat; lengths in quarter notes (unrounded), in order.
std::vector<double> phraseLengths(const Composition& c);
std::vector<MetricValue> computeFormDescriptors(const Composition& c);  // six, registry order

// MG-267: development of the opening motif on the melody line. Cells of four intervals (cell 0 = motif); each
// later cell is classified (first match): repeat, augmentation, diminution, inversion, retrograde,
// retrograde_inversion, variation, other.
std::vector<std::string> developmentCellClasses(const Composition& c);
std::vector<Tick> motifReturnTicks(const Composition& c);  // onsets of every exact (transposed) motif occurrence, opening included
std::vector<MetricValue> computeDevelopmentDescriptors(const Composition& c);  // five, registry order

// MG-268: expressive descriptors (six, registry order). When every velocity a velocity-based descriptor
// considers is identical (no dynamics recorded), that descriptor is unknown rather than 0.
std::vector<MetricValue> computeExpressiveDescriptors(const Composition& c);

// MG-269: audio preview descriptors (seven, registry order) of 16-bit PCM. Measurements of a render with the
// project's own instrument set (timbre, mix and limiter included), never statements about the composition,
// perceived loudness, brightness or quality. Samples are read as value / 32768; mono = mean of the channels.
struct PcmClip {
    int sampleRate = 22050;
    int channels = 2;
    std::vector<std::int16_t> samples;  // interleaved
    std::size_t frames() const { return channels > 0 ? samples.size() / static_cast<std::size_t>(channels) : 0; }
};
inline constexpr int kAudioPreviewRate = 22050;
inline constexpr double kAudioPreviewMaxSeconds = 600.0;
audio::RenderOptions audioPreviewOptions();          // 22050 Hz, 1 s tail, default gain + limiter, mute/solo, <= 600 s
PcmClip pcmFromBuffer(const audio::Buffer& b);       // clamp to -1..1, round(x * 32767): identical to audio::encodeWav16
Result<PcmClip> previewPcm(const Composition& c);    // render(c, audioPreviewOptions()) quantized; render errors propagate
Result<PcmClip> decodePcm16Wav(const std::vector<std::uint8_t>& bytes);  // RIFF/WAVE 16-bit PCM only
std::vector<MetricValue> computeAudioDescriptors(const PcmClip& clip);
std::vector<MetricValue> computeAudioPreviewDescriptors(const Composition& c);

using NamedComposition = std::pair<std::string, Composition>;
// Canonical baseline snapshot (39 metrics per fixture, %.17g, LF line endings).
std::string baselineSnapshot(const std::vector<NamedComposition>& fixtures);
// Line differences (CRLF tolerant); empty means identical. Each entry names fixture and metric.
std::vector<std::string> diffSnapshots(const std::string& expected, const std::string& actual);

// MG-623 song family (research EP-4): chorus hook recurrence and distinctiveness, melody-chord fit with the rules of the
// research lab prototype docs/lab/songs/fit.py (style-aware through HarmonicSettings tensions, section-aware minimum),
// section contrast over declared sections or 8-bar blocks with bar-based confidence, and the energy curve against the
// plan's section ENERGY values. Descriptors and guards, never quality scores.
// Per-track melody-chord fit of every non-empty track that is not Drums/Percussion and not on the percussion channel,
// in score order. Chord at an onset: the last chord (by start, stable) with start <= t < start + duration; chord tones:
// the chord's pitch classes plus (root + tension) mod 12 for each tension of `s`. Strong beat: tickInBar == 0, or
// tickInBar == 2 * ppq when the note's bar has numerator 4. In-scale: key scale of the composition (fallback major).
struct TrackChordFit {
    std::string track;
    std::string role;
    std::size_t notes = 0;
    double chordToneTime = 0.0;                  // duration on chord tones / total duration (0 when total is 0)
    std::optional<double> strongBeatChordTones;  // chord-tone strong-beat notes / strong-beat notes; none without one
    double inScaleTime = 0.0;                    // duration in scale / total duration (0 when total is 0)
    int low = 0;
    int high = 0;
};
std::vector<TrackChordFit> melodyChordFitByTrack(const Composition& c, const HarmonicSettings& s);
// Segments of song.section_contrast: at least two declared sections (start-bar order), otherwise consecutive 8-bar
// blocks from bar 0 to the bar of the last onset (a trailing partial block is kept when it has at least 4 bars).
struct SongSegment {
    std::string label;
    int startBar = 0;
    int bars = 0;
    bool declared = false;
};
std::vector<SongSegment> songContrastSegments(const Composition& c);
std::vector<MetricValue> computeSongDescriptors(const Composition& c);  // eight, registry order

std::string registryJson();      // canonical machine-readable export (schema version, count, specs)
std::string registryMarkdown();  // generated catalog report

}  // namespace mg::analysis
