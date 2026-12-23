#pragma once
// MG-2630 (extends MG-667): the per-leap response report. Every leap of the melody line (a move of a fourth or more,
// |interval| >= 5, on analysis::melodyNotes) with its position, size and direction, and for the two leap rules of the
// registry, immediate recovery (`melody.leap_recovery`: answered by a contrary step of at most 2 semitones at once) and
// gap fill (`interval.gap_fill`: contrary motion filling at least half the leap within the next 1..3 intervals),
// whether the leap qualifies, whether it was answered and at which step. Per rule: coverage (qualified of all leaps),
// answered of qualified, the at-once and late counts, and the share, which equals the registered metric's value
// whenever that metric is known; unknown and null exactly when the metric is unknown. Diagnostics, not quality.
// Contract: specs/2630-mg-2630-extends-mg-667-registry-wide-metric-report-engine-and-seed-v/contracts/seed-compare-and-leaps.md.
// Qt-free, no I/O.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"

namespace mg::analysis {

inline constexpr const char* kLeapReportSchema = "mg.leap_report.v1";
inline constexpr std::size_t kMaxListedLeaps = 4096;

struct LeapRuleJudgement {
    bool qualified = false;
    bool answered = false;
    std::optional<int> step;  // 1 = at once; 2 or 3 = late (gap fill only)
};

struct LeapResponse {
    std::size_t index = 0;  // 0-based note index of the leap's first note in the melody line
    MusicalPosition position;
    int interval = 0;  // signed semitones
    LeapRuleJudgement recovery, gapFill;
};

struct LeapRuleSummary {
    std::string metric;  // melody.leap_recovery | interval.gap_fill
    std::size_t leaps = 0, qualified = 0, answered = 0, answeredAtOnce = 0, answeredLate = 0;
    std::optional<double> coverage;  // qualified / leaps
    std::optional<double> share;     // answered / qualified; null when the registered metric is unknown
    bool unknown = false;            // the registered metric is unknown
    std::string reason;              // set when coverage or share is null
};

struct LeapReport {
    std::string reason;  // set when there is no melody line (then leaps is empty)
    std::size_t leapsTotal = 0;
    std::vector<LeapResponse> leaps;  // at most kMaxListedLeaps, in line order
    std::vector<LeapRuleSummary> rules;  // recovery, then gap fill
};

LeapReport leapResponses(const Composition& c);
// {schema, interpretation, reason?, leaps_total, leaps_listed, leaps: [{index, position, interval, direction,
//  recovery: {qualified, answered, step}, gap_fill: {...}}], rules: [{metric, leaps, qualified, coverage, answered,
//  answered_at_once, answered_late, share, unknown, reason?}]}; step, coverage and share are null when absent.
Json leapReportToJson(const LeapReport& r);

}  // namespace mg::analysis
