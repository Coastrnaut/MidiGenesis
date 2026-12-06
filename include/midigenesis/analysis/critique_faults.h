#pragma once
// MG-748 (R6-161): critique fault classes, an addition to the R6-018 planting library (transform_suite.h) beside the
// frozen MG-681 seeded-fault suite (fault_suite.h, unchanged). Plants one fault of a frozen class and size into a song,
// deterministically from (song, class, size, seed), and returns the faulted song with a label from construction
// (schema midigenesis.r6.critique_fault_labels.v1; class rules in
// specs/748-mg-748-counterfactual-planted-fault-critique-harness/plan.md D1). Locked notes and tracks are never edited.
// Qt-free, offline, integer arithmetic and the portable RandomStream only.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kCritiqueFaultLabelsSchema = "midigenesis.r6.critique_fault_labels.v1";
inline constexpr int kCritiqueFaultListVersion = 1;

// register_collision, off_key_notes, leap_insertion, density_spike, flattened_velocity, bass_non_chord_tones.
const std::vector<std::string>& critiqueFaultClasses();
// 2, 8 (bars).
const std::vector<int>& critiqueFaultSizes();

struct CritiqueFaultRequest {
    std::string songId;  // recorded in the label
    std::string faultClass;
    int size = 2;
    std::uint64_t seed = 0;
};

struct CritiqueFaultResult {
    Composition output;
    Json label;  // midigenesis.r6.critique_fault_labels.v1
};

// Errors (the pair is skipped with the code's last word as reason): critique_fault.unknown_class,
// critique_fault.unknown_size, critique_fault.too_short, critique_fault.no_bass, critique_fault.no_chords,
// critique_fault.no_track, critique_fault.no_eligible_window.
Result<CritiqueFaultResult> plantCritiqueFault(const Composition& input, const CritiqueFaultRequest& request);

// Bars of the song (sections and note ends), as the fault suites count them.
int critiqueSongBars(const Composition& c);

}  // namespace mg::analysis
