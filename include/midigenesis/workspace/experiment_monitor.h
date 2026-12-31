#pragma once
// MG-3635 (F26): the read model behind the experiment monitor. Qt-free (std::filesystem and mg::Json only), so the
// studio panel's worker threads and the CLI (`midigenesis experiment status|cancel`, MG-3634) share it. It reads one server-owned experiment root, the same
// folder that `scripts/morph_stdio.py --handoff-root` and `midigenesis experiment` write:
//   <root>/experiment-<run_id>/ experiment.json (run_id, plan digest), plan.json or intent.json, result.json
//                                (mg.experiment.result/1), cancel, checkpoint-*.json, work/<proof>/manifest.json
//   <root>/<any>/ plan.json, run.json (mg.experiment.run/1), result.json, cancel: a lifecycle controller workspace
//                                (MG-3629) without experiment.json; its row id is the first 32 hex of SHA-256 of the folder name
//   <root>/revisions/*.json      revision records {id, parent, title, chart, source_sha256, midi_sha256, verified, state}
//   <root>/pointers/<title>.json the private selection pointer {title, revision, generation, prior:[revision...]}
// Divergence note (2026-12-16): MG-3629 (F20 controller) and MG-3632 (F23 revision store) are not merged yet. This
// reader follows their contracts in MGCHART-TAKEOVER.md and specs/3629, specs/3632: run states queued, running, paused,
// completed, retained and failed (an explicit `state` field of the run record wins over the derived one), immutable
// JSON revision records and a generation-checked pointer. The two write operations (cancel, rollback) are the only
// writes; both check what they change first and write atomically (new file, then rename). When MG-3632 lands its
// store replaces FolderMonitorSource::rollback behind the same MonitorSource interface. MG-3635 amendment 001: a title
// whose pointer belongs to the MG-3632 store rolls back through RevisionStore::rollback under the title lease.
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::monitor {

struct RunRow {
    std::string runId;
    std::string title;     // three-digit title id or the plan's id; "-" when the plan names none
    std::string question;
    std::string state;     // queued, running, paused, completed, retained, failed
    std::string stop;      // the run record's stop reason, verbatim
    std::string decision;  // retain, select, ... verbatim
    bool promoted = false;
    bool stale = false;    // state running but the record was not updated within the stale window
    int completed = 0, pending = 0, failed = 0, skipped = 0;
    std::int64_t updatedSeconds = 0;  // seconds since the epoch of the last record write
};

struct ChoiceRow {
    std::string id, state, reason, alias;
    bool control = false, eligible = false, useful = false;
    std::optional<double> chartDelta, midiDelta, chartFromOriginal, midiFromOriginal;
    std::vector<std::pair<std::string, double>> terms;  // named score terms of this choice, when recorded
};

struct RevisionNode {
    std::string id, parent, title, label, state, chart, sourceSha, midiSha;
    bool verified = false;
    bool current = false;  // the title's private pointer names this revision
    bool candidate = false;  // derived from a run's choice, not a stored revision
};

struct EvidenceLink {
    std::string label, relativePath, sha256;  // relativePath is relative to the root; sha256 empty when not recorded
    bool exists = false;
    bool matches = true;  // false when a recorded sha256 differs from the file on disk
};

struct DiffLine {
    char op = ' ';  // ' ' unchanged, '-' removed, '+' added
    std::string text;
    bool protectedLane = false;  // the line belongs to a lane the plan locks
};

struct PointerState {
    std::string title, revision;
    std::int64_t generation = 0;
    std::vector<std::string> prior;
    std::string note;  // MG-4916: after going back: what the person must know, empty as a rule
};

struct RunDetail {
    RunRow row;
    std::vector<ChoiceRow> choices;
    std::vector<RevisionNode> revisions;
    std::vector<EvidenceLink> evidence;
    std::vector<std::string> protectedLanes;
    std::optional<PointerState> pointer;
};

// The shared service the panel talks to. Reads may run on worker threads at the same time; the two writes are
// called from one thread.
class MonitorSource {
public:
    virtual ~MonitorSource() = default;
    virtual Result<std::vector<RunRow>> listRuns() = 0;
    virtual Result<RunDetail> detail(const std::string& runId) = 0;
    // Line diff of two revisions' chart files; protected lanes come from the run's plan.
    virtual Result<std::vector<DiffLine>> diff(const std::string& runId, const std::string& fromRevision, const std::string& toRevision) = 0;
    // Records a cancel request for a queued or running run (the run honours it at its next step boundary).
    virtual Status requestCancel(const std::string& runId) = 0;
    // Restores the title's previous selection when the pointer generation still equals expectedGeneration.
    virtual Result<PointerState> rollback(const std::string& title, std::int64_t expectedGeneration) = 0;
};

class FolderMonitorSource : public MonitorSource {
public:
    explicit FolderMonitorSource(std::filesystem::path root, std::int64_t staleSeconds = 600);
    Result<std::vector<RunRow>> listRuns() override;
    Result<RunDetail> detail(const std::string& runId) override;
    Result<std::vector<DiffLine>> diff(const std::string& runId, const std::string& fromRevision, const std::string& toRevision) override;
    Status requestCancel(const std::string& runId) override;
    Result<PointerState> rollback(const std::string& title, std::int64_t expectedGeneration) override;
    const std::filesystem::path& root() const { return root_; }
    void setStoreBoundaryForTest(std::function<bool(const std::string&)> at) { storeBoundary_ = std::move(at); }  // StoreOptions::crashAt

private:
    Result<std::filesystem::path> runFolder(const std::string& runId) const;
    // MG-3635 amendment 001: the rollback of a title whose pointer belongs to the MG-3632 revision store.
    Result<PointerState> storeRollback(const std::string& title, std::int64_t expectedGeneration, std::chrono::steady_clock::time_point until);
    std::filesystem::path root_;
    std::int64_t staleSeconds_;
    std::function<bool(const std::string&)> storeBoundary_;
};

// Derives one of the six run states from a run record (mg.experiment.result/1 or a record with an explicit state).
std::string runState(const Json& result, bool hasResult);
// Plain line diff (longest common subsequence) with protected-lane marks; a lane is the line's first token.
std::vector<DiffLine> lineDiff(const std::string& before, const std::string& after, const std::vector<std::string>& protectedLanes);
// One run workspace (a folder holding experiment.json), as `midigenesis experiment status|cancel WORKSPACE` and the
// chart.experiment status and cancel actions see it. runStatus returns result.json as written, or
// {"run_id": ID, "stop": "queued"} before the first write. A lifecycle controller workspace (run.json, MG-3629) is
// answered by exper::status and exper::cancel, with the same refusal of a finished run. cancelRun records a cancel request (file `cancel`,
// {"at": ns}) for a queued or running run and refuses any other state with monitor.cancel.not_running.
Result<Json> runStatus(const std::filesystem::path& workspace);
Status cancelRun(const std::filesystem::path& workspace);

// True for a 32-character lowercase hex run id.
bool validRunId(const std::string& id);

}  // namespace mg::monitor
