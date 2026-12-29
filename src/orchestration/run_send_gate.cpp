// Run send gate (MG-4749). See include/midigenesis/orchestration/run_send_gate.h.
#include "midigenesis/orchestration/run_send_gate.h"

#include <chrono>
#include <string_view>

#include "midigenesis/orchestration/cancellation.h"
#include "midigenesis/orchestration/pause_resume.h"

namespace mg::orch {

Status storedRunStatus(ws::WorkspaceStore& store, const ws::SessionId& session) {
    auto reader = store.read();
    if (!reader.ok()) return reader.error();
    auto row = reader.value()->session(session);
    if (!row.ok()) return row.error();
    if (!row.value()) return Status::fail("orch.session.not_found", "no session " + session.str());
    auto events = reader.value()->eventsFor(session.str());
    if (!events.ok()) return events.error();
    bool pausing = false;
    for (const auto& e : events.value()) {
        const std::string_view kind = e.kind;
        if (kind == kCancelRecordEvent) return Status::fail("orch.cancel.cancelled", "the session was cancelled");
        if (kind == kPauseRequestedEvent) pausing = true;
        if (kind == kPauseSettledEvent || kind == kResumedEvent) pausing = false;
    }
    switch (row.value()->status) {
        case ws::SessionStatus::Cancelled: return Status::fail("orch.cancel.cancelled", "the session was cancelled");
        case ws::SessionStatus::Completed: return Status::fail("orch.session.closed", "the session is closed");
        case ws::SessionStatus::Interrupted: return Status::fail("orch.session.interrupted", "the session was interrupted");
        case ws::SessionStatus::Paused: return Status::fail("orch.pause.paused", "the session is paused");
        case ws::SessionStatus::Active: break;
    }
    if (pausing) return Status::fail("orch.pause.pending", "a pause is pending");
    return reader.value()->whole();  // MG-5313: a cancel or a pause may stand in the part that wasn't read
}

bool runMayWait(const Error& e) {
    return e.code == "orch.pause.pending" || e.code == "orch.pause.paused" || e.code == kRunWaitsForSaveCode;  // MG-4707
}

RunSendGate::RunSendGate(StatusReader stored, std::function<void()> onChange, std::function<void()> onRefused)
    : stored_(std::move(stored)), onChange_(std::move(onChange)), onRefused_(std::move(onRefused)) {}

Status RunSendGate::pass(bool send, bool wait, bool saveHolds) {
    constexpr auto kLookAgain = std::chrono::milliseconds(500);  // a stored pause may be lifted without resume() here
    bool told = false;
    std::unique_lock lock(m_);
    const auto tell = [&](const std::function<void()>& f) {
        lock.unlock();
        if (f) f();
        lock.lock();
    };
    for (;;) {
        if (stopped_) return Status::fail(kRunStoppedCode, "the run was stopped; nothing was sent");
        bool hold = paused_;
        if (!hold && stored_) {
            lock.unlock();
            const Status st = stored_();
            lock.lock();
            if (stopped_) continue;
            if (!st.ok() && !runMayWait(st.error())) {
                refusal_ = st.error();
                stopped_ = true;
                tell(onRefused_);
                return st;
            }
            forSave_ = !st.ok() && st.error().code == kRunWaitsForSaveCode;
            hold = paused_ || (!st.ok() && (saveHolds || !forSave_));
        }
        if (!hold) {
            if (send) ++inFlight_;
            waiting_ = false;
            if (told) tell(onChange_);
            return okStatus();
        }
        if (!wait) return Status::fail("orch.pause.paused", "the run is paused");
        waiting_ = true;
        if (!told) {
            told = true;
            tell(onChange_);
            continue;  // the state may have changed meanwhile
        }
        wake_.wait_for(lock, kLookAgain);
    }
}

void RunSendGate::endSend() {
    bool tell = false;
    {
        std::lock_guard lock(m_);
        --inFlight_;
        tell = paused_;
    }
    if (tell && onChange_) onChange_();
}

ai::SendAnswer GatedRequest::ask(ai::SendAsk what) {
    leave();
    if (what == ai::SendAsk::Waits) return gate_->stopped() ? ai::SendAnswer::No : ai::SendAnswer::Yes;
    const Status st = gate_->beginSend(what == ai::SendAsk::WhenAllowed);
    underWay_ = st.ok();
    return st.ok() ? ai::SendAnswer::Yes : runMayWait(st.error()) ? ai::SendAnswer::Wait : ai::SendAnswer::No;
}

void GatedRequest::leave() {
    if (underWay_) gate_->endSend();
    underWay_ = false;
}

void RunSendGate::pause() {
    std::lock_guard lock(m_);
    paused_ = true;
}

void RunSendGate::resume() {
    {
        std::lock_guard lock(m_);
        paused_ = waiting_ = false;
    }
    wake_.notify_all();
}

void RunSendGate::stop() {
    {
        std::lock_guard lock(m_);
        stopped_ = true;
    }
    wake_.notify_all();
}

bool RunSendGate::paused() const {
    std::lock_guard lock(m_);
    return paused_ || waiting_;
}

bool RunSendGate::waitsForSave() const {
    std::lock_guard lock(m_);
    return waiting_ && forSave_ && !paused_;
}

bool RunSendGate::stopped() const {
    std::lock_guard lock(m_);
    return stopped_;
}

bool RunSendGate::inFlight() const {
    std::lock_guard lock(m_);
    return inFlight_ > 0;
}

std::optional<Error> RunSendGate::refusal() const {
    std::lock_guard lock(m_);
    return refusal_;
}

}  // namespace mg::orch
