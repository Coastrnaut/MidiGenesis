// MG-358 task DAG (Qt-free contract in mg_core): kinds and roles, regions, the default song plan, cycle refusal with
// the cycle path, deterministic topological order, readiness from MG-357 states, and independence checked against a
// brute-force reachability oracle.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <string>

#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/task_dag.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::vector<SongSection> threeSections() { return {{"intro", 1, 4}, {"verse", 5, 12}, {"chorus", 13, 20}}; }
std::vector<SongSection> sections(int n) {
    std::vector<SongSection> s;
    for (int i = 0; i < n; ++i) s.push_back({"s" + std::to_string(i + 1), i * 8 + 1, i * 8 + 8});
    return s;
}
PlannedTask task(std::string key, TaskKind kind = TaskKind::Harmony, std::vector<std::string> prereqs = {}) {
    PlannedTask t;
    t.key = std::move(key);
    t.kind = kind;
    t.role = std::string(roleForTaskKind(kind));
    t.prerequisites = std::move(prereqs);
    return t;
}
std::set<std::string> asSet(const std::vector<std::string>& v) { return {v.begin(), v.end()}; }
// Brute-force reachability oracle over the prerequisite lists.
bool reach(const TaskGraph& g, const std::string& from, const std::string& to) {
    std::set<std::string> seen;
    std::function<bool(const std::string&)> dfs = [&](const std::string& k) {
        if (!seen.insert(k).second) return false;
        for (const auto& p : g.find(k)->prerequisites)
            if (p == to || dfs(p)) return true;
        return false;
    };
    return dfs(from);
}
}  // namespace

class TestTaskDag : public QObject {
    Q_OBJECT
private slots:
    void kindsAndRoles() {
        static_assert(kTaskKindCount == 8);
        const std::map<std::string, std::string> roles = {{"form", "form_specialist"},         {"harmony", "harmony_specialist"},
                                                          {"motif", "melody_specialist"},      {"bass", "bass_specialist"},
                                                          {"rhythm", "rhythm_specialist"},     {"orchestration", "orchestrator"},
                                                          {"expression", "expression_specialist"}, {"review", "reviewer"}};
        for (auto k : allTaskKinds()) {
            const std::string n(taskKindName(k));
            QCOMPARE(taskKindFromName(n), std::optional<TaskKind>(k));
            QCOMPARE(std::string(roleForTaskKind(k)), roles.at(n));
            QVERIFY(findRoleProfile(roleForTaskKind(k)) != nullptr);
        }
        QVERIFY(!taskKindFromName("melody"));
        QVERIFY(prerequisiteKinds(TaskKind::Form).empty());
        QCOMPARE(prerequisiteKinds(TaskKind::Rhythm), std::vector<TaskKind>{TaskKind::Form});
        QCOMPARE(prerequisiteKinds(TaskKind::Review), std::vector<TaskKind>{TaskKind::Expression});
    }

    void regionsAndKeys() {
        QVERIFY(validateRegion(TaskRegion::wholeSong()).ok());
        QVERIFY(validateRegion(TaskRegion::section("verse", 1, 8)).ok());
        QVERIFY(validateRegion(TaskRegion::section("v", kMaxPlanBar, kMaxPlanBar)).ok());
        for (const auto& bad : {TaskRegion::section("v", 0, 4), TaskRegion::section("v", 5, 4), TaskRegion::section("v", 1, kMaxPlanBar + 1),
                                TaskRegion::section("", 1, 2), TaskRegion::section(std::string(65, 'x'), 1, 2), TaskRegion::section("a\nb", 1, 2)}) {
            const auto s = validateRegion(bad);
            QVERIFY(!s.ok());
            QCOMPARE(s.error().code, std::string("orch.dag.region"));
        }
        QVERIFY(TaskRegion::section("a", 1, 4).overlaps(TaskRegion::section("b", 4, 8)));
        QVERIFY(!TaskRegion::section("a", 1, 4).overlaps(TaskRegion::section("b", 5, 8)));
        QVERIFY(TaskRegion::wholeSong().overlaps(TaskRegion::section("b", 5, 8)));
        QVERIFY(TaskRegion::section("b", 5, 8).overlaps(TaskRegion::wholeSong()));
        QVERIFY(isValidPlanKey("bass@s01"));
        QVERIFY(isValidPlanKey("a"));
        QVERIFY(isValidPlanKey(std::string(96, 'a')));
        for (const char* bad : {"", "Bass", "_x", "bass s01", "bass/s01", "-x"}) QVERIFY2(!isValidPlanKey(bad), bad);
        QVERIFY(!isValidPlanKey(std::string(97, 'a')));
    }

