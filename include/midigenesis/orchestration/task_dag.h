#pragma once
// Task DAG (MG-358). Contract: specs/358-mg-358-task-dag/contracts/task-dag.md.
// The durable plan of a song session as a dependency graph (autocreator.md section 6: lead plan -> harmonic/motif
// foundation -> independent track/section tasks -> orchestration -> expression -> review), not 20 independent chats.
// Each planned task has a stable plan key, a kind (mapped to one of the 20 role profiles) and a region (whole song or a
// section's bars). Edges that would close a cycle are refused with the cycle path, so a graph is always acyclic and
// executable; readiness counts only succeeded prerequisites (MG-357 states). MG-359 persists tasks and edges. Part of
// mg_core: pure and deterministic, no Qt, no storage, no network.
#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/task_lifecycle.h"

namespace mg::orch {

enum class TaskKind { Form, Harmony, Motif, Bass, Rhythm, Orchestration, Expression, Review };
inline constexpr std::size_t kTaskKindCount = 8;
inline constexpr std::size_t kMaxPlannedTasks = 512;
inline constexpr std::size_t kMaxPrerequisites = 64;
inline constexpr std::size_t kMaxPlanSections = 64;
inline constexpr std::size_t kMaxRegionLabelBytes = 64;
inline constexpr int kMaxPlanBar = 100000;
inline constexpr const char* kTaskDagSchema = "mg.task.dag/1";

const std::array<TaskKind, kTaskKindCount>& allTaskKinds();
std::string_view taskKindName(TaskKind k);  // form | harmony | motif | bass | rhythm | orchestration | expression | review
std::optional<TaskKind> taskKindFromName(std::string_view name);
// The built-in role profile that performs this kind (FR-002).
std::string_view roleForTaskKind(TaskKind k);
// Kinds a task of kind `k` waits for when their regions overlap (FR-010).
const std::vector<TaskKind>& prerequisiteKinds(TaskKind k);

struct TaskRegion {
    bool song = true;   // whole song
    std::string label;  // section only: display label, 1..64 bytes
    int fromBar = 0;    // section only: 1-based inclusive
    int toBar = 0;
    static TaskRegion wholeSong() { return TaskRegion{}; }
    static TaskRegion section(std::string label, int fromBar, int toBar) { return TaskRegion{false, std::move(label), fromBar, toBar}; }
    // True when the regions share a bar; the whole song overlaps everything.
    bool overlaps(const TaskRegion& o) const;
    bool operator==(const TaskRegion&) const = default;
};
Status validateRegion(const TaskRegion& r);  // orch.dag.region
// [a-z0-9][a-z0-9_.:@-]{0,95}
bool isValidPlanKey(std::string_view key);
// MG-4749: a task that only holds the paid answers of a role that has no work in the plan. The person's approval of the plan, the
// next task to run and the end of the session don't depend on it.
inline constexpr std::string_view kAnswerTaskPrefix = "answers@";
bool isAnswerTask(std::string_view key);

struct PlannedTask {
    std::string key;
    TaskKind kind = TaskKind::Form;
    TaskRegion region;
    std::string role;  // a built-in role profile id
    std::vector<std::string> prerequisites;  // plan keys, insertion order
    // MG-1591: an optional task may be skipped (TaskState::Cancelled); its dependents then run through `fallback`, the
    // planned way to do without it (1..200 bytes, required for optional tasks, empty for required ones).
    bool optional = false;
    std::string fallback;
};
inline constexpr std::size_t kMaxFallbackBytes = 200;

class TaskGraph {
public:
    // Adds a task with prerequisites that must already exist (so it cannot close a cycle). Errors: orch.dag.key,
    // orch.dag.duplicate, orch.dag.unknown, orch.dag.self, orch.dag.limit, orch.dag.region, orch.dag.role,
    // orch.dag.fallback (MG-1591). Unchanged
    // on error; duplicate prerequisites in the list are stored once.
    Status addTask(PlannedTask task);
    // `task` waits for `dependsOn`. Idempotent for an existing edge. Errors: orch.dag.unknown, orch.dag.self,
    // orch.dag.limit, orch.dag.cycle (message names the path "a -> b -> ... -> a"). Unchanged on error.
    Status addDependency(std::string_view task, std::string_view dependsOn);

    const std::vector<PlannedTask>& tasks() const { return tasks_; }
    const PlannedTask* find(std::string_view key) const;
    std::size_t edgeCount() const;
    // Kahn's algorithm; among available tasks the earliest added comes first.
    std::vector<std::string> topologicalOrder() const;
    // True when `ancestor` is a direct or indirect prerequisite of `task`.
    bool dependsOn(std::string_view task, std::string_view ancestor) const;
    // True when neither task depends (directly or indirectly) on the other; false for unknown keys or a == b.
    bool independent(std::string_view a, std::string_view b) const;

    // {"schema":"mg.task.dag/1","tasks":[{"key","kind","role","region":{...},"prerequisites":[...]}]}
    Json toJson() const;
    // Loads tasks, then adds edges in stored order with every check (a stored cycle -> orch.dag.cycle). Errors:
    // orch.dag.json (shape) and all add errors.
    static Result<TaskGraph> fromJson(const Json& j);

private:
    std::optional<std::size_t> indexOf(std::string_view key) const;
    // Path of prerequisite links from `from` to `to` (inclusive), empty when unreachable.
    std::vector<std::size_t> path(std::size_t from, std::size_t to) const;
    std::vector<PlannedTask> tasks_;
    std::map<std::string, std::size_t, std::less<>> index_;
};

struct BlockedTask {
    std::string key;
    std::vector<std::string> blockedBy;  // prerequisites not satisfied, prerequisite order
    // MG-1591: "waits for <key> (<state>)" per missing prerequisite, joined by "; " ("<key> was skipped but is
    // required" for a cancelled required one).
    std::string reason;
};
// MG-1591: a dependent that runs because an optional prerequisite was skipped.
struct FallbackUse {
    std::string task;
    std::string skipped;
    std::string fallback;
};
struct ReadyReport {
    std::vector<std::string> ready;    // queued tasks whose prerequisites are all satisfied, topological order
    std::vector<BlockedTask> blocked;  // the other queued tasks, topological order
    std::vector<FallbackUse> fallbacks;  // MG-1591: per ready task and skipped optional prerequisite, topological order
};
// Keys missing from `states` count as queued.
// A prerequisite is satisfied when it succeeded, or (MG-1591) when it is optional and was skipped (cancelled).
ReadyReport readyTasks(const TaskGraph& graph, const std::map<std::string, TaskState, std::less<>>& states);
// MG-1591: whether `key` may start now. Errors: orch.dag.unknown; orch.dag.blocked ("<key> cannot start: <reason>").
Status checkCanStart(const TaskGraph& graph, const std::map<std::string, TaskState, std::less<>>& states, std::string_view key);

struct SongSection {
    std::string label;
    int fromBar = 1, toBar = 1;
};
// Default plan (FR-010): form/harmony/motif@song, per section i bass/rhythm/orchestration/expression@sNN, review@song;
// edges from the precedence table restricted to overlapping regions. Errors: orch.dag.limit (> 64 sections),
// orch.dag.region (invalid or overlapping sections).
Result<TaskGraph> planSongDag(const std::vector<SongSection>& sections);

}  // namespace mg::orch
