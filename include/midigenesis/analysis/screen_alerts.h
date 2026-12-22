#pragma once
// MG-3348: originality alerts. Each hit of the near-literal screen (MG-669 report, with MG-1243 shared runs and MG-1244
// located passages) becomes one alert that names, together, the song passage and the reference passage, the feature
// that fired, the reference set screened, the threshold and the stage that ran the screen. The alerts restate the
// report; they measure nothing new and keep the screen's statement that it is not a judgement of overlap risk or merit.
// Qt-free, read-only, offline. Contract: specs/3348-mg-3348-full-review-group-draft-07a/contracts/screen-alerts.md.
#include <cstddef>
#include <string_view>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis {

inline constexpr const char* kScreenAlertsSchema = "mg.screen.alerts/1";
inline constexpr std::size_t kMaxScreenStageBytes = 64;
inline constexpr const char* kScreenAlertOverlapFeature = "top-line 6-note sequence overlap";
inline constexpr const char* kScreenAlertRunFeature = "shared exact run";

// The alert set of one screen report (schema midigenesis.originality_screen/1): one alert per match whose hit or run_hit
// is true, in the report's match order. `stage` names where the screen ran (1..64 bytes, no control characters).
// Errors: screen.alert.report (not a screen report), screen.alert.stage.
Result<Json> screenAlertsJson(const Json& report, std::string_view stage);

// Completeness of one alert: both passages with a track (located ones with bars and ticks), at least one feature, a
// reference set that is not empty, a threshold with value and status, and a stage. Errors: screen.alert.passage,
// screen.alert.feature, screen.alert.reference_set, screen.alert.threshold, screen.alert.stage.
Status checkScreenAlert(const Json& alert);

}  // namespace mg::analysis
