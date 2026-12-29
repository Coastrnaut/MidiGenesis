#pragma once
// Run send gate (MG-4749). Contract: specs/4749-mg-4749-cancel-stops-sends/contracts/run-send-gate.md.
// One per run. Before each role, tool turn, request and repeated request the run's thread asks here: go on, wait (paused)
// or end (stopped). The person's Pause, Resume and Cancel arrive from the window's thread. When the run belongs to a saved
// session, every question also reads the session's stored status: a session that is cancelled, closed, interrupted or cannot
// be read ends the run and nothing more is sent. Thread-safe. Part of mg_core: no Qt, no network.
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

inline constexpr const char* kRunStoppedCode = "orch.run.stopped";
// MG-4707: the run waits in the gate (sends nothing) while saving the open song fails; it goes on once a save succeeds.
inline constexpr const char* kRunWaitsForSaveCode = "orch.pause.save_failing";

// What the stored records of `session` say about new work. ok: go on. orch.pause.pending, orch.pause.paused: wait for the
// person. orch.cancel.cancelled, orch.session.closed, orch.session.interrupted, orch.session.not_found and the store's own
// errors: nothing may start.
Status storedRunStatus(ws::WorkspaceStore& store, const ws::SessionId& session);
bool runMayWait(const Error& e);  // a pause, or a save that fails (MG-4707)

class RunSendGate {
public:
    using StatusReader = std::function<Status()>;
    // `stored`: called on the run's thread, without the gate's lock (empty: the run has no saved session).
    // `onChange`: the run began or ended waiting, or a request ended while the run is paused.
    // `onRefused`: the stored status ended the run (once). Both are called on the run's thread, without the lock.
    explicit RunSendGate(StatusReader stored = {}, std::function<void()> onChange = {}, std::function<void()> onRefused = {});

    // The run's thread. ok: go on; waits while the run is paused. An error: the run was stopped, nothing may start.
    Status admit() { return pass(false, true); }
    // Before a role. MG-4707: a save that fails doesn't hold it, because it may send nothing; its first request or tool turn asks again.
    Status admitRole() { return pass(false, true, false); }
    Status beginSend(bool wait = true) { return pass(true, wait); }  // admit() and one request under way, in one step
    void endSend();

    // The person.
    void pause();
    void resume();
    void stop();  // final

    bool paused() const;  // by the person here, or the run waits because the stored session is paused, or for a save
    bool waitsForSave() const;  // MG-4707: only for a save of the song (kRunWaitsForSaveCode); it goes on by itself
    bool stopped() const;
    bool inFlight() const;
    std::optional<Error> refusal() const;  // the stored status that ended the run

private:
    Status pass(bool send, bool wait, bool saveHolds = true);
    StatusReader stored_;
    std::function<void()> onChange_, onRefused_;
    mutable std::mutex m_;
    std::condition_variable wake_;
    bool paused_ = false, waiting_ = false, forSave_ = false, stopped_ = false;
    int inFlight_ = 0;
    std::optional<Error> refusal_;
};

// One request of the run, from the gate's first yes to its answer. It answers the layers that wait before they send
// (ai::StructuredRequest::askToSend), so that a request waiting for its turn never counts as under way. The run's thread only.
class GatedRequest {
public:
    explicit GatedRequest(std::shared_ptr<RunSendGate> gate) : gate_(std::move(gate)) {}
    ~GatedRequest() { leave(); }
    GatedRequest(const GatedRequest&) = delete;
    GatedRequest& operator=(const GatedRequest&) = delete;
    ai::SendAnswer ask(ai::SendAsk what);

private:
    void leave();
    std::shared_ptr<RunSendGate> gate_;
    bool underWay_ = false;
};

}  // namespace mg::orch
