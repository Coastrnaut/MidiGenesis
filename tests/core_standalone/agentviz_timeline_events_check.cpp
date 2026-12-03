// MG-470 timeline task events (Qt-free, every preset): task bars and proposal markers from stored records, one lane per
// role, bars mapped through the arrangement timeline's time map and viewport. An every-pixel oracle over the drawn
// rectangles checks that a click resolves to exactly the event drawn there (proposal markers on top), and every
// event's region selection equals the bars and tracks of its stored assignment (MG-435 selectBars). Unknown tracks are
// refused, never widened; reading writes nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_timeline_events.h"
#include "midigenesis/timeline/render.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}, {"chorus", "chorus", 4, 4, 0.5, 0.5, false}};
    for (const char* name : {"Bass", "Drums"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        for (int b = 0; b < 8; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = 480;
            n.pitch = 40;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
}  // namespace

MG_TEST_MAIN(agentviz_timeline_events_check) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "events").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    check(person.edit(song(), "seed").ok(), "seed");
    SessionService sessions(store);
    DurableSessionConfig cfg;
    cfg.branch = "main";
    auto created = sessions.create(cfg, planSongDag({{"verse", 1, 4}, {"chorus", 5, 8}}).value(), TaskActor::user());
    check(created.ok(), "session");
    if (!created.ok()) return 1;
    const auto sid = created.value().record.id;
    auto id = [&](const char* key) { return created.value().task(key)->record.id; };
    {
        AssignmentService assign(store);
        auto cur = assign.current(id("bass@s02")).value();
        auto next = cur.assignment;
        next.scope.tracks = {"Bass"};
        check(assign.reassign(id("bass@s02"), 1, next, TaskActor::user(), "bass only").ok(), "scope bass");
        cur = assign.current(id("rhythm@s01")).value();
        next = cur.assignment;
        next.scope.tracks = {"Strings"};  // not in the song
        check(assign.reassign(id("rhythm@s01"), 1, next, TaskActor::user(), "strings").ok(), "scope strings");
    }
    check(sessions.transition(id("form@song"), TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok(), "ready");
    check(sessions.transition(id("form@song"), TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok(), "running");
    // A stored candidate for bass@s02 (a proposal marker).
    const auto base = svc.snapshot("main").take();
    NotePatch p;
    p.add = {NoteAdd{"Bass", 45, 5 * kBar, 240, 90}};
    const auto r = checkNotePatch(base.envelope.score, IngestScope::bars("bass_specialist", 5, 8, {"Bass"}), p);
    check(r.outcome == IngestOutcome::Accepted, "patch accepted");
    auto stored = storeIngestedCandidate(svc, ws::processIdGenerator(), id("bass@s02"), CandidateProvenance{"bass_specialist", "offline", "", false},
                                         base, r, ws::UtcTime{1700000000000});
    check(stored.ok(), "candidate stored");

    const auto seqBefore = store.read().value()->maxSequence().value();
    auto t = taskTimelineFor(svc, sid);
    check(t.ok(), "timeline loaded");
    if (!t.ok()) return 1;
    check(store.read().value()->maxSequence().value() == seqBefore, "reading writes nothing");
    const auto& tt = t.value();
    const std::size_t tasks = created.value().tasks.size();
    check(tt.events.size() == tasks + 1, "one event per task plus one proposal marker");
    check(tt.songBars == 8, "song bars");
    // Lanes: one per role in first-task order.
    check(tt.laneRoles.size() == 8 && tt.laneRoles[0] == "form_specialist", "lanes by role");
    for (const auto& e : tt.events) check(tt.laneRoles[e.lane] == e.role, "event in its role's lane");
    const auto& marker = tt.events.back();
    check(marker.kind == TaskEventKind::Proposal && marker.key == "bass@s02" && marker.candidateRevision == stored.value().record.candidateRevision.str(),
          "proposal marker is the stored candidate");
    check(marker.fromBar == 5 && marker.toBar == 8, "marker region = task region");
    for (const auto& e : tt.events) check(!containsPercentOrEstimate(e.label()), "no percent in labels");
    check(tt.details(tt.events.size() - 1).find(stored.value().record.candidateRevision.str()) != std::string::npos, "marker details name the candidate");

    // Geometry and every-pixel hit oracle.
    const Composition s = svc.snapshot("main").take().envelope.score;
    auto timeline = tl::Timeline::build(s).value();
    tl::TimelineLayout layout;
    layout.width = 1000;
    roll::Viewport vp;
    vp.width = layout.canvasWidth();
    vp.zoom = {1, 16};  // 1 px per 16 ticks: 120 px per bar
    const auto canvas = layout.canvasViewport(vp);
    const auto rects = taskEventRects(tt, timeline, canvas, layout.headerWidth);
    check(rects.size() == tt.events.size(), "one rect per event");
    for (const auto& rc : rects) {
        const auto& e = tt.events[rc.event];
        const std::int64_t x0 = layout.headerWidth + canvas.xOfTick(timeline.timeMap().barToTick(e.fromBar - 1));
        check(rc.x == x0, "rect starts at the region's first bar");
        if (e.kind == TaskEventKind::Task)
            check(rc.x + rc.w == layout.headerWidth + canvas.xOfTick(timeline.timeMap().barToTick(e.toBar)), "task bar ends at the region's end");
        else
            check(rc.w >= 24 && rc.h >= 20, "marker target at least 24 px wide");
    }
    std::size_t probed = 0, mismatched = 0;
    const int lanes = static_cast<int>(tt.laneRoles.size());
    for (int y = 0; y < lanes * kEventLaneHeight; ++y)
        for (int x = 0; x < layout.width; ++x) {
            // Oracle: the last rect containing the point (proposal markers were appended last).
            std::optional<std::size_t> expect;
            for (const auto& rc : rects)
                if (x >= rc.x && x < rc.x + rc.w && y >= rc.y && y < rc.y + rc.h) expect = rc.event;
            if (hitTaskEvent(rects, x, y) != expect) ++mismatched;
            ++probed;
        }
    check(mismatched == 0, "every pixel resolves to the drawn event");
    // The marker wins over the bass@s02 bar under it.
    for (const auto& rc : rects)
        if (tt.events[rc.event].kind == TaskEventKind::Proposal)
            check(hitTaskEvent(rects, rc.x + 2, rc.y + 2) == rc.event, "marker on top");

    // Exact region selection.
    for (const auto& e : tt.events) {
        auto scope = taskEventScope(e, timeline, s);
        if (e.key == "rhythm@s01") {
            check(!scope.ok() && scope.error().code == "orch.timeline.tracks", "unknown track refused, never widened");
            continue;
        }
        check(scope.ok(), "scope resolves");
        if (!scope.ok()) continue;
        check(scope.value().firstBar == e.fromBar - 1 && scope.value().endBar == e.toBar, "bars exactly the region");
        if (e.key == "bass@s02") check(scope.value().tracks == std::vector<StableId>{s.tracks[0].id}, "tracks exactly the scope");
        if (e.key == "form@song") check(scope.value().tracks.size() == 2 && e.wholeSong, "whole song covers every lane");
    }
    if (failures == 0) std::printf("agentviz_timeline_events_check: OK (%zu events, %zu pixels)\n", tt.events.size(), probed);
    return failures == 0 ? 0 : 1;
}
