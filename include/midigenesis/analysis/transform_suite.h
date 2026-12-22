#pragma once
// MG-675 (R6-018): planted-transform suite. Plants one transformed occurrence of a top-voice source passage into a
// song, deterministically from (song, transform, level, seed), and returns the output song with a label document of
// what was planted where (schema midigenesis.r6.planted_labels.v1; contract in
// specs/675-mg-675-planted-transform-suite/contracts/planted-labels.md). Labels come from construction only: nothing
// here calls a detector or metric. Qt-free, offline, integer arithmetic and the portable RandomStream only.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

enum class PlantTransform : std::uint8_t { Transpose, ReRhythm, Ornament, InnerVoice, Reharmonise, Fragment, Augment };

inline constexpr const char* kPlantedLabelsSchema = "midigenesis.r6.planted_labels.v1";
inline constexpr const char* kPlantedSetSchema = "midigenesis.r6.planted_set.v1";
// Bumped on any change of the parameter grid or the planting algorithm (golden label files are regenerated then).
inline constexpr int kTransformSuiteVersion = 1;
inline constexpr int kPlantLevels = 4;

// The seven transforms in the order of the frozen seed list (tests/fixtures/r6/main/planted-transform-seeds.json).
const std::vector<PlantTransform>& plantTransforms();
std::string plantTransformName(PlantTransform t);  // transpose, re_rhythm, ornament, inner_voice, reharmonise, fragment, augment
std::optional<PlantTransform> plantTransformFromName(std::string_view name);

struct PlantRequest {
    std::string songId;     // recorded in the label (e.g. "main-01")
    std::string transform;  // one of the seven names
    int level = 1;          // 1..kPlantLevels
    std::uint64_t seed = 0;
};

struct PlantResult {
    Composition output;
    Json label;  // midigenesis.r6.planted_labels.v1
};

// Errors: transform.unknown, transform.bad_level, transform.no_source, transform.no_target, transform.no_inner_voice.
Result<PlantResult> plantTransform(const Composition& input, const PlantRequest& request);

// Checks that `label` describes how `output` was made from `input`: hashes, every removed/moved/replaced/planted item,
// no unlabelled change, source notes present, and the transform relation between source and planted notes (computed
// from the label alone). Returns one message per problem; empty = the label agrees with the notes.
std::vector<std::string> verifyPlanting(const Composition& input, const Composition& output, const Json& label);

// Lowercase hex sha256 of the canonical JSON dump of the composition.
std::string compositionSha256(const Composition& c);

// ---- MG-717 (R6-145): graded construct planting classes (src/analysis/transform_suite_constructs.cpp). Contract:
// specs/717-mg-717-graded-construct-planting-classes-in-the-one-pla/contracts/construct-planting.md. Same library and
// label schema (kPlantedLabelsSchema, "class": "construct"); labels count the planted units, never a metric value.
inline constexpr int kConstructLevels = 6;  // levels 0..5; 0 = untouched input
// Bumped on any change of a construct's eligibility, selection or edit (the frozen level-set manifest changes then).
inline constexpr int kConstructSuiteVersion = 1;

// repetition, loop_form, motif_recurrence, pitch_order, onset_regularity, chord_fit, register_separation, dynamics, density
const std::vector<std::string>& constructNames();

struct ConstructRequest {
    std::string songId;     // recorded in the label
    std::string construct;  // one of constructNames()
    int level = 0;          // 0..kConstructLevels-1
    std::uint64_t seed = 0;
};

// Errors: construct.unknown, construct.bad_level. Level 0 returns the input unchanged (planted 0).
Result<PlantResult> plantConstruct(const Composition& input, const ConstructRequest& request);

// ---- chore C57 (E32, MG-792): whole-song copy plants (src/analysis/transform_suite_copies.cpp). Two copy types that
// the seven motif transforms above do not cover, for the album near-duplicate guard calibration. Separate from
// plantTransforms() so the frozen seven-transform list, its seed list and every planted set stay unchanged. Same label
// schema (kPlantedLabelsSchema, "class": "copy"); labels come from construction only.
//  - exact: the output is the input unchanged (one occurrence spanning the whole song, track "*").
//  - section_transplant: the notes of every unlocked track and the chords of one section (the source, chosen by the
//    seed among the sections holding notes) replace those of another section (the target, chosen by the seed among the
//    other sections whose first k bars span the same ticks, k = the shorter section's length, with no lock in the way),
//    aligned at the target's first bar. Errors: transform.no_source (fewer than two sections, or none with notes),
//    transform.no_target (no eligible target).
// The level (1..kPlantLevels) is checked and recorded; neither copy type has a graded parameter, so it has no effect.
inline constexpr int kCopySuiteVersion = 1;
const std::vector<std::string>& copyTransformNames();  // exact, section_transplant
bool isCopyTransform(std::string_view name);
// Errors: transform.unknown, transform.bad_level, transform.no_source, transform.no_target.
Result<PlantResult> plantCopy(const Composition& input, const PlantRequest& request);

// ---- MG-1875 (CAP-0349 part 4): varied-repeat plant (src/analysis/transform_suite_varied.cpp). The section transplant
// above at the same seed, then V = floor(f * N + 0.5) of the N copied notes of pitched tracks (not channel 9 or a drum
// or percussion role) moved by a whole step (+2, or -2 above pitch 125; timing, length and velocity kept), chosen by
// the seed. Label: class copy, transform "varied_repeat", params {varied_fraction, repeat_notes, varied_notes,
// achieved_fraction = V/N}, changes.varied_notes [{before, after}]; no band or tolerance is claimed. A new entry point:
// the transform, copy and construct lists and every planted set stay unchanged.
inline constexpr int kVariedRepeatVersion = 1;
struct VariedRepeatRequest {
    std::string songId;
    double variedFraction = 0.0;  // 0..1
    std::uint64_t seed = 0;
};
// Errors: transform.bad_fraction, transform.no_source (also N = 0), transform.no_target.
Result<PlantResult> plantVariedRepeat(const Composition& input, const VariedRepeatRequest& request);

// MG-3466: one note of a suite label or occurrence, relative to its start tick.
struct SuiteNote {
    Tick off;
    Tick dur;
    int pitch;
    int vel;
};
// The notes of a label's or occurrence's JSON list (only `role` when given), ordered by onset, pitch, duration and
// velocity. Pure.
std::vector<SuiteNote> suiteNotesInOrder(const Json& notes, Tick base, const char* role = nullptr);

}  // namespace mg::analysis
