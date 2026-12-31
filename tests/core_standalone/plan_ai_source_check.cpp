// MG-3985: a plan saved from an AI plan keeps that plan's id in its first revision, an alternative takes it over, and the
// records of all other plans have the same fields as before (Qt-free, in-memory store).
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/plan_editing.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::vector<Json> revisions(ws::WorkspaceStore& store) {
    std::vector<Json> out;
    auto rd = std::move(store.read()).take();  // the events are copied before the reader goes away
    const auto events = rd->events(100000).take();
    for (const auto& e : events)
        if (e.kind == kPlanRevisionEvent) out.push_back(Json::parse(e.payload).value());
    return out;
}
const Json* revisionOf(const std::vector<Json>& all, const std::string& plan, bool first) {
    for (const auto& j : all)
        if (j["plan"].asString() == plan && j["parent"].isString() != first) return &j;
    return nullptr;
}
}  // namespace

MG_TEST_MAIN(plan_ai_source_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "plans", ids).take();
    PlanEditor editor(song, ids);
    const std::string attempt = "evt_01900000-0000-7000-8000-000000000001";

    PlanDraft d = defaultPlanDraft();
    auto linked = editor.save("", d, "", TaskActor::user(), attempt);
    CHECK(linked.ok() && linked.value().aiPlan == attempt);
    CHECK(linked.value().headHash == planDraftHash(d));  // the id isn't part of the plan's content
    d.sections[1].bars = 12;
    auto second = editor.save(linked.value().id, d, linked.value().headHash, TaskActor::user());
    CHECK(second.ok() && second.value().aiPlan == attempt && second.value().revisions.size() == 2);
    auto other = editor.createAlternative(linked.value().id, "Longer", TaskActor::user());
    CHECK(other.ok() && other.value().aiPlan == attempt);

    PlanDraft plain = defaultPlanDraft();
    plain.name = "Mine";
    auto own = editor.save("", plain, "", TaskActor::user());
    CHECK(own.ok() && own.value().aiPlan.empty());
    auto late = editor.save(own.value().id, d, own.value().headHash, TaskActor::user(), attempt);
    CHECK(late.ok() && late.value().aiPlan.empty());  // a plan that exists isn't linked afterwards

    const auto all = revisions(store);
    CHECK(all.size() == 5);
    const Json* first = revisionOf(all, linked.value().id, true);
    const Json* later = revisionOf(all, linked.value().id, false);
    const Json* unlinked = revisionOf(all, own.value().id, true);
    CHECK(first && later && unlinked);
    CHECK((*first)["aiPlan"].asString() == attempt);
    for (const Json* j : {later, unlinked}) CHECK(j->dump().find("aiPlan") == std::string::npos);

    // Read again by a new service over the same store.
    auto again = ws::WorkspaceService::open(store, ids).take();
    PlanEditor reader(again, ids);
    CHECK(reader.load(linked.value().id).take().record.aiPlan == attempt);
    CHECK(reader.load(own.value().id).take().record.aiPlan.empty());
    std::printf("plan_ai_source_check: OK\n");
    return 0;
}