    void addTaskRefusals() {
        TaskGraph g;
        QVERIFY(g.addTask(task("form@song", TaskKind::Form)).ok());
        QCOMPARE(g.addTask(task("form@song", TaskKind::Form)).error().code, std::string("orch.dag.duplicate"));
        QCOMPARE(g.addTask(task("Bad Key")).error().code, std::string("orch.dag.key"));
        QCOMPARE(g.addTask(task("h", TaskKind::Harmony, {"missing"})).error().code, std::string("orch.dag.unknown"));
        QCOMPARE(g.addTask(task("h", TaskKind::Harmony, {"h"})).error().code, std::string("orch.dag.self"));
        auto badRole = task("h");
        badRole.role = "nobody";
        QCOMPARE(g.addTask(badRole).error().code, std::string("orch.dag.role"));
        auto badRegion = task("h");
        badRegion.region = TaskRegion::section("v", 3, 1);
        QCOMPARE(g.addTask(badRegion).error().code, std::string("orch.dag.region"));
        std::vector<std::string> many;
        for (std::size_t i = 0; i <= kMaxPrerequisites; ++i) {
            QVERIFY(g.addTask(task("p" + std::to_string(i))).ok());
            many.push_back("p" + std::to_string(i));
        }
        QCOMPARE(g.addTask(task("h", TaskKind::Harmony, many)).error().code, std::string("orch.dag.limit"));
        QCOMPARE(g.tasks().size(), std::size_t{kMaxPrerequisites + 2});
        QVERIFY(g.addTask(task("dup", TaskKind::Harmony, {"form@song", "form@song"})).ok());
        QCOMPARE(g.find("dup")->prerequisites.size(), std::size_t{1});
        TaskGraph full;
        for (std::size_t i = 0; i < kMaxPlannedTasks; ++i) QVERIFY(full.addTask(task("t" + std::to_string(i))).ok());
        QCOMPARE(full.addTask(task("one_more")).error().code, std::string("orch.dag.limit"));
    }

    // SC-002: 4 + 4N tasks; every edge justified by precedence and overlap, none missing.
    void defaultPlanShape() {
        for (int n : {0, 1, 3, 8}) {
            auto g = planSongDag(sections(n));
            QVERIFY2(g.ok(), g.ok() ? "" : g.error().message.c_str());
            const auto& ts = g.value().tasks();
            QCOMPARE(ts.size(), std::size_t(4 + 4 * n));
            std::size_t edges = 0;
            for (const auto& t : ts) {
                QCOMPARE(t.role, std::string(roleForTaskKind(t.kind)));
                std::set<std::string> expected;
                for (const auto& u : ts) {
                    const auto& pk = prerequisiteKinds(t.kind);
                    if (std::find(pk.begin(), pk.end(), u.kind) != pk.end() && t.region.overlaps(u.region)) expected.insert(u.key);
                }
                QCOMPARE(asSet(t.prerequisites), expected);
                edges += t.prerequisites.size();
            }
            QCOMPARE(g.value().edgeCount(), edges);
        }
        auto g = planSongDag(threeSections()).value();
        QVERIFY(g.find("form@song") && g.find("harmony@song") && g.find("motif@song") && g.find("review@song"));
        QCOMPARE(asSet(g.find("bass@s02")->prerequisites), (std::set<std::string>{"harmony@song", "motif@song"}));
        QCOMPARE(asSet(g.find("rhythm@s02")->prerequisites), (std::set<std::string>{"form@song"}));
        QCOMPARE(asSet(g.find("orchestration@s02")->prerequisites),
                 (std::set<std::string>{"harmony@song", "motif@song", "bass@s02", "rhythm@s02"}));
        QCOMPARE(asSet(g.find("review@song")->prerequisites),
                 (std::set<std::string>{"expression@s01", "expression@s02", "expression@s03"}));
        QCOMPARE(g.find("bass@s02")->region, TaskRegion::section("verse", 5, 12));
        QCOMPARE(g.topologicalOrder().front(), std::string("form@song"));
        QCOMPARE(g.topologicalOrder().back(), std::string("review@song"));
        // Refusals.
        QCOMPARE(planSongDag({{"a", 1, 8}, {"b", 8, 12}}).error().code, std::string("orch.dag.region"));
        QCOMPARE(planSongDag({{"a", 4, 3}}).error().code, std::string("orch.dag.region"));
        QCOMPARE(planSongDag(sections(65)).error().code, std::string("orch.dag.limit"));
        QVERIFY(planSongDag(sections(64)).ok());
    }

