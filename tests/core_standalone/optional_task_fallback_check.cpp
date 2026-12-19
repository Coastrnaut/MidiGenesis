// MG-1591 (CAP-0215 AC-2): skipping an optional task lets its dependent run through the planned fallback, a skipped
// required task keeps its dependent blocked with a reason, a blocked start names each missing prerequisite and its state,
// and plans without optional tasks save exactly as before.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>

#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_lifecycle.h"

namespace {
int failures = 0;
std::string codeOf(const mg::Status& s) { return s.ok() ? std::string() : s.error().code; }
std::string msgOf(const mg::Status& s) { return s.ok() ? std::string() : s.error().message; }
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
}  // namespace

MG_TEST_MAIN(optional_task_fallback_check) {
    using namespace mg;
    using namespace mg::orch;
    using States = std::map<std::string, TaskState, std::less<>>;
    const std::string fb = "without a motif the melody follows the chord tones";

    TaskGraph g;
    check(g.addTask({"harmony@song", TaskKind::Harmony, TaskRegion::wholeSong(), "harmony_specialist", {}}).ok(), "add harmony");
    PlannedTask motif{"motif@song", TaskKind::Motif, TaskRegion::wholeSong(), "melody_specialist", {"harmony@song"}};
    motif.optional = true;
    check(codeOf(g.addTask(motif)) == "orch.dag.fallback", "optional without fallback refused");
    motif.fallback = std::string(201, 'x');
    check(codeOf(g.addTask(motif)) == "orch.dag.fallback", "fallback over 200 bytes refused");
    motif.fallback = fb;
    check(g.addTask(motif).ok(), "add optional motif");
    PlannedTask bad{"bass@song", TaskKind::Bass, TaskRegion::wholeSong(), "bass_specialist", {"harmony@song"}};
    bad.fallback = "x";
    check(codeOf(g.addTask(bad)) == "orch.dag.fallback", "fallback on a required task refused");
    check(g.addTask({"orchestration@s01", TaskKind::Orchestration, TaskRegion::section("A", 1, 8), "orchestrator",
                     {"harmony@song", "motif@song"}})
              .ok(),
          "add dependent");

    // Skipped optional: the dependent is ready through the fallback.
    States st{{"harmony@song", TaskState::Succeeded}, {"motif@song", TaskState::Cancelled}};
    auto r = readyTasks(g, st);
    check(r.ready.size() == 1 && r.ready[0] == "orchestration@s01", "dependent ready after skip");
    check(r.fallbacks.size() == 1 && r.fallbacks[0].task == "orchestration@s01" && r.fallbacks[0].skipped == "motif@song" &&
              r.fallbacks[0].fallback == fb,
          "fallback use reported");
    check(checkCanStart(g, st, "orchestration@s01").ok(), "start allowed after skip");

    // A failed optional task still blocks, with a reason naming it and its state.
    st["motif@song"] = TaskState::Failed;
    r = readyTasks(g, st);
    check(r.ready.empty() && r.blocked.size() == 1 && r.blocked[0].reason == "waits for motif@song (failed)", "failure blocks with reason");
    auto s = checkCanStart(g, st, "orchestration@s01");
    check(!s.ok() && codeOf(s) == "orch.dag.blocked" && msgOf(s).find("motif@song (failed)") != std::string::npos, "blocked start names prerequisite");

    // A skipped required task blocks and says it is required.
    st = States{{"harmony@song", TaskState::Cancelled}, {"motif@song", TaskState::Succeeded}};
    s = checkCanStart(g, st, "orchestration@s01");
    check(!s.ok() && msgOf(s).find("harmony@song was skipped but is required") != std::string::npos, "skipped required named");
    // Nothing done yet: every missing prerequisite with its state.
    s = checkCanStart(g, States{}, "orchestration@s01");
    check(msgOf(s) == "orchestration@s01 cannot start: waits for harmony@song (queued); waits for motif@song (queued)",
          "all missing prerequisites named");
    check(codeOf(checkCanStart(g, States{}, "nope@song")) == "orch.dag.unknown", "unknown key");

    // Save and load keeps optional + fallback; a plan without optional tasks saves as before.
    auto back = TaskGraph::fromJson(g.toJson());
    check(back.ok() && back->find("motif@song")->optional && back->find("motif@song")->fallback == fb, "round trip keeps fallback");
    auto plain = planSongDag({{"A", 1, 8}});
    check(plain.ok(), "default plan");
    const std::string text = plain->toJson().dump();
    check(text.find("optional") == std::string::npos && text.find("fallback") == std::string::npos, "default plan unchanged");

    if (failures) return 1;
    std::printf("optional_task_fallback_check: OK\n");
    return 0;
}
