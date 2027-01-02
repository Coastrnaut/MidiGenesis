#pragma once
// Resume routing (MG-494). Contract: specs/494-mg-494-resume-retry-routing/contracts/resume-routing.md.
// What the person sees and decides when a project with unfinished provider work is reopened (autocreator.md section 6:
// "show pending tasks, provider configuration issues and user Resume action; do not send automatically"):
// - resumeOverview: a read-only list of every unresolved request (MG-341: never sent, unknown, response incomplete),
//   every pending provider pause (MG-493) and every interrupted durable tool loop (MG-494), each with the choices that
//   the owning authority offers. It never sends, retries or writes.
// - ResumeRouter::switchProvider: the person moves an unfinished task to another provider profile (or offline) through
//   the MG-360 assignment history. Refused for agents, for the same profile, without the host's confirmation that the
//   MG-486 consent check for the new provider succeeded (not needed for offline), and while the task still has a
//   request or loop turn whose outcome is unknown (that one may already have been charged; the person decides it
//   first). Nothing is sent; the next request of the task uses the new profile.
// Unknown requests are retried or abandoned through RequestJournal::resolve / RetryPolicy::explicitRetry, pauses through
// ProviderPauseLog::resolve, loop turns through ws::resolveUnknownTurn, budgets renewed through
// ProviderBudgetLedger::renewSession - each the single authority for its record. Part of mg_core: no Qt, no network.
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

enum class ResumeItemKind { Request, Pause, ToolLoop };
std::string_view resumeItemKindName(ResumeItemKind k);  // request | pause | tool_loop

struct ResumeItem {
    ResumeItemKind kind = ResumeItemKind::Request;
    std::optional<ws::TaskId> task;  // requests and loops
    std::string id;                  // attempt id, provider attempt id, or loop id
    std::string state;               // never_sent | unknown | response_incomplete | rate_limited | ... | decision_needed | in_progress
    bool billable = true;
    std::vector<std::string> choices;  // e.g. retry, abandon, send, wait_and_retry, continue_offline, switch_provider, cancel, resume
    std::string explanation;           // fixed text: what happened and whether a charge may already have occurred
};

struct ResumeOverview {
    std::vector<ResumeItem> items;  // requests (oldest first), then pauses, then loops
};

// Read-only. Errors: ws.store.*, ws.toolloop.integrity.
Result<ResumeOverview> resumeOverview(ws::WorkspaceStore& store);

// MG-4854: a checked switch that is not stored yet.
struct PreparedSwitch {
    ws::TaskId task;
    std::uint32_t expectedVersion = 0;
    TaskAssignment next;
    std::string reason;
};

class ResumeRouter {
public:
    using Clock = std::function<ws::UtcTime()>;
    explicit ResumeRouter(ws::WorkspaceStore& store, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Errors: orch.resume.not_permitted, orch.resume.same_profile, orch.resume.consent, orch.resume.unresolved, and the
    // MG-360 assignment errors (orch.assign.profile, orch.assign.role_offline_only, orch.assign.state, ...).
    Result<AssignmentRecord> switchProvider(const ws::TaskId& task, std::string targetProfile, bool consentConfirmed, const ws::Actor& actor);
    // MG-4854: the checks of switchProvider without a write (same errors, before those of the assignment itself).
    Result<PreparedSwitch> prepareSwitch(const ws::TaskId& task, std::string targetProfile, bool consentConfirmed, const ws::Actor& actor);

private:
    ws::WorkspaceStore* store_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