    // SC-001: cycles refused with the path; graph unchanged.
    void cycleRefusal() {
        TaskGraph g;
        for (const char* k : {"a", "b", "c", "d"}) QVERIFY(g.addTask(task(k)).ok());
        QVERIFY(g.addDependency("a", "b").ok());
        QVERIFY(g.addDependency("b", "c").ok());
        const std::string before = g.toJson().dump();
        auto s = g.addDependency("c", "a");
        QVERIFY(!s.ok());
        QCOMPARE(s.error().code, std::string("orch.dag.cycle"));
        QVERIFY2(s.error().message.find("c -> a -> b -> c") != std::string::npos, s.error().message.c_str());
        QCOMPARE(g.toJson().dump(), before);
        QCOMPARE(g.addDependency("b", "a").error().code, std::string("orch.dag.cycle"));  // two-cycle
        QCOMPARE(g.addDependency("a", "a").error().code, std::string("orch.dag.self"));
        QCOMPARE(g.addDependency("a", "zz").error().code, std::string("orch.dag.unknown"));
        QCOMPARE(g.edgeCount(), std::size_t{2});
        QVERIFY(g.addDependency("a", "b").ok());  // idempotent
        QCOMPARE(g.edgeCount(), std::size_t{2});
        QVERIFY(g.addDependency("d", "a").ok());
        // Long chain.
        TaskGraph chain;
        for (int i = 0; i < 100; ++i) QVERIFY(chain.addTask(task("n" + std::to_string(i), TaskKind::Harmony, i ? std::vector<std::string>{"n" + std::to_string(i - 1)} : std::vector<std::string>{})).ok());
        QCOMPARE(chain.addDependency("n0", "n99").error().code, std::string("orch.dag.cycle"));
        // Cycle in every plan stage edge reversed.
        auto plan = planSongDag(threeSections()).value();
        for (const auto& t : plan.tasks())
            for (const auto& p : t.prerequisites) QCOMPARE(plan.addDependency(p, t.key).error().code, std::string("orch.dag.cycle"));
    }

