#pragma once
// MG-3633 (F24): experiment reporting over controller workspaces (MG-3629). Part of mg_core: Qt-free.
// Spec: specs/3633-mg-3633-mgchart-experiment-reporting/spec.md.
//
// Every measure is reported separately with its source; there is no combined score. Request ids are partitioned into
// preflight rejections, aliases and unique requests; unique requests into completed, failed, skipped and pending (a
// running or unresolved request is pending at a snapshot). Cache reuse, measurement exclusion, refusal, eligibility and
// strict results are overlapping attributes of those states, never extra states. Denominators stay distinct: credited
// MIDI, score pairs, independent causes and unique qualifying title ids. Rates come only from title counts over
// engineer and elapsed hours; a missing denominator is "unknown", a zero rate says so, and either withholds the
// delivery forecast. Evaluations per second are never turned into a forecast.
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::exper {

struct Transition {
    std::string title;
    std::string kind;      // rotated, unresolved, reopened, entered, left
    std::string evidence;  // the evidence that justified it (a digest or a record path)
};

struct ReportInput {
    std::vector<std::filesystem::path> workspaces;
    std::set<std::string> startingStrict;  // the pinned starting set of verified strict title ids
    std::optional<double> engineerHours, elapsedHours, qaHours;
    std::vector<Transition> transitions;
};

// mg.experiment.report/1. Codes: report.workspace (unreadable run), report.partition (a partition does not add up).
Result<Json> buildReport(const ReportInput& in);

}  // namespace mg::exper
