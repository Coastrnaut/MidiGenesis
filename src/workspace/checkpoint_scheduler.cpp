#include "midigenesis/workspace/checkpoint_scheduler.h"

#include "midigenesis/workspace/damage_context.h"

// Periodic checkpoint (MG-343). Contract: specs/343-mg-343-periodic-checkpoint/contracts/checkpoint-scheduler.md.
namespace mg::ws {

Status validateCheckpointOptions(const CheckpointOptions& o) {
    if (o.intervalMs < kMinCheckpointIntervalMs || o.intervalMs > kMaxCheckpointIntervalMs)
        return Status::fail("ws.checkpoint.options", "the checkpoint interval must be between 2 and 60 seconds");
    return okStatus();
}

bool isReservedOutcomeKey(std::string_view key) {
    for (std::string_view p : {"candidate.", "proposal.", "result."})
        if (key.substr(0, p.size()) == p) return true;
    return false;
}

Result<CheckpointScheduler> CheckpointScheduler::create(WorkspaceService& service, std::string branch, SaveTracker* tracker,
                                                        CheckpointOptions options, std::int64_t nowMs) {
    if (auto st = validateCheckpointOptions(options); !st) return st.error();
    bool keysRemoved = false;
    auto b = draftsToExtend(service, branch, &keysRemoved);
    CheckpointScheduler s(service, std::move(branch), tracker, options);
    s.baseMs_ = nowMs;
    if (b.ok()) {
        s.bundle_ = std::move(b).take();
        s.view_.dirty = keysRemoved && !service.readOnly();  // MG-5023: the next checkpoint stores the drafts without the key
        return s;
    }
    s.heldBack_ = b.error();
    if (isDamageCode(b.error().code))
        if (auto older = latestDrafts(service, s.branch_); older.ok()) s.older_ = std::move(older).take();
    return s;
}

void CheckpointScheduler::holdBack(Error why) {
    heldBack_ = std::move(why);
    bundle_ = DraftBundle{};
    older_ = DraftBundle{};
}

Result<std::optional<std::string>> CheckpointScheduler::recordText() {
    using R = Result<std::optional<std::string>>;
    if (!heldBack_) return R(bundle_.dump());
    if (auto stored = draftsToExtend(*service_, branch_); stored.ok()) {
        for (const auto& [key, text] : bundle_.all())
            if (auto s = stored->set(key, text); !s.ok()) return s.error();
        return R(stored->dump());
    }
    return typedText(bundle_) ? R(bundle_.dump()) : R(std::optional<std::string>{});
}

Status CheckpointScheduler::setDraft(std::string key, std::string text) {
    if (isReservedOutcomeKey(key))
        return Status::fail("ws.checkpoint.kind", "AI results are saved when they arrive, never by the checkpoint timer");
    if (auto cur = draft(key); cur && *cur == text) return okStatus();
    if (auto st = draftHoldsNoKey(key, text); !st) return st;  // MG-5023: whichever way it comes; the last draft without a key stays
    if (auto st = bundle_.set(std::move(key), std::move(text)); !st) return st;
    view_.dirty = true;
    return okStatus();
}

void CheckpointScheduler::eraseDraft(std::string_view key) {
    if (!bundle_.get(key)) return;
    bundle_.erase(key);
    view_.dirty = true;
}

std::optional<std::string> CheckpointScheduler::draft(std::string_view key) const {
    auto text = bundle_.get(key);
    return text ? text : older_.get(key);
}

std::optional<std::int64_t> CheckpointScheduler::nextDue() const {
    if (!view_.dirty) return std::nullopt;
    return view_.lastAttemptMs.value_or(baseMs_) + options_.intervalMs;
}

Result<CheckpointRecord> CheckpointScheduler::write(CheckpointReason reason, std::int64_t nowMs) {
    view_.lastAttemptMs = nowMs;
    auto text = recordText();
    auto r = text.ok() ? service_->checkpoint(branch_, reason, std::move(text).take(), Actor::user(), options_.session)  // MG-2181
                       : Result<CheckpointRecord>(text.error());
    if (!r.ok()) {
        ++view_.failures;
        view_.error = r.error();
        if (tracker_ && r.error().code != "ws.service.read_only") tracker_->failed(r.error());
        return r.error();
    }
    ++view_.checkpoints;
    view_.dirty = false;
    // A failure this scheduler reported is resolved by this successful write; a failure of manual edits is not ours.
    if (view_.error && tracker_) {
        const SaveView sv = tracker_->view();
        if (sv.error && sv.error->code == view_.error->code && sv.error->message == view_.error->message) tracker_->clearFailure();
    }
    view_.error.reset();
    view_.last = r.value();
    return r;
}

Result<std::optional<CheckpointRecord>> CheckpointScheduler::tick(std::int64_t nowMs) {
    auto due = nextDue();
    if (!due || nowMs < *due) return std::optional<CheckpointRecord>{};
    auto r = write(CheckpointReason::Timer, nowMs);
    if (!r.ok()) return r.error();
    return std::optional<CheckpointRecord>(std::move(r).take());
}

Result<CheckpointRecord> CheckpointScheduler::stage(std::int64_t nowMs) { return write(CheckpointReason::Stage, nowMs); }
Result<CheckpointRecord> CheckpointScheduler::close(std::int64_t nowMs) { return write(CheckpointReason::Close, nowMs); }
Result<CheckpointRecord> CheckpointScheduler::saveNow(std::int64_t nowMs) { return write(CheckpointReason::Manual, nowMs); }

}  // namespace mg::ws