    void jsonRoundTripAndStoredCycle() {
        auto g = planSongDag(threeSections()).value();
        auto back = TaskGraph::fromJson(g.toJson());
        QVERIFY(back.ok());
        QCOMPARE(back.value().toJson().dump(), g.toJson().dump());
        QCOMPARE(g.toJson()["schema"].asString(), std::string(kTaskDagSchema));
        // A stored cycle (b needs a, a needs b) is reported, not loaded.
        auto stored = Json::parse(R"({"schema":"mg.task.dag/1","tasks":[
            {"key":"a","kind":"harmony","role":"harmony_specialist","region":{"song":true},"prerequisites":["b"]},
            {"key":"b","kind":"harmony","role":"harmony_specialist","region":{"song":true},"prerequisites":["a"]}]})");
        QVERIFY(stored.ok());
        auto loaded = TaskGraph::fromJson(stored.value());
        QVERIFY(!loaded.ok());
        QCOMPARE(loaded.error().code, std::string("orch.dag.cycle"));
        for (const char* bad : {R"({"schema":"x","tasks":[]})", R"({"schema":"mg.task.dag/1"})",
                                R"({"schema":"mg.task.dag/1","tasks":[{"key":"a","kind":"nope","role":"reviewer","region":{"song":true},"prerequisites":[]}]})",
                                R"({"schema":"mg.task.dag/1","tasks":[{"key":"a","kind":"review","role":"reviewer","region":{"label":"v","from":2,"to":1},"prerequisites":[]}]})",
                                R"({"schema":"mg.task.dag/1","tasks":[{"key":"a","kind":"review","role":"reviewer","region":{"song":true},"prerequisites":["zz"]}]})"}) {
            auto j = Json::parse(bad);
            QVERIFY(j.ok());
            QVERIFY2(!TaskGraph::fromJson(j.value()).ok(), bad);
        }
    }

    // SC-003: ready set at every stage of a full run.
    void readySimulation() {
        auto g = planSongDag(threeSections()).value();
        std::map<std::string, TaskState, std::less<>> st;
        QCOMPARE(readyTasks(g, st).ready, std::vector<std::string>{"form@song"});
        auto succeed = [&](std::initializer_list<const char*> keys) {
            for (auto k : keys) st[k] = TaskState::Succeeded;
        };
        succeed({"form@song"});
        QCOMPARE(asSet(readyTasks(g, st).ready), (std::set<std::string>{"harmony@song", "rhythm@s01", "rhythm@s02", "rhythm@s03"}));
        succeed({"harmony@song"});
        QCOMPARE(asSet(readyTasks(g, st).ready), (std::set<std::string>{"motif@song", "rhythm@s01", "rhythm@s02", "rhythm@s03"}));
        succeed({"motif@song"});
        QCOMPARE(asSet(readyTasks(g, st).ready),
                 (std::set<std::string>{"bass@s01", "bass@s02", "bass@s03", "rhythm@s01", "rhythm@s02", "rhythm@s03"}));
        succeed({"bass@s01", "bass@s02", "bass@s03", "rhythm@s01", "rhythm@s02"});
        QCOMPARE(asSet(readyTasks(g, st).ready), (std::set<std::string>{"orchestration@s01", "orchestration@s02", "rhythm@s03"}));
        succeed({"rhythm@s03", "orchestration@s01", "orchestration@s02", "orchestration@s03"});
        QCOMPARE(asSet(readyTasks(g, st).ready), (std::set<std::string>{"expression@s01", "expression@s02", "expression@s03"}));
        succeed({"expression@s01", "expression@s02", "expression@s03"});
        QCOMPARE(readyTasks(g, st).ready, std::vector<std::string>{"review@song"});
        succeed({"review@song"});
        QVERIFY(readyTasks(g, st).ready.empty());
        QVERIFY(readyTasks(g, st).blocked.empty());
    }

    void blockedByNonSucceeded() {
        auto g = planSongDag(threeSections()).value();
        std::map<std::string, TaskState, std::less<>> st = {{"form@song", TaskState::Succeeded}, {"harmony@song", TaskState::Succeeded}};
        for (auto bad : {TaskState::Failed, TaskState::WaitingApproval, TaskState::Uncertain, TaskState::Cancelled, TaskState::Running,
                         TaskState::Interrupted}) {
            st["motif@song"] = bad;
            const auto r = readyTasks(g, st);
            QVERIFY(std::find(r.ready.begin(), r.ready.end(), "bass@s01") == r.ready.end());
            auto it = std::find_if(r.blocked.begin(), r.blocked.end(), [](const BlockedTask& b) { return b.key == "bass@s01"; });
            QVERIFY(it != r.blocked.end());
            QCOMPARE(it->blockedBy, std::vector<std::string>{"motif@song"});
            // Non-queued tasks are never listed as ready or blocked.
            QVERIFY(std::none_of(r.blocked.begin(), r.blocked.end(), [](const BlockedTask& b) { return b.key == "motif@song"; }));
        }
        // A ready (not queued) task is not reported again.
        st["motif@song"] = TaskState::Succeeded;
        st["bass@s01"] = TaskState::Ready;
        const auto r = readyTasks(g, st);
        QVERIFY(std::find(r.ready.begin(), r.ready.end(), "bass@s01") == r.ready.end());
    }

    // SC-004: independence matches the oracle on every pair.
    void independenceOracle() {
        auto g = planSongDag(threeSections()).value();
        int independentPairs = 0;
        for (const auto& a : g.tasks())
            for (const auto& b : g.tasks()) {
                const bool expected = a.key != b.key && !reach(g, a.key, b.key) && !reach(g, b.key, a.key);
                QCOMPARE(g.independent(a.key, b.key), expected);
                QCOMPARE(g.dependsOn(a.key, b.key), a.key != b.key && reach(g, a.key, b.key));
                if (expected) ++independentPairs;
            }
        QVERIFY(independentPairs > 0);
        QVERIFY(g.independent("bass@s02", "rhythm@s02"));
        QVERIFY(g.independent("bass@s01", "bass@s03"));
        QVERIFY(!g.independent("orchestration@s02", "bass@s02"));
        QVERIFY(g.dependsOn("review@song", "form@song"));
        QVERIFY(!g.independent("x", "bass@s01"));
    }

    void topologicalDeterminism() {
        TaskGraph g;
        QVERIFY(g.addTask(task("c")).ok());
        QVERIFY(g.addTask(task("a")).ok());
        QVERIFY(g.addTask(task("b", TaskKind::Harmony, {"c"})).ok());
        QVERIFY(g.addDependency("c", "a").ok());
        QCOMPARE(g.topologicalOrder(), (std::vector<std::string>{"a", "c", "b"}));
        auto p1 = planSongDag(threeSections()).value().topologicalOrder();
        auto p2 = planSongDag(threeSections()).value().topologicalOrder();
        QCOMPARE(p1, p2);
    }
};

MG_QTEST_APPLESS_MAIN(test_task_dag, TestTaskDag)
#include "test_task_dag.moc"
