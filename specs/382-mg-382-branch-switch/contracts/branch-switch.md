# Contract: branch switch (MG-382)

## mg::ws (include/midigenesis/workspace/branch_switch.h)

```cpp
struct SwitchTarget { BranchRecord branch; Snapshot head; UndoState undo; };
// Errors: ws.switch.unknown (no such branch name or id), ws.switch.archived, ws.blob.*, ws.envelope.* (content).
Result<SwitchTarget> resolveSwitchTarget(WorkspaceService& service, std::string_view branch);

struct PendingWork {
    BranchRecord branch;
    std::vector<WorkspaceSessionRecord> sessions;  // target = branch, status active | paused | interrupted
    std::vector<TaskRecord> tasks;                 // of those sessions, status not approved/rejected/cancelled/skipped
    std::vector<ProposalRecord> proposals;         // pending; candidate -> task -> session targets the branch
    std::optional<CheckpointRecord> checkpoint;    // latest of the branch
    std::vector<std::string> draftKeys;            // keys of its draft bundle, sorted
};
// One read snapshot; writes nothing. Errors: ws.switch.unknown, ws.store.*.
Result<PendingWork> pendingWork(WorkspaceService& service, std::string_view branch);

// The single cross-branch guard. Ok when `origin` is empty (work recorded before MG-382: branch unknown) or equals
// `active`. Error ws.bridge.branch: "prepared for branch <origin>; the active branch is <active>".
Status requireOrigin(const BranchRecord& active, const std::optional<BranchId>& origin, std::string_view originName = {});
```

## DocumentBridge / workbench bridge changes

```cpp
const BranchId& DocumentBridge::branchId() const;                      // head().branch.id
Result<CommitResult> approve(Composition, std::string_view baseToken, std::string label,
                             const std::optional<BranchId>& origin = std::nullopt);
Result<CommitResult> commitEnvelope(RevisionEnvelope, ChangeKind, std::string_view baseToken, std::string label,
                                    const std::optional<BranchId>& origin = std::nullopt);
Result<CommitResult> acceptStoredCandidate(DocumentBridge&, const RevisionId&, const std::string& hash,
                                           std::string_view baseToken, std::string label,
                                           const std::optional<BranchId>& origin = std::nullopt);
struct WorkbenchPreview { ...; std::optional<BranchId> originBranch; };  // set by previewOnWorkspace
```

The guard runs before any service call; a refusal sets lastError() and writes nothing.

## orch changes

- `CandidateRecord::branch` (`std::optional<ws::BranchId>`), JSON member `"branch"` only when set; store functions set it
  from `base.branch.id`; `approveCandidate` passes it as origin.
- `SyncedDocument`: `homeBranch()`; `switchBranch` and gestures run a pass only while the home branch is active, from the
  last head observed on it. On a foreign branch the report has `ran = false`.

## mg::tl (include/midigenesis/timeline/selection_carry.h)

```cpp
struct SelectionState { std::vector<StableId> tracks; StableId active = 0; std::vector<StableId> notes;
                        std::optional<RangeScope> range; };
struct CarriedSelection { SelectionState kept; std::size_t droppedTracks = 0, droppedNotes = 0; bool rangeDropped = false;
                          bool activeDropped = false; };
SelectionState selectionStateOf(const SharedSelection& s);
CarriedSelection carrySelection(const SelectionState& from, const Composition& target);  // deterministic, never fails
void applyCarried(SharedSelection& s, const CarriedSelection& c);
```

## Studio (src/gui/document.h)

```cpp
bool switchBranch(const QString& branch, mg::tl::SharedSelection* selection = nullptr, QString* error = nullptr);
QString activeBranch() const;          // name; "" in legacy mode
QStringList branchNames() const;       // non-archived, creation order
std::optional<mg::tl::CarriedSelection> lastCarry() const;
bool approve(const Composition&, const QString& baseToken, const QString& label, QString* error, const QString& originBranchId);
bool acceptStoredCandidate(..., QString* error, const QString& originBranchId);
```

Error codes: ws.switch.unknown, ws.switch.archived, ws.bridge.branch, doc.ws.no_workspace, plus the MG-342 save error
code when the pending edit could not be stored (switch refused).
