// Qt-free check of MG-1237: a parallel role result written against harmony that an earlier merged result in the same
// batch changed is held back as a context_stale conflict naming the shared bars (spec
// specs/1237-mg-1237-parallel-role-merge-reports-harmonic-context-conflicts). Cases: ac1 (bars 5-8 named, both plan
// orders, 1/2/8 workers x 10 runs with equal digests), planted (contextCheck=false merges both: today's footprint-only
// rule), ac2 (disjoint bars, drums, bass + melody, explicit no-harmony declaration, analysis job). Work functions are
// local mocks; no provider and no network. merged_draft (T013): a result that no longer fits the combined draft is a conflict
// of that kind and is stored. digest (T014): without a context_stale job the digest is the one from before this feature.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    for (const char* name : {"Chords", "Lead", "Bass", "Drums"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        if (std::string(name) == "Drums") t.channel = kPercussionChannel;
        c.tracks.push_back(t);
    }
    return c;
}

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    ws::Snapshot base;
    TaskGraph plan;
};

void addPlan(TaskGraph& g, const std::string& key, TaskKind kind) {
    PlannedTask t;
    t.key = key;
    t.kind = kind;
    t.region = TaskRegion::wholeSong();
    t.role = std::string(roleForTaskKind(kind));
    if (!g.addTask(t).ok()) std::fprintf(stderr, "plan task %s refused\n", key.c_str());
}

void setup(World& w) {
    w.svc.emplace(ws::WorkspaceService::create(w.store, "context").take());
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    (void)person.edit(song(), "seed");
    w.base = w.svc->snapshot("main").take();
    addPlan(w.plan, "harmony", TaskKind::Harmony);
    addPlan(w.plan, "melody", TaskKind::Motif);
    addPlan(w.plan, "bass", TaskKind::Bass);
    addPlan(w.plan, "drums", TaskKind::Rhythm);
    addPlan(w.plan, "review", TaskKind::Review);
}

ws::TaskId newTask() { return ws::processIdGenerator().next<ws::IdKind::Task>().take(); }

// A generation job adding one note on `track` in each bar from..to (1-based) with an optional random delay.
RoleJob job(const std::string& key, const std::string& role, const std::string& track, int from, int to, int pitch,
            std::function<int()> delayMs = {}) {
    RoleJob j;
    j.key = key;
    j.task = newTask();
    j.role = role;
    j.kind = JobKind::Generation;
    j.scope = IngestScope::bars(role, from, to, {track});
    j.mock = true;
    j.work = [track, from, to, pitch, delayMs](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
        if (delayMs) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs()));
        NotePatch p;
        for (int b = from; b <= to; ++b) p.add.push_back(NoteAdd{track, pitch, (b - 1) * kBar, 960, 90});
        return roleResultDocument("adds notes", {}, p);
    };
    return j;
}

const JobReport* find(const BatchReport& r, const std::string& key) {
    for (const auto& j : r.jobs)
        if (j.key == key) return &j;
    return nullptr;
}

