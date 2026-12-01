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
// MG-547 asynchronous store (fix of the MG-545 drag-release measurement): with setAsyncStore(true) a completed edit is
// never stored on the calling (UI) thread. takeDue() hands the due pending copy to the caller as an AsyncStoreJob (the
// copy becomes "in flight": still shown, still pending, tracker Saving); the caller runs storeEdit() on the workspace
// writer thread (its own connection, WriterQueue) and returns the result with finishAsync(). A successful store installs
// the committed head in the bridge without re-reading it (DocumentBridge::adoptHead) and keeps showing the same
// Composition object (references held by views stay valid); edits completed meanwhile stay pending on top of it and the
// badge returns to pending, never "saved", until they are stored too. Synchronous flush() is refused while a store is in
// flight (ws.autosave.busy): the owner waits for the writer first.
#include <cstdint>
#include <memory>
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
    std::optional<CommitResult> commit;  // Committed only
    std::optional<Error> error;          // Refused / Failed
    bool shownReplaced = false;          // MG-547: shown() is now another object (observers must re-read it)
};

// True for workspace refusals that no retry can fix (research R4); false for storage failures.
bool isRefusal(const Error& error);

// MG-547: one due pending copy handed to the workspace writer thread.
struct AsyncStoreJob {
    std::uint64_t ticket = 0;
    std::string branch;                         // branch id of the bridge
    std::string baseToken;                      // head the copy was edited from
    std::shared_ptr<const Composition> edited;  // shared with the UI (read-only on both sides)
    std::string label;
};
// What the writer thread stored: the commit and the new head with its undo state (adopted by the UI bridge).
struct StoredEdit {
    CommitResult commit;
    Snapshot head;
    UndoState undo;
    bool sameAsEdited = false;  // the stored score serializes exactly like the job's copy (it may differ: plan mirror)
};
// Runs on the writer thread against the writer's own service: stores the job's copy as the person's gesture on the
// job's branch through DocumentBridge::edit, only when the branch head is still the job's base token (otherwise
// ws.service.stale; the service re-checks inside its transaction). Errors: DocumentBridge::attach/edit errors,
// ws.bridge.noop when nothing changed.
Result<StoredEdit> storeEdit(WorkspaceService& service, const AsyncStoreJob& job);

class EditAutosave {
public:
    // Errors: ws.autosave.options.
    static Result<EditAutosave> create(DocumentBridge& bridge, SaveTracker& tracker, AutosaveOptions options = {});

    const Composition& shown() const;    // preview, else pending, else in flight, else the stored head
    const Composition& working() const;  // pending, else in flight, else the stored head (never the preview)
    bool hasPending() const { return pending_ != nullptr || inFlight_ != nullptr; }  // in flight = not yet stored
    bool storing() const { return inFlight_ != nullptr; }                             // MG-547: a store is in flight
    bool previewing() const { return preview_.has_value(); }
    const AutosaveOptions& options() const { return options_; }

    void beginPreview(Composition preview);   // replaces any preview; writes nothing
    void updatePreview(Composition preview);  // begins one when none is active
    void cancelPreview();

    // A completed edit: ends any preview, becomes the pending copy, arms the deadline. With debounce 0 it is stored at
    // once and the result returned; otherwise Nothing is returned and tick() stores it later.
    FlushResult completed(Composition edited, std::string label, std::int64_t nowMs);
    // Deadline of the pending copy; empty when nothing is pending or after a storage failure (until re-armed).
    std::optional<std::int64_t> deadline() const;
    FlushResult tick(std::int64_t nowMs);  // stores only when the deadline passed
    FlushResult flush();                   // stores any pending copy now (before undo, approval, export, close)
    FlushResult retry();                   // explicit retry after a storage failure (same as flush)

    // ---- MG-547 asynchronous store ----
    void setAsyncStore(bool on) { async_ = on; }  // completed() then never stores synchronously
    bool asyncStore() const { return async_; }
    // The due pending copy (deadline passed, or `force` for an explicit flush/retry) as a job, when no store is in
    // flight; the tracker moves to Saving. nullopt when nothing is due.
    std::optional<AsyncStoreJob> takeDue(std::int64_t nowMs, bool force = false);
    // The writer's answer for `ticket` (an unknown ticket returns Nothing and changes nothing). Same outcome rules as
    // flush(): committed -> head adopted, tracker committed (then pending again when newer edits wait); refusal -> the
    // in-flight copy and any edit built on it are dropped, head shown; storage failure -> sticky, copy kept pending.
    FlushResult finishAsync(std::uint64_t ticket, Result<StoredEdit> result);

    std::uint64_t writesAttempted() const { return writes_; }  // commit attempts (oracle: no write per preview)
    std::string pendingLabel() const;                          // the combined, bounded label

private:
    EditAutosave(DocumentBridge& bridge, SaveTracker& tracker, AutosaveOptions options)
        : bridge_(&bridge), tracker_(&tracker), options_(options) {}

    DocumentBridge* bridge_;
    SaveTracker* tracker_;
    AutosaveOptions options_;
    // Heap-held so that the object a view references keeps its address from pending through in flight to stored.
    std::shared_ptr<const Composition> pending_;
    std::shared_ptr<const Composition> inFlight_;  // MG-547
    std::shared_ptr<const Composition> settled_;   // last stored copy; shown while it is the bridge's head
    RevisionToken settledToken_;
    std::optional<Composition> preview_;
    std::vector<std::string> labels_;
    std::vector<std::string> inFlightLabels_;
    std::uint64_t ticket_ = 0;
    std::int64_t firstMs_ = 0, lastMs_ = 0;
    bool armed_ = false;
    bool async_ = false;
    std::uint64_t writes_ = 0;
    void settle(std::shared_ptr<const Composition> stored);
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
