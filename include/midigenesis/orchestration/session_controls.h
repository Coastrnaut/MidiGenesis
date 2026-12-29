#pragma once
// Session controls (MG-459). Contract: specs/459-mg-459-session-controls/contracts/session-controls.md.
// One place for the person's run controls of a durable song session - start, pause, resume, cancel and save & close -
// and the truthful state they act on: the session status, the pause phase, whether the run was started, the actual
// task counts by MG-357 state, the requests waiting for the person's decision, and for every control whether it is
// available now and, when not, why. Every control is the person's and goes through the existing authority: start
// records a durable run start (guided and collaborative: after the plan approval and, for collaborative, the
// milestones; autonomous: the MG-369 explicit start with the limits of the current MG-458 policy), pause and resume are
// MG-370, cancel is MG-371, save & close pauses new work, saves a close checkpoint of the session branch and records what
// was open. Reopening runs the MG-357 restart rule only (running tasks become interrupted or uncertain); it never
// dispatches, queues, retries or resumes - the person resumes explicitly. admitTask() is the gate a dispatcher asks
// before starting a task. Nothing here sends provider requests. Part of mg_core: no Qt, no network.
#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/cancellation.h"
#include "midigenesis/orchestration/pause_resume.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kRunStartedEvent = "session.run_started";
inline constexpr const char* kRunStartedSchema = "mg.session.run_started/1";
inline constexpr const char* kClosedByPersonEvent = "session.closed_by_person";
inline constexpr const char* kClosedByPersonSchema = "mg.session.closed/1";
inline constexpr const char* kSessionReopenedEvent = "session.reopened";
inline constexpr const char* kSessionReopenedSchema = "mg.session.reopened/1";

enum class SessionControl { Start, Pause, Resume, Cancel, SaveClose };
inline constexpr std::size_t kSessionControlCount = 5;
std::string_view sessionControlName(SessionControl c);  // start | pause | resume | cancel | save_close

struct ControlAvailability {
    SessionControl control = SessionControl::Start;
    bool available = false;
    std::string reason;  // why not, in plain words (empty when available)
};

struct SessionControlState {
    ws::SessionId session;
    ws::SessionMode mode = ws::SessionMode::Guided;
    ws::SessionStatus status = ws::SessionStatus::Active;
    PausePhase phase = PausePhase::Running;
    bool started = false;  // a run start is recorded (autonomous: an MG-369 start record)
    std::array<std::size_t, kTaskStateCount> counts{};  // by TaskState order
    std::size_t pendingDecisions = 0;                    // unresolved requests of this session (MG-341)
    std::vector<ControlAvailability> controls;           // SessionControl order
    std::size_t count(TaskState s) const { return counts[static_cast<std::size_t>(s)]; }
    const ControlAvailability& control(SessionControl c) const { return controls[static_cast<std::size_t>(c)]; }
};
// Plain text of the actual counts, e.g. "2 queued, 1 running, 1 waiting for your approval, 3 done"; never a percentage
// or an estimated time.
std::string taskCountsText(const SessionControlState& s);
std::string sessionStatusText(const SessionControlState& s);

struct CloseReport {
    std::optional<ws::CheckpointId> checkpoint;
    std::vector<std::string> running;           // tasks still running: interrupted (or uncertain when a request may have been sent) on reopen
    std::size_t pendingDecisions = 0;
    std::array<std::size_t, kTaskStateCount> counts{};
};

struct ReopenReport {
    RecoveryReport recovery;
    SessionControlState state;
};

class SessionControls {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The services and the journal must share one store and outlive this object.
    SessionControls(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal,
                    ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Errors: orch.session.not_found, orch.session.corrupt, ws.store.*.
    Result<SessionControlState> state(const ws::SessionId& session);
    // Errors (each control): orch.controls.not_permitted (not the person), orch.controls.unavailable (with the reason of
    // state()), ws.service.read_only, and the errors of the underlying authority.
    Result<SessionControlState> start(const ws::SessionId& session, const TaskActor& actor);
    // MG-4749: records a run that is going already and was not started here (the AI song flow, the Session tab), so that Pause can be
    // stored. It starts nothing, so it asks for no approved plan.
    Result<SessionControlState> noteRun(const ws::SessionId& session, const TaskActor& actor);
    Result<SessionControlState> pause(const ws::SessionId& session, const TaskActor& actor, std::string reason = "paused by the person");
    // MG-5313: `asksModel`: can the run that goes on ask a model? Then ws.store.part_read refuses it before anything is written, when the
    // records of the session can be read only in part. Whoever can't tell says yes.
    Result<SessionControlState> resume(const ws::SessionId& session, const TaskActor& actor, bool asksModel);
    Status readWhole(const ws::SessionId& session) const;  // MG-5313: sessionReadWhole for this song
    Result<SessionControlState> cancel(const ws::SessionId& session, const TaskActor& actor, std::string reason = "cancelled by the person");
    Result<CloseReport> saveAndClose(const ws::SessionId& session, const TaskActor& actor);
    // After the project is opened again: the MG-357 restart rule only. Never dispatches. Idempotent.
    Result<ReopenReport> reopen(const ws::SessionId& session);
    // The dispatcher's gate before starting a task: run started, not pausing/paused, not interrupted, not cancelled.
    // Errors: orch.controls.not_started, orch.pause.pending, orch.pause.paused, orch.session.interrupted,
    // orch.cancel.cancelled, orch.session.closed.
    Status admitTask(const ws::TaskId& task);
    CancellationSignal& signal() { return signal_; }

private:
    ws::UtcTime now() const;
    Status requireAvailable(const SessionControlState& s, SessionControl c) const;
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::RequestJournal* journal_;
    ws::IdGenerator* ids_;
    Clock clock_;
    CancellationSignal signal_;
};

}  // namespace mg::orch
