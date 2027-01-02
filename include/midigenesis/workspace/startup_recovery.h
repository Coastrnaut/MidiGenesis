#pragma once
// Startup recovery (MG-346). Contract: specs/346-mg-346-startup-recovery/contracts/startup-recovery.md; decision:
// autocreator.md section 5 items 4-5 ("resume from committed boundary, no automatic network on reopen"; "recovery
// browser offers inspect, resume, restore as new workspace, export; no destructive default") and section 6 ("on
// project reopen, show pending tasks ... and user Resume action; do not send automatically").
// - scanRecovery() is read-only and takes no provider, transport or network object. It classifies the previous session
//   from durable records only:
//     dirty        tasks of an active or paused session were left running, or the latest checkpoint is not a close
//                  checkpoint (MG-343 writes a stage checkpoint at session start, MG-345 the close checkpoint), or the
//                  close checkpoint does not name the current head (versions stored after the close);
//                  or (MG-558) a request is still marked dispatched (in flight) while its task is still running: under
//                  the project lock it can only have been left by a process that stopped, also in workspaces written
//                  without studio checkpoints (a graceful close already moved such tasks, which stays interrupted);
//     interrupted  not dirty, and an unfinished session has interrupted or uncertain tasks waiting for Resume;
//     clean        otherwise (also a workspace without any checkpoint, with a note).
//   It reports the stored head, the latest checkpoint with its drafts, active and interrupted tasks, the next task,
//   pending proposals and the MG-341 pending request decisions.
// - recoverSession() is the person's Recover: RequestJournal::recover() (dispatched attempts without a result become
//   uncertain, MG-339) and the MG-357 restart rule for every active or paused session (MG-359), then a fresh scan. It
//   never sends, resumes or deletes anything.
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

enum class SessionCondition { Clean, Interrupted, Dirty };
std::string_view sessionConditionName(SessionCondition c);  // clean | interrupted | dirty
enum class RecoveryAction { Recover, OpenReadOnly, Export };
std::string_view recoveryActionName(RecoveryAction a);  // recover | open_read_only | export

inline constexpr std::size_t kRecoveryListLimit = 200;

// MG-2454 (extends MG-343; contract specs/2454-mg-2454-extends-mg-343-periodic-checkpoint/contracts/recovery-times.md):
// the recovered draft's age against the saved score, and each draft item with the checkpoint it came from.
enum class DraftAgeClass { Newer, Older, Same };
std::string_view draftAgeClassName(DraftAgeClass c);  // newer | older | same
struct DraftAge {
    DraftAgeClass cls = DraftAgeClass::Same;
    std::int64_t seconds = 0;  // checkpoint time minus head time, whole seconds, truncated toward zero
    UtcTime draftTime;         // the latest checkpoint's creation time
};
struct RestoredItem {
    std::string key;  // draft key (never the draft text)
    CheckpointId checkpoint;
    UtcTime time;     // that checkpoint's creation time
};

struct RecoveryScan {
    SessionCondition condition = SessionCondition::Clean;
    std::vector<std::string> reasons;              // plain sentences, no paths
    Snapshot head;                                 // the committed boundary to resume from
    std::optional<CheckpointInfo> checkpoint;      // latest checkpoint of the branch (its drafts when they can be read)
    std::vector<TaskRecord> activeTasks;           // running tasks of active or paused sessions
    std::vector<TaskRecord> interruptedTasks;      // interrupted or uncertain tasks of unfinished sessions
    std::optional<TaskRecord> nextTask;            // first unfinished task of the most recent unfinished session
    std::vector<ProposalRecord> pendingProposals;  // waiting for the person's review
    std::vector<PendingDecision> pendingDecisions; // MG-341 never_sent / unknown / response_incomplete requests
    std::vector<RecoveryAction> actions;           // recover, open_read_only, export (recover first)
    // MG-2454: the saved score's stored time (head version), the draft's age against it (only with a checkpoint) and the
    // draft keys of storedDrafts (MG-4387: the newest checkpoint with drafts that can be read) with that checkpoint's id
    // and time (sorted key order, at most kRecoveryListLimit). Keys and times only, never draft text or paths.
    UtcTime headTime;
    std::optional<DraftAge> draftAge;
    std::vector<RestoredItem> restoredItems;
    std::vector<std::string> unreadableSessions;  // MG-3054: the error codes of sessions that can't be read (also in `reasons`)
    bool needsAttention() const { return condition == SessionCondition::Dirty || !pendingDecisions.empty(); }
};

// Read-only. Errors: ws.service.branch, ws.blob.*, ws.envelope.*, orch.session.*, ws.store.*.
// MG-551 follow-up (1M-note open): `knownHead` is the branch head the caller already read and verified in this session
// (the open's DocumentBridge head). While the branch still points at that version (checked against the stored version
// record, no content read) it is reported as is instead of being read and decoded a second time; when the branch moved
// the head is read as before. Null: the head is always read.
Result<RecoveryScan> scanRecovery(WorkspaceService& service, std::string_view branch = "main", const Snapshot* knownHead = nullptr);
// The person's Recover. Its marks never move a branch head, so a `knownHead` is reused by the closing scan under the
// same rule. Errors: ws.service.read_only, ws.store.*, orch.*.
Result<RecoveryScan> recoverSession(WorkspaceService& service, RequestJournal& journal, std::string_view branch = "main",
                                    const Snapshot* knownHead = nullptr);

}  // namespace mg::ws
