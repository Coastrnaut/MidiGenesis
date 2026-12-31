#pragma once
// MG-742 (R6-216) located voice-leading checkers. Contract: specs/742-mg-742-located-voice-leading-checkers/contracts/
// voice-checker-api.md. Two readings that never share a rule id and are never mixed in one report:
//  - definitions reading (checkVoiceLeading): the eight vl.* rules of the frozen theory definitions
//    (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, sections 2-10) over a voiced passage (voices
//    in declared role order), reported as mg.theory.finding/1 objects (section 15);
//  - metric reading (checkVoiceLeadingMetric): located instances of the version-1 formulas of the four voice.* rate
//    metrics under their own metric.voice.* rule ids (mg.theory.metric_finding/1, scope "metric"), with the
//    observation counts, so findings / observations equals each metric's raw value (a descriptive rate only).
// Consumer rule: findings with scope "convention" or "metric" are observations, never verdicts.
// Qt-free, no I/O, deterministic.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::theory {

// sha256 of the frozen definitions file (recorded in tests/r6/theory/fixtures/manifest.json).
inline constexpr const char* kTheoryDefinitionsSha256 = "c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8";
// MG-877: sha256 of theory definitions version 2 (docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md,
// a delta on version 1; read with amendment A1). Version 2 is selected per call (VoiceCheckOptions::definitionsVersion).
inline constexpr const char* kTheoryDefinitionsV2Sha256 = "202eeebd3eed9754cdf9ac4f4ea516669e3fd41d6cd655d8864bad4d50ab4760";

struct VoiceNote {
    Tick onset = 0;
    Tick duration = 0;
    int pitch = 60;
    Tick end() const { return onset + duration; }
};

struct PassageVoice {
    std::string name;
    int track = 0;  // note list: 0-based index in role order; song: composition track index
    int low = 0, high = 127;  // inclusive range profile
    std::vector<VoiceNote> notes;  // sorted by onset, non-overlapping (checked)
};

struct PassageKey {
    int tonic = 0;  // pitch class
    bool minor = false;
    bool operator==(const PassageKey&) const = default;
};

struct KeyAt {
    Tick tick = 0;
    std::optional<PassageKey> key;  // nullopt: no key from this tick on
};

struct ChordSpan {
    Tick tick = 0;
    Tick duration = 0;
    std::string roman;  // definitions vocabulary, or "" when unknown
    int rootPc = 0;
    std::vector<int> pcs;
    std::optional<int> seventhPc;
    Tick end() const { return tick + duration; }
};

struct MeterAt {
    Tick tick = 0;
    int numerator = 4;
    int denominator = 4;
};

struct VoicedPassage {
    std::string passageId;
    int ppq = 480;
    std::vector<MeterAt> meter{MeterAt{}};
    std::vector<PassageVoice> voices;  // role order, index 0 highest
    std::vector<KeyAt> keys;           // sorted by tick; empty = no key
    std::vector<ChordSpan> chords;     // sorted, non-overlapping; empty = no chord map
    std::string texture;               // two_voice, chorale, pop, song, ...
    std::vector<Tick> phraseEnds;
    const TimeMap* timeMap = nullptr;  // songs: bar/beat from the time map; else the 4/4, 480-PPQ formula
};

struct Finding {
    std::string ruleId;
    std::optional<std::string> subtype;
    std::vector<int> tracks;
    std::vector<std::string> voices;
    int bar = 1;
    double beat = 1.0;
    Tick tick = 0;
    std::string severity = "warning";
    Json evidence = Json::object();
    int definitionsVersion = 1;  // MG-877: selects the definitions_sha256 written by findingToJson
};

struct NotApplicable {
    std::string ruleId;
    std::optional<Tick> tick;  // nullopt: rule level
    std::string reason;        // no_chord_map, no_key, no_upper_pair, input_out_of_scope, unknown_chord, key_change
    std::string cause;         // input_out_of_scope: meter, ppq, off_grid, short_gap
};

// MG-877 (V13): a note still off the PPQ/4 and PPQ/6 grids after `pre/1` (tick = its snapped onset).
struct OffGridNote {
    Tick tick = 0;
    std::string voice;
};

