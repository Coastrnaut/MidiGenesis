#include "midigenesis/workspace/startup_recovery.h"

#include <algorithm>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/plan_bridge.h"

// Startup recovery (MG-346). Contract: specs/346-mg-346-startup-recovery/contracts/startup-recovery.md.
namespace mg::ws {

std::string_view sessionConditionName(SessionCondition c) {
    switch (c) {
        case SessionCondition::Clean: return "clean";
        case SessionCondition::Interrupted: return "interrupted";
        case SessionCondition::Dirty: return "dirty";
    }
    return "dirty";
}

std::string_view recoveryActionName(RecoveryAction a) {
    switch (a) {
        case RecoveryAction::Recover: return "recover";
        case RecoveryAction::OpenReadOnly: return "open_read_only";
        case RecoveryAction::Export: return "export";
    }
    return "recover";
}

std::string_view draftAgeClassName(DraftAgeClass c) {
    switch (c) {
        case DraftAgeClass::Newer: return "newer";
        case DraftAgeClass::Older: return "older";
        case DraftAgeClass::Same: return "same";
    }
    return "same";
}

namespace {
bool unfinished(SessionStatus s) {
    return s == SessionStatus::Active || s == SessionStatus::Paused || s == SessionStatus::Interrupted;
}
// MG-560 (finding F2): plain request sessions (MG-339..341 journal-only sessions, policy without the mg.session/1
// schema) are not orchestration sessions and are not loaded through the MG-359 service. A policy that is not a JSON
// object, or that names the orchestration schema, is treated as an orchestration session so that damage is reported.
bool orchestrationPolicy(const std::string& policy) {
    auto j = Json::parse(policy);
    if (!j.ok() || !j.value().isObject()) return true;
    const Json& schema = j.value()["schema"];
    return schema.isString() && schema.asString() == orch::kSessionPolicySchema;
}
bool resumable(orch::TaskState s) {
    using orch::TaskState;
    return s == TaskState::Running || s == TaskState::Interrupted || s == TaskState::Uncertain || s == TaskState::Ready ||
           s == TaskState::Queued;
}
// MG-551 follow-up: the known head is reused only while the branch still names exactly that version (id and token of the
// stored version record; one record lookup, no content read).
bool stillHead(WorkspaceService& service, std::string_view branch, const Snapshot& known) {
    auto h = service.history(branch, 1);
    return h.ok() && h->size() == 1 && h->front().record.id == known.revision.id && h->front().token == known.token;
}
}  // namespace

Result<RecoveryScan> scanRecovery(WorkspaceService& service, std::string_view branch, const Snapshot* knownHead) {
    RecoveryScan s;
    std::size_t inFlight = 0;
    if (knownHead && stillHead(service, branch, *knownHead)) {
        s.head = *knownHead;
    } else {
        auto head = service.snapshot(branch);
        if (!head.ok()) return head.error();
        s.head = std::move(head).take();
    }
    {
        auto reader = service.store().read();
        if (!reader.ok()) return reader.error();
        auto cp = reader.value()->latestCheckpoint(s.head.branch.id);
        if (!cp.ok()) return cp.error();
        if (cp.value()) s.checkpoint = CheckpointInfo{*cp.value(), std::nullopt};
    }
    std::optional<Error> unchecked;  // MG-4743: a failed look at the drafts is said with its reason; a draft that can't be read is named by the window
    if (s.checkpoint && s.checkpoint->record.draftHash) {  // drafts that can't be read never stop the scan (MG-4387)
        if (auto draft = service.draftOf(s.checkpoint->record); draft.ok()) s.checkpoint->draft = std::move(draft).take();
        else if (!isDamageCode(draft.error().code)) unchecked = draft.error();
    }
    // MG-2454: the saved score's time apart from the draft's, and the draft items with the checkpoint they come from.
    s.headTime = s.head.revision.createdAt;
    if (s.checkpoint) {
        const UtcTime at = s.checkpoint->record.createdAt;
        const std::int64_t seconds = (at.ms - s.headTime.ms) / 1000;  // truncated toward zero
        s.draftAge = DraftAge{seconds > 0 ? DraftAgeClass::Newer : seconds < 0 ? DraftAgeClass::Older : DraftAgeClass::Same, seconds, at};
        // MG-4387: not always those of the newest checkpoint. MG-4743: when they can't be checked, none is listed and the scan goes on.
        if (const auto stored = storedDrafts(service, branch); !stored.ok()) unchecked = stored.error();
        else
            for (const auto& [key, text] : stored.value().bundle.all()) {
                if (s.restoredItems.size() == kRecoveryListLimit) break;
                s.restoredItems.push_back(RestoredItem{key, stored.value().record->id, stored.value().record->createdAt});
            }
    }

    // Sessions and tasks (read-only loads through the MG-359 service).
    orch::SessionService sessions(service.store());
    auto list = sessions.list();
    if (!list.ok()) return list.error();
    std::optional<orch::SessionView> latestUnfinished;
    std::vector<std::string> unreadable;
    for (const auto& rec : list.value()) {
        if (!unfinished(rec.status)) continue;
        if (!orchestrationPolicy(rec.policy)) continue;  // MG-560: a plain request session has no lifecycle to load
        auto view = sessions.load(rec.id);
        if (!view.ok()) {  // reported, never repaired or deleted here; the rest of the workspace still recovers
            unreadable.push_back(view.error().code);
            continue;
        }
        for (const auto& t : view->tasks) {
            if (t.state == orch::TaskState::Running && rec.status != SessionStatus::Interrupted) s.activeTasks.push_back(t.record);
            else if (t.state == orch::TaskState::Interrupted || t.state == orch::TaskState::Uncertain)
                s.interruptedTasks.push_back(t.record);
        }
        if (!latestUnfinished || rec.createdAt.ms >= latestUnfinished->record.createdAt.ms) latestUnfinished = std::move(view).take();
    }
    if (latestUnfinished)
        for (const auto& t : latestUnfinished->tasks)  // queue order
            if (resumable(t.state)) {
                s.nextTask = t.record;
                break;
            }
    {
        auto reader = service.store().read();
        if (!reader.ok()) return reader.error();
        auto p = reader.value()->proposals(ProposalStatus::Pending, kRecoveryListLimit);
        if (!p.ok()) return p.error();
        s.pendingProposals = std::move(p).take();
        // MG-558: a request still marked dispatched at open time whose task is still running. Under the project lock no
        // other process can hold it, so it was left in flight by a process that stopped (also in workspaces written
        // without studio checkpoints). A graceful close (MG-345) has already moved such a task to uncertain or
        // interrupted; that case stays "interrupted".
        auto attempts = reader.value()->attempts(std::nullopt, 100000);
        if (!attempts.ok()) return attempts.error();
        for (const auto& a : attempts.value()) {
            if (a.state != DispatchState::Dispatched) continue;
            auto task = reader.value()->task(a.task);
            if (!task.ok()) return task.error();
            if (task.value() && task.value()->status == TaskStatus::Running) ++inFlight;
        }
    }
    RequestJournal journal(service.store());
    auto d = journal.pendingDecisions(kRecoveryListLimit);
    if (!d.ok()) return d.error();
    s.pendingDecisions = std::move(d).take();

    // Classification from durable markers only.
    if (!s.activeTasks.empty()) s.reasons.push_back("tasks were left running: the studio did not close normally");
    if (!s.checkpoint) {
        s.reasons.push_back("no close record exists yet (a workspace created before checkpoints or never closed by the studio)");
    } else if (s.checkpoint->record.reason != CheckpointReason::Close) {
        s.reasons.push_back("the last session did not record a normal close");
    } else if (s.checkpoint->record.revision != s.head.revision.id) {
        s.reasons.push_back("versions were stored after the last normal close");
    }
    if (inFlight > 0)
        s.reasons.push_back(std::to_string(inFlight) +
                            " request(s) were in flight when the program stopped; Recover marks them uncertain for your decision");
    const bool dirty = inFlight > 0 || !s.activeTasks.empty() ||
                       (s.checkpoint && (s.checkpoint->record.reason != CheckpointReason::Close ||
                                         s.checkpoint->record.revision != s.head.revision.id));
    if (dirty) s.condition = SessionCondition::Dirty;
    else if (!s.interruptedTasks.empty()) {
        s.condition = SessionCondition::Interrupted;
        s.reasons.push_back(std::to_string(s.interruptedTasks.size()) +
                            " task(s) were interrupted and wait for your Resume; nothing runs until you choose");
    }
    if (unchecked) s.reasons.push_back("the saved drafts could not be checked (" + unchecked->message + ")");
    s.unreadableSessions = unreadable;
    for (const auto& code : unreadable) s.reasons.push_back("an orchestration session could not be read (" + code + ")");
    if (!s.pendingDecisions.empty())
        s.reasons.push_back(std::to_string(s.pendingDecisions.size()) +
                            " request(s) need your decision; nothing is resent automatically");
    s.actions = {RecoveryAction::Recover, RecoveryAction::OpenReadOnly, RecoveryAction::Export};
    return s;
}

Result<RecoveryScan> recoverSession(WorkspaceService& service, RequestJournal& journal, std::string_view branch,
                                    const Snapshot* knownHead) {
    if (service.readOnly()) return Result<RecoveryScan>::fail("ws.service.read_only", "the workspace is open read-only");
    auto r = journal.recover();  // dispatched attempts without a result become uncertain; never dispatches
    if (!r.ok()) return r.error();
    orch::SessionService sessions(service.store());
    auto list = sessions.list();
    if (!list.ok()) return list.error();
    for (const auto& rec : list.value()) {
        // running -> interrupted / uncertain; never dispatches. A session that cannot be read is left untouched and
        // reported by the scan below. MG-4603 T014 (FR-004): every session, not only Active or Paused ones, so a task
        // left Running is never kept Running for ever; recoverAfterRestart changes the status of Active and Paused
        // sessions only.
        (void)sessions.recoverAfterRestart(rec.id);
    }
    return scanRecovery(service, branch, knownHead);
}

}  // namespace mg::ws
