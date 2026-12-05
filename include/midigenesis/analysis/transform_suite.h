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

}  // namespace mg::analysis
