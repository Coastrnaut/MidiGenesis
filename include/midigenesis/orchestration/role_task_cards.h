#pragma once
// Role task cards (MG-468). Contract: specs/468-mg-468-role-task-cards/contracts/task-cards.md.
// One card per durable orchestration task (MG-359 tasks of a session), generated only from stored records: the task row
// and its lifecycle history (state, last reason, dispatch intent), the current assignment (MG-360: role, provider
// profile, region and tracks, version), the request attempts of the task with their journal links to the MG-485
// provider ledger (model label, reserved budget, reported usage; unknown usage stays unknown, never estimated), and
// the task's stored candidates (MG-363: last result with note counts, candidate version and branch, provenance with
// the mock flag). A mock provider or a model that was not recorded is labelled as such, never as a real model. Reading
// opens one store snapshot at a time and writes nothing. Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

// What the provider ledger and the journal recorded for one request attempt of the task.
struct TaskAttemptView {
    ws::AttemptRecord attempt;
    std::optional<ws::ProviderAttemptRecord> provider;  // via the journal entry's provider attempt, when linked
};

struct TaskBudgetView {
    std::int64_t callBudget = 0;   // task row: allowed provider calls (0 = none)
    std::size_t attempts = 0;      // stored request attempts
    std::int64_t reservedMicros = 0;  // sum of attempt reservations
    std::size_t usageKnownAttempts = 0, usageUnknownAttempts = 0;
    std::int64_t inputTokens = 0, outputTokens = 0;  // sums over attempts with known usage
    std::optional<std::int64_t> costMicros;          // sum of reported costs; nullopt when no attempt reported one
    std::string currency;                            // label from the provider ledger when known
    std::string text() const;  // "calls 1 of 2 allowed; reserved 0.002 USD; usage: 120 in / 300 out tokens (1 attempt), 1 attempt unknown"
};

struct TaskLastResult {
    bool present = false;
    std::string recordHash, candidateRevision, candidateBranch;
    std::size_t added = 0, removed = 0, modified = 0;
    std::string provenance;  // "offline algorithmic (no model)" | "mock provider (protocol test, not a real model)" | "model <label> via <profile>" | "provider <profile>, model not recorded"
    bool mock = false;
    std::string providerProfile, model;  // as stored in the candidate provenance
    std::string decision;                // the person's newest patch decision (MG-473 handoff view), "" when not read
    std::string badge;                   // MG-471 provenance badge text of this candidate (last result only), "" when not read
    ws::UtcTime at;
    std::string text() const;
};

struct TaskCard {
    ws::TaskId task;
    std::string key, kind, role, roleTitle;
    std::uint32_t assignmentVersion = 0;
    std::string region;               // "whole song" | "<label>, bars <a>-<b>"
    TaskRegion regionScope;           // the same region as stored (whole song, or label and 1-based inclusive bars)
    std::vector<std::string> tracks;  // empty = every track of the region
    std::string providerProfile;      // "offline" or an opaque "pp_" id
    std::string providerText;         // "offline (native algorithms)" | "provider profile pp_..."
    std::string model;                // recorded model label, "" when none recorded
    bool mock = false;                // the recorded exchange used a mock provider
    std::string modelText() const;    // "model claude-x" | "mock provider (protocol test, not a real model)" | "model not recorded" | "no model (offline)"
    TaskState state = TaskState::Queued;
    bool dispatchIntent = false;
    std::string lastReason;           // reason of the latest stored transition
    std::uint32_t transitions = 0;
    TaskBudgetView budget;
    TaskLastResult lastResult;
    std::vector<TaskLastResult> results;  // every stored candidate, oldest first (lastResult = results.back())
    std::string title() const;             // "<symbol> <role title> - <key> - <state>"
    std::vector<std::string> lines() const;  // title, assignment, tracks/bars, provider/model, status, budget, last result
    std::string text() const;               // lines joined
};

// Pure: one card from the stored records of one task.
TaskCard buildTaskCard(const SessionTaskView& task, const std::vector<TaskAttemptView>& attempts, const std::vector<StoredCandidate>& candidates);

struct TaskCardSet {
    ws::SessionId session;
    std::vector<TaskCard> cards;  // session queue order
    std::vector<const TaskCard*> forRole(std::string_view role) const;
    std::string text() const;
};
// Loads the session, each task's attempts (journal and provider ledger links) and candidates, one snapshot at a time.
// Errors: orch.session.not_found, orch.session.corrupt, cand.*, ws.store.*.
Result<TaskCardSet> roleTaskCardsFor(ws::WorkspaceService& service, const ws::SessionId& session);

}  // namespace mg::orch