int caseAc1() {
    World w;
    setup(w);
    std::string digest;
    int runs = 0;
    for (int workers : {1, 2, 8}) {
        for (int run = 0; run < 10; ++run) {
            auto rng = std::make_shared<std::mt19937>(static_cast<unsigned>(workers * 31 + run));
            auto mtx = std::make_shared<std::mutex>();
            auto delay = [rng, mtx]() {
                std::lock_guard<std::mutex> l(*mtx);
                return static_cast<int>((*rng)() % 5);
            };
            SharedBudget budget;
            auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                      {job("harmony", "harmony_specialist", "Chords", 5, 8, 57, delay),
                                       job("melody", "melody_specialist", "Lead", 5, 8, 72, delay)},
                                      budget, ParallelOptions{workers});
            CHECK(r.ok());
            const JobReport* h = find(r.value(), "harmony");
            const JobReport* m = find(r.value(), "melody");
            CHECK(h && h->outcome == JobOutcome::Merged && h->conflictKind.empty());
            CHECK(m && m->outcome == JobOutcome::Conflict && m->conflictKind == "context_stale");
            CHECK(m->conflictWith == "harmony");
            CHECK((m->contextBars == std::vector<int>{5, 6, 7, 8}));
            CHECK(m->candidateRecordHash.has_value());  // kept as its own candidate, never merged
            if (digest.empty()) digest = r.value().digest();
            CHECK(r.value().digest() == digest);
            ++runs;
        }
    }
    CHECK(runs == 30);
    // Reverse plan order: the later (harmony) result is held back, so no draft holds both.
    SharedBudget budget;
    auto rev = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                {job("melody", "melody_specialist", "Lead", 5, 8, 72), job("harmony", "harmony_specialist", "Chords", 5, 8, 57)},
                                budget);
    CHECK(rev.ok());
    CHECK(find(rev.value(), "melody")->outcome == JobOutcome::Merged);
    const JobReport* h = find(rev.value(), "harmony");
    CHECK(h->outcome == JobOutcome::Conflict && h->conflictKind == "context_stale" && h->conflictWith == "melody");
    CHECK((h->contextBars == std::vector<int>{5, 6, 7, 8}));
    std::printf("ac1: melody on bars 5-8 against rewritten chords is context_stale (bars 5,6,7,8), 30 runs equal; reverse order holds back harmony\n");
    return 0;
}

int casePlanted() {
    World w;
    setup(w);
    SharedBudget budget;
    ParallelOptions off;
    off.contextCheck = false;  // planted failure: today's footprint-only merge
    auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                              {job("harmony", "harmony_specialist", "Chords", 5, 8, 57), job("melody", "melody_specialist", "Lead", 5, 8, 72)},
                              budget, off);
    CHECK(r.ok());
    CHECK(find(r.value(), "harmony")->outcome == JobOutcome::Merged);
    CHECK(find(r.value(), "melody")->outcome == JobOutcome::Merged);  // the old rule merges both: the check is what catches AC-1
    std::printf("planted: with the check off both AC-1 jobs merge (footprint-only rule)\n");
    return 0;
}

