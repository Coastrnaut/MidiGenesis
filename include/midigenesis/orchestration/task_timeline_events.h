#pragma once
// Timeline task events (MG-470). Contract: specs/470-mg-470-timeline-task-events/contracts/timeline-events.md.
// Task activity and proposal markers laid over the arrangement timeline, from stored records only: one task event per
// durable task of a session spanning the bars of its assignment region (whole-song tasks span the whole song), in one
// lane per role (lanes in order of the role's first task), and one proposal marker per candidate stored for the task
// (MG-363) at the start bar of its task region. Geometry maps bars to the arrangement timeline's ticks and viewport,
// so the strip lines up with the timeline above it; hit testing uses exactly the drawn rectangles (proposal markers on
// top of task bars). A hit resolves to the exact region the task covers (bars and track ids of the song, through the
// MG-435 range selection) and to the task's details (MG-468 card). Nothing here writes, starts or sends anything.
// Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/role_task_cards.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/pianoroll/viewport.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class TaskEventKind { Task, Proposal };
std::string_view taskEventKindName(TaskEventKind k);  // task | proposal

struct TaskTimelineEvent {
    TaskEventKind kind = TaskEventKind::Task;
    std::size_t card = 0;          // index into TaskTimeline::cards (the task's card)
    std::string key, role, taskId;
    TaskState state = TaskState::Queued;
    bool wholeSong = false;
    int fromBar = 1, toBar = 1;    // 1-based inclusive
    std::vector<std::string> tracks;  // task scope track names (empty = all)
    std::size_t lane = 0;
    // Proposal markers only: the stored candidate.
    std::string candidateRevision, candidateBranch, recordHash;
    std::string label() const;     // "<symbol> harmony@song running, bars 1-8" | "proposal: candidate <rev> of bass@s01"
};

struct TaskTimeline {
    std::optional<ws::SessionId> session;
    std::vector<std::string> laneRoles;  // role id per lane
    std::vector<TaskTimelineEvent> events;  // task events in queue order, then proposal markers
    std::vector<TaskCard> cards;            // MG-468 cards, queue order
    int songBars = 1;
    std::string details(std::size_t event) const;  // card text, plus the candidate for a proposal marker
    std::string text() const;
};

// Pure: events from the MG-468 cards (each carries its region scope, tracks and every stored candidate).
TaskTimeline buildTaskTimeline(const TaskCardSet& cards, int songBars);
// Errors: orch.session.*, cand.*, ws.*.
Result<TaskTimeline> taskTimelineFor(ws::WorkspaceService& service, const ws::SessionId& session, std::string_view branch = "main");

// ---- geometry (shared by drawing and hit testing) ----
struct EventRect {
    std::size_t event = 0;
    std::int64_t x = 0, y = 0, w = 1, h = 1;
};
inline constexpr int kEventLaneHeight = 24;
inline constexpr int kProposalMarkerWidth = 24;  // WCAG 2.2 SC 2.5.8 minimum target
// `canvasVp` maps ticks to canvas x (TimelineLayout::canvasViewport); `xOffset` is the header width. Task bars first,
// proposal markers last (drawn on top).
std::vector<EventRect> taskEventRects(const TaskTimeline& t, const tl::Timeline& timeline, const roll::Viewport& canvasVp, int xOffset);
// The topmost event under (x, y): proposal markers before task bars. nullopt when nothing is there.
std::optional<std::size_t> hitTaskEvent(const std::vector<EventRect>& rects, std::int64_t x, std::int64_t y);

// The exact region an event covers: bars [fromBar-1, toBar) and the scope tracks matched by name (all lanes when the
// scope names none). Errors: timeline.* (stale timeline, bounds), orch.timeline.tracks (no named track is in the song).
Result<tl::RangeScope> taskEventScope(const TaskTimelineEvent& e, const tl::Timeline& timeline, const Composition& song);

}  // namespace mg::orch
