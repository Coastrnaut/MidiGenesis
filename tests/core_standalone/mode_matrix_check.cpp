// Qt-free MG-2468 check (core.mode_transition_matrix, AC-4): every cell of the mode transition matrix
// (contracts/mode-transition-matrix.md in specs/2468-mg-2468-extends-mg-367-guided-mode) is tried against the real
// guided, collaborative and autonomous controllers, with a task brought into the cell's from-state by MG-357 moves and no
// approval or start given: a gated cell must be refused with its code, an allowed cell must pass the mode's gate.
// A pair outside the MG-357 table is refused in every mode. A task keeps the run policy version it started under when a
// newer one is saved; a task started afterwards gets the newer one. Planted fault PF-5: one guided cell flipped from
// gated to allowed in mode_matrix.cpp gives a mismatch here. Offline, scripted mock candidate only, no provider.
#include "mg_test_main.h"
#include <cstdio>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/mode_matrix.h"
#include "midigenesis/orchestration/run_policy.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

// The MG-357 moves from queued to `target` (shortest path over the table).
std::vector<const AllowedTransition*> pathTo(TaskState target) {
    std::map<TaskState, std::vector<const AllowedTransition*>> seen{{TaskState::Queued, {}}};
    std::deque<TaskState> todo{TaskState::Queued};
    while (!todo.empty()) {
        const TaskState s = todo.front();
        todo.pop_front();
        if (s == target) return seen[s];
        for (const auto& t : taskTransitionTable()) {
            if (t.from != s || seen.count(t.to)) continue;
            auto p = seen[s];
            p.push_back(&t);
            seen[t.to] = p;
            todo.push_back(t.to);
        }
    }
    return {};
}

TaskActor actorFor(const AllowedTransition& t, const std::string& role) {
    if (t.system) return TaskActor::systemActor();
    if (t.user) return TaskActor::user();
    return TaskActor::agent(role);
}

const char* modeName(ws::SessionMode m) {
    return m == ws::SessionMode::Guided ? "guided" : m == ws::SessionMode::Collaborative ? "collaborative" : "autonomous";
}

int matrixCells() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "matrix", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    ws::RequestJournal journal(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    CollaborativeMode collab(song, sessions, ids, mgtest::StepClock{});
    AutonomousMode autonomy(song, sessions, journal, ids, mgtest::StepClock{});

    const auto& cells = modeTransitionMatrix();
    CHECK(taskTransitionTable().size() == 23 && cells.size() == 3 * taskTransitionTable().size());
    int mismatches = 0;
    int n = 0;
    for (const ModeMatrixCell& cell : cells) {
        // One session per cell, each on its own draft branch.
        const std::string branch = "cell-" + std::to_string(++n);
        CHECK(song.createBranch(branch, ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        auto sid = mgtest::createModeSession(sessions, cell.mode, branch);
        CHECK(sid.ok());
        const ws::TaskId task = mgtest::taskId(sessions, sid.value(), "form@song");
        const std::string role = sessions.load(sid.value()).value().task("form@song")->record.role;
        for (const AllowedTransition* step : pathTo(cell.from))
            CHECK(mgtest::moveTask(sessions, sid.value(), "form@song", step->to, actorFor(*step, role)).ok());
        CHECK(sessions.load(sid.value()).value().task("form@song")->state == cell.from);
        // The guided completion gate holds only for a task that stored a candidate.
        if (cell.mode == ws::SessionMode::Guided && cell.from == TaskState::Running && cell.to == TaskState::Succeeded)
            CHECK(mgtest::produceCandidate(song, sessions, sid.value(), "form@song", branch).ok());
        const Status got = cell.mode == ws::SessionMode::Guided          ? guided.checkTransition(task, cell.to)
                           : cell.mode == ws::SessionMode::Collaborative ? collab.checkTransition(task, cell.to)
                                                                         : autonomy.checkTransition(task, cell.to);
        const bool match = cell.outcome == MatrixOutcome::Allowed ? got.ok() : (!got.ok() && got.error().code == cell.code);
        if (!match) {
            ++mismatches;
            std::fprintf(stderr, "mismatch: %s %s -> %s: table %s %s, controller %s\n", modeName(cell.mode),
                         std::string(taskStateName(cell.from)).c_str(), std::string(taskStateName(cell.to)).c_str(),
                         std::string(matrixOutcomeName(cell.outcome)).c_str(), std::string(cell.code).c_str(),
                         got.ok() ? "ok" : got.error().code.c_str());
        }
    }
    CHECK(mismatches == 0);
    // Outside the table: refused in every mode by MG-357.
    for (TaskActor a : {TaskActor::user(), TaskActor::systemActor()}) {
        auto s = checkTaskTransition(TaskState::Succeeded, TaskState::Running, a);
        CHECK(!s.ok() && s.error().code == "orch.task.transition");
    }
    std::printf("mode matrix: %zu cells, 0 mismatches\n", cells.size());
    return 0;
}

// A task keeps the policy version it started under (FR-010).
int policyKept() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "policy kept", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    RunPolicyService policy(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "draft-1").take();
    CHECK(guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    auto start = [&](const std::string& key) {
        if (auto s = mgtest::moveTask(sessions, sid, key, TaskState::Ready, TaskActor::systemActor()); !s.ok()) return s;
        return mgtest::moveTask(sessions, sid, key, TaskState::Running, TaskActor::systemActor());
    };
    CHECK(start("form@song").ok());
    RunPolicy next;
    next.mode = ws::SessionMode::Collaborative;
    auto change = policy.apply(sid, next, TaskActor::user(), "a newer version");
    CHECK(change.ok() && change.value().changed && change.value().version.version == 1);
    auto kept = policy.effectiveFor(mgtest::taskId(sessions, sid, "form@song"));
    CHECK(kept.ok() && kept.value().version == 0 && kept.value().policy.mode == ws::SessionMode::Guided);
    CHECK(start("harmony@song").ok());
    auto later = policy.effectiveFor(mgtest::taskId(sessions, sid, "harmony@song"));
    CHECK(later.ok() && later.value().version == 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mode_matrix_check) {
    if (matrixCells() + policyKept() != 0) return 1;
    std::printf("mode_matrix_check: OK\n");
    return 0;
}
