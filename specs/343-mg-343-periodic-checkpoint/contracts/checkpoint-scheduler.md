# Contract: CheckpointScheduler (mg_core, include/midigenesis/workspace/checkpoint_scheduler.h)

```cpp
namespace mg::ws {
inline constexpr std::int64_t kDefaultCheckpointIntervalMs = 10000, kMinCheckpointIntervalMs = 2000, kMaxCheckpointIntervalMs = 60000;
struct CheckpointOptions { std::int64_t intervalMs = kDefaultCheckpointIntervalMs; };
Status validateCheckpointOptions(const CheckpointOptions&);              // ws.checkpoint.options
bool isReservedOutcomeKey(std::string_view key);                          // candidate.* | proposal.* | result.*
struct CheckpointView { bool dirty; std::uint64_t checkpoints, failures; std::optional<std::int64_t> lastAttemptMs;
                        std::optional<CheckpointRecord> last; std::optional<Error> error; };
class CheckpointScheduler {
public:
    static Result<CheckpointScheduler> create(WorkspaceService&, std::string branch, SaveTracker* tracker,
                                              CheckpointOptions, std::int64_t nowMs);   // loads the stored bundle
    Status setDraft(std::string key, std::string text);   // ws.checkpoint.kind, ws.draft.key, ws.draft.limit
    void eraseDraft(std::string_view key);
    std::optional<std::string> draft(std::string_view key) const;
    const DraftBundle& bundle() const;
    std::optional<std::int64_t> nextDue() const;          // empty while clean
    Result<std::optional<CheckpointRecord>> tick(std::int64_t nowMs);
    Result<CheckpointRecord> stage(std::int64_t nowMs);
    Result<CheckpointRecord> close(std::int64_t nowMs);
    Result<CheckpointRecord> saveNow(std::int64_t nowMs);  // manual
    const CheckpointView& view() const;
};
}
```

Errors of writes: those of `WorkspaceService::checkpoint` (ws.service.read_only, ws.service.branch, ws.store.*,
ws.blob.*). A failed write keeps the overlay dirty; the next timer attempt is one interval after the failed one.

Studio (`StudioDocument`, attached): `saveDraft(key, text, reason = manual)` writes through the scheduler (stage
reason for composer persist points); `setDraftDirty(key, text)` marks only; `checkpointStage()`, `checkpointClose()`;
`setCheckpointOptions(...)`; `checkpointView()`; signal `saveStateChanged()` after failures/successes.
MainWindow option `checkpointIntervalMs` (default 10000).