struct VoiceCheckReport {
    std::string passageId;
    std::vector<Finding> findings;            // order: tick, rule id, voices, subtype
    std::vector<NotApplicable> notApplicable;  // rule level first (rule order), then by tick
    // MG-877, version 2 only (version 1 reports leave them at their defaults and write none of them):
    int definitionsVersion = 1;
    std::string preprocessing;          // "pre/1" when applied, else ""
    std::vector<Finding> diagnostics;   // findings at notes still off the grid after pre/1 (never verdicts)
    std::vector<OffGridNote> offGrid;   // the notes still off the grid after pre/1
};

enum class CheckInput { Score, Performed };

struct VoiceCheckOptions {
    std::vector<std::string> rules;  // subset of the rule ids of the selected version; empty = all
    // MG-877: 1 = frozen version 1 (default, byte-identical to MG-742); 2 = theory-definitions-v2.md (V5-V8, V11, V13).
    int definitionsVersion = 1;
    CheckInput input = CheckInput::Score;  // Performed needs version 2 and preprocessing "pre/1" (V13)
    std::string preprocessing;             // "" or "pre/1"
};

struct MetricFinding {
    std::string ruleId;  // metric.voice.*
    std::string metric;  // the voice.* metric it counts for
    std::vector<int> tracks;
    std::vector<std::string> voices;
    int bar = 1;
    double beat = 1.0;
    Tick tick = 0;
    Json witness = Json::object();
};

// MG-4190: a place the version-1 formula counts that is not what its rule says, kept outside the findings so that no
// reader reports it while (findings + counted) / observations still equals each version-1 raw value.
struct CountedPlace {
    MetricFinding finding;  // as it would have been as a finding
    std::string mark;       // crossed_parts | repeated_then_resolved | repeated
};

struct MetricReport {
    // MG-5031: a parallel that only shows when the notes are paired by part has "by_part" in its witness; the version-1
    // formula does not count it, so (findings without by_part + counted) / observations equals each raw value.
    std::vector<MetricFinding> findings;
    std::vector<CountedPlace> counted;                // MG-4190; JSON "counted" only when non-empty
    std::map<std::string, std::size_t> observations;  // the four rate metric ids
};

// The eight definitions rule ids in definitions order.
const std::vector<std::string>& voiceRuleIds();
// MG-877: the version 2 located rule ids: the eight version 1 rules, then vl.dim_to_perfect_fifth (V11).
const std::vector<std::string>& voiceRuleIdsV2();
// The six metric-reading rule ids.
const std::vector<std::string>& metricVoiceRuleIds();

// mg.theory.notes/1 (already parsed). Errors: theory.notes_invalid (the message names the field).
// definitionsVersion 2 (MG-877, V7) accepts overlapping notes in one voice (notes sorted by onset), separated by sep/1 in
// checkVoiceLeading.
Result<VoicedPassage> voicedPassageFromNotes(const Json& notesList, std::string texture = {}, int definitionsVersion = 1);
// Song adapter (FR-017): role order by median pitch (highest first) unless trackOrder is given (a subset allowed);
// romans from the chord root and pitch classes by the quality table; key per tick. Errors: theory.notes_invalid.
Result<VoicedPassage> voicedPassageFromComposition(const Composition& c, std::vector<int> trackOrder = {});
// Definitions reading. Errors: theory.voice_not_monophonic (names the voice; version 1), theory.notes_invalid (unknown
// rule id, bad version, performed input under version 1), theory.preprocessing_missing (version 2 performed input
// without the declared step pre/1; names the passage).
Result<VoiceCheckReport> checkVoiceLeading(const VoicedPassage& p, const VoiceCheckOptions& o = {});
// Metric reading (version-1 formulas of voice.parallel_perfect_rate, voice.crossing_rate, voice.spacing_wide_rate,
// voice.unresolved_tendency). Implemented in src/analysis/metric_voice_findings.cpp.
MetricReport checkVoiceLeadingMetric(const Composition& c);

Json findingToJson(const Finding& f);
Json metricFindingToJson(const MetricFinding& f);
Json reportToJson(const VoiceCheckReport& r);  // mg.theory.voice_report/1, sorted keys
Json reportToJson(const MetricReport& r);      // mg.theory.metric_report/1

}  // namespace mg::theory
