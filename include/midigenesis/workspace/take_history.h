#pragma once
// Take history (MG-2470, extends the MG-372 retry policy). Contract:
// specs/2470-mg-2470-extends-mg-372-retry-policy-privacy-provider-consent-or-spen/contracts/take-history.md.
// One role task's requests as the person sees them: every recorded attempt ("take") oldest first, grouped into chains by
// the journal's retry links, each with its outcome, retry decision, counted cost and who asked for the retry; and at most
// one candidate per chain with the state of its proposal. Read from what MG-340/341/372 already store, in one read
// transaction: nothing is written, sent or judged. Rows hold ids, numbers and fixed words only, never a prompt, an
// answer, a key or a path. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr const char* kTakeHistorySchema = "mg.take_history/1";
inline constexpr const char* kTakeNotRecorded = "not recorded";
inline constexpr std::size_t kMaxTakeChains = 100;

struct TakeRow {
    int take = 1;  // 1-based within its chain
    AttemptId attempt;
    Outcome outcome = Outcome::NeverSent;  // committed = the take that brought the candidate
    std::string failureClass;              // failureClassName, or kTakeNotRecorded; empty for a take that did not fail
    std::string decision;                  // retryActionName, or kTakeNotRecorded; empty for a take that did not fail
    std::optional<std::int64_t> countedMicros;  // what the take counts against its budget; nullopt = the price is unknown
    std::optional<AttemptId> retryOf;
    std::string retriedBy;  // who asked for this take: automatic, the actor's label or kTakeNotRecorded; empty for take 1
};

struct TakeChain {
    std::vector<TakeRow> takes;
    std::optional<CandidateId> candidate;
    std::optional<ProposalStatus> proposal;  // nullopt with a candidate: not recorded
    std::string problem;  // empty, ws.take_history.inconsistent or ws.take_history.damaged_chain (then no candidate is named)
};

struct TakeHistory {
    TaskId task;
    std::string role;
    std::vector<TakeChain> chains;  // in the order of their first take
    std::size_t truncated = 0;      // chains left out beyond kMaxTakeChains
};

// Errors: ws.take_history.not_found, ws.store.*.
Result<TakeHistory> readTakeHistory(WorkspaceStore& store, const TaskId& task);
Json takeHistoryToJson(const TakeHistory& h);  // {"schema", "task", "role", "chains", "truncated"}

// The tasks that made at least one request, in session order: how a person finds a task to look at.
struct TaskTakes {
    TaskId task;
    std::string role;
    std::size_t takes = 0;
};
Result<std::vector<TaskTakes>> tasksWithTakes(WorkspaceStore& store);

}  // namespace mg::ws
