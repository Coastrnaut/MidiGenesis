#pragma once
// MG-2994: the readable report of `studio theory check --report` (schema mg.theory.check_report/1). It is read from the
// check's own result: every finding entry names its rule, the written convention it applies (document, version,
// section and title), its scope, the definitions version and hash (metric findings: the formula version, no hash) and
// the notes it is located at (voice, track, pitch and name, tick, bar, beat), taken from the finding's own evidence;
// a cadence entry also names its kind and which of the two cadence readings it comes from;
// every selected rule has one line with the check's own outcome and, when it did not apply, the checker's reasons.
// Nothing is re-measured and no checker result changes. Qt-free (mg_core).
// Contract: specs/2994-mg-2994-cap-evaluation-metrics-theory-check-report-eng/contracts/check-report.md.
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::theory {

inline constexpr const char* kCheckReportSchema = "mg.theory.check_report/1";

// `checkResult` is the result object of `studio theory check` (schema mg.studio.theory_check/1 fields rules, families,
// rule_outcomes). `song` gives the meter for bar and beat; nullptr (a note list) uses 4/4 at 480 ticks per quarter, as
// the checkers locate a note list.
Json checkReport(const Json& checkResult, const Composition* song);

}  // namespace mg::theory
