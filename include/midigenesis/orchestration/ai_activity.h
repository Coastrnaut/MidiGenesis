#pragma once
// AI activity view (MG-595). Contract: specs/595-mg-595-ai-activity-view/contracts/ai-activity.md.
// One read model of what the AI is doing now, built from durable records only: tasks working now (running, uncertain,
// interrupted) as MG-468 task cards, each open song session with counted progress (MG-469 task status words, "N of M
// tasks finished", never a percentage or estimate) and its MG-475 result counts, the MG-454 approval inbox, the MG-463
// cost and token view of the newest recorded budget period (estimates labelled, unknown named, never zero), and MG-594
// contextual actions without a final outcome. Every row carries a link (kind and ids) to its details. Building writes
// nothing and sends nothing; damaged records become notes. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class ActivityLinkKind { Task, Session, Approval, Cost, Action };
std::string_view activityLinkKindName(ActivityLinkKind k);  // task | session | approval | cost | action

struct ActivityLink {
    ActivityLinkKind kind = ActivityLinkKind::Session;
    std::string id;       // task id, session id, candidate record hash (approval), period label (cost), action id
    std::string session;  // owning session ("" for cost and actions without a session)
};

struct ActivityTask {
    std::string session, task, key, role, state, region, provider, model;
    bool mock = false;
    bool dispatchIntent = false;
    ActivityLink link;
    std::string text() const;  // "running - bass_specialist - bass@s02 (verse, bars 5-12) - offline (native algorithms), no model (offline)"
};

struct ActivitySession {
    std::string session, mode, status, branch, label;
    std::size_t total = 0, finished = 0, running = 0, waiting = 0, failed = 0, queued = 0, uncertain = 0, interrupted = 0;
    std::size_t accepted = 0, rejected = 0, waitingResults = 0;  // MG-475 result counts
    ActivityLink link;
    std::string progressText() const;  // "3 of 7 tasks finished (1 running, 2 waiting approval, ...)"
    std::string text() const;
};

struct ActivityApproval {
    std::string title, text;
    ActivityLink link;
};

struct ActivityCost {
    std::string label;       // budget period
    bool budgetExists = false;
    int attempts = 0, openAttempts = 0, uncertainAttempts = 0, unknownCostAttempts = 0;
    std::int64_t requests = 0, inputTokens = 0, outputTokens = 0, knownCostMicros = 0;
    std::string currency;
    std::string totals;  // MG-463 totalsText (says "lower bound" with unknown costs)
    ActivityLink link;
    std::string text() const;  // always labels cost as an estimate from recorded attempts
};

struct ActivityAction {
    std::string id, label, state, stateText;
    ActivityLink link;
};

struct AiActivity {
    std::vector<ActivityTask> now;
    std::vector<ActivitySession> sessions;  // open sessions with at least one unfinished task
    std::size_t settledSessions = 0;        // open sessions whose every task is finished (counted, not listed)
    std::vector<ActivityApproval> approvals;
    std::optional<ActivityCost> cost;  // nullopt = nothing recorded in the provider ledger
    std::vector<ActivityAction> actions;
    std::vector<std::string> notes;  // records that could not be read, with the reason
    bool empty() const;
    std::string summary() const;  // short, e.g. "1 working, 2 to approve" or "idle"
    std::string text() const;     // every section as text
};

// Reads only. Errors: ws.store.* (a damaged session or record is reported in notes instead).
Result<AiActivity> buildAiActivity(ws::WorkspaceService& song, SessionService& sessions, const std::vector<std::string>& configuredLabels = {});

}  // namespace mg::orch
