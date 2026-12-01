#pragma once
// Reviewer dashboard (MG-480). Contract: specs/480-mg-480-reviewer-dashboard/contracts/reviewer-dashboard.md.
// A read-only view of one song version (a branch head): review coverage per section from the durable review tasks of
// the sessions on that branch (reviewed at this version, at an older version, pending, failed, not reviewed), the
// findings the independent critic measures on this version (MG-216, offline and deterministic: metric, bars, track,
// measured and typical value, deviation) as unresolved findings, the findings cited by kept durable critique rounds
// (MG-374) that are no longer measured, and the metrics that could not be measured. Every count is the size of a
// listed set of finding or task ids; unresolved findings can be re-verified by measuring again. The dashboard states
// its measurement basis and never presents a quality score, a taste judgement or a listening claim. Nothing is
// written or sent. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class CoverageStatus { ReviewedCurrent, ReviewedOlder, Pending, Failed, None };
std::string_view coverageStatusName(CoverageStatus s);   // reviewed_current | reviewed_older | pending | failed | none
std::string_view coverageStatusWords(CoverageStatus s);  // "reviewed at this version", ...

struct DashboardFinding {
    std::string id;  // critic finding id
    std::string metric, kind, track;
    int bar = 1, bars = 1;
    double value = 0, typical = 0, deviation = 0;
    std::vector<std::string> sections;  // labels of the sections the bars touch ("whole song" without sections)
    std::vector<std::string> targetedBy;  // kept critique rounds that cited this finding ("<task>/<loop>#<round>")
    std::string text() const;
};

struct ResolvedFinding {
    CritiqueCitation citation;  // as cited by the round
    std::string round;          // "<task>/<loop>#<round>"
    std::string text() const;   // "... no longer flagged at this version"
};

struct NotMeasured {
    std::string metric, reason;
};

struct CoverageRow {
    std::string section;  // label or "whole song"
    int fromBar = 1, toBar = 1;
    CoverageStatus status = CoverageStatus::None;
    std::vector<std::string> tasks;  // task ids behind the status
    std::string text() const;
};

struct ReviewerDashboard {
    std::string branch;
    ws::RevisionId revision;
    std::string basis;  // the measurement basis sentence
    std::vector<std::string> metricsEvaluated;
    std::vector<DashboardFinding> findings;  // unresolved: measured on this version
    std::vector<ResolvedFinding> resolved;   // cited by kept rounds, not measured now
    std::vector<NotMeasured> notMeasured;
    std::vector<CoverageRow> coverage;       // song order
    std::vector<std::string> notes;
    std::string criticError;  // e.g. orch.critic.empty_score (nothing could be measured)
    std::size_t unresolvedCount() const { return findings.size(); }
    std::size_t resolvedCount() const { return resolved.size(); }
    std::size_t notMeasuredCount() const { return notMeasured.size(); }
    std::size_t sectionsWith(CoverageStatus s) const;
    std::vector<std::string> findingIdsInSection(std::string_view section) const;
    std::string countsText() const;
    std::string text() const;
};

// Errors: ws.* (unknown branch, unreadable store). Damaged sessions and critique records become notes.
Result<ReviewerDashboard> buildReviewerDashboard(ws::WorkspaceService& song, SessionService& sessions, std::string_view branch = "main");
// Every unresolved finding is reproduced by the critic on `score` (orch.critique.citation names the first mismatch).
Status verifyDashboardFindings(const ReviewerDashboard& d, const Composition& score);

}  // namespace mg::orch
