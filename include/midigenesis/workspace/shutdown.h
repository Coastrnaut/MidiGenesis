#pragma once
// Graceful shutdown (MG-345). Contract: specs/345-mg-345-graceful-shutdown/contracts/shutdown.md; decision:
// autocreator.md section 5 item 4 ("checkpoint ... plus stage transitions and close"; "cancel stops new dispatch and
// preserves prior completed results; late in-flight responses handled explicitly").
// gracefulShutdown() runs, in this order, on the thread that owns the store:
//   1. stopDispatch (the host's hook: cancels queued provider work; requests already sent are not waited for and are
//      classified on reopen by MG-341 - nothing is resent);
//   2. the pending manual edit is stored (MG-342 flush); a workspace refusal is reported but does not block the close,
//      unless the host asks to stop there (MG-3934: the studio's window stays open once, so that the person reads which
//      edits were taken back; nothing after step 2 has then run, and the next close finds no waiting edit).
//      MG-4370: edits that are still unsaved after this last try are handed to the hook keepUnsaved. A close is never
//      recorded as normal while an unsaved edit is kept nowhere;
//   3. for every orchestration session, the MG-357 restart rule recorded by the MG-359 session service: running tasks
//      become interrupted, or uncertain when a dispatch intent was recorded; active/paused sessions with moved tasks
//      become interrupted; queued tasks, finished tasks and received results are untouched;
//   4. only when 2 and 3 succeeded: the close checkpoint with the current drafts (MG-343). A close checkpoint at the
//      stored head is what startup recovery (MG-346) reads as "closed normally".
// Nothing is ever deleted and nothing is sent. A failure is reported (clean = false) and leaves every record as it was,
// so recovery stays available. A read-only opener (second instance) writes nothing and is never clean, so closing it
// can never mark another instance's session closed. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct ShutdownInputs {
    WorkspaceService* service = nullptr;         // required
    EditAutosave* autosave = nullptr;            // optional (no manual edits pending)
    CheckpointScheduler* checkpoints = nullptr;  // optional: without it there is no close checkpoint (never clean)
    std::function<void()> stopDispatch;          // optional; called first
    bool stopWhenTakenBack = false;              // MG-3934: a refused edit ends the sequence after step 2 (not clean)
    // MG-4370: keeps the edits that are still unsaved (EditAutosave::hasPending) where the next open finds them. Called at
    // most once, and never when the sequence ended at stopWhenTakenBack. Missing or failed: the close is not recorded.
    std::function<Status()> keepUnsaved;
};

struct ShutdownReport {
    bool clean = false;     // every step succeeded and the close checkpoint was written
    bool readOnly = false;  // nothing was written (read-only opener)
    std::optional<FlushResult> edits;
    bool editsKept = false;  // MG-4370: edits are not saved, but kept for the next open
    std::vector<std::pair<TaskId, orch::TaskState>> moved;
    std::vector<SessionId> sessionsInterrupted;
    std::optional<CheckpointRecord> closeCheckpoint;
    std::vector<Error> failures;  // in step order; a refused edit is listed but does not block the close
};

ShutdownReport gracefulShutdown(const ShutdownInputs& in, std::int64_t nowMs);
// One plain sentence for the studio: what was kept, what was interrupted, what failed (reasons and counts only).
std::string describeShutdown(const ShutdownReport& r);

}  // namespace mg::ws
