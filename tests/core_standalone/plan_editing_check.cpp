// Qt-free MG-452 plan editing check (mg_core only; every preset including core-only): validation reports every
// problem with its field; the preview equals a hand-computed oracle (bar ranges, 40 s estimate, the default song plan's
// task keys and edges; a disabled kind's tasks vanish and their dependants inherit their prerequisites); previewing and
// editing store nothing; saves are durable, stale saves are refused with nothing stored; rejection and alternatives
// keep the source byte-identical; start creates exactly one session whose tasks equal the preview; agents, the system
// and read-only workspaces are refused; a tampered revision is reported damaged; reopening lists the same plans.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/workspace/content_hash.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};
bool hasField(const std::vector<PlanDiagnostic>& d, const std::string& field, PlanSeverity sev = PlanSeverity::Error) {
    for (const auto& x : d)
        if (x.field == field && x.severity == sev) return true;
    return false;
}
std::map<std::string, std::vector<std::string>> edges(const TaskGraph& g) {
    std::map<std::string, std::vector<std::string>> m;
    for (const auto& t : g.tasks()) m[t.key] = t.prerequisites;
    return m;
}
std::size_t countEvents(ws::WorkspaceStore& store) { return store.read().value()->events(100000).value().size(); }
std::size_t countSessions(ws::WorkspaceStore& store) { return store.read().value()->sessions().value().size(); }
}  // namespace