int caseAc2() {
    World w;
    setup(w);
    ParallelOptions inspectMerge;
    inspectMerge.allowDeclaredOverlap = true;  // MG-4768: one pair below declares the same bars on purpose
    auto run = [&](std::vector<RoleJob> jobs) { SharedBudget b; return runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, jobs, b, inspectMerge); };
    auto allMerged = [](const BatchReport& r) {
        for (const auto& j : r.jobs)
            if (j.outcome != JobOutcome::Merged && j.outcome != JobOutcome::Analysis) return false;
        return true;
    };
    // Disjoint bars.
    auto a = run({job("harmony", "harmony_specialist", "Chords", 1, 4, 57), job("melody", "melody_specialist", "Lead", 5, 8, 72)});
    CHECK(a.ok() && allMerged(a.value()));
    // Drums against new chords in the same bars: percussion does not depend on harmony.
    auto d = run({job("harmony", "harmony_specialist", "Chords", 5, 8, 57), job("drums", "rhythm_specialist", "Drums", 5, 8, 36)});
    CHECK(d.ok() && allMerged(d.value()));
    // Bass and melody, same bars, different tracks: neither changes harmonic context.
    auto bm = run({job("bass", "bass_specialist", "Bass", 5, 8, 40), job("melody", "melody_specialist", "Lead", 5, 8, 72)});
    CHECK(bm.ok() && allMerged(bm.value()));
    // A harmony role that declares it does not change the harmony.
    RoleJob voicing = job("harmony", "harmony_specialist", "Chords", 5, 8, 57);
    voicing.harmonicContext = false;
    auto v = run({voicing, job("melody", "melody_specialist", "Lead", 5, 8, 72)});
    CHECK(v.ok() && allMerged(v.value()));
    // An analysis job never causes or receives a context conflict.
    RoleJob review;
    review.key = "review";
    review.task = newTask();
    review.role = "reviewer";
    review.kind = JobKind::Analysis;
    review.scope = IngestScope::song("reviewer");
    review.work = [](const ws::Snapshot&, SharedBudget&) -> Result<Json> { return roleResultDocument("ok", {Finding{"Lead", 6, "note"}}, {}); };
    auto an = run({job("harmony", "harmony_specialist", "Chords", 5, 8, 57), review});
    CHECK(an.ok() && allMerged(an.value()) && find(an.value(), "review")->outcome == JobOutcome::Analysis);
    // Two harmony jobs on the same bars of different tracks: each changes the other's context, the later is held back.
    auto hh = run({job("harmony", "harmony_specialist", "Chords", 5, 8, 57), job("melody", "harmony_specialist", "Lead", 5, 8, 72)});
    CHECK(hh.ok() && find(hh.value(), "melody")->conflictKind == "context_stale");
    // Overlapping cells stay an ordinary overlap conflict.
    auto ov = run({job("harmony", "harmony_specialist", "Chords", 5, 8, 57), job("melody", "melody_specialist", "Chords", 5, 8, 72)});
    CHECK(ov.ok() && find(ov.value(), "melody")->conflictKind == "overlap" && find(ov.value(), "melody")->contextBars.empty());
    // A harmony result that was not merged (out of scope: quarantined) makes nothing stale.
    RoleJob bad = job("harmony", "harmony_specialist", "Chords", 5, 8, 57);
    bad.scope = IngestScope::bars("harmony_specialist", 1, 2, {"Chords"});
    auto nm = run({bad, job("melody", "melody_specialist", "Lead", 5, 8, 72)});
    CHECK(nm.ok() && find(nm.value(), "harmony")->outcome == JobOutcome::Quarantined);
    CHECK(find(nm.value(), "melody")->outcome == JobOutcome::Merged);
    std::printf("ac2: disjoint bars, drums, bass+melody, declared non-harmony and analysis jobs merge with no conflict\n");
    return 0;
}

// The song has no sections, so its last note sets its length. "bass" takes away the only note of bar 40; "melody" writes in
// bar 45, which is near enough to the end of the song it read (bar 40) and too far from the end of the shortened one (bar 1).
// The two share no cell and no bar, so only the combined draft shows that they do not fit together.
int caseMergedDraft() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "merged-draft").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    Composition c = song();
    c.sections.clear();
    const StableId first = c.allocateId(), last = c.allocateId();
    c.tracks[2].notes = {{first, 0, 960, 40, 90}, {last, 39 * kBar, 960, 40, 90}};
    CHECK(person.edit(c, "seed").ok());
    const ws::Snapshot base = svc.snapshot("main").take();
    CHECK(base.envelope.score.totalBars() == 40);
    const Composition& before = base.envelope.score;
    StableId lastNow = 0;
    for (const auto& n : before.tracks[2].notes)
        if (n.start == 39 * kBar) lastNow = n.id;
    CHECK(lastNow != 0);
    TaskGraph plan;
    addPlan(plan, "bass", TaskKind::Bass);
    addPlan(plan, "melody", TaskKind::Motif);

    RoleJob cut = job("bass", "bass_specialist", "Bass", 40, 40, 40);
    cut.scope = IngestScope::song("bass_specialist");
    cut.work = [lastNow](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
        NotePatch p;
        p.remove.push_back(lastNow);
        return roleResultDocument("takes the last note away", {}, p);
    };
    RoleJob late = job("melody", "melody_specialist", "Lead", 45, 45, 72);
    late.scope = IngestScope::song("melody_specialist");

    for (const bool storeAll : {true, false}) {
        ParallelOptions options;
        options.storeJobCandidates = storeAll;
        options.allowDeclaredOverlap = true;  // MG-4768: both parts declare the whole song
        SharedBudget budget;
        auto r = runParallelBatch(svc, ws::processIdGenerator(), plan, base, {cut, late}, budget, options);
        CHECK(r.ok());
        const JobReport* b = find(r.value(), "bass");
        const JobReport* m = find(r.value(), "melody");
        CHECK(b && b->outcome == JobOutcome::Merged && b->conflictKind.empty());
        CHECK(m && m->outcome == JobOutcome::Conflict && m->conflictKind == "merged_draft" && m->conflictWith == "merged-draft");
        CHECK(m->overlapCells.empty() && m->contextBars.empty());
        CHECK(m->candidateRecordHash.has_value());  // never lost, also when merged results are not stored on their own
        CHECK(b->candidateRecordHash.has_value() == storeAll);
    }
    // Alone, the late phrase is fine: it is the combined draft that refuses it.
    SharedBudget budget;
    auto alone = runParallelBatch(svc, ws::processIdGenerator(), plan, base, {late}, budget);
    CHECK(alone.ok() && find(alone.value(), "melody")->outcome == JobOutcome::Merged);
    std::printf("merged_draft: a result that no longer fits the combined draft is held back, named and stored\n");
    return 0;
}

