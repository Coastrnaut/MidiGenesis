#pragma once
// MG-3683 (owner decision 221, research Q46): the industrial weight profile v2, calibrated beside v1. A seeded split of
// the industrial titles by title (half calibrate, half check); per term of v1's positive-weight terms the calibration
// half's median is the target, its inter-quartile range (IQR) the band (tolerance IQR/2) and max(IQR, 0.01) the scale
// (analysis::termFit); equal weights; a term unknown on more than half of the calibration half is excluded. Every
// target is "typicality vs the historical industrial cohort": the industrial FORMAT document states no style value.
// The calibrated profile is a pinned resource (analysis.profile.industrial-v2, mg.weight_profile/1) loaded by the name
// industrial-v2; the name industrial stays v1. Qt-free, network-free, deterministic.
// Spec: specs/3683-mg-3683-industrial-profile-calibration/.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis {

inline constexpr const char* kIndustrialV2Profile = "industrial-v2";
inline constexpr const char* kIndustrialV2ResourceId = "analysis.profile.industrial-v2";
inline constexpr const char* kWeightProfileSchema = "mg.weight_profile/1";
inline constexpr const char* kProfileCalibrationSchema = "mg.profile_calibration/1";
inline constexpr double kBandScaleFloor = 0.01;
inline constexpr const char* kTypicalityOrigin = "typicality vs the historical industrial cohort (calibration split median, IQR)";

// Reads a mg.weight_profile/1 document into a banded profile (name = version). Error score.unknown_profile naming the
// reason: schema, version, empty terms, a term without weight/target/tolerance/scale, weight <= 0, tolerance < 0 or
// scale <= 0.
Result<WeightProfile> readProfileDocument(std::string_view text);
// The embedded industrial-v2 profile (read once), its sha256 set from the resource text. Error score.unknown_profile
// when the build carries no such resource.
Result<WeightProfile> industrialV2Profile();

// Linear interpolation between order statistics (type 7): position (n - 1) p of the sorted values; values non-empty.
double quantile(const std::vector<double>& sorted, double p);

// The seeded split: key sha256("<seed>:<title>"), ascending (ties by title); the first ceil(n/2) calibrate.
struct Split {
    std::vector<std::string> calibrate, check, excluded;  // each sorted by title
};
Split seededSplit(const std::vector<std::string>& titles, const std::vector<std::string>& excluded, std::int64_t seed);

struct CalibrationTitle {
    std::string title;      // three digits
    std::string chartText;  // the chart bytes as read
};
struct CalibrationInput {
    std::vector<CalibrationTitle> titles;
    std::vector<std::string> excluded;
    std::int64_t seed = 3683;
    std::string listSha256;                   // sha256 of the list file bytes
    std::optional<std::string> formatSha256;  // sha256 of the FORMAT document, when given
};
struct CalibrationOutput {
    Json profile;       // mg.weight_profile/1
    std::string split;  // title<TAB>half, sorted by title
    Json report;        // mg.profile_calibration/1
};
// Analyses every included title once (dialect industrial, weights industrial, lead from the MG-3684 map) and derives
// the profile, split and report. Errors: profile_calibration.input (duplicate or malformed title, no titles left),
// or the chart analysis error of a title (its message names the title).
Result<CalibrationOutput> calibrateIndustrialProfile(const CalibrationInput& input);

// MG-3683 amendment 002 (FR-023, research): a title's relative floor is min(O's v2 value, q1), where q1 is the
// check-half v2 first quartile over complete titles in a calibration report (check.v2.q1 of an amendment-002 report;
// 0.722932 in the pinned report, sha256 3e2ea058...). It comes only from a complete O v2 composite. An incomplete O
// (lead unknown) has no pass mark: the JSON string kNoPassMark. `studio chart calibrate` reports it per check row;
// accept.py does not apply it.
inline constexpr const char* kNoPassMark = "no pass mark: O partial";
struct V2Floor {
    double q1 = 0.0;
    std::string reportSha256;  // sha256 of the report text read; empty inside the report that computes it
};
// The floor of an mg.profile_calibration/1 report written under amendment 002 (it has `partial`); error
// profile_calibration.floor for any other text.
Result<V2Floor> v2FloorFromReport(std::string_view reportText);
// {"mark": min(O, q1), "floor": q1[, "report_sha256"]} for a complete O, else Json(kNoPassMark).
Json v2PassMark(double originalValue, bool originalComplete, const V2Floor& floor);

}  // namespace mg::analysis
