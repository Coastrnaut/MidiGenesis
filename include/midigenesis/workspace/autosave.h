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
// - MG-4265: an edit made while a store is in flight is never dropped with it (finishAsync).
// - MG-563: a stale refusal after a save that was reported as failed but stored anyway (uncertain outcome) confirms that
//   save when the stored head holds exactly the pending music (saved, no new version; specs/563-.../contracts).
// Not thread-safe: use it on the thread that owns the bridge's store. Part of mg_core: no Qt, no network.
// MG-547 asynchronous store (fix of the MG-545 drag-release measurement): with setAsyncStore(true) a completed edit is
// never stored on the calling (UI) thread. takeDue() hands the due pending copy to the caller as an AsyncStoreJob (the
// copy becomes "in flight": still shown, still pending, tracker Saving); the caller runs storeEdit() on the workspace
// writer thread (its own connection, WriterQueue) and returns the result with finishAsync(). A successful store installs
// the committed head in the bridge without re-reading it (DocumentBridge::adoptHead) and keeps showing the same
// Composition object (references held by views stay valid); edits completed meanwhile stay pending on top of it and the
// badge returns to pending, never "saved", until they are stored too. Synchronous flush() is refused while a store is in
// flight (ws.autosave.busy): the owner waits for the writer first.
// Amendment, owner decision 2026-12-01: "Separate undo steps": every person edit is its own undo step, even inside the
// autosave pause; durable saves still batch. Each completed edit is a separate pending step; a store (synchronous
// flush() or the writer thread's storeEdit()) writes all due steps in order as separate versions in ONE transaction
// (DocumentBridge::editSequence), never one merged version.
#include <cstdint>
#include <functional>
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
inline constexpr std::size_t kMaxTakenBackNames = 300;       // MG-3934: characters of names in one notice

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
    bool shownReplaced = false;          // MG-547: shown() is now another object (observers must re-read it)

    // MG-563: Committed without a new version because an earlier save reported as failed had in fact stored exactly the
    // pending music (commit is then empty; the tracker names the stored head).
    bool confirmed = false;

    // MG-3934: Refused only: the labels of the edits that were taken back, oldest first (the store in flight, then those that waited).
    std::vector<std::string> takenBack;
};

// MG-3934 (contract: specs/3934-mg-3934-folder-refused-edit-told/contracts/taken-back.md): why the workspace refused, in words.
std::string refusalReason(const Error& error);
// "Taken back: Move note; Change chord. Reason: the song was changed elsewhere."; empty when nothing was taken back.
std::string takenBackText(const FlushResult& result);

// True for workspace refusals that no retry can fix (research R4); false for storage failures.
bool isRefusal(const Error& error);

// MG-547: the due pending steps handed to the workspace writer thread (amendment 2026-12-01: every step, in order,
// each stored as its own version).
struct AsyncStoreJob {
    std::uint64_t ticket = 0;
    std::string branch;              // branch id of the bridge
    std::string baseToken;           // head the first step was edited from
    std::vector<GestureStep> steps;  // oldest first; songs shared with the UI (read-only on both sides)
    ListeningAids listeningAids = ListeningAids::Strict;  // MG-3938: as the bridge that took the edits
};
// What the writer thread stored: the commits and the new head with its undo state (adopted by the UI bridge).
struct StoredEdit {
    CommitResult commit;                // the last version written
    std::vector<CommitResult> commits;  // every version written, oldest first
    Snapshot head;
    UndoState undo;
    bool sameAsEdited = false;  // the stored head serializes exactly like the job's last step (it may differ: plan mirror)
};
// Runs on the writer thread against the writer's own service: stores the job's steps as the person's gestures on the
// job's branch through DocumentBridge::editSequence (one version each, one transaction), only when the branch head is still the job's base token (otherwise
// ws.service.stale; the service re-checks inside its transaction). Errors: DocumentBridge::attach/editSequence errors,
// ws.bridge.noop when nothing changed.
Result<StoredEdit> storeEdit(WorkspaceService& service, const AsyncStoreJob& job);

class EditAutosave {
public:
    // Errors: ws.autosave.options.
    static Result<EditAutosave> create(DocumentBridge& bridge, SaveTracker& tracker, AutosaveOptions options = {});

