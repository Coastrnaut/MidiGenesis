#pragma once
// MG-681 (R6-036): seeded-fault suite, an addition to the R6-018 planting library (transform_suite.h). Plants one
// musical fault of a frozen class into a song, deterministically from (song, class, seed), and returns the fault song
// with a label of the exact edit (schema midigenesis.r6.fault_labels.v1; contract in
// specs/681-mg-681-seeded-fault-song-set-and-answer-key/contracts/fault-labels.md; class definitions frozen in
// tests/r6/faults/README.md). Labels come from construction only. Qt-free, offline, integer arithmetic and the portable
// RandomStream only.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kFaultLabelsSchema = "midigenesis.r6.fault_labels.v1";
inline constexpr const char* kFaultSetSchema = "midigenesis.r6.fault_set.v1";
inline constexpr const char* kFaultManifestSchema = "midigenesis.r6.fault_manifest.v1";
// Bumped on any change of a class definition (the committed answer key and manifest are regenerated then).
inline constexpr int kFaultSuiteVersion = 1;

// wrong_chord_tone, register_collision, broken_section_count, tempo_drift, recurrence_over_ceiling (frozen order).
const std::vector<std::string>& faultClasses();

struct FaultRequest {
    std::string songId;      // recorded in the label (e.g. "main-01")
    std::string faultClass;  // one of faultClasses()
    std::uint64_t seed = 0;
    // Optional acceptance check (input, candidate output). recurrence_over_ceiling tries its eligible places in seeded
    // order and takes the first accepted one; the answer key uses "exact recurrence (MG-671) rises". This keeps the
    // library independent of the evolution module. Ignored by the other classes.
    std::function<bool(const Composition&, const Composition&)> accept;
};

struct FaultResult {
    Composition output;
    Json label;  // midigenesis.r6.fault_labels.v1
};

// Errors: fault.unknown_class, fault.no_chord_tone, fault.no_collision, fault.no_section, fault.no_steady_section,
// fault.no_melody_bar.
Result<FaultResult> plantFault(const Composition& input, const FaultRequest& request);

// Checks that `label` describes how `output` was made from `input` (hashes, every labelled edit, no unlabelled change)
// and that the class relation holds. Reads the label only. Returns one message per problem; empty = agrees.
std::vector<std::string> verifyFault(const Composition& input, const Composition& output, const Json& label);

}  // namespace mg::analysis
