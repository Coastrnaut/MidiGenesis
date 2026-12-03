// MG-469 progress map (Qt-free, every preset): a track x section matrix whose statuses come only from stored tasks and
// approval moves. A two-section, two-track song with a durable session drives every status: not started, queued
// (waiting for a prerequisite), running, draft (waiting for approval, and completed without an approval move),
// approved (the person's approve move), blocked (failed task, and queued behind a failed prerequisite). An independent
// oracle recomputes every cell from the stored task rows; no cell text has a percent or an estimate; a task naming a
// track the song lacks gets its own row; reading writes nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>

#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/progress_map.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/task_dag.h"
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

Composition song() {
    Composition c;
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}, {"chorus", "chorus", 4, 4, 0.5, 0.5, false}};
    for (const char* name : {"Bass", "Drums"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        Note n;
        n.id = c.allocateId();
        n.start = 0;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
        c.tracks.push_back(t);
    }
    return c;
}

std::size_t rowOf(const ProgressMap& m, const char* name) {
    for (std::size_t i = 0; i < m.rows.size(); ++i)
        if (m.rows[i].name == name) return i;
    return m.rows.size();
}
}  // namespace

MG_TEST_MAIN(agentviz_progress_map_check) {
    // No session: every cell not started; one row per track, one column per section (no outside column).
    const Composition s = song();
    const ProgressMap empty = buildProgressMap(s, nullptr);
    check(empty.rows.size() == 2 && empty.columns.size() == 2 && empty.cellsWithStatus(ProgressStatus::NotStarted) == 4, "empty map");
    check(empty.columns[1].fromBar == 5 && empty.columns[1].toBar == 8, "section bars 1-based inclusive");

    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "progress").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    check(person.edit(s, "seed").ok(), "seed");
    SessionService sessions(store);
    DurableSessionConfig cfg;
    cfg.branch = "main";
    // Plan: form/harmony/motif @song; bass/rhythm/orchestration/expression per section; review @song.
    auto created = sessions.create(cfg, planSongDag({{"verse", 1, 4}, {"chorus", 5, 8}}).value(), TaskActor::user());
    check(created.ok(), "session");
    if (!created.ok()) return 1;
    const auto sid = created.value().record.id;
    auto id = [&](const char* key) { return created.value().task(key)->record.id; };
    const auto sys = TaskActor::systemActor();
    const auto user = TaskActor::user();
    auto move = [&](const char* key, std::initializer_list<TaskState> path, const TaskActor& last) {
        auto v = sessions.load(sid).value();
        auto st = v.task(key)->state;
        std::uint32_t n = v.task(key)->transitionCount();
        std::size_t i = 0;
        for (auto to : path) {
            const bool isLast = ++i == path.size();
            check(sessions.transition(id(key), st, n, to, isLast ? last : sys, std::string("move to ") + std::string(taskStateName(to))).ok(), key);
            st = to;
            ++n;
        }
    };
    // Scope bass and rhythm tasks to tracks: bass -> Bass, rhythm -> Drums, expression@s02 -> "Strings" (not in the song).
    {
        AssignmentService assign(store);
        auto scope = [&](const char* key, std::vector<std::string> tracks) {
            auto cur = assign.current(id(key)).value();
            auto next = cur.assignment;
            next.scope.tracks = std::move(tracks);
            check(assign.reassign(id(key), cur.version, next, user, "scope tracks").ok(), "reassign tracks");
        };
        scope("bass@s01", {"Bass"});
        scope("bass@s02", {"Strings"});
        scope("rhythm@s01", {"Drums"});
        scope("rhythm@s02", {"Drums"});
        scope("orchestration@s01", {"Drums"});
        scope("orchestration@s02", {"Drums"});
        scope("expression@s01", {"Drums"});
        scope("expression@s02", {"Drums"});
    }
    move("review@song", {TaskState::Cancelled}, user);  // not counted
    // form: approved by the person; harmony: completed by the system (draft); motif: waiting for approval (draft);
    move("form@song", {TaskState::Ready, TaskState::Running, TaskState::WaitingApproval, TaskState::Succeeded}, user);
    move("harmony@song", {TaskState::Ready, TaskState::Running, TaskState::Succeeded}, sys);
    move("motif@song", {TaskState::Ready, TaskState::Running, TaskState::WaitingApproval}, sys);
    // bass@s01 running; rhythm@s01 failed; rhythm@s02 cancelled.
    move("bass@s01", {TaskState::Ready, TaskState::Running}, sys);
    move("rhythm@s01", {TaskState::Ready, TaskState::Running, TaskState::Failed}, sys);
    move("rhythm@s02", {TaskState::Cancelled}, user);

    const auto before = [&] {
        auto r = store.read().value();
        return std::to_string(r->maxSequence().value()) + "|" + std::to_string(r->events(100000).value().size());
    }();
    auto mapR = progressMapFor(svc, sid);
    check(mapR.ok(), "map loaded");
    if (!mapR.ok()) return 1;
    const auto& m = mapR.value();
    {
        auto r = store.read().value();
        check(std::to_string(r->maxSequence().value()) + "|" + std::to_string(r->events(100000).value().size()) == before, "reading writes nothing");
    }
    check(m.rows.size() == 3 && m.rows[2].name == "Strings" && m.rows[2].missing, "missing track row");
    check(m.columns.size() == 2, "no outside column needed");
    check(m.cancelled == 2 && m.tasks == created.value().tasks.size(), "task counts (rhythm@s02 and review cancelled)");

    const auto bass = rowOf(m, "Bass"), drums = rowOf(m, "Drums"), strings = rowOf(m, "Strings");
    using P = ProgressStatus;
    auto n = [&](std::size_t r, std::size_t c, P st) { return m.cell(r, c).counts[static_cast<std::size_t>(st)]; };
    // Bass x verse: form approved, harmony and motif drafts, bass@s01 running -> running.
    check(m.cell(bass, 0).status == P::Running, "bass verse running");
    check(n(bass, 0, P::Approved) == 1 && n(bass, 0, P::Draft) == 2 && n(bass, 0, P::Running) == 1, "bass verse counts");
    check(m.cell(bass, 0).text() == "running (1 running, 2 draft, 1 approved)", "cell text with exact counts");
    // Bass x chorus: only the song-wide approval and drafts -> draft.
    check(m.cell(bass, 1).status == P::Draft, "bass chorus draft");
    // Drums x verse: rhythm@s01 failed, orchestration@s01 and expression@s01 behind it -> 3 blocked.
    check(m.cell(drums, 0).status == P::Blocked && n(drums, 0, P::Blocked) == 3, "drums verse blocked");
    // Drums x chorus: rhythm@s02 cancelled (not counted) blocks orchestration@s02 and expression@s02.
    check(m.cell(drums, 1).status == P::Blocked && n(drums, 1, P::Blocked) == 2, "drums chorus blocked by a cancelled prerequisite");
    // Strings (named by bass@s02, not in the song): verse not started, chorus queued (waiting for motif@song).
    check(m.cell(strings, 0).status == P::NotStarted && m.cell(strings, 0).text() == "not started", "strings verse not started");
    check(m.cell(strings, 1).status == P::Queued, "strings chorus queued");
    check(m.cellLabel(strings, 1).find("waiting for") != std::string::npos, "queued reason names the prerequisite");
    check(m.cellLabel(drums, 1).find("prerequisite rhythm@s02 cancelled") != std::string::npos, "blocked reason names the cause");
    // Harmony completed by the system is a draft, never approved; form's approval move makes it approved.
    for (const auto& t : m.cell(bass, 0).tasks) {
        if (t.key == "harmony@song") check(t.status == P::Draft && t.reason == "completed without an approval move", "system completion is draft");
        if (t.key == "form@song") check(t.status == P::Approved, "person's approval is approved");
    }

    // Oracle: recompute every cell from the stored rows and recorded moves, independently of the map code.
    auto view = sessions.load(sid).value();
    std::map<std::string, int> oracle;  // task key -> status index (-1 cancelled)
    for (const auto& t : view.tasks) {
        int st = -1;
        bool userApproved = false;
        for (const auto& h : t.history) userApproved = userApproved || (h.to == TaskState::Succeeded && h.from == TaskState::WaitingApproval && h.actor == "user");
        switch (t.state) {
            case TaskState::Cancelled: st = -1; break;
            case TaskState::Running: st = 2; break;
            case TaskState::WaitingApproval: st = 3; break;
            case TaskState::Succeeded: st = userApproved ? 4 : 3; break;
            case TaskState::Failed:
            case TaskState::Interrupted:
            case TaskState::Uncertain: st = 5; break;
            default: {
                st = 1;
                // Any ancestor (graph from the stored plan) that failed, was cancelled, interrupted or uncertain blocks.
                for (const auto& u : view.tasks) {
                    if (!view.graph.dependsOn(t.key, u.key)) continue;
                    const auto ps = u.state;
                    if (ps == TaskState::Failed || ps == TaskState::Cancelled || ps == TaskState::Interrupted || ps == TaskState::Uncertain) st = 5;
                }
            }
        }
        oracle[t.key] = st;
    }
    for (std::size_t r = 0; r < m.rows.size(); ++r)
        for (std::size_t c = 0; c < m.columns.size(); ++c) {
            std::size_t counts[6] = {};
            for (const auto& t : view.tasks) {
                const int st = oracle[t.key];
                if (st < 0) continue;
                const auto& reg = t.assignment.scope.region;
                const bool col = reg.song || (reg.fromBar <= m.columns[c].toBar && m.columns[c].fromBar <= reg.toBar);
                const auto& tr = t.assignment.scope.tracks;
                bool row = false;
                if (tr.empty()) row = !m.rows[r].missing;
                for (const auto& trackName : tr) row = row || trackName == m.rows[r].name;
                if (col && row) ++counts[st];
            }
            for (int k = 1; k < 6; ++k) check(m.cell(r, c).counts[k] == counts[k], "oracle counts");
            const ProgressStatus order[] = {ProgressStatus::Blocked, ProgressStatus::Running, ProgressStatus::Draft, ProgressStatus::Queued,
                                            ProgressStatus::Approved};
            ProgressStatus expect = ProgressStatus::NotStarted;
            for (auto o : order)
                if (counts[static_cast<std::size_t>(o)] > 0) {
                    expect = o;
                    break;
                }
            check(m.cell(r, c).status == expect, "oracle status");
            check(!containsPercentOrEstimate(m.cellLabel(r, c)), "no percent in cells");
        }
    // Every status of the vocabulary is reachable and has a unique cue.
    for (int k = 0; k < 6; ++k) {
        const auto w = progressStatusWord(static_cast<ProgressStatus>(k));
        check(vizCue(w).word == w, "cue for each progress status");
        check(vizThemeColor("high-contrast", vizCue(w).colorToken).has_value(), "token exists");
    }
    check(m.cellLabel(bass, 0).find(std::string(vizCue("running").symbol)) != std::string::npos, "cell label carries the symbol");
    check(m.text().find("session " + sid.str()) != std::string::npos, "text names the session");
    check(!progressMapFor(svc, ws::processIdGenerator().next<ws::IdKind::Session>().value()).ok(), "missing session refused");

    if (failures == 0) std::printf("agentviz_progress_map_check: OK (%zu cells)\n", m.cells.size());
    return failures == 0 ? 0 : 1;
}
