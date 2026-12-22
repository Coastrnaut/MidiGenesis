#pragma once
// Agent result summaries (MG-475). Contract: specs/475-mg-475-agent-result-summaries/contracts/result-summaries.md.
// One plain-text account, per durable song session (MG-359), of every output its specialists produced and what became
// of it, read from stored records only: accepted, rejected or revision requested (the person's newest patch decision,
// MG-367..369, with its rationale and approved version), withdrawn (superseded by an MG-365 rebase, a recorded MG-365
// conflict, an MG-364 stale label or a cancelled task, each with its stored reason) or still waiting; plus results that
// produced no candidate (MG-362 task.result: summarized, quarantined with issue codes). Reasons are copied from the
// records ("no reason recorded" when empty), never generated; a result's own MG-455 summary is quoted only under its
// heading and disclaimer, never as the model's reasoning. Every line references the full stored artifact (candidate
// record, version, draft branch, patch), which stays unchanged and loadable. Building the summary stores nothing and
// contacts no provider. Part of mg_core: no Qt, no network.
// MG-2527 (specs/2527-mg-2527-extends-mg-475-agent-result-summaries): each line also carries the person's latest MG-503
// annotation note verbatim with the bars its "bar N" / "bars N-M" markers name, every earlier decision of the person on
// the same take (oldest first) and, for a rebased successor, its direct original with that original's newest decision.
// The text adds them only when present, so MG-475 lines without them are byte-identical.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class OutputOutcome { Accepted, Rejected, RevisionRequested, Withdrawn, Waiting };
std::string_view outputOutcomeName(OutputOutcome o);  // accepted | rejected | revision requested | withdrawn | waiting
enum class WithdrawnCause { None, Superseded, Conflict, Stale, TaskCancelled };
std::string_view withdrawnCauseName(WithdrawnCause c);  // none | superseded | conflict | stale | task cancelled

struct EarlierDecision {
    OutputOutcome choice = OutputOutcome::Accepted;  // accepted | rejected | revision requested
    std::string rationale;                           // recorded text or "no reason recorded"
    ws::UtcTime at;
};

struct OutputLine {
    std::string record;
    ws::TaskId task;
    std::string taskKey, role;
    std::string provider;  // plain label from the record
    bool mock = false;
    OutputOutcome outcome = OutputOutcome::Waiting;
    WithdrawnCause cause = WithdrawnCause::None;
    std::string reason;             // recorded text or "no reason recorded"
    std::vector<std::string> also;  // other applicable records, e.g. "also labelled stale (notes Bass@1)"
    std::optional<ws::RevisionId> resultRevision;  // accepted
    ws::RevisionId candidateRevision;
    std::string candidateBranch, patchHash;
    std::optional<std::string> summary;  // MG-455 recorded summary
    ws::UtcTime createdAt;
    std::optional<std::string> note;              // MG-2527: latest non-empty annotation note, byte for byte
    std::vector<int> bars;                        // MG-2527: bars named by the note's markers, ascending, unique
    std::vector<EarlierDecision> earlier;         // MG-2527: decisions before the newest, oldest first
    std::optional<std::string> supersedes;        // MG-2527: record hash of the direct original (rebase predecessor)
    std::optional<EarlierDecision> supersededDecision;  // MG-2527: that original's newest decision
    std::string text() const;
};

// MG-2527: bar numbers named by "bar N" / "bars N" markers (any letter case, one space, optional "-M" range with
// N <= M and M - N < 64) in a person's text; ascending, without duplicates. Other spellings name nothing.
std::vector<int> barMarkers(std::string_view text);

struct ResultOutcomeLine {
    std::string taskKey, role;
    std::string outcome;  // summarized | quarantined
    std::vector<std::string> issueCodes;
    std::string text() const;
};

struct ResultSummary {
    ws::SessionId session;
    std::string branch;
    std::vector<OutputLine> lines;  // grouped by role (first appearance in queue order), then queue and storage order
    std::vector<ResultOutcomeLine> results;
    std::size_t accepted = 0, rejected = 0, revisionRequested = 0, withdrawn = 0, waiting = 0, summarized = 0, quarantined = 0;
    std::vector<std::string> notes;  // damaged records
    std::string text() const;
};

inline constexpr const char* kNoReasonRecorded = "no reason recorded";

// Errors: orch.session.*, ws.*. Stores nothing.
Result<ResultSummary> buildResultSummary(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session);
// Loads every referenced candidate record (all hashes verified); returns how many. Errors: cand.*, ws.blob.*.
Result<std::size_t> verifyArtifacts(ws::WorkspaceService& song, const ResultSummary& summary);

}  // namespace mg::orch