    const Composition& shown() const;    // preview, else pending, else in flight, else the stored head
    const Composition& working() const;  // pending, else in flight, else the stored head (never the preview)
    bool hasPending() const { return !pending_.empty() || !inFlight_.empty(); }  // in flight = not yet stored
    bool storing() const { return !inFlight_.empty(); }                          // MG-547: a store is in flight
    std::size_t pendingSteps() const { return pending_.size() + inFlight_.size(); }  // edits not stored yet (one version each)
    bool previewing() const { return preview_.has_value(); }
    const AutosaveOptions& options() const { return options_; }

    void beginPreview(Composition preview);   // replaces any preview; writes nothing
    void updatePreview(Composition preview);  // begins one when none is active
    void cancelPreview();

    // A completed edit: ends any preview, becomes a new pending step (shown on top of the earlier ones), arms the
    // deadline. With debounce 0 it is stored at once and the result returned; otherwise Nothing is returned and tick()
    // (or takeDue()) stores every pending step later (one version each, one transaction).
    FlushResult completed(Composition edited, std::string label, std::int64_t nowMs);
    // Deadline of the pending copy; empty when nothing is pending or after a storage failure (until re-armed).
    std::optional<std::int64_t> deadline() const;
    FlushResult tick(std::int64_t nowMs);  // stores only when the deadline passed
    // Stores any pending copy now (before undo, approval, export, close). MG-563, MG-4265: when the store is stale because
    // an earlier save of the first steps arrived although it was reported as failed, those count as saved and are not
    // written again; the rest is stored on top when nothing else follows them.
    FlushResult flush();
    FlushResult retry();                   // explicit retry after a storage failure (same as flush)

    // ---- MG-547 asynchronous store ----
    void setAsyncStore(bool on) { async_ = on; }  // completed() then never stores synchronously
    // MG-4132 FR-007: while on, a refusal (flush() or finishAsync()) keeps every refused step pending and shown, in
    // order, marks the tracker failed (sticky, no timer retry) and does not re-read the head. The studio turns it on only
    // for the store that runs before an action (StudioDocument::storePendingEdits), so the action stops and the edit
    // stays in the window. Off (default): a refusal discards the steps as before, unless they were kept before (refused in
    // this mode, or their save failed in either mode): kept steps, and later ones made on top of them, stay until they
    // are stored or the person takes them out.
    void setKeepOnRefusal(bool on) { keepOnRefusal_ = on; }
    bool keepOnRefusal() const { return keepOnRefusal_; }
    // MG-4132: the same for ws.service.stale only (another writer stored a version). The studio turns it on for the save that
    // Undo starts while nothing is kept; takeBackLast() then takes the last edit out.
    void setKeepWhenStale(bool on) { keepWhenStale_ = on; }
    // The person's Undo of the newest kept step, after its save was refused: that step goes and is named in `takenBack`, the
    // earlier ones stay kept on their version. When none is left, the stored head is shown and the failure is cleared.
    // Outcome Refused with the refusal; Nothing when no refused step waits. Writes nothing.
    FlushResult takeBackLast();
    // Pending steps whose save failed (always kept) or was refused in keep mode. No later refusal discards them.
    bool kept() const { return kept_; }
    bool keptAfterRefusal() const { return kept_ && reported_ && isRefusal(*reported_); }  // the last save was refused
    void releaseKept() { kept_ = false; }  // the person takes them out: the next refusal discards them
    bool asyncStore() const { return async_; }
    // The due pending copy (deadline passed, or `force` for an explicit flush/retry) as a job, when no store is in
    // flight; the tracker moves to Saving. nullopt when nothing is due.
    std::optional<AsyncStoreJob> takeDue(std::int64_t nowMs, bool force = false);
    // The writer's answer for `ticket` (an unknown ticket returns Nothing and changes nothing). Same outcome rules as
    // flush(): committed -> head adopted, tracker committed (then pending again when newer edits wait); refusal -> the
    // in-flight copy is dropped, head shown, its edits named in `takenBack`; storage failure -> sticky, copy kept pending.
    // MG-3934, MG-4265: edits completed meanwhile stay pending and shown after a refusal and after ws.bridge.noop. They are
    // stored next (deadline kept), or, after ws.service.stale, held on the version they were made on (no deadline, tracker
    // failed, bridge not refreshed). A stale answer for edits that are stored already confirms them (see flush()).
    FlushResult finishAsync(std::uint64_t ticket, Result<StoredEdit> result);

