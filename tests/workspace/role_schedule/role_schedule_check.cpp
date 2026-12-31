// Qt-free check of MG-1259: role tasks declare tracks, bars and a merge position before any parallel call; overlapping
// declarations are refused before any provider call, naming both roles and the bars (spec
// specs/1259-mg-1259-role-task-schedule-with-declared-scopes-and-merge-order). Cases: ac1 (melody_specialist and
// lead_composer on Lead bars 9-16 refused with 0 calls; all-track entry vs Bass 12-13; each other refusal code), planted
// (the same jobs through the unscheduled batch call twice and end with a conflict), ac2 (Bass then Lead merge in
// order with 2 calls; exact card lines; out-of-scope result quarantined; empty schedule). The "provider" is a counting
// mock inside the job work; no network.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/role_schedule.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.sections = {{"a", "verse", 0, 16, 0.5, 0.5, false}};
    for (const char* name : {"Lead", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        c.tracks.push_back(t);
    }
    return c;
}

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    ws::Snapshot base;
    TaskGraph plan;
    std::shared_ptr<std::atomic<int>> calls = std::make_shared<std::atomic<int>>(0);
};

void addPlan(TaskGraph& g, const std::string& key, TaskKind kind, const std::string& role) {
    PlannedTask t;
    t.key = key;
    t.kind = kind;
    t.region = TaskRegion::wholeSong();
    t.role = role;
    if (!g.addTask(t).ok()) std::fprintf(stderr, "plan task %s refused\n", key.c_str());
}

void setup(World& w) {
    w.svc.emplace(ws::WorkspaceService::create(w.store, "schedule").take());
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    (void)person.edit(song(), "seed");
    w.base = w.svc->snapshot("main").take();
    addPlan(w.plan, "melody", TaskKind::Motif, "melody_specialist");
    addPlan(w.plan, "lead", TaskKind::Orchestration, "lead_composer");
    addPlan(w.plan, "bass", TaskKind::Bass, "bass_specialist");
}

// A generation job whose work "calls the provider" (counts) and adds notes on `track` in bars from..to.
RoleJob job(World& w, const std::string& key, const std::string& role, const std::string& track, int from, int to, int pitch) {
    RoleJob j;
    j.key = key;
    j.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    j.role = role;
    j.kind = JobKind::Generation;
    j.scope = IngestScope::song(role);  // replaced by the schedule's declared scope
    j.mock = true;
    auto calls = w.calls;
    j.work = [calls, track, from, to, pitch](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
        calls->fetch_add(1);
        NotePatch p;
        for (int b = from; b <= to; ++b) p.add.push_back(NoteAdd{track, pitch, (b - 1) * kBar, 960, 90});
        return roleResultDocument("notes", {}, p);
    };
    return j;
}

RoleScheduleEntry entry(const std::string& key, const std::string& role, std::vector<std::string> tracks, int a, int b, int pos) {
    return RoleScheduleEntry{key, role, std::move(tracks), a, b, pos};
}

int caseAc1() {
    World w;
    setup(w);
    SharedBudget budget;
    RoleSchedule s{{entry("melody", "melody_specialist", {"Lead"}, 9, 16, 1), entry("lead", "lead_composer", {"Lead"}, 9, 16, 2)}};
    auto r = runScheduledBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, s,
                               {job(w, "melody", "melody_specialist", "Lead", 9, 16, 72), job(w, "lead", "lead_composer", "Lead", 9, 16, 74)},
                               budget);
    CHECK(CODE(r, "orch.schedule.overlap"));
    const auto& msg = r.error().message;
    CHECK(msg.find("melody_specialist") != std::string::npos && msg.find("lead_composer") != std::string::npos);
    CHECK(msg.find("Lead") != std::string::npos && msg.find("9-16") != std::string::npos);
    CHECK(w.calls->load() == 0);
    // An all-track entry against Bass 12-13.
    RoleSchedule all{{entry("lead", "lead_composer", {}, 1, 16, 1), entry("bass", "bass_specialist", {"Bass"}, 12, 13, 2)}};
    auto a = validateRoleSchedule(all);
    CHECK(CODE(a, "orch.schedule.overlap") && a.error().message.find("Bass, bars 12-13") != std::string::npos);
    RoleSchedule both{{entry("lead", "lead_composer", {}, 1, 4, 1), entry("bass", "bass_specialist", {}, 3, 8, 2)}};
    auto b = validateRoleSchedule(both);
    CHECK(CODE(b, "orch.schedule.overlap") && b.error().message.find("all tracks, bars 3-4") != std::string::npos);
    // Each other refusal, all before any call.
    CHECK(CODE(validateRoleSchedule({{entry("bass", "bass_specialist", {"Bass"}, 1, 2, 1), entry("bass", "bass_specialist", {"Bass"}, 5, 6, 2)}}),
               "orch.schedule.duplicate"));
    CHECK(CODE(validateRoleSchedule({{entry("bass", "bass_specialist", {"Bass"}, 0, 2, 1)}}), "orch.schedule.scope"));
    CHECK(CODE(validateRoleSchedule({{entry("bass", "bass_specialist", {"Bass"}, 4, 2, 1)}}), "orch.schedule.scope"));
    CHECK(CODE(validateRoleSchedule({{entry("bass", "bass_specialist", {"Bass"}, 1, 2, 1), entry("melody", "melody_specialist", {"Lead"}, 1, 2, 1)}}),
               "orch.schedule.merge_order"));
    CHECK(CODE(validateRoleSchedule({{entry("bass", "bass_specialist", {"Bass"}, 1, 2, 2)}}), "orch.schedule.merge_order"));
    SharedBudget b2;
    CHECK(CODE(runScheduledBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, {{entry("bass", "bass_specialist", {"Bass"}, 1, 2, 1)}},
                                 {job(w, "melody", "melody_specialist", "Lead", 1, 2, 72)}, b2),
               "orch.schedule.unscheduled"));
    CHECK(CODE(runScheduledBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                 {{entry("bass", "bass_specialist", {"Bass"}, 1, 2, 1), entry("melody", "melody_specialist", {"Lead"}, 1, 2, 2)}},
                                 {job(w, "bass", "bass_specialist", "Bass", 1, 2, 40)}, b2),
               "orch.schedule.unscheduled"));
    CHECK(w.calls->load() == 0);
    std::printf("ac1: overlap on Lead 9-16 refused naming both roles, 0 calls; all-track overlap named; every refusal before any call\n");
    return 0;
}

