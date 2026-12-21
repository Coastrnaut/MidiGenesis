#pragma once
// MG-2538: what a run left behind, for the person who goes on after a failure or an interruption. Contract:
// specs/2538-mg-2538-extends-mg-494-resume-retry-routing/contracts/run-trace.md.
// - runTrace: one step per stored request (MG-338..341) and per tool-loop turn (MG-494) with its role; sent, answer,
//   candidate, applied version, duplicate and unknown are separate labels. A finished tool loop is not a recovered run:
//   only a version in the song (or the person's decision to end the task) finishes a task.
// - draftsSince: the active drafts whose newest version was stored since a point in time.
// Read-only: nothing is written, sent, retried or decided; no request or answer text. Part of mg_core.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

struct TraceStep {
    int number = 0;            // from 1, in order of tasks, then of time
    std::string session, task, role, taskState;
    std::string source = "none";  // request | tool_loop | none (the task has no request yet)
    std::string id;            // attempt id, or "<loop>#<turn>"
    std::string state;         // the recorded state
    bool sent = false;
    std::string answer = "none";  // none | incomplete | complete
    std::string candidate;     // id of the stored candidate, or empty
    std::string applied;       // version that holds the candidate in the song, or empty
    int duplicateOf = 0;       // an earlier step of the same task with the same content was sent too; 0: none
    bool unknown = false;      // sent, and nobody knows whether it was processed
    bool abandoned = false;    // the person decided not to go on with it
    bool operator==(const TraceStep&) const = default;
};

struct RunTrace {
    std::vector<TraceStep> steps;
    int resumeAt = 0;  // number of the earliest unfinished step; 0: none
    bool recovered = false;
};

// Errors: ws.store.*.
Result<RunTrace> runTrace(ws::WorkspaceStore& store);
Json runTraceJson(const RunTrace& t);         // mg.run-trace/1
std::string runTraceText(const RunTrace& t);  // one line per step, then where to go on

// Names of the active drafts whose newest version was stored at or after `since`. Errors: ws.store.*.
Result<std::vector<std::string>> draftsSince(ws::WorkspaceService& song, ws::UtcTime since);

}  // namespace mg::orch
