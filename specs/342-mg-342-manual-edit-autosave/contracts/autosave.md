# Contract: EditAutosave (mg_core, include/midigenesis/workspace/autosave.h)

```cpp
namespace mg::ws {
inline constexpr std::int64_t kDefaultAutosaveDebounceMs = 500;
inline constexpr std::int64_t kMaxAutosaveDebounceMs = 2000;
inline constexpr std::int64_t kDefaultAutosaveMaxDelayMs = 2000;
inline constexpr std::int64_t kMaxAutosaveMaxDelayMs = 10000;

struct AutosaveOptions { std::int64_t debounceMs = kDefaultAutosaveDebounceMs; std::int64_t maxDelayMs = kDefaultAutosaveMaxDelayMs; };
Status validateAutosaveOptions(const AutosaveOptions&);   // ws.autosave.options

enum class FlushOutcome { Nothing, Committed, NoChange, Refused, Failed };
struct FlushResult { FlushOutcome outcome; std::optional<CommitResult> commit; std::optional<Error> error; };

class EditAutosave {
public:
    static Result<EditAutosave> create(DocumentBridge& bridge, SaveTracker& tracker, AutosaveOptions options = {});
    const Composition& shown() const;            // preview > pending > stored head
    const Composition& working() const;          // pending > stored head (no preview)
    bool hasPending() const; bool previewing() const;
    void beginPreview(Composition preview);      // replaces any preview; no write, no tracker change
    void updatePreview(Composition preview);     // begins one when none
    void cancelPreview();
    void completed(Composition edited, std::string label, std::int64_t nowMs);  // ends preview; marks pending
    std::optional<std::int64_t> deadline() const;
    FlushResult tick(std::int64_t nowMs);        // flushes only when due; after a failure no deadline exists until
                                                 // a new completed edit re-arms it (or retry()/flush() is called)
    FlushResult flush();                         // store pending now (before undo/approve/close)
    FlushResult retry();                         // explicit retry after a failure
    std::uint64_t writesAttempted() const;       // number of commit attempts (oracle for "no write per move")
};

enum class BadgeState { Clean, Pending, Saving, Saved, Failed };
struct SaveBadge { BadgeState state; std::string text; std::optional<std::uint64_t> version; bool retryOffered; };
SaveBadge saveBadge(const SaveView& view);
std::string_view badgeStateName(BadgeState);     // clean | pending | saving | saved | failed
}
```

Errors: `ws.autosave.options` (debounce outside 0..2000, maxDelay outside debounce..10000). Commit errors are those of
`DocumentBridge::edit`; classification per research R4. A failed flush never stores a partial version (single
transaction, MG-338).

Additive MG-337 change: `SaveTracker::discardPending()` returns a pending/saving state to saved (when a commit was
recorded) or clean, without counting a commit; a sticky failure stays.

Studio (`StudioDocument`, attached mode): `setAutosaveOptions(AutosaveOptions)`, `flushAutosave()`, `retrySave()`,
`saveBadge()`, `beginPreview/updatePreview/cancelPreview`, signal `saveStateChanged()`. MainWindow: status-bar QLabel
`saveBadge` (accessible name "Save status: <text>") and action "Retry save" (enabled when failed).

## Amendment 2026-12-01 (owner decision)

Owner decision 2026-12-01: "Separate undo steps": every person edit is its own undo step, even inside the autosave
pause; durable saves still batch. Recorded in docs/round3/migration.md; it supersedes FR-002, SC-002 and the
2026-11-30 burst clarification of this feature, whose text is kept as recorded.

- `completed()` appends a pending step (its own label); `pendingSteps()` counts them; `pendingLabel()` stays a bounded
  summary for display only.
- `flush()`/`tick()` store every pending step in order through `DocumentBridge::editSequence`, which submits them to
  `WorkspaceService::commitSequence`: one store transaction, one version (and one durable undo step) per step, each
  step prepared against the version before it. Steps equal to their predecessor store no version; all steps equal to
  the head -> `NoChange`. `FlushResult::commits` lists the versions written (oldest first); `commit` is the last.
- A refusal of any step refuses the whole batch (nothing stored, pending discarded, as before); a storage failure keeps
  every step pending in order; `writesAttempted()` still counts store attempts (one per batch).
- MG-547 writer-thread path (merged after MG-547): `takeDue()` hands every due step to the writer as
  `AsyncStoreJob::steps` (oldest first); `storeEdit()` stores them through `DocumentBridge::editSequence` on the writer's
  own connection (one version per step, one transaction) and returns `StoredEdit::commits`; `finishAsync()` adopts the
  head; a storage failure puts the in-flight steps back before newer pending ones; nothing is stored on the UI thread.