int casePlanted() {
    World w;
    setup(w);
    SharedBudget budget;
    std::vector<RoleJob> jobs{job(w, "melody", "melody_specialist", "Lead", 9, 16, 72), job(w, "lead", "lead_composer", "Lead", 9, 16, 74)};
    for (auto& j : jobs) j.scope = IngestScope::bars(j.role, 9, 16, {"Lead"});
    ParallelOptions unchecked;
    unchecked.allowDeclaredOverlap = true;  // MG-4768: the batch checks the declared bars itself
    auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, jobs, budget, unchecked);
    CHECK(r.ok());
    CHECK(w.calls->load() == 2);  // both paid for
    bool conflict = false;
    for (const auto& j : r->jobs) conflict = conflict || j.outcome == JobOutcome::Conflict;
    CHECK(conflict);
    std::printf("planted: without the check both calls are made and one result ends as a conflict\n");
    return 0;
}

int caseAc2() {
    World w;
    setup(w);
    SharedBudget budget;
    RoleSchedule s{{entry("melody", "melody_specialist", {"Lead"}, 9, 16, 2), entry("bass", "bass_specialist", {"Bass"}, 9, 16, 1)}};
    auto r = runScheduledBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, s,
                               {job(w, "melody", "melody_specialist", "Lead", 9, 16, 72), job(w, "bass", "bass_specialist", "Bass", 9, 16, 40)},
                               budget);
    if (!r.ok()) std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok() && r->jobs.size() == 2);
    CHECK(r->jobs[0].key == "bass" && r->jobs[1].key == "melody");
    CHECK(r->jobs[0].outcome == JobOutcome::Merged && r->jobs[1].outcome == JobOutcome::Merged);
    CHECK(w.calls->load() == 2);
    const auto card = roleScheduleCard(s);
    CHECK((card == std::vector<std::string>{"1. bass_specialist: Bass, bars 9-16", "2. melody_specialist: Lead, bars 9-16"}));
    const auto cj = roleScheduleCardJson(s).dump();
    CHECK(cj.find("\"first_bar\":9") != std::string::npos && cj.find("\"position\":1") != std::string::npos);
    // A result outside its declared scope (Lead bar 3 for a Lead 9-16 entry) is quarantined.
    World q;
    setup(q);
    SharedBudget b3;
    auto out = runScheduledBatch(*q.svc, ws::processIdGenerator(), q.plan, q.base, {{entry("melody", "melody_specialist", {"Lead"}, 9, 16, 1)}},
                                 {job(q, "melody", "melody_specialist", "Lead", 3, 3, 72)}, b3);
    CHECK(out.ok() && out->jobs.size() == 1 && out->jobs[0].outcome == JobOutcome::Quarantined);
    // Empty schedule, no jobs: nothing runs.
    SharedBudget b4;
    auto empty = runScheduledBatch(*q.svc, ws::processIdGenerator(), q.plan, q.base, {}, {}, b4);
    CHECK(empty.ok() && empty->jobs.empty());
    CHECK(roleScheduleCard({}).empty());
    std::printf("ac2: bass then melody merge in schedule order, 2 calls, exact card; out-of-scope result quarantined; empty schedule runs nothing\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(role_schedule_check) {
    if (caseAc1() != 0) return 1;
    if (casePlanted() != 0) return 1;
    if (caseAc2() != 0) return 1;
    std::printf("role_schedule_check: OK\n");
    return 0;
}
