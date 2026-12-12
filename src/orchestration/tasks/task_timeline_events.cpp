// MG-470 timeline task events: task activity and proposal markers over the arrangement (read-only).
#include "midigenesis/orchestration/task_timeline_events.h"

#include <algorithm>

#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/task_lifecycle.h"

namespace mg::orch {

std::string_view taskEventKindName(TaskEventKind k) { return k == TaskEventKind::Task ? "task" : "proposal"; }

std::string TaskTimelineEvent::label() const {
    const std::string bars = wholeSong ? "whole song" : "bars " + std::to_string(fromBar) + "-" + std::to_string(toBar);
    if (kind == TaskEventKind::Proposal) return "\xE2\x97\x86 proposal: candidate " + candidateRevision + " of " + key + ", " + bars;  // U+25C6
    const auto word = taskStateName(state);
    return std::string(vizCue(word).symbol) + " " + key + " " + std::string(word) + ", " + bars;
}

std::string TaskTimeline::details(std::size_t event) const {
    if (event >= events.size()) return {};
    const auto& e = events[event];
    std::string s;
    if (e.kind == TaskEventKind::Proposal)
        s = "Proposal marker: stored candidate " + e.candidateRevision + " on " + e.candidateBranch + " (record " + e.recordHash + ")\n";
    if (e.card < cards.size()) s += cards[e.card].text();
    return s;
}

std::string TaskTimeline::text() const {
    std::string s = "Task events - " + (session ? "session " + session->str() : std::string("no session")) + ", " +
                    std::to_string(events.size()) + " event(s) in " + std::to_string(laneRoles.size()) + " lane(s)\n";
    for (const auto& e : events) s += "lane " + std::to_string(e.lane + 1) + " (" + e.role + "): " + e.label() + "\n";
    return s;
}

TaskTimeline buildTaskTimeline(const TaskCardSet& set, int songBars) {
    TaskTimeline t;
    t.session = set.session;
    t.cards = set.cards;
    t.songBars = std::max(1, songBars);
    auto laneOf = [&](const std::string& role) {
        for (std::size_t i = 0; i < t.laneRoles.size(); ++i)
            if (t.laneRoles[i] == role) return i;
        t.laneRoles.push_back(role);
        return t.laneRoles.size() - 1;
    };
    std::vector<TaskTimelineEvent> proposals;
    for (std::size_t i = 0; i < set.cards.size(); ++i) {
        const auto& c = set.cards[i];
        TaskTimelineEvent e;
        e.kind = TaskEventKind::Task;
        e.card = i;
        e.key = c.key;
        e.role = c.role;
        e.taskId = c.task.str();
        e.state = c.state;
        e.wholeSong = c.regionScope.song;
        e.fromBar = e.wholeSong ? 1 : std::max(1, c.regionScope.fromBar);
        e.toBar = e.wholeSong ? t.songBars : std::max(e.fromBar, c.regionScope.toBar);
        e.tracks = c.tracks;
        e.lane = laneOf(c.role);
        t.events.push_back(e);
        for (const auto& r : c.results) {
            TaskTimelineEvent p = e;
            p.kind = TaskEventKind::Proposal;
            p.candidateRevision = r.candidateRevision;
            p.candidateBranch = r.candidateBranch;
            p.recordHash = r.recordHash;
            proposals.push_back(std::move(p));
        }
    }
    for (auto& p : proposals) t.events.push_back(std::move(p));
    return t;
}

Result<TaskTimeline> taskTimelineFor(ws::WorkspaceService& service, const ws::SessionId& session, std::string_view branch) {
    auto snap = service.snapshot(branch);
    if (!snap.ok()) return snap.error();
    const auto& song = snap.value().envelope.score;
    auto timeline = tl::Timeline::build(song);
    if (!timeline.ok()) return timeline.error();
    auto cards = roleTaskCardsFor(service, session);
    if (!cards.ok()) return cards.error();
    return buildTaskTimeline(cards.value(), std::max(1, timeline.value().endBar()));
}

std::vector<EventRect> taskEventRects(const TaskTimeline& t, const tl::Timeline& timeline, const roll::Viewport& canvasVp, int xOffset) {
    std::vector<EventRect> out;
    const auto& tm = timeline.timeMap();
    for (std::size_t i = 0; i < t.events.size(); ++i) {
        const auto& e = t.events[i];
        const std::int64_t x0 = xOffset + canvasVp.xOfTick(tm.barToTick(e.fromBar - 1));
        const std::int64_t x1 = xOffset + canvasVp.xOfTick(tm.barToTick(e.toBar));
        EventRect r;
        r.event = i;
        r.y = static_cast<std::int64_t>(e.lane) * kEventLaneHeight + 2;
        r.h = kEventLaneHeight - 4;
        if (e.kind == TaskEventKind::Task) {
            r.x = x0;
            r.w = std::max<std::int64_t>(1, x1 - x0);
        } else {
            r.x = x0;  // marker at the start bar of the task region, a fixed-size target
            r.w = kProposalMarkerWidth;
        }
        out.push_back(r);
    }
    return out;
}

std::optional<std::size_t> hitTaskEvent(const std::vector<EventRect>& rects, std::int64_t x, std::int64_t y) {
    for (auto it = rects.rbegin(); it != rects.rend(); ++it)  // proposals were added last: they are on top
        if (x >= it->x && x < it->x + it->w && y >= it->y && y < it->y + it->h) return it->event;
    return std::nullopt;
}

Result<tl::RangeScope> taskEventScope(const TaskTimelineEvent& e, const tl::Timeline& timeline, const Composition& song) {
    std::vector<StableId> tracks;
    for (const auto& name : e.tracks)
        for (const auto& tr : song.tracks)
            if (tr.name == name) tracks.push_back(tr.id);
    if (!e.tracks.empty() && tracks.empty())
        return Result<tl::RangeScope>::fail("orch.timeline.tracks", "none of the task's tracks is in the song");
    return tl::selectBars(timeline, song, e.fromBar - 1, e.toBar, tracks);  // exact bars; out of range is refused, never clipped
}

}  // namespace mg::orch
