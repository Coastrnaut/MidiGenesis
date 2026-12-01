#pragma once
// Progress map (MG-469). Contract: specs/469-mg-469-progress-map/contracts/progress-map.md.
// A track x section matrix of a song for one durable orchestration session. Each cell's status is derived only from the
// stored tasks whose assignment scope covers it (region overlapping the section's bars; tracks empty = every track,
// else matched by track name) and from their recorded moves: not started (no task), queued (queued or ready, waiting
// for prerequisites that may still succeed), running, draft (a result exists that no person approved: waiting for
// approval, or completed by the system or an agent without an approval move), approved (succeeded through the
// person's approve move), blocked (failed, interrupted or uncertain, or queued behind a prerequisite that failed, was
// cancelled, was interrupted or is uncertain). Cancelled tasks do not count. A cell with several tasks shows the first
// status of blocked > running > draft > queued > approved, with the exact count of tasks per status - never a percent,
// a progress bar or an estimate. Track names a task names that the song lacks get their own row; regions outside every
// section get an "outside sections" column. Part of mg_core: no Qt, no network, no filesystem; reading writes nothing.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class ProgressStatus { NotStarted, Queued, Running, Draft, Approved, Blocked };
inline constexpr std::size_t kProgressStatusCount = 6;
std::string_view progressStatusWord(ProgressStatus s);  // not started | queued | running | draft | approved | blocked

// The status one task contributes (nullopt for cancelled tasks), with the reason ("waiting for harmony@song",
// "prerequisite bass@s01 failed", "completed without an approval move", ...).
struct TaskProgress {
    std::optional<ProgressStatus> status;
    std::string reason;
};
TaskProgress taskProgress(const SessionTaskView& task, const SessionView& session);

struct ProgressCellTask {
    std::string key, role, taskId;
    ProgressStatus status = ProgressStatus::Queued;
    std::string reason;
};

struct ProgressCell {
    ProgressStatus status = ProgressStatus::NotStarted;
    std::size_t counts[kProgressStatusCount] = {};  // tasks per status (NotStarted unused)
    std::vector<ProgressCellTask> tasks;            // queue order
    std::string text() const;  // "running (1 running, 2 approved)" | "not started"
};

struct ProgressRow {
    StableId trackId = 0;  // 0 for the "tracks not in the song" row
    std::string name;
    bool missing = false;  // named by a task but not in the song
};
struct ProgressColumn {
    std::string label;
    int fromBar = 0, toBar = 0;  // 1-based inclusive (task convention); outside column: 0, 0
    bool outside = false;
};

struct ProgressMap {
    std::optional<ws::SessionId> session;
    std::vector<ProgressRow> rows;
    std::vector<ProgressColumn> columns;
    std::vector<ProgressCell> cells;  // rows.size() * columns.size(), row-major
    std::size_t tasks = 0, cancelled = 0;
    const ProgressCell& cell(std::size_t row, std::size_t column) const { return cells[row * columns.size() + column]; }
    std::size_t cellsWithStatus(ProgressStatus s) const;
    std::string cellLabel(std::size_t row, std::size_t column) const;  // "<track>, <section bars>: <cell text>"
    std::string text() const;
};

// Pure. `session == nullptr`: every cell not started.
ProgressMap buildProgressMap(const Composition& song, const SessionView* session);
// Reads the main head and the session (one snapshot at a time). Errors: orch.session.*, ws.*.
Result<ProgressMap> progressMapFor(ws::WorkspaceService& service, const ws::SessionId& session, std::string_view branch = "main");

}  // namespace mg::orch