    std::uint64_t writesAttempted() const { return writes_; }  // commit attempts (oracle: no write per preview)
    std::string pendingLabel() const;                          // pending steps' labels, combined and bounded (display)
    // MG-4370: for the file that keeps the unsaved edits.
    std::vector<std::string> pendingLabels() const;            // every edit not stored yet, oldest first
    std::optional<Error> keptReason() const { return kept_ ? reported_ : std::nullopt; }  // why the last save did not store them
    // MG-1835: the caller's clock (ms, the same clock as completed()/tick()). When set, each confirmed save also records
    // on the tracker when it was confirmed and its delay from the oldest edit it stored (SaveView::confirmedAtMs). Without a
    // clock nothing changes.
    void setClock(std::function<std::int64_t()> nowMs) { clock_ = std::move(nowMs); }

private:
    EditAutosave(DocumentBridge& bridge, SaveTracker& tracker, AutosaveOptions options)
        : bridge_(&bridge), tracker_(&tracker), options_(options) {}

    DocumentBridge* bridge_;
    SaveTracker* tracker_;
    AutosaveOptions options_;
    // Songs are heap-held so that the object a view references keeps its address from pending through in flight to
    // stored. Oldest first; each step is stored as its own version.
    std::vector<GestureStep> pending_;
    std::vector<GestureStep> inFlight_;           // MG-547
    std::shared_ptr<const Composition> settled_;  // last stored copy; shown while it is the bridge's head
    RevisionToken settledToken_;
    std::optional<Composition> preview_;
    std::uint64_t ticket_ = 0;
    std::int64_t firstMs_ = 0, lastMs_ = 0;
    std::int64_t inFlightFirstMs_ = 0;           // MG-1835: oldest edit time of the batch handed to takeDue()
    std::function<std::int64_t()> clock_;        // MG-1835: see setClock()
    void confirmTime(std::int64_t oldestEditMs);  // MG-1835: after a committed(), when a clock is set
    bool armed_ = false;
    bool async_ = false;
    bool keepOnRefusal_ = false;     // MG-4132
    bool keepWhenStale_ = false;     // MG-4132
    bool kept_ = false;              // MG-4132: see kept()
    std::optional<Error> reported_;  // MG-4132: the failure this object reported to the tracker, until stored or dropped
    std::uint64_t writes_ = 0;
    void settle(std::shared_ptr<const Composition> stored);
    bool keeps(const Error& refusal) const;      // MG-4132: this refusal leaves the steps pending
    void report(const Error& error);             // a failed or refused save whose steps stay pending, from now on kept
    void markStored();                           // every step of the last save is stored
    void settleFailure();                        // nothing waits for the last save any more: its "Save failed" goes too
    void drop();                                 // the pending steps go without a save, and with them the failure reported for them
    struct Arrived {            // MG-4265
        std::size_t steps = 0;  // how many of the steps are stored already
        bool atHead = false;    // the last of them is the branch head
        std::optional<Snapshot> head;
    };
    Arrived arrivedSteps(const std::vector<GestureStep>& steps) const;
    bool confirmArrived(std::vector<GestureStep>& steps, bool newerWaiting, std::int64_t oldestEditMs);
};

enum class BadgeState { Clean, Pending, Saving, Saved, Failed };
std::string_view badgeStateName(BadgeState s);  // clean | pending | saving | saved | failed

struct SaveBadge {
    BadgeState state = BadgeState::Clean;
    std::string text;                      // "No changes" | "Unsaved changes" | "Saving..." | "Saved (version N)" | "Save failed: ..."
    std::optional<std::uint64_t> version;  // Saved only: sequence of the committed head token
    bool retryOffered = false;             // Failed only
    std::optional<std::int64_t> confirmedAtMs, confirmDelayMs;  // MG-1835: copied from SaveView; the text is unchanged
};
SaveBadge saveBadge(const SaveView& view);

}  // namespace mg::ws
