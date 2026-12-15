#pragma once
// Manual edit synchronization (MG-366). Contract: specs/366-mg-366-manual-edit-synchronization/contracts/edit-sync.md.
// After every manual gesture (edit, undo, redo, branch switch) the session's pending work is re-evaluated against the
// resulting current version: tasks whose declared reads changed get MG-364 stale labels, and every pending candidate
// (not stale-labelled, not superseded by an earlier rebase, not already on the current version) is rebased by MG-365
// when nothing collides - same patch, every MG-362 check rerun, stored as a new candidate on the current version - or
// staged for review with its reasons. Gestures go through the MG-327 document bridge unchanged, so a result prepared on
// an older version can never overwrite later manual changes: approving it is refused as stale, and agents can never
// commit to the main branch. A pass never approves, dispatches work or moves a branch, is idempotent per version and
// stores nothing on a read-only workspace. Part of mg_core: no Qt, no network.
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::orch {

struct SyncTask {
    ws::TaskId task;
    ReadSet reads;
    IngestScope scope;
    bool final = false;  // succeeded or cancelled: never labelled, its candidates still re-evaluated
};

struct SyncReport {
    bool ran = false;     // false when the gesture produced no new version
    bool stored = true;   // false on a read-only workspace (computed, nothing recorded)
    std::string previousToken, headToken;
    ws::RevisionId head;
    std::vector<ws::TaskId> staleTasks;
    std::vector<std::pair<std::string, std::string>> rebased;  // (candidate record, new record on the current version)
    std::vector<ConflictRecord> conflicts;                     // staged for review
    std::vector<std::string> unchanged;                        // candidates already on the current version
};

// The sync tasks of a loaded MG-359 session: reads from readSetFor, scope from the current MG-360 assignment
// (ingestScopeOf), final for succeeded and cancelled tasks.
std::vector<SyncTask> syncTasksFor(const SessionView& session);

// One pass from `previousHead` to `head`. Errors: ws.*, cand.*, orch.*.
Result<SyncReport> synchronize(ws::WorkspaceService& service, ws::IdGenerator& ids, const std::vector<SyncTask>& tasks,
                               const ws::Snapshot& previousHead, const ws::Snapshot& head, ws::UtcTime at);

// The person's document bridge with a synchronization pass after every gesture that produced a new version.
// MG-382: the tasks belong to the branch the document was attached to (the session's target, its "home" branch). Passes
// run only while the home branch is active; on any other branch gestures and switches report ran = false and store
// nothing, so pending work never moves to another branch. Returning home runs one pass from the last head observed on
// the home branch (nothing when it did not move).
// GCC 15 (linux-ci, -O3 -Werror) reports -Wmaybe-uninitialized for the fields of an empty lastHome_ when the implicit
// move constructor below is inlined into Result<SyncedDocument> (SyncedDocument::attach). std::optional's move reads the
// payload only when it is engaged, and every field has a default (store.h), so this is a false positive. The warning is
// silenced for this class only, and only for GCC; every other warning stays on.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
class SyncedDocument {
public:
    using Clock = std::function<ws::UtcTime()>;
    static Result<SyncedDocument> attach(ws::WorkspaceService& service, std::string branch, std::vector<SyncTask> tasks,
                                         ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // The gesture's own errors are returned unchanged (no pass runs on a refused gesture).
    Result<SyncReport> edit(Composition edited, std::string label);
    Result<SyncReport> undo();
    Result<SyncReport> redo();
    Result<SyncReport> switchBranch(std::string branch);
    const ws::BranchId& homeBranch() const { return home_; }

    ws::DocumentBridge& bridge() { return *bridge_; }
    const std::vector<SyncTask>& tasks() const { return tasks_; }
    void setTasks(std::vector<SyncTask> tasks) { tasks_ = std::move(tasks); }
    const std::optional<SyncReport>& lastReport() const { return last_; }

private:
    SyncedDocument(ws::WorkspaceService& service, ws::DocumentBridge bridge, std::vector<SyncTask> tasks, ws::IdGenerator& ids, Clock clock)
        : service_(&service), bridge_(std::move(bridge)), tasks_(std::move(tasks)), ids_(&ids), clock_(std::move(clock)) {
        home_ = bridge_->head().branch.id;
    }
    Result<SyncReport> after(const ws::Snapshot& previous);
    ws::WorkspaceService* service_;
    std::optional<ws::DocumentBridge> bridge_;
    std::vector<SyncTask> tasks_;
    ws::IdGenerator* ids_;
    Clock clock_;
    std::optional<SyncReport> last_;
    ws::BranchId home_;
    std::optional<ws::Snapshot> lastHome_;  // the home head observed when the document last left the home branch
};
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif

}  // namespace mg::orch
