#pragma once
// Manual edit autosave (MG-342). Contract: specs/342-mg-342-manual-edit-autosave/contracts/autosave.md; decision:
// autocreator.md section 5 "Commit protocol and recovery" item 4.
// - A completed edit (mouse released, key press done, value committed) becomes the pending working copy and arms a
//   deadline: min(last completed edit + debounce, first pending edit + maximum delay). tick(now) stores the pending copy
//   through DocumentBridge::edit (the single compare-and-commit path) once the deadline passed; flush() stores it now.
// - A preview (drag, resize) is a separate transient slot: it is never stored, never marks anything pending and never
//   touches the SaveTracker.
// - The MG-337 SaveTracker is driven strictly around the commit: beginSave() before, committed(token) only after a
//   successful commit, so "saved" names the stored head. Storage errors keep the pending copy, are sticky and are not
//   retried by the timer (a new completed edit, retry() or flush() tries again). Workspace refusals (stale, locked,
//   read-only, not permitted, invalid) discard the pending copy and return to the stored head; they are not storage
//   failures. Time is supplied by the caller in milliseconds (simulated in tests).
// Not thread-safe: use it on the thread that owns the bridge's store. Part of mg_core: no Qt, no network.
// Amendment, owner decision 2026-12-01: "Separate undo steps": every person edit is its own undo step, even inside the
// autosave pause; durable saves still batch. Each completed edit is a separate pending step; a store writes all pending
// steps in order as separate versions in one transaction (DocumentBridge::editSequence), never one merged version.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/durability.h"

namespace mg::ws {

inline constexpr std::int64_t kDefaultAutosaveDebounceMs = 500;
inline constexpr std::int64_t kMaxAutosaveDebounceMs = 2000;
inline constexpr std::int64_t kDefaultAutosaveMaxDelayMs = 2000;
inline constexpr std::int64_t kMaxAutosaveMaxDelayMs = 10000;
inline constexpr std::size_t kMaxAutosaveLabelBytes = 2000;  // service reason limit

struct AutosaveOptions {
    std::int64_t debounceMs = kDefaultAutosaveDebounceMs;  // 0..2000; 0 = store at once
    std::int64_t maxDelayMs = kDefaultAutosaveMaxDelayMs;  // debounceMs..10000
};
// ws.autosave.options when outside the bounds above.
Status validateAutosaveOptions(const AutosaveOptions& options);

enum class FlushOutcome { Nothing, Committed, NoChange, Refused, Failed };
std::string_view flushOutcomeName(FlushOutcome o);  // nothing | committed | no_change | refused | failed

struct FlushResult {
    FlushOutcome outcome = FlushOutcome::Nothing;
    std::optional<CommitResult> commit;  // Committed only: the last version written
    std::vector<CommitResult> commits;   // Committed only: every version written by this store, oldest first
    std::optional<Error> error;          // Refused / Failed
};

// True for workspace refusals that no retry can fix (research R4); false for storage failures.
bool isRefusal(const Error& error);

class EditAutosave {
public:
    // Errors: ws.autosave.options.
    static Result<EditAutosave> create(DocumentBridge& bridge, SaveTracker& tracker, AutosaveOptions options = {});

    const Composition& shown() const;    // preview, else pending, else the stored head
    const Composition& working() const;  // pending, else the stored head (never the preview)
    bool hasPending() const { return !pending_.empty(); }
    std::size_t pendingSteps() const { return pending_.size(); }  // completed edits not stored yet (one version each)
    bool previewing() const { return preview_.has_value(); }
    const AutosaveOptions& options() const { return options_; }

    void beginPreview(Composition preview);   // replaces any preview; writes nothing
    void updatePreview(Composition preview);  // begins one when none is active
    void cancelPreview();

    // A completed edit: ends any preview, becomes a new pending step (shown on top of the earlier ones), arms the
    // deadline. With debounce 0 it is stored at once and the result returned; otherwise Nothing is returned and tick()
    // stores every pending step later (one version each, one transaction).
    FlushResult completed(Composition edited, std::string label, std::int64_t nowMs);
    // Deadline of the pending copy; empty when nothing is pending or after a storage failure (until re-armed).
    std::optional<std::int64_t> deadline() const;
    FlushResult tick(std::int64_t nowMs);  // stores only when the deadline passed
    FlushResult flush();                   // stores any pending copy now (before undo, approval, export, close)
    FlushResult retry();                   // explicit retry after a storage failure (same as flush)

    std::uint64_t writesAttempted() const { return writes_; }  // commit attempts (oracle: no write per preview)
    std::string pendingLabel() const;                          // the pending steps' labels, combined and bounded (display)

private:
    EditAutosave(DocumentBridge& bridge, SaveTracker& tracker, AutosaveOptions options)
        : bridge_(&bridge), tracker_(&tracker), options_(options) {}

    DocumentBridge* bridge_;
    SaveTracker* tracker_;
    AutosaveOptions options_;
    std::vector<GestureStep> pending_;  // oldest first; each stored as its own version
    std::optional<Composition> preview_;
    std::int64_t firstMs_ = 0, lastMs_ = 0;
    bool armed_ = false;
    std::uint64_t writes_ = 0;
};

enum class BadgeState { Clean, Pending, Saving, Saved, Failed };
std::string_view badgeStateName(BadgeState s);  // clean | pending | saving | saved | failed

struct SaveBadge {
    BadgeState state = BadgeState::Clean;
    std::string text;                      // "No changes" | "Unsaved changes" | "Saving..." | "Saved (version N)" | "Save failed: ..."
    std::optional<std::uint64_t> version;  // Saved only: sequence of the committed head token
    bool retryOffered = false;             // Failed only
};
SaveBadge saveBadge(const SaveView& view);

}  // namespace mg::ws
