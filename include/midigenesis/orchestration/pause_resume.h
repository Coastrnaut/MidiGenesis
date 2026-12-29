#pragma once
// Pause and resume (MG-370). Contract: specs/370-mg-370-pause-and-resume/contracts/pause-resume.md.
// The person's pause takes effect at once for new work: no task starts and no request is admitted; pending jobs are
// cancelled (ready tasks go back to the queue, recorded-but-never-sent requests are abandoned through the MG-341
// person's resolution, so nothing was charged). Running tasks finish their current atomic step (their next lifecycle
// move); when none is running the session becomes paused (MG-359) and a checkpoint of its branch is saved. Resume
// continues from the durable records: completed tasks are never run again, interrupted tasks are queued by the person's
// MG-357 resume move, and uncertain tasks and unknown or incomplete requests are left untouched for the person's MG-341
// decision. Every step is an append-only event (subject = session). Nothing here sends, queues or retries provider
// work. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kPauseRequestedEvent = "session.pause_requested";
inline constexpr const char* kPauseSettledEvent = "session.pause_settled";
inline constexpr const char* kResumedEvent = "session.resumed";
inline constexpr const char* kPauseRequestSchema = "mg.pause.request/1";
inline constexpr const char* kPauseSettledSchema = "mg.pause.settled/1";
inline constexpr const char* kResumedSchema = "mg.pause.resumed/1";
inline constexpr std::size_t kMaxPauseReasonBytes = 2000;

enum class PausePhase { Running, Pausing, Paused };
std::string_view pausePhaseName(PausePhase p);  // running | pausing | paused

struct PauseState {
    PausePhase phase = PausePhase::Running;
    std::size_t runningTasks = 0;
    std::optional<ws::CheckpointId> checkpoint;  // set by the settle that paused the session
};

struct PauseRequestResult {
    std::vector<ws::TaskId> requeued;
    std::vector<ws::AttemptId> abandoned;
    PauseState state;
};

struct ResumePlan {
    std::optional<ws::CheckpointInfo> checkpoint;  // latest checkpoint of the session's branch
    std::vector<std::string> completed, toRun, waitingApproval, interrupted, uncertain, failed;  // plan keys
    std::vector<ws::PendingDecision> pendingDecisions;  // this session's unresolved requests (MG-341)
};

struct ResumeReport {
    std::vector<ws::TaskId> requeued;   // interrupted -> queued
    std::size_t kept = 0;               // succeeded tasks (unchanged)
    std::vector<std::string> untouched;  // uncertain tasks (plan keys)
    std::vector<ws::AttemptId> pendingRequests;  // unresolved requests left for the person
    // MG-2454: the stage checkpoint the resume wrote on the session's branch (carries the latest drafts forward), so the
    // recovery point is after the resume. Set on every successful resume.
    std::optional<ws::CheckpointId> checkpoint;
};

// MG-5313: could the session, its entries, tasks and requests be read to their end? For whatever lets a run with a model go on.
Status sessionReadWhole(ws::WorkspaceStore& store, const ws::SessionId& session);

class PauseControl {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The services and the journal must share one store and outlive the controller.
    PauseControl(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal, ws::IdGenerator& ids = ws::processIdGenerator(),
                 Clock clock = {});

    // Errors: orch.pause.not_permitted, orch.pause.reason, orch.pause.pending, orch.pause.paused, orch.session.closed,
    // orch.session.*, ws.journal.*, ws.store.*.
    Result<PauseRequestResult> requestPause(const ws::SessionId& session, const TaskActor& actor, std::string reason);
    // Pauses (with a checkpoint) once a pending request has no running task left. Idempotent; the dispatcher calls it
    // after every task move.
    Result<PauseState> settle(const ws::SessionId& session);
    Result<PauseState> state(const ws::SessionId& session);
    // Starts (queued -> ready, ready -> running) are refused while pausing or paused.
    Status checkTransition(const ws::TaskId& task, TaskState to);
    Result<TaskTransition> transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                      const TaskActor& actor, std::string reason);
    // Request admission for the session: refused while pausing (orch.pause.pending) or paused (orch.pause.paused).
    Status admit(const ws::SessionId& session);
    // admit() plus: refused while the task has an unresolved request (orch.pause.unknown_request).
    Status admitTask(const ws::TaskId& task);
    Result<ResumePlan> resumePlan(const ws::SessionId& session);
    // Errors: orch.pause.not_permitted, orch.pause.running (nothing to resume), orch.session.closed, orch.session.*. MG-5313: and
    // ws.store.part_read before anything is written, unless the run is known to use no model.
    Result<ResumeReport> resume(const ws::SessionId& session, const TaskActor& actor, bool asksModel = true);

private:
    ws::UtcTime now() const;
    Result<bool> pending(const ws::SessionId& session, Status* whole = nullptr);  // `whole`: StoreReader::whole of the reader that it used
    Status appendEvent(const ws::SessionId& session, const char* kind, const std::string& payload);
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::RequestJournal* journal_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
