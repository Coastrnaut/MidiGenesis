#include "midigenesis/workspace/autosave.h"

#include "midigenesis/core/project.h"

#include <algorithm>
#include <iterator>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/workspace/disk_fault.h"

// Manual edit autosave (MG-342). Contract: specs/342-mg-342-manual-edit-autosave/contracts/autosave.md.
// MG-547: asynchronous store on the workspace writer thread (fix of the MG-545 drag-release measurement).
// Amendment, owner decision 2026-12-01: "Separate undo steps": one version per completed edit, one transaction per batch.
namespace mg::ws {

Status validateAutosaveOptions(const AutosaveOptions& o) {
    if (o.debounceMs < 0 || o.debounceMs > kMaxAutosaveDebounceMs)
        return Status::fail("ws.autosave.options", "the autosave pause must be between 0 and 2000 ms");
    if (o.maxDelayMs < o.debounceMs || o.maxDelayMs > kMaxAutosaveMaxDelayMs)
        return Status::fail("ws.autosave.options", "the autosave maximum delay must be between the pause and 10000 ms");
    return okStatus();
}

std::string_view flushOutcomeName(FlushOutcome o) {
    switch (o) {
        case FlushOutcome::Nothing: return "nothing";
        case FlushOutcome::Committed: return "committed";
        case FlushOutcome::NoChange: return "no_change";
        case FlushOutcome::Refused: return "refused";
        case FlushOutcome::Failed: return "failed";
    }
    return "failed";
}

// Research R4: refusals are decisions of the workspace about the edit itself (a retry cannot change them); everything
// else (ws.store.*, ws.blob.*, unknown codes) is treated as a storage failure, conservatively.
bool isRefusal(const Error& e) {
    const std::string& c = e.code;
    auto starts = [&](std::string_view p) { return c.rfind(p, 0) == 0; };
    // RP-179 C07: a lock change that also changes the content, or clears a lock without the override, is refused for the
    // edit itself too (MG-1562 W-006: the song refused because of a lock is taken back).
    return c == "ws.service.stale" || c == "ws.service.locked" || c == "ws.service.lock_change_content" ||
           c == "ws.service.lock_override_required" || c == "ws.service.read_only" || c == "ws.service.not_permitted" ||
           c == "ws.service.text" || c == "ws.service.noop" || c == "ws.service.branch" || starts("ws.envelope.") ||
           starts("ws.bridge.");
}

Result<EditAutosave> EditAutosave::create(DocumentBridge& bridge, SaveTracker& tracker, AutosaveOptions options) {
    if (auto st = validateAutosaveOptions(options); !st) return st.error();
    return EditAutosave(bridge, tracker, options);
}

const Composition& EditAutosave::shown() const {
    if (preview_) return *preview_;
    return working();
}

const Composition& EditAutosave::working() const {
    if (!pending_.empty()) return *pending_.back().score;
    if (!inFlight_.empty()) return *inFlight_.back().score;
    // MG-547: the stored copy keeps being shown (same object, same content) while it is the bridge's head.
    if (settled_ && settledToken_ == bridge_->head().token) return *settled_;
    return bridge_->score();
}

void EditAutosave::beginPreview(Composition preview) { preview_ = std::move(preview); }
void EditAutosave::updatePreview(Composition preview) { preview_ = std::move(preview); }
void EditAutosave::cancelPreview() { preview_.reset(); }

FlushResult EditAutosave::completed(Composition edited, std::string label, std::int64_t nowMs) {
    preview_.reset();
    if (pending_.empty()) firstMs_ = nowMs;
    // Owner decision 2026-12-01 ("Separate undo steps"): a new step, never merged into the earlier ones.
    pending_.push_back(GestureStep{std::make_shared<const Composition>(std::move(edited)), std::move(label)});
    lastMs_ = nowMs;
    armed_ = true;
    tracker_->markPending();
    if (options_.debounceMs == 0 && !async_) return flush();
    return {};
}

std::optional<std::int64_t> EditAutosave::deadline() const {
    if (pending_.empty() || !armed_) return std::nullopt;
    return std::min(lastMs_ + options_.debounceMs, firstMs_ + options_.maxDelayMs);
}

FlushResult EditAutosave::tick(std::int64_t nowMs) {
    auto d = deadline();
    if (!d || nowMs < *d) return {};
    return flush();
}

namespace {
std::string combinedLabel(const std::vector<std::string>& labels, std::size_t maxBytes = kMaxAutosaveLabelBytes) {
    std::string out;
    std::size_t used = 0;
    for (const auto& l : labels) {
        const std::string piece = out.empty() ? l : "; " + l;
        // Keep room for the " (+N more)" suffix (at most 16 bytes).
        if (out.size() + piece.size() > maxBytes - 16) break;
        out += piece;
        ++used;
    }
    if (used == 0 && !labels.empty()) {
        out = labels.front().substr(0, maxBytes - 16);
        used = 1;
    }
    if (used < labels.size()) out += " (+" + std::to_string(labels.size() - used) + " more)";
    if (out.empty()) out = "edit";
    return out;
}
void addLabels(std::vector<std::string>& to, const std::vector<GestureStep>& steps) {
    for (const auto& s : steps) to.push_back(s.label);
}
}  // namespace

std::string refusalReason(const Error& error) {
    if (error.code == "ws.service.stale") return "the song was changed elsewhere";
    if (error.code == "ws.service.read_only") return "the song folder is open for reading only";
    std::string text = error.message.empty() ? error.code : error.message;
    while (!text.empty() && text.back() == '.') text.pop_back();  // the sentence around it ends with one
    return text;
}

std::string takenBackText(const FlushResult& result) {
    if (result.takenBack.empty() || !result.error) return {};
    return "Taken back: " + combinedLabel(result.takenBack, kMaxTakenBackNames) + ". Reason: " + refusalReason(*result.error) + ".";
}

std::string EditAutosave::pendingLabel() const {
    std::vector<std::string> labels;
    labels.reserve(pending_.size());
    for (const auto& s : pending_) labels.push_back(s.label);
    return combinedLabel(labels);
}

std::vector<std::string> EditAutosave::pendingLabels() const {
    std::vector<std::string> labels;
    addLabels(labels, inFlight_);
    addLabels(labels, pending_);
    return labels;
}

void EditAutosave::settle(std::shared_ptr<const Composition> stored) {
    settled_ = std::move(stored);
    settledToken_ = bridge_->head().token;
}

void EditAutosave::report(const Error& error) {
    tracker_->failed(error);  // sticky; no timer retry until re-armed by a new edit or an explicit retry
    reported_ = error;
    kept_ = true;  // MG-4132: refused or failed, no later save throws these steps away
    armed_ = false;
}

bool EditAutosave::keeps(const Error& refusal) const {
    return keepOnRefusal_ || kept_ || (keepWhenStale_ && refusal.code == "ws.service.stale");
}

void EditAutosave::markStored() {
    reported_.reset();
    kept_ = false;
}

void EditAutosave::settleFailure() {
    tracker_->discardPending();
    // "Save failed" was about these steps; a failure that something else reported (a checkpoint) is not ours to clear.
    if (const auto v = tracker_->view(); reported_ && v.error && v.error->code == reported_->code && v.error->message == reported_->message)
        tracker_->clearFailure();
    markStored();
}

void EditAutosave::drop() {
    settleFailure();
    pending_.clear();
    armed_ = false;
}

FlushResult EditAutosave::takeBackLast() {
    FlushResult out;
    if (pending_.empty() || !inFlight_.empty() || !keptAfterRefusal()) return out;
    out.outcome = FlushOutcome::Refused;
    out.error = reported_;
    out.takenBack.push_back(pending_.back().label);
    pending_.pop_back();  // each step holds the whole song: the one before it is shown again
    if (pending_.empty()) {
        drop();
        if (out.error->code == "ws.service.stale") (void)bridge_->refresh();
    }
    out.shownReplaced = true;
    return out;
}

// MG-4265: how many of `steps` (oldest first, made on the bridge's version) are stored already, and the branch head read
// for the answer. Reads only; a read error counts as "none stored".
EditAutosave::Arrived EditAutosave::arrivedSteps(const std::vector<GestureStep>& steps) const {
    Arrived out;
    auto head = bridge_->service().snapshot(bridge_->branch());
    if (!head.ok() || steps.empty() || !steps.back().score) return out;
    out.head = std::move(head).take();
    // MG-563: the head holds the music of the last step, whoever stored it.
    if (toJson(out.head->envelope.score).dump() == toJson(*steps.back().score).dump()) {
        out.steps = steps.size();
        out.atHead = true;
        return out;
    }
    // A save is accepted only on the version it was made on, so an own save that arrived directly follows that version:
    // compare the versions after it with what editSequence() writes, step by step.
    auto history = bridge_->service().history(bridge_->branch(), kMaxHistoryLimit);  // newest first
    if (!history.ok()) return out;
    const auto& versions = history.value();
    const auto base = std::find_if(versions.begin(), versions.end(),
                                   [&](const RevisionSummary& v) { return v.record.id == bridge_->head().revision.id; });
    if (base == versions.end()) return out;
    auto at = base;  // the newest version found to be one of the steps
    RevisionEnvelope before = bridge_->head().envelope;
    std::string beforeHash = base->record.envelopeHash;
    for (std::size_t i = 0; i < steps.size() && steps[i].score; ++i) {
        auto env = envelopeWithScore(before, *steps[i].score, "manual edit: " + steps[i].label);
        if (!env.ok()) break;
        std::string hash = envelopeHash(env.value());
        if (hash != beforeHash) {  // a step equal to the one before it has no version of its own
            if (at == versions.begin() || std::prev(at)->record.envelopeHash != hash) break;
            --at;
        }
        before = std::move(env).take();
        beforeHash = std::move(hash);
        if (at != base) out.steps = i + 1;
    }
    out.atHead = out.steps > 0 && at->record.id == out.head->revision.id;
    return out;
}

void EditAutosave::confirmTime(std::int64_t oldestEditMs) {
    if (clock_) tracker_->confirmedAt(clock_(), oldestEditMs);
}

// MG-4265: after a stale refusal: takes the steps that are stored already out of `steps`. True when the save counts as
// done: they are the branch head, which the bridge then shows (what is left can be stored on top of it), or nothing is
// left. False otherwise; the bridge then keeps its version, so nothing left is ever written over a newer one.
bool EditAutosave::confirmArrived(std::vector<GestureStep>& steps, bool newerWaiting, std::int64_t oldestEditMs) {
    Arrived a = arrivedSteps(steps);
    if (a.steps == 0) return false;
    if (a.atHead) {  // exactly the version that was compared; a later one is found by the next store
        auto undo = bridge_->service().undoState(bridge_->branch());
        if (!bridge_->adoptHead(std::move(*a.head), undo.ok() ? undo.value() : UndoState{}).ok()) return false;
    } else if (a.steps == steps.size() && !newerWaiting) {
        if (!bridge_->refresh().ok()) return false;
    }
    steps.erase(steps.begin(), steps.begin() + static_cast<std::ptrdiff_t>(a.steps));
    if (!a.atHead && (!steps.empty() || newerWaiting)) return false;
    // MG-1835 FR-004: a save reported failed (its answer lost) and found stored by this read-back: confirmed with its
    // source marked (SaveView::confirmedByReadBack), as resolveLostSave does; otherwise an ordinary commit.
    if (tracker_->view().state == SaveState::Failed) tracker_->confirmedFromReadBack(bridge_->head().token);
    else tracker_->committed(bridge_->head().token);
    confirmTime(oldestEditMs);
    const bool restKept = kept_ && (!steps.empty() || newerWaiting);
    markStored();
    kept_ = restKept;  // what is left had been kept before: no later save throws it away either
    return true;
}

FlushResult EditAutosave::flush() {
    if (pending_.empty()) return {};
    FlushResult out;
    if (!inFlight_.empty()) {  // MG-547: the owner waits for the writer's answer first
        out.outcome = FlushOutcome::Failed;
        out.error = Error{"ws.autosave.busy", "an earlier change is still being stored"};
        return out;
    }
    ++writes_;
    tracker_->beginSave();
    const std::int64_t batchFirstMs = firstMs_;
    auto r = bridge_->editSequence(pending_);  // one version per step, one transaction
    if (r.ok()) {
        out.commits = std::move(r).take();
        tracker_->committed(out.commits.back().token);  // strictly after the store committed: "saved" names this head
        confirmTime(batchFirstMs);
        markStored();
        pending_.clear();
        armed_ = false;
        settled_.reset();
        out.shownReplaced = true;  // the shown object is now the head's score: observers re-read it
        out.outcome = FlushOutcome::Committed;
        out.commit = out.commits.back();
        return out;
    }
    const Error e = r.error();
    if (e.code == "ws.bridge.noop") {  // the shown song equals the stored head: nothing to store
        drop();
        out.shownReplaced = true;
        out.outcome = FlushOutcome::NoChange;
        return out;
    }
    // MG-563, MG-4265: an earlier save may have been reported as failed although it was stored (uncertain outcome). Such
    // edits are saved: nothing is written for them again. Edits made after them are stored now, on top.
    if (e.code == "ws.service.stale" && confirmArrived(pending_, false, batchFirstMs)) {
        if (!pending_.empty()) {
            tracker_->markPending();
            return flush();
        }
        armed_ = false;
        out.shownReplaced = true;
        out.outcome = FlushOutcome::Committed;
        out.confirmed = true;
        return out;
    }
    if (isRefusal(e) && keeps(e)) {  // MG-4132: the edit stays pending and shown
        report(e);
        out.outcome = FlushOutcome::Refused;
        out.error = e;
        return out;
    }
    if (isRefusal(e)) {  // the edit itself cannot be stored: discard it and show the stored head again
        addLabels(out.takenBack, pending_);
        drop();
        if (e.code == "ws.service.stale") (void)bridge_->refresh();
        out.shownReplaced = true;
        out.outcome = FlushOutcome::Refused;
        out.error = e;
        return out;
    }
    report(e);  // pending kept
    out.outcome = FlushOutcome::Failed;
    out.error = e;
    return out;
}

FlushResult EditAutosave::retry() { return flush(); }

std::optional<AsyncStoreJob> EditAutosave::takeDue(std::int64_t nowMs, bool force) {
    if (!inFlight_.empty() || pending_.empty()) return std::nullopt;
    if (!force) {
        auto d = deadline();
        if (!d || nowMs < *d) return std::nullopt;
    }
    inFlight_ = std::move(pending_);
    inFlightFirstMs_ = firstMs_;
    pending_.clear();
    armed_ = false;
    ++writes_;
    tracker_->beginSave();
    AsyncStoreJob job;
    job.ticket = ++ticket_;
    job.branch = bridge_->branchId().str();
    job.baseToken = bridge_->token();
    job.listeningAids = bridge_->listeningAids();
    job.steps = inFlight_;  // shares the immutable songs; every step becomes its own version
    return job;
}

FlushResult EditAutosave::finishAsync(std::uint64_t ticket, Result<StoredEdit> r) {
    FlushResult out;
    if (inFlight_.empty() || ticket != ticket_) return out;  // not the store in flight: nothing changes
    std::vector<GestureStep> steps = std::move(inFlight_);
    inFlight_.clear();
    std::shared_ptr<const Composition> stored = steps.back().score;  // the newest stored step (shown when settled)
    if (r.ok()) {
        StoredEdit s = std::move(r).take();
        const RevisionToken token = s.head.token;
        if (auto st = bridge_->adoptHead(std::move(s.head), std::move(s.undo)); !st.ok()) {
            (void)bridge_->refresh();  // stored, but the head could not be installed: read it
            settled_.reset();
            out.shownReplaced = pending_.empty();
        } else if (s.sameAsEdited) {
            settle(std::move(stored));  // the same object stays shown
        } else {
            settled_.reset();
            out.shownReplaced = pending_.empty();  // the stored head differs from what was shown (pending edits stay shown)
        }
        tracker_->committed(token);  // strictly after the writer committed
        confirmTime(inFlightFirstMs_);  // MG-1835: before markPending, so newer edits keep this confirmed time
        markStored();
        if (!pending_.empty()) {
            tracker_->markPending();  // newer edits are not stored yet: never "saved" for them
            armed_ = true;
        }
        out.outcome = FlushOutcome::Committed;
        out.commit = s.commit;
        out.commits = std::move(s.commits);
        return out;
    }
    const Error e = r.error();
    if (e.code == "ws.service.stale" && confirmArrived(steps, !pending_.empty(), inFlightFirstMs_)) {  // MG-4265: this save had arrived
        steps.insert(steps.end(), std::make_move_iterator(pending_.begin()), std::make_move_iterator(pending_.end()));
        pending_ = std::move(steps);
        armed_ = !pending_.empty();
        if (armed_) tracker_->markPending();
        out.shownReplaced = !armed_;
        out.outcome = FlushOutcome::Committed;
        out.confirmed = true;
        return out;
    }
    if (e.code != "ws.bridge.noop" && isRefusal(e) && keeps(e)) {  // MG-4132: every step stays pending, in order
        steps.insert(steps.end(), std::make_move_iterator(pending_.begin()), std::make_move_iterator(pending_.end()));
        pending_ = std::move(steps);
        report(e);
        out.outcome = FlushOutcome::Refused;
        out.error = e;
        return out;
    }
    if (!pending_.empty() && (e.code == "ws.bridge.noop" || isRefusal(e))) {
        // MG-4265: edits made meanwhile stay, each with the whole song. They are stored next; when the song was changed
        // elsewhere they wait on the version they were made on (the head is not re-read), so they never go over it.
        const bool held = e.code == "ws.service.stale";
        if (e.code != "ws.bridge.noop" && !steps.empty()) {  // what is left of the refused edits is in the next one: its name says so
            std::vector<std::string> names;
            for (const auto& s : steps) names.push_back(s.label);
            names.push_back(pending_.front().label);
            pending_.front().label = combinedLabel(names);
        }
        if (held) {
            report(e);  // MG-4132: kept until they are stored or the person takes them out
        } else {
            settleFailure();
            tracker_->markPending();
            armed_ = true;
        }
        out.outcome = e.code == "ws.bridge.noop" ? FlushOutcome::NoChange : FlushOutcome::Refused;
        if (out.outcome == FlushOutcome::Refused) out.error = e;
        return out;
    }
    if (e.code == "ws.bridge.noop" || isRefusal(e)) {
        // The copy cannot be stored and nothing was made after it: show the stored head again.
        if (e.code != "ws.bridge.noop") addLabels(out.takenBack, steps);
        drop();
        settled_.reset();
        if (e.code == "ws.service.stale") (void)bridge_->refresh();
        out.shownReplaced = true;
        out.outcome = e.code == "ws.bridge.noop" ? FlushOutcome::NoChange : FlushOutcome::Refused;
        if (out.outcome == FlushOutcome::Refused) out.error = e;
        return out;
    }
    // Storage failure: sticky; every in-flight step stays pending, in order before the newer ones, and is not re-armed.
    steps.insert(steps.end(), std::make_move_iterator(pending_.begin()), std::make_move_iterator(pending_.end()));
    pending_ = std::move(steps);
    report(e);
    out.outcome = FlushOutcome::Failed;
    out.error = e;
    return out;
}

Result<StoredEdit> storeEdit(WorkspaceService& service, const AsyncStoreJob& job) {
    if (job.steps.empty() || !job.steps.back().score) return Error{"ws.autosave.job", "the store job has no song"};
    auto bridge = DocumentBridge::attach(service, job.branch);
    if (!bridge.ok()) return bridge.error();
    if (bridge.value().token() != job.baseToken)
        return Error{"ws.service.stale", "the song changed since this edit was made; it was not stored"};
    bridge.value().setListeningAids(job.listeningAids);
    auto r = bridge.value().editSequence(job.steps);  // one version per step, one transaction
    if (!r.ok()) return r.error();
    StoredEdit out;
    out.commits = std::move(r).take();
    out.commit = out.commits.back();
    out.head = bridge.value().head();
    out.undo = bridge.value().undoState();
    out.sameAsEdited = toJson(out.head.envelope.score).dump() == toJson(*job.steps.back().score).dump();
    return out;
}

std::string_view badgeStateName(BadgeState s) {
    switch (s) {
        case BadgeState::Clean: return "clean";
        case BadgeState::Pending: return "pending";
        case BadgeState::Saving: return "saving";
        case BadgeState::Saved: return "saved";
        case BadgeState::Failed: return "failed";
    }
    return "failed";
}

SaveBadge saveBadge(const SaveView& v) {
    SaveBadge b;
    switch (v.state) {
        case SaveState::Clean:
            b.state = BadgeState::Clean;
            b.text = "No changes";
            break;
        case SaveState::Pending:
            b.state = BadgeState::Pending;
            b.text = "Unsaved changes";
            break;
        case SaveState::Saving:
            b.state = BadgeState::Saving;
            b.text = "Saving...";
            break;
        case SaveState::Saved:
            if (v.token) {
                b.state = BadgeState::Saved;
                b.version = v.token->sequence;
                b.text = "Saved (version " + std::to_string(v.token->sequence) + ")";
            } else {  // a commit without a version (e.g. a checkpoint): never claim a version
                b.state = BadgeState::Saved;
                b.text = "Saved";
            }
            break;
        case SaveState::Failed:
            b.state = BadgeState::Failed;
            b.retryOffered = true;
            b.text = "Save failed: " + (v.error ? personFaultText(*v.error) : std::string("unknown error"));
            if (v.saving) b.text += " (retrying...)";
            break;
    }
    b.confirmedAtMs = v.confirmedAtMs;  // MG-1835
    b.confirmDelayMs = v.confirmDelayMs;
    return b;
}

}  // namespace mg::ws