// The digest as it was before MG-1237: no conflict kind and no context bars, whatever the job's outcome.
std::string digestBefore(const BatchReport& r) {
    Json j = Json::object();
    j["base"] = r.baseToken;
    j["base_moved"] = r.baseMoved;
    j["merged_hash"] = r.mergedHash ? Json(*r.mergedHash) : Json();
    Json arr = Json::array();
    for (const auto& x : r.jobs) {
        Json o = Json::object();
        o["key"] = x.key;
        o["outcome"] = std::string(jobOutcomeName(x.outcome));
        o["result"] = x.resultHash;
        Json cells = Json::array();
        for (const auto& c : x.overlapCells) cells.push(Json(c));
        o["cells"] = cells;
        o["conflict_with"] = x.conflictWith;
        o["findings"] = static_cast<std::int64_t>(x.findings);
        o["error"] = x.errorCode;
        arr.push(o);
    }
    j["jobs"] = arr;
    return sha256Hex(j.dump());
}

int caseDigest() {
    World w;
    setup(w);
    auto run = [&](const std::vector<RoleJob>& jobs, bool check) {
        SharedBudget budget;
        ParallelOptions options;
        options.contextCheck = check;
        options.allowDeclaredOverlap = true;  // MG-4768: one pair below declares the same bars on purpose
        return runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, jobs, budget, options);
    };
    // One merged job and one ordinary overlap conflict, none stale: the same digest with the check on, with it off, and
    // as it was before this feature.
    const std::vector<RoleJob> overlap = {job("harmony", "harmony_specialist", "Chords", 5, 8, 57), job("melody", "melody_specialist", "Chords", 5, 8, 72)};
    auto on = run(overlap, true), off = run(overlap, false);
    CHECK(on.ok() && off.ok());
    CHECK(find(on.value(), "melody")->conflictKind == "overlap");
    CHECK(on.value().digest() == off.value().digest());
    CHECK(on.value().digest() == digestBefore(on.value()));
    // A stale job is in the digest with its kind and bars, so there the two differ.
    auto stale = run({job("harmony", "harmony_specialist", "Chords", 5, 8, 57), job("melody", "melody_specialist", "Lead", 5, 8, 72)}, true);
    CHECK(stale.ok() && find(stale.value(), "melody")->conflictKind == "context_stale");
    CHECK(stale.value().digest() != digestBefore(stale.value()));
    std::printf("digest: unchanged without a context_stale job (check on, check off and the earlier form agree)\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(parallel_context_check) {
    if (caseAc1() != 0) return 1;
    if (casePlanted() != 0) return 1;
    if (caseAc2() != 0) return 1;
    if (caseMergedDraft() != 0) return 1;
    if (caseDigest() != 0) return 1;
    std::printf("context_stale_check: OK\n");
    return 0;
}
