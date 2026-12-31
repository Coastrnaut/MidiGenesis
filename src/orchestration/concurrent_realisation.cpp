// MG-1276 concurrent role realisation experiment. See concurrent_realisation.h.
#include "midigenesis/orchestration/concurrent_realisation.h"

#include <algorithm>
#include <atomic>
#include <map>
#include <memory>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_conflicts.h"

namespace mg::orch {

namespace {

struct TrackRole {
    std::string role;
    TaskKind kind;
};

TrackRole roleFor(const Track& t) {
    if (t.name == "Bass") return {"bass_specialist", TaskKind::Bass};
    if (t.name == "Lead" || t.name == "Melody") return {"melody_specialist", TaskKind::Motif};
    if (t.channel == kPercussionChannel) return {"rhythm_specialist", TaskKind::Rhythm};
    return {"orchestrator", TaskKind::Orchestration};
}

std::string chordSummary(const Composition& c) {
    std::string out;
    for (const auto& ch : c.chords) out += (out.empty() ? "" : " ") + ch.symbol;
    return out;
}

std::string requestText(const std::string& arm, const std::string& tracks, const Composition& plan) {
    const int bars = plan.endTick() > 0 ? plan.timeMap.tickToBar(plan.endTick() - 1).bar + 1 : 0;
    int chordBars = 0;
    for (const auto& ch : plan.chords) chordBars = std::max(chordBars, plan.timeMap.tickToBar(ch.start).bar + 1);
    return "mg.realise/1 arm=" + arm + " tracks=" + tracks + " bars=" + std::to_string(std::max(bars, chordBars)) +
           " chords=" + chordSummary(plan);
}

struct Arm {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    ws::Snapshot base;
};

Status seed(Arm& a, const Composition& base) {
    auto svc = ws::WorkspaceService::create(a.store, "realise");
    if (!svc.ok()) return svc.error();
    a.svc.emplace(std::move(svc).take());
    auto person = ws::DocumentBridge::attach(*a.svc);
    if (!person.ok()) return person.error();
    if (auto e = person.value().edit(base, "plan"); !e.ok()) return e.error();
    auto snap = a.svc->snapshot("main");
    if (!snap.ok()) return snap.error();
    a.base = std::move(snap).take();
    return okStatus();
}

// One RoleJob whose work sends `text` once through the shared budget and parses the reply.
RoleJob realiseJob(const std::string& key, const std::string& role, IngestScope scope, ai::ModelProvider& provider,
                   std::string text, std::shared_ptr<std::atomic<int>> calls) {
    RoleJob j;
    j.key = key;
    j.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    j.role = role;
    j.kind = JobKind::Generation;
    j.scope = std::move(scope);
    j.providerProfile = provider.name();
    j.mock = provider.isMock();
    j.work = [&provider, text = std::move(text), calls](const ws::Snapshot&, SharedBudget& budget) -> Result<Json> {
        SharedBudgetProvider guarded(provider, budget);
        ai::StructuredRequest req;
        req.maxTokens = 4096;
        req.turns = {{"user", text, {}, {}}};
        auto r = guarded.send(req);
        calls->fetch_add(guarded.sent());  // a send the budget refused is not a call
        if (!r.ok) return Error{r.failure.code.empty() ? std::string("orch.realise.send") : r.failure.code, "the provider request failed"};
        auto doc = Json::parse(r.text);
        if (!doc.ok()) return Json(r.text);  // not a role result: the batch quarantines it (ingest.schema)
        return doc.value();
    };
    return j;
}

Result<ws::Snapshot> armSong(Arm& a, const BatchReport& br) {
    if (!br.mergedBranch) return a.base;
    return a.svc->snapshot(*br.mergedBranch);
}

void score(ArmReport& arm, const Composition& planSong, const ws::Snapshot& base, const ws::Snapshot& song,
           const std::map<std::string, std::string>& outcomes) {
    const auto fit = analysis::melodyChordFitByTrack(song.envelope.score, analysis::harmonicSettingsFrom(song.envelope.score));
    for (const auto& t : planSong.tracks) {
        TrackScore s;
        s.track = t.name;
        s.role = roleFor(t).role;
        auto o = outcomes.find(t.name);
        s.outcome = o == outcomes.end() ? std::string("none") : o->second;
        for (const auto& st : song.envelope.score.tracks)
            if (st.name == t.name) s.notes = st.notes.size();
        if (t.channel != kPercussionChannel)
            for (const auto& f : fit)
                if (f.track == t.name) s.chordToneTime = f.chordToneTime;
        if (t.channel != kPercussionChannel && !s.chordToneTime) s.chordToneTime = 0.0;  // pitched track with no notes
        arm.tracks.push_back(std::move(s));
    }
    ws::StagedMerge sm;
    sm.current = base.envelope;
    sm.proposed = song.envelope;
    const auto findings = ws::semanticFindings(sm);
    arm.mergeCheck.ran = true;
    arm.mergeCheck.findings = findings.size();
    for (const auto& f : findings) arm.mergeCheck.keys.push_back(f.key);
    std::sort(arm.mergeCheck.keys.begin(), arm.mergeCheck.keys.end());
}

Json armJson(const ArmReport& a) {
    Json o = Json::object();
    o["arm"] = a.arm;
    o["planned_calls"] = Json(a.plannedCalls);
    o["calls"] = Json(a.calls);
    Json tracks = Json::array();
    for (const auto& t : a.tracks) {
        Json x = Json::object();
        x["track"] = t.track;
        x["role"] = t.role;
        x["outcome"] = t.outcome;
        x["notes"] = Json(static_cast<std::int64_t>(t.notes));
        x["chord_tone_time"] = t.chordToneTime ? Json(*t.chordToneTime) : Json();
        tracks.push(x);
    }
    o["tracks"] = tracks;
    Json mc = Json::object();
    mc["ran"] = Json(a.mergeCheck.ran);
    mc["findings"] = Json(static_cast<std::int64_t>(a.mergeCheck.findings));
    Json keys = Json::array();
    for (const auto& k : a.mergeCheck.keys) keys.push(Json(k));
    mc["keys"] = keys;
    o["merge_check"] = mc;
    return o;
}

}  // namespace

Json realisationReportJson(const RealisationReport& r) {
    Json o = Json::object();
    o["schema"] = Json("mg.realise.report/1");
    o["plan_hash"] = r.planHash;
    o["dry_plan"] = Json(r.dryPlan);
    o["concurrent"] = armJson(r.concurrent);
    o["single"] = armJson(r.single);
    return o;
}

std::string RealisationReport::digest() const { return sha256Hex(realisationReportJson(*this).dump()); }

Result<RealisationReport> runConcurrentRealisation(std::string_view mglPlan, ai::ModelProvider& provider, const RealisationOptions& options) {
    using R = Result<RealisationReport>;
    if (!provider.isMock())
        return R::fail("orch.realise.not_offline", "the realisation experiment runs offline only, with a mock provider");
    auto parsed = mgl::parseText(mglPlan);
    if (!parsed.ok()) return R::fail("orch.realise.plan", "the MGL plan does not parse");
    auto compiled = mgl::compile(*parsed.document);
    if (!compiled.ok() || !compiled.composition) return R::fail("orch.realise.plan", "the MGL plan does not compile");
    Composition planSong = *compiled.composition;
    std::vector<const Track*> pitched;
    for (const auto& t : planSong.tracks)
        if (t.channel != kPercussionChannel) pitched.push_back(&t);
    if (pitched.empty()) return R::fail("orch.realise.no_tracks", "the plan has no pitched track to realise");
    Composition base = planSong;
    for (auto& t : base.tracks) t.notes.clear();

    RealisationReport report;
    report.planHash = sha256Hex(std::string(mglPlan));
    report.dryPlan = options.dryPlan;
    report.concurrent.arm = "concurrent";
    report.concurrent.plannedCalls = static_cast<int>(base.tracks.size());
    report.single.arm = "single";
    report.single.plannedCalls = 1;
    if (options.dryPlan) return report;

    std::string allNames;
    for (const auto& t : base.tracks) allNames += (allNames.empty() ? "" : ",") + t.name;

    // ---- concurrent arm: one job per track in one batch ----
    {
        Arm a;
        if (auto s = seed(a, base); !s.ok()) return s.error();
        TaskGraph plan;
        std::vector<RoleJob> jobs;
        std::map<std::string, std::string> trackOf;  // plan key -> track name (track names may not be valid keys)
        auto calls = std::make_shared<std::atomic<int>>(0);
        for (const auto& t : base.tracks) {
            const auto tr = roleFor(t);
            PlannedTask pt;
            pt.key = "realise-" + std::to_string(trackOf.size() + 1);
            trackOf[pt.key] = t.name;
            pt.kind = tr.kind;
            pt.region = TaskRegion::wholeSong();
            pt.role = tr.role;
            if (auto added = plan.addTask(pt); !added.ok()) return added.error();
            IngestScope scope = IngestScope::song(tr.role);
            scope.tracks = {t.name};
            if (options.declaredScope) scope = options.declaredScope(t, scope);
            jobs.push_back(realiseJob(pt.key, tr.role, scope, provider, requestText("concurrent", t.name, base), calls));
        }
        SharedBudget budget({report.concurrent.plannedCalls});  // one call per track
        ParallelOptions po;
        po.workers = options.workers;
        po.storeJobCandidates = false;
        auto br = runParallelBatch(*a.svc, ws::processIdGenerator(), plan, a.base, jobs, budget, po);
        if (!br.ok()) return br.error();
        auto song = armSong(a, br.value());
        if (!song.ok()) return song.error();
        std::map<std::string, std::string> outcomes;
        for (const auto& j : br->jobs) outcomes[trackOf.at(j.key)] = std::string(jobOutcomeName(j.outcome));
        report.concurrent.calls = calls->load();
        score(report.concurrent, base, a.base, song.value(), outcomes);
    }
    // ---- single arm: one whole-song job ----
    {
        Arm a;
        if (auto s = seed(a, base); !s.ok()) return s.error();
        TaskGraph plan;
        PlannedTask pt;
        pt.key = "realise-song";
        pt.kind = TaskKind::Orchestration;
        pt.region = TaskRegion::wholeSong();
        pt.role = "lead_composer";
        if (auto added = plan.addTask(pt); !added.ok()) return added.error();
        auto calls = std::make_shared<std::atomic<int>>(0);
        std::vector<RoleJob> jobs{realiseJob(pt.key, pt.role, IngestScope::song(pt.role), provider, requestText("single", allNames, base), calls)};
        SharedBudget budget({report.single.plannedCalls});  // one call
        ParallelOptions po;
        po.workers = 1;
        po.storeJobCandidates = false;
        auto br = runParallelBatch(*a.svc, ws::processIdGenerator(), plan, a.base, jobs, budget, po);
        if (!br.ok()) return br.error();
        auto song = armSong(a, br.value());
        if (!song.ok()) return song.error();
        std::map<std::string, std::string> outcomes;
        const std::string o = br->jobs.empty() ? std::string("none") : std::string(jobOutcomeName(br->jobs.front().outcome));
        for (const auto& t : base.tracks) outcomes[t.name] = o;
        report.single.calls = calls->load();
        score(report.single, base, a.base, song.value(), outcomes);
    }
    return report;
}

}  // namespace mg::orch
