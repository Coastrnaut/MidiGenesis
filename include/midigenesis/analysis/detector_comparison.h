#pragma once
// MG-2634 (AC-1, extends MG-669): the detector comparison of the screen. For one song and each given reference, every
// subsystem on main that compares a song's notes with given reference notes reports its own verdict by its own rule,
// and the pair is marked a conflict when at least one says match and at least one says no match (unknown and not
// applicable take neither side). Subsystems: the near-literal screen in its three modes (match = its outcome hit), the
// interval and contour representations of the all_voice mode (match = known and containment at or above the screen
// threshold), the invariant fingerprint (diversity.h; match = similarity at or above 0.8, unknown when either
// fingerprint is empty) and the reference guard's note run (reference_guard.h; match = 16 consecutive notes shared).
// The factory catalogue likeness is listed as not applicable: it compares with the factory's own catalogue through a
// judge profile, not with a given reference. Read-only, deterministic, offline, Qt-free.
// Contract: specs/2634-mg-2634-extends-mg-669-originality-screen-as-a-product-comma-36/data-model.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr double kComparisonFingerprintMatch = 0.8;  // the batch diversity duplicate threshold

// One subsystem's verdict on one reference.
struct DetectorVerdict {
    std::string subsystem;
    std::string detector;
    std::string version;
    std::optional<double> score;
    std::string verdict;  // match | no_match | unknown | not_applicable
    std::string rule;
    std::string reason;   // when unknown or not applicable
};

// The conflict of one reference's verdicts: match and no_match sides (unknown and not_applicable on neither).
struct DetectorConflict {
    bool conflict = false;
    std::vector<std::string> matchSide;
    std::vector<std::string> noMatchSide;
};
DetectorConflict detectorConflict(const std::vector<DetectorVerdict>& verdicts);

// The verdicts for one reference, in the fixed subsystem order above.
Result<std::vector<DetectorVerdict>> detectorVerdicts(const Composition& candidate, const ScreenSource& source, double threshold);

// The report block: {statement, entries [{source, verdicts [...], conflict, match_side, no_match_side}]}. Errors are
// those of the screen.
Result<Json> detectorComparisonJson(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold);

}  // namespace mg::analysis
