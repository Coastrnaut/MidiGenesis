#include "midigenesis/workspace/autosave.h"

#include "midigenesis/core/project.h"

#include <algorithm>
#include <string>

// Manual edit autosave (MG-342). Contract: specs/342-mg-342-manual-edit-autosave/contracts/autosave.md.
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
    return c == "ws.service.stale" || c == "ws.service.locked" || c == "ws.service.read_only" || c == "ws.service.not_permitted" ||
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

const Composition& EditAutosave::working() const { return pending_ ? *pending_ : bridge_->score(); }

void EditAutosave::beginPreview(Composition preview) { preview_ = std::move(preview); }
void EditAutosave::updatePreview(Composition preview) { preview_ = std::move(preview); }
void EditAutosave::cancelPreview() { preview_.reset(); }

FlushResult EditAutosave::completed(Composition edited, std::string label, std::int64_t nowMs) {
    preview_.reset();
    if (!pending_) {
        firstMs_ = nowMs;
        labels_.clear();
    }
    pending_ = std::move(edited);
    labels_.push_back(std::move(label));
    lastMs_ = nowMs;
    armed_ = true;
    tracker_->markPending();
    if (options_.debounceMs == 0) return flush();
    return {};
}

std::optional<std::int64_t> EditAutosave::deadline() const {
    if (!pending_ || !armed_) return std::nullopt;
    return std::min(lastMs_ + options_.debounceMs, firstMs_ + options_.maxDelayMs);
}

FlushResult EditAutosave::tick(std::int64_t nowMs) {
    auto d = deadline();
    if (!d || nowMs < *d) return {};
    return flush();
}

std::string EditAutosave::pendingLabel() const {
    std::string out;
    std::size_t used = 0;
    for (const auto& l : labels_) {
        const std::string piece = out.empty() ? l : "; " + l;
        // Keep room for the " (+N more)" suffix (at most 16 bytes).
        if (out.size() + piece.size() > kMaxAutosaveLabelBytes - 16) break;
        out += piece;
        ++used;
    }
    if (used == 0 && !labels_.empty()) {
        out = labels_.front().substr(0, kMaxAutosaveLabelBytes - 16);
        used = 1;
    }
    if (used < labels_.size()) out += " (+" + std::to_string(labels_.size() - used) + " more)";
    if (out.empty()) out = "edit";
    return out;
}

FlushResult EditAutosave::flush() {
    if (!pending_) return {};
    FlushResult out;
    ++writes_;
    tracker_->beginSave();
    auto r = bridge_->edit(*pending_, pendingLabel());
    if (r.ok()) {
        tracker_->committed(r->token);  // strictly after the store committed: "saved" names this head
        pending_.reset();
        labels_.clear();
        armed_ = false;
        out.outcome = FlushOutcome::Committed;
        out.commit = std::move(r).take();
        return out;
    }
    const Error e = r.error();
    if (e.code == "ws.bridge.noop") {  // the shown song equals the stored head: nothing to store
        tracker_->discardPending();
        pending_.reset();
        labels_.clear();
        armed_ = false;
        out.outcome = FlushOutcome::NoChange;
        return out;
    }
    if (e.code == "ws.service.stale") {
        // MG-563: an earlier save may have been reported as failed although its commit was stored (an error after the
        // commit step: uncertain outcome). When the stored head holds exactly the pending music, that save is confirmed:
        // "saved" names the stored head and nothing new is written. Different music keeps the stale refusal below.
        auto refreshed = bridge_->refresh();
        if (refreshed.ok() && toJson(bridge_->score()).dump() == toJson(*pending_).dump()) {
            tracker_->committed(bridge_->head().token);
            pending_.reset();
            labels_.clear();
            armed_ = false;
            out.outcome = FlushOutcome::Committed;
            out.confirmed = true;
            return out;
        }
    }
    if (isRefusal(e)) {  // the edit itself cannot be stored: discard it and show the stored head again
        tracker_->discardPending();
        pending_.reset();
        labels_.clear();
        armed_ = false;
        if (e.code == "ws.service.stale") (void)bridge_->refresh();
        out.outcome = FlushOutcome::Refused;
        out.error = e;
        return out;
    }
    tracker_->failed(e);  // sticky; pending kept; no timer retry until re-armed by a new edit or an explicit retry
    armed_ = false;
    out.outcome = FlushOutcome::Failed;
    out.error = e;
    return out;
}

FlushResult EditAutosave::retry() { return flush(); }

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
            b.text = "Save failed: " + (v.error ? v.error->message : std::string("unknown error"));
            if (v.saving) b.text += " (retrying...)";
            break;
    }
    return b;
}

}  // namespace mg::ws