MG_TEST_MAIN(plan_editing_check) {
    // ---- validation ----
    PlanDraft d = defaultPlanDraft();
    CHECK(d.sections.size() == 3 && d.songKinds.size() == 4 && d.sectionKinds.size() == 4);
    CHECK(!hasPlanErrors(validatePlanDraft(d)));
    {
        PlanDraft bad = d;
        bad.brief.tempoBpm = 0;
        bad.brief.meterDenominator = 3;
        bad.brief.meterNumerator = 33;
        bad.sections[1].label = "";
        bad.sections[2].bars = 0;
        bad.brief.instruments = {"bass", "Bass"};
        bad.brief.genre = std::string("pop\x01", 4);
        bad.brief.targetSeconds = 4000;
        bad.name = "";
        auto v = validatePlanDraft(bad);
        CHECK(hasField(v, "brief.tempoBpm"));
        CHECK(hasField(v, "brief.meterDenominator"));
        CHECK(hasField(v, "brief.meterNumerator"));
        CHECK(hasField(v, "sections[1].label"));
        CHECK(hasField(v, "sections[2].bars"));
        CHECK(hasField(v, "brief.instruments[1]"));
        CHECK(hasField(v, "brief.genre"));
        CHECK(hasField(v, "brief.targetSeconds"));
        CHECK(hasField(v, "name"));
        for (const auto& x : v) CHECK(x.code.rfind("plan.", 0) == 0 && !x.message.empty());
        auto p = previewPlan(bad);
        CHECK(!p.valid && p.graph.tasks().empty());
        CHECK(!planGraphFor(bad).ok() && planGraphFor(bad).error().code == "orch.plan.invalid");
    }
    {
        PlanDraft none = d;
        none.songKinds.clear();
        none.sectionKinds.clear();
        CHECK(hasField(validatePlanDraft(none), "kinds"));
        PlanDraft dup = d;
        dup.sections[2].label = "VERSE";
        CHECK(hasField(validatePlanDraft(dup), "sections[2].label"));
        PlanDraft empty = d;
        empty.sections.clear();
        CHECK(hasField(validatePlanDraft(empty), "sections"));
        PlanDraft many = d;
        many.sections.clear();
        for (int i = 0; i < 65; ++i) many.sections.push_back({"s" + std::to_string(i), 1});
        CHECK(hasField(validatePlanDraft(many), "sections"));
        PlanDraft warn = d;
        warn.brief.targetSeconds = 120;  // estimate 40 s: differs by more than 25%
        auto w = validatePlanDraft(warn);
        CHECK(!hasPlanErrors(w) && hasField(w, "brief.targetSeconds", PlanSeverity::Warning));
        warn.brief.targetSeconds = 45;  // within 25%
        CHECK(validatePlanDraft(warn).empty());
        PlanDraft longPrompt = d;
        longPrompt.brief.prompt.assign(kMaxBriefBytes + 1, 'a');
        CHECK(hasField(validatePlanDraft(longPrompt), "brief.prompt"));
        CHECK(!planTextProblems(longPrompt).empty());
        PlanDraft incomplete = d;
        incomplete.brief.tempoBpm = 0;  // musically invalid but well-formed text: may be saved
        CHECK(planTextProblems(incomplete).empty());
    }

    // ---- preview oracle ----
    {
        auto p = previewPlan(d);
        CHECK(p.valid && p.totalBars == 20);
        CHECK(p.ranges.size() == 3);
        CHECK(p.ranges[0].label == "intro" && p.ranges[0].fromBar == 1 && p.ranges[0].toBar == 4);
        CHECK(p.ranges[1].fromBar == 5 && p.ranges[1].toBar == 12);
        CHECK(p.ranges[2].fromBar == 13 && p.ranges[2].toBar == 20);
        CHECK(p.estimatedSeconds == 40.0);
        auto oracle = planSongDag({{"intro", 1, 4}, {"verse", 5, 12}, {"chorus", 13, 20}}).take();
        CHECK(p.graph.toJson().dump() == oracle.toJson().dump());
        CHECK(p.text.find("bars 1-4") != std::string::npos && p.text.find("estimate") != std::string::npos);
        CHECK(estimatePlanSeconds(10, 90, 6, 8) == 10 * 3.0 * 60.0 / 90.0);
    }
    {
        PlanDraft noExpr = d;
        noExpr.sectionKinds = {TaskKind::Bass, TaskKind::Rhythm, TaskKind::Orchestration};
        auto p = previewPlan(noExpr);
        CHECK(p.valid && p.graph.tasks().size() == 13);
        auto e = edges(p.graph);
        CHECK(!e.count("expression@s01"));
        CHECK((e["review@song"] == std::vector<std::string>{"orchestration@s01", "orchestration@s02", "orchestration@s03"}));
        CHECK((e["orchestration@s02"] == std::vector<std::string>{"harmony@song", "motif@song", "bass@s02", "rhythm@s02"}));
        PlanDraft noHarmony = d;
        noHarmony.songKinds = {TaskKind::Form, TaskKind::Motif, TaskKind::Review};
        auto q = previewPlan(noHarmony);
        auto f = edges(q.graph);
        CHECK(!f.count("harmony@song"));
        CHECK((f["motif@song"] == std::vector<std::string>{"form@song"}));
        CHECK((f["bass@s01"] == std::vector<std::string>{"form@song", "motif@song"}));
        CHECK((f["orchestration@s01"] == std::vector<std::string>{"form@song", "motif@song", "bass@s01", "rhythm@s01"}));
        // The topological order of the remaining tasks is the full plan's order restricted to them.
        auto full = previewPlan(d).graph.topologicalOrder();
        std::vector<std::string> restricted;
        for (const auto& k : full)
            if (f.count(k)) restricted.push_back(k);
        CHECK(q.graph.topologicalOrder() == restricted);
    }
    {
        PlanDraft big = d;
        big.sections.clear();
        for (int i = 0; i < 64; ++i) big.sections.push_back({"part " + std::to_string(i + 1), 8});
        const auto t0 = std::chrono::steady_clock::now();
        auto p = previewPlan(big);
        const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        CHECK(p.valid && p.graph.tasks().size() == 4 + 64 * 4);
        std::printf("preview of 64 sections: %.2f ms\n", ms);
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
        CHECK(ms < 50.0);
#endif
    }

    // ---- JSON round trip ----
    {
        PlanDraft r = d;
        r.brief.prompt = "A bright pop song\nwith a long chorus";
        r.brief.instruments = {"piano", "bass"};
        r.brief.constraints = {"keep the chorus singable"};
        auto back = planDraftFromJson(planDraftToJson(r));
        CHECK(back.ok() && back.value() == r);
        CHECK(planDraftHash(r) == ws::contentHash(ws::BlobKind::Brief, planDraftToJson(r).dump()));
        CHECK(!planDraftFromJson(Json::parse("{\"schema\":\"other\"}").value()).ok());
    }

    // ---- durable operations ----
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "plans", ids).take();
    PlanEditor editor(song, ids, StepClock{});
    const auto headBefore = song.snapshot("main").take().token.str();
    const std::size_t eventsBefore = countEvents(store);
    (void)previewPlan(d);
    (void)validatePlanDraft(d);
    CHECK(countEvents(store) == eventsBefore);

    CHECK(!editor.save("", d, "", TaskActor::agent("lead_composer")).ok());
    CHECK(editor.save("", d, "", TaskActor::agent("lead_composer")).error().code == "orch.plan.not_permitted");
    CHECK(editor.save("", d, "", TaskActor::systemActor()).error().code == "orch.plan.not_permitted");
    CHECK(countEvents(store) == eventsBefore);
    PlanDraft badText = d;
    badText.name = std::string(65, 'n');
    CHECK(editor.save("", badText, "", TaskActor::user()).error().code == "orch.plan.invalid_text");

    auto a1 = editor.save("", d, "", TaskActor::user());
    CHECK(a1.ok());
    const std::string planA = a1.value().id;
    CHECK(planA.rfind("evt_", 0) == 0 && a1.value().status == PlanStatus::Draft && a1.value().revisions.size() == 1);
    CHECK(a1.value().headHash == planDraftHash(d));
    CHECK(editor.save(planA, d, "", TaskActor::user()).error().code == "orch.plan.stale");

    PlanDraft d2 = d;
    d2.brief.tempoBpm = 96;
    d2.sections[2].bars = 16;
    auto a2 = editor.save(planA, d2, a1.value().headHash, TaskActor::user());
    CHECK(a2.ok() && a2.value().revisions.size() == 2 && a2.value().revisions[1].parent == a1.value().headHash);
    // A second editor that still holds revision 1 is refused; nothing stored.
    const std::size_t beforeStale = countEvents(store);
    PlanDraft d3 = d;
    d3.name = "Other";
    auto stale = editor.save(planA, d3, a1.value().headHash, TaskActor::user());
    CHECK(!stale.ok() && stale.error().code == "orch.plan.stale");
    CHECK(countEvents(store) == beforeStale);
    CHECK(editor.save("evt_00000000-0000-7000-8000-000000000000", d, "x", TaskActor::user()).error().code == "orch.plan.unknown");

    // Alternative: same content, new name, linked; the source is unchanged.
    auto b = editor.createAlternative(planA, "Plan B", TaskActor::user());
    CHECK(b.ok() && b.value().id != planA && b.value().name == "Plan B");
    CHECK(b.value().sourcePlan == planA && b.value().sourceHash == a2.value().headHash);
    auto loadedB = editor.load(b.value().id).take();
    PlanDraft expectB = d2;
    expectB.name = "Plan B";
    CHECK(loadedB.draft == expectB);
    CHECK(editor.load(planA).take().draft == d2);
    CHECK(editor.createAlternative(planA, "x", TaskActor::agent("lead_composer")).error().code == "orch.plan.not_permitted");
    CHECK(editor.createAlternative(planA, "", TaskActor::user()).error().code == "orch.plan.invalid_text");

    // Reject: status, reason kept, start refused until a newer revision is saved.
    CHECK(editor.reject(planA, a2.value().headHash, "", TaskActor::agent("reviewer")).error().code == "orch.plan.not_permitted");
    CHECK(editor.reject(planA, a1.value().headHash, "old", TaskActor::user()).error().code == "orch.plan.stale");
    auto rj = editor.reject(planA, a2.value().headHash, "too long for the intro", TaskActor::user());
    CHECK(rj.ok() && rj.value().status == PlanStatus::Rejected && rj.value().decisions.back().rationale == "too long for the intro");
    CHECK(editor.reject(planA, a2.value().headHash, "again", TaskActor::user()).error().code == "orch.plan.rejected");
    SessionService sessions(store, ids, StepClock{});
    DurableSessionConfig cfg;
    cfg.mode = ws::SessionMode::Guided;
    cfg.branch = "main";
    auto refused = editor.start(planA, a2.value().headHash, cfg, sessions, TaskActor::user());
    CHECK(!refused.ok() && refused.error().code == "orch.plan.rejected");
    CHECK(countSessions(store) == 0);

    // Invalid plans cannot start; saving an invalid but well-formed draft is allowed.
    PlanDraft broken = expectB;
    broken.brief.tempoBpm = 0;
    auto b2 = editor.save(b.value().id, broken, b.value().headHash, TaskActor::user());
    CHECK(b2.ok());
    CHECK(editor.start(b.value().id, b2.value().headHash, cfg, sessions, TaskActor::user()).error().code == "orch.plan.invalid");
    auto b3 = editor.save(b.value().id, expectB, b2.value().headHash, TaskActor::user());
    CHECK(b3.ok() && b3.value().status == PlanStatus::Draft);

    // Start: one session with exactly the previewed graph; nothing dispatched; no song version.
    CHECK(editor.start(b.value().id, b3.value().headHash, cfg, sessions, TaskActor::agent("lead_composer")).error().code ==
          "orch.plan.not_permitted");
    CHECK(editor.start(b.value().id, b2.value().headHash, cfg, sessions, TaskActor::user()).error().code == "orch.plan.stale");
    CHECK(countSessions(store) == 0);
    auto st = editor.start(b.value().id, b3.value().headHash, cfg, sessions, TaskActor::user());
    CHECK(st.ok());
    CHECK(st.value().record.status == PlanStatus::Started && st.value().record.session == st.value().session.record.id);
    CHECK(st.value().session.graph.toJson().dump() == previewPlan(expectB).graph.toJson().dump());
    CHECK(st.value().session.tasks.size() == previewPlan(expectB).graph.tasks().size());
    for (const auto& t : st.value().session.tasks) CHECK(t.state == TaskState::Queued && !t.dispatchIntent);
    CHECK(st.value().session.brief == planBriefText(expectB));
    CHECK(countSessions(store) == 1);
    CHECK(store.read().value()->attemptsForSession(st.value().session.record.id).value().empty());
    CHECK(song.snapshot("main").take().token.str() == headBefore);
    CHECK(editor.start(b.value().id, b3.value().headHash, cfg, sessions, TaskActor::user()).error().code == "orch.plan.started");
    CHECK(editor.save(b.value().id, expectB, b3.value().headHash, TaskActor::user()).error().code == "orch.plan.started");
    CHECK(countSessions(store) == 1);

    // A rejected plan returns to draft when a newer revision is saved, and can then start (FR-006).
    PlanDraft d2b = d2;
    d2b.sections[0].bars = 8;
    auto a3 = editor.save(planA, d2b, a2.value().headHash, TaskActor::user());
    CHECK(a3.ok() && a3.value().status == PlanStatus::Draft && a3.value().revisions.size() == 3);
    CHECK(a3.value().decisions.size() == 1 && a3.value().decisions[0].choice == "reject");
    auto stA = editor.start(planA, a3.value().headHash, cfg, sessions, TaskActor::user());
    CHECK(stA.ok() && stA.value().record.status == PlanStatus::Started && countSessions(store) == 2);

    // Reopen: a new service over the same store lists identical plans.
    auto listed = editor.list().take();
    CHECK(listed.size() == 2);
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        PlanEditor again(reopened, ids, StepClock{});
        auto l2 = again.list().take();
        CHECK(l2.size() == listed.size());
        for (std::size_t i = 0; i < l2.size(); ++i) {
            CHECK(l2[i].id == listed[i].id && l2[i].status == listed[i].status && l2[i].headHash == listed[i].headHash);
            CHECK(l2[i].revisions.size() == listed[i].revisions.size() && l2[i].decisions.size() == listed[i].decisions.size());
            CHECK(l2[i].name == listed[i].name && l2[i].sourcePlan == listed[i].sourcePlan && l2[i].session == listed[i].session);
        }
        CHECK(again.load(planA).take().draft == d2b);
    }

    // Read-only workspace: reads work, writes are refused with nothing stored.
    {
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        PlanEditor reader(ro, ids, StepClock{});
        CHECK(reader.list().ok() && reader.list().value().size() == 2);
        const std::size_t n = countEvents(store);
        auto w = reader.save("", d, "", TaskActor::user());
        CHECK(!w.ok() && w.error().code == "ws.service.read_only");
        CHECK(reader.createAlternative(planA, "C", TaskActor::user()).error().code == "ws.service.read_only");
        CHECK(countEvents(store) == n);
        store.setReadOnly(false);
    }

    // MG-5023: no text of a plan is stored with an access key (made up), whichever way it comes; the message names the field only.
    {
        const std::string key = "a slow songsk-ant-fake0123456789";
        ws::MemoryWorkspaceStore s4;
        auto svc = ws::WorkspaceService::create(s4, "keys", ids).take();
        PlanEditor e4(svc, ids, StepClock{});
        auto good = e4.save("", d, "", TaskActor::user()).take();
        const std::size_t n = countEvents(s4);
        const std::pair<const char*, std::function<void(PlanDraft&)>> fields[] = {
            {"name", [&](PlanDraft& x) { x.name = key; }},
            {"brief.prompt", [&](PlanDraft& x) { x.brief.prompt = key; }},
            {"brief.genre", [&](PlanDraft& x) { x.brief.genre = key; }},
            {"brief.mood", [&](PlanDraft& x) { x.brief.mood = key; }},
            {"brief.key", [&](PlanDraft& x) { x.brief.key = key; }},
            {"brief.tuning", [&](PlanDraft& x) { x.brief.tuning = key; }},
            {"brief.instruments[0]", [&](PlanDraft& x) { x.brief.instruments = {key, key}; }},
            {"brief.constraints[0]", [&](PlanDraft& x) { x.brief.constraints = {key}; }},
            {"sections[1].label", [&](PlanDraft& x) { x.sections[1].label = key; }},
            {"sections[1].from", [&](PlanDraft& x) { x.sections[1].from = key; }}};
        for (const auto& [field, put] : fields) {
            PlanDraft x = d;
            put(x);
            auto r = e4.save(good.id, x, good.headHash, TaskActor::user());
            CHECK(!r.ok() && r.error().code == "orch.plan.invalid_text" && r.error().message.rfind(std::string(field) + ": ", 0) == 0);
            CHECK(r.error().message.find("sk-ant") == std::string::npos);
            for (const auto& p : validatePlanDraft(x)) CHECK(p.message.find("sk-ant") == std::string::npos);
        }
        CHECK(e4.createAlternative(good.id, key, TaskActor::user()).error().code == "orch.plan.invalid_text");
        CHECK(countEvents(s4) == n);

        // A plan that an earlier version stored with one: shown whole, not started, saved again without the key.
        PlanDraft old = d;
        old.brief.prompt = key;
        const std::string bytes = planDraftToJson(old).dump();
        const auto id = ids.next<ws::IdKind::Event>().take();
        {
            auto tx = s4.write().take();
            CHECK(tx->writeBlobs().put(ws::BlobKind::Brief, bytes).ok());
            Json p = Json::object();
            p["schema"] = Json(kPlanEventSchema);
            p["plan"] = Json(id.str());
            p["hash"] = Json(planDraftHash(old));
            p["parent"] = Json();
            p["name"] = Json(old.name);
            p["actor"] = Json("user");
            CHECK(tx->appendEvent(ws::EventRecord{id, kPlanRevisionEvent, svc.info().id.str(), p.dump(), StepClock{}()}).ok());
            CHECK(tx->commit().ok());
        }
        auto loaded = e4.load(id.str());
        CHECK(loaded.ok() && loaded.value().draft == old);
        SessionService runs(s4, ids, StepClock{});
        const std::size_t before = countEvents(s4);
        CHECK(e4.start(id.str(), planDraftHash(old), DurableSessionConfig{}, runs, TaskActor::user()).error().code == "orch.plan.invalid_text");
        CHECK(countEvents(s4) == before);
        old.brief.prompt = "a slow song";
        CHECK(e4.save(id.str(), old, loaded.value().record.headHash, TaskActor::user()).ok());
    }

    // Damaged revision: reported, never silently used.
    {
        ws::MemoryWorkspaceStore s2;
        auto svc = ws::WorkspaceService::create(s2, "damage", ids).take();
        PlanEditor e2(svc, ids, StepClock{});
        auto p = e2.save("", d, "", TaskActor::user()).take();
        CHECK(s2.corruptBlobForTest(p.headHash, "{}"));
        auto l = e2.list();
        CHECK(l.ok() && l.value().size() == 1 && l.value()[0].status == PlanStatus::Damaged);
        CHECK(e2.load(p.id).error().code == "orch.plan.damaged");
    }

    // MG-4169: a long workspace keeps every plan (AC-1). 100,001 other records after the plans used to push the
    // first revisions out of the newest-100,000 window (orch.plan.record or a missing plan).
    {
        ws::MemoryWorkspaceStore s3;
        auto svc = ws::WorkspaceService::create(s3, "long", ids).take();
        PlanEditor e3(svc, ids, StepClock{});
        auto pa = e3.save("", d, "", TaskActor::user()).take();
        auto rejected = e3.reject(pa.id, pa.headHash, "intro too short", TaskActor::user());
        CHECK(rejected.ok() && rejected.value().status == PlanStatus::Rejected);
        PlanDraft other = d;
        other.name = "Plan B";
        auto pb = e3.save("", other, "", TaskActor::user()).take();
        {
            auto tx = s3.write().take();
            const std::string subj = svc.info().id.str();
            for (int i = 0; i < 100001; ++i) {
                std::optional<std::string> s = (i % 2 == 0) ? std::optional<std::string>(subj) : std::nullopt;
                CHECK(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), "judge.pair.result", s, "{}",
                                                      ws::UtcTime{1800000000000 + i}})
                          .ok());
            }
            CHECK(tx->commit().ok());
        }
        auto l = e3.list();
        CHECK(l.ok() && l.value().size() == 2);
        CHECK(l.value()[0].id == pa.id && l.value()[0].status == PlanStatus::Rejected && l.value()[0].decisions.size() == 1);
        CHECK(l.value()[1].id == pb.id && l.value()[1].status == PlanStatus::Draft);
        auto la = e3.load(pa.id);
        CHECK(la.ok() && la.value().record.revisions.size() == 1);
        PlanDraft edited = la.value().draft;
        edited.sections[0].bars = 8;
        auto sa = e3.save(pa.id, edited, pa.headHash, TaskActor::user());
        CHECK(sa.ok() && sa.value().revisions.size() == 2 && sa.value().status == PlanStatus::Draft);
        auto alt = e3.createAlternative(pb.id, "Plan C", TaskActor::user());
        CHECK(alt.ok() && alt.value().sourcePlan && *alt.value().sourcePlan == pb.id);
        CHECK(e3.list().value().size() == 3);
    }

    // MG-4169: an unreadable history is named and nothing is written (AC-2).
    {
        ws::MemoryWorkspaceStore s4;
        auto svc = ws::WorkspaceService::create(s4, "unreadable", ids).take();
        PlanEditor e4(svc, ids, StepClock{});
        auto p = e4.save("", d, "", TaskActor::user()).take();
        s4.failSubjectReadsForTest();
        const std::size_t n = s4.read().value()->events(1000000).value().size();
        auto l = e4.list();
        CHECK(!l.ok() && l.error().code == "orch.plan.history_unreadable");
        CHECK(l.error().message.find("plan history") != std::string::npos && l.error().message.find("ws.store.io") != std::string::npos);
        CHECK(e4.load(p.id).error().code == "orch.plan.history_unreadable");
        CHECK(e4.save(p.id, d, p.headHash, TaskActor::user()).error().code == "orch.plan.history_unreadable");
        CHECK(e4.save("", d, "", TaskActor::user()).error().code == "orch.plan.history_unreadable");
        CHECK(e4.reject(p.id, p.headHash, "no", TaskActor::user()).error().code == "orch.plan.history_unreadable");
        CHECK(e4.createAlternative(p.id, "B", TaskActor::user()).error().code == "orch.plan.history_unreadable");
        CHECK(s4.read().value()->events(1000000).value().size() == n);
    }

    std::printf("plan_editing_check: OK\n");
    return 0;
}
