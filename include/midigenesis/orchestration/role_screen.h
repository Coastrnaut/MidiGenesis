#pragma once
// MG-1599 (CAP-0219): facts a role screen shows before a run, as data and plain text (Qt-free, no provider):
//  AC-1 one table of the effective pitch range of each part role (override > low tuning > usual range);
//  AC-2 the tool set of every role, from the run settings alone, before anything is sent;
//  AC-3 a stored example output of each runnable role, "none" for contract-only roles;
//  AC-4 the task graph difference after a constraint change (added, removed, changed prerequisites).
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/task_dag.h"

namespace mg::orch {

struct RoleRangeRow {
    TrackRole role = TrackRole::Other;
    int low = 0, high = 127;
    std::string source;  // override | tuning | usual
};
// One row per part role of the song's tracks (first track of a role decides its program) and per overridden role, in
// TrackRole order. Overrides: role -> {low, high}, MIDI 0..127, low <= high. Errors: orch.roles.range.
Result<std::vector<RoleRangeRow>> effectiveRoleRanges(const Composition& song, const std::map<TrackRole, std::pair<int, int>>& overrides);
// "<role>: <low>..<high> (<source>)" per row, or "No roles in this song".
std::string roleRangeTableText(const std::vector<RoleRangeRow>& rows);

struct RoleToolRow {
    std::string role;
    bool toolsOn = true;
    std::vector<std::string> tools;  // empty when tools are off or the role has no tools
};
// The tool set of each role (in the given order) from the run settings. Errors: orch.roles.unknown.
Result<std::vector<RoleToolRow>> roleToolListing(const std::vector<std::string>& roles, bool toolsOn);
// "<role>: <tool>, <tool>" | "<role>: no tools" | "<role>: tools off".
std::string roleToolListingText(const std::vector<RoleToolRow>& rows);

// The stored example output of a runnable role; "none" for a contract-only role. Errors: orch.roles.unknown.
Result<std::string> roleExampleOutput(std::string_view role);

struct TaskPrerequisiteChange {
    std::string key;
    std::vector<std::string> before, after;
};
struct TaskGraphDiff {
    std::vector<std::string> added, removed;      // key order
    std::vector<TaskPrerequisiteChange> changed;  // key order: prerequisites, role or kind changed
    bool empty() const { return added.empty() && removed.empty() && changed.empty(); }
};
TaskGraphDiff diffTaskGraphs(const TaskGraph& before, const TaskGraph& after);
// "added: <key>" / "removed: <key>" / "changed: <key> (<before> -> <after>)" lines, or "No difference".
std::string taskGraphDiffText(const TaskGraphDiff& d);

}  // namespace mg::orch
