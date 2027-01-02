// Qt-free parallel role execution check (MG-373): links only mg_core, runs in every preset including core-only.
// Deterministic single-writer merge over 1/2/8 workers with random delays; overlap/conflict matrix; dependent and
// duplicate batches refused before any work; analysis findings only; quarantined, failed and empty batches; a manual
// edit before the merge (no merged draft for an old base); main never written; one shared call/token/time budget across
// workers (not multiplied); cancellation; the durable MG-485 limit under concurrent workers; every tool-loop turn charged.
// Mock providers only; nothing is sent anywhere.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <exception>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;
namespace ai = mg::ai;
constexpr Tick kBar = 1920;

static_assert(kDefaultParallelWorkers == 4 && kMaxParallelWorkers == 16, "worker defaults (spec FR-003)");

Composition song() {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    for (const char* name : {"Bass", "Drums", "Pads", "Lead"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        for (int b = 0; b < 8; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = 480;
            n.pitch = 48;
            t.notes.push_back(n);
        }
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

void addPlan(TaskGraph& g, const std::string& key, TaskKind kind, int from, int to, std::vector<std::string> pre = {}) {
    PlannedTask t;
    t.key = key;
    t.kind = kind;
    t.region = from == 0 ? TaskRegion::wholeSong() : TaskRegion::section("A", from, to);
    t.role = std::string(roleForTaskKind(kind));
    t.prerequisites = std::move(pre);
    if (!g.addTask(t).ok()) std::fprintf(stderr, "plan task %s refused\n", key.c_str());
}

void setup(World& w) {
    w.svc.emplace(ws::WorkspaceService::create(w.store, "parallel").take());
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    (void)person.edit(song(), "seed");
    w.base = w.svc->snapshot("main").take();
    addPlan(w.plan, "bass", TaskKind::Bass, 1, 4);
    addPlan(w.plan, "drums", TaskKind::Rhythm, 1, 4);
    addPlan(w.plan, "pads", TaskKind::Orchestration, 5, 8);
    addPlan(w.plan, "lead", TaskKind::Motif, 5, 8);
    addPlan(w.plan, "review", TaskKind::Review, 0, 0);
    addPlan(w.plan, "bass2", TaskKind::Bass, 3, 6);
    addPlan(w.plan, "expr", TaskKind::Expression, 1, 4, {"bass"});
    for (int i = 0; i < 10; ++i) addPlan(w.plan, "note" + std::to_string(i), TaskKind::Review, 0, 0);
}

ws::TaskId newTask() { return ws::processIdGenerator().next<ws::IdKind::Task>().take(); }

// A generation job adding one note on `track` at 1-based `bar`; delays are injected to shuffle completion order.
RoleJob addJob(const std::string& key, const std::string& role, const std::string& track, int bar, int from, int to,
               std::function<int()> delayMs = {}) {
    RoleJob j;
    j.key = key;
    j.task = newTask();
    j.role = role;
    j.kind = JobKind::Generation;
    j.scope = IngestScope::bars(role, from, to, {track});
    j.work = [track, bar, delayMs](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
        if (delayMs) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs()));
        NotePatch p;
        p.add = {NoteAdd{track, 60 + bar, (bar - 1) * kBar + 960, 240, 90}};
        return roleResultDocument("adds one note", {}, p);
    };
    return j;
}

RoleJob reviewJob(const std::string& key, std::function<int()> delayMs = {}) {
    RoleJob j;
    j.key = key;
    j.task = newTask();
    j.role = "reviewer";
    j.kind = JobKind::Analysis;
    j.scope = IngestScope::song("reviewer");
    j.work = [delayMs](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
        if (delayMs) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs()));
        return roleResultDocument("two observations", {Finding{"Bass", 2, "repeated pitch"}, Finding{"Lead", 6, "wide leap"}}, {});
    };
    return j;
}

// MG-5404: the first bass note of bar 5 starts 2 ticks early. It counts in bar 4 for a task of bars 3-6 and in bar 5 for one of bars 5-8;
// a change by both is still a conflict, and the first change is kept.
int checkOneEarlyNoteTwoTasks();
// MG-4768: these batches declare overlapping bars on purpose, to test how the merge treats the results.
ParallelOptions overlapping(int workers) {
    ParallelOptions o;
    o.workers = workers;
    o.allowDeclaredOverlap = true;
    return o;
}

const JobReport* job(const BatchReport& r, const std::string& key) {
    for (const auto& j : r.jobs)
        if (j.key == key) return &j;
    return nullptr;
}

std::size_t eventCount(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

int checkMergeAndDeterminism() {
    World w;
    setup(w);
    std::string digest;
    std::optional<std::string> mergedHash;
    int runs = 0;
    for (int workers : {1, 2, 8}) {
        for (int run = 0; run < 10; ++run) {
            auto rng = std::make_shared<std::mt19937>(static_cast<unsigned>(workers * 100 + run));
            auto mtx = std::make_shared<std::mutex>();
            auto delay = [rng, mtx]() {
                std::lock_guard<std::mutex> l(*mtx);
                return static_cast<int>((*rng)() % 6);
            };
            // Batch order is the plan order; bass2 writes Bass@3 like bass (conflict); review is analysis only.
            std::vector<RoleJob> jobs{addJob("bass", "bass_specialist", "Bass", 3, 1, 4, delay),
                                      addJob("drums", "rhythm_specialist", "Drums", 2, 1, 4, delay),
                                      addJob("pads", "orchestrator", "Pads", 6, 5, 8, delay),
                                      addJob("lead", "melody_specialist", "Lead", 7, 5, 8, delay),
                                      reviewJob("review", delay),
                                      addJob("bass2", "bass_specialist", "Bass", 3, 3, 6, delay)};
            SharedBudget budget;
            auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, jobs, budget, overlapping(workers));
            CHECK(r.ok());
            const BatchReport& rep = r.value();
            CHECK(rep.jobs.size() == 6);
            const char* order[] = {"bass", "drums", "pads", "lead", "review", "bass2"};
            for (std::size_t i = 0; i < 6; ++i) CHECK(rep.jobs[i].key == order[i]);  // plan order, not completion order
            for (const char* k : {"bass", "drums", "pads", "lead"}) CHECK(job(rep, k)->outcome == JobOutcome::Merged && job(rep, k)->candidateRecordHash);
            CHECK(job(rep, "review")->outcome == JobOutcome::Analysis && job(rep, "review")->findings == 2 && !job(rep, "review")->candidateRecordHash);
            const JobReport* c = job(rep, "bass2");
            CHECK(c->outcome == JobOutcome::Conflict && c->conflictWith == "bass" && c->candidateRecordHash);
            CHECK(c->overlapCells.size() == 1 && c->overlapCells[0] == "Bass@3");
            CHECK(rep.mergedHash && rep.mergedBranch && !rep.baseMoved);
            if (digest.empty()) {
                digest = rep.digest();
                mergedHash = rep.mergedHash;
            }
            CHECK(rep.digest() == digest);
            CHECK(rep.mergedHash == mergedHash);
            CHECK(w.svc->snapshot("main").take().token.str() == w.base.token.str());  // main never written
            ++runs;
        }
    }
    CHECK(runs == 30);
    // The merged draft is the base plus exactly the four merged additions (the conflicting bass2 note is not in it).
    {
        auto again = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                      {addJob("bass", "bass_specialist", "Bass", 3, 1, 4), addJob("drums", "rhythm_specialist", "Drums", 2, 1, 4),
                                       addJob("pads", "orchestrator", "Pads", 6, 5, 8), addJob("lead", "melody_specialist", "Lead", 7, 5, 8),
                                       reviewJob("review"), addJob("bass2", "bass_specialist", "Bass", 4, 3, 6)},
                                      *std::make_unique<SharedBudget>(), overlapping(4));
        CHECK(again.ok() && again.value().mergedRevision && again.value().mergedHash);
        CHECK(job(again.value(), "bass2")->outcome == JobOutcome::Merged);  // Bass@4 is disjoint from Bass@3
        auto rev = ws::RevisionId::parse(*again.value().mergedRevision);
        CHECK(rev.ok());
        auto env = ws::loadStoredCandidate(*w.svc, rev.value(), *again.value().mergedHash);
        CHECK(env.ok());
        const Composition& m = env.value().score;
        std::size_t baseNotes = 0, mergedNotes = 0;
        for (const auto& t : w.base.envelope.score.tracks) baseNotes += t.notes.size();
        for (const auto& t : m.tracks) mergedNotes += t.notes.size();
        CHECK(mergedNotes == baseNotes + 5);
        auto has = [&](const std::string& track, int pitch, Tick start) {
            for (const auto& t : m.tracks)
                if (t.name == track)
                    for (const auto& n : t.notes)
                        if (n.pitch == pitch && n.start == start) return true;
            return false;
        };
        CHECK(has("Bass", 63, 2 * kBar + 960) && has("Drums", 62, 1 * kBar + 960) && has("Pads", 66, 5 * kBar + 960) &&
              has("Lead", 67, 6 * kBar + 960) && has("Bass", 64, 3 * kBar + 960));
        // With the conflicting variant the draft holds only the four merged notes.
        auto conflictRun = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                            {addJob("bass", "bass_specialist", "Bass", 3, 1, 4), addJob("drums", "rhythm_specialist", "Drums", 2, 1, 4),
                                             addJob("pads", "orchestrator", "Pads", 6, 5, 8), addJob("lead", "melody_specialist", "Lead", 7, 5, 8),
                                             reviewJob("review"), addJob("bass2", "bass_specialist", "Bass", 3, 3, 6)},
                                            *std::make_unique<SharedBudget>(), overlapping(4));
        CHECK(conflictRun.ok());
        auto rev2 = ws::RevisionId::parse(*conflictRun.value().mergedRevision);
        auto env2 = ws::loadStoredCandidate(*w.svc, rev2.value(), *conflictRun.value().mergedHash);
        CHECK(env2.ok());
        std::size_t n2 = 0;
        for (const auto& t : env2.value().score.tracks) n2 += t.notes.size();
        CHECK(n2 == baseNotes + 4);
    }
    std::printf("merge: plan-order single writer, 4 merged, 1 conflict (Bass@3), 1 analysis; identical over 30 runs of 1/2/8 workers\n");
    return 0;
}

int checkConflictMatrixAndRefusals() {
    World w;
    setup(w);
    std::atomic<int> ran{0};
    auto counted = [&ran](RoleJob j) {
        auto inner = j.work;
        j.work = [inner, &ran](const ws::Snapshot& s, SharedBudget& b) {
            ++ran;
            return inner(s, b);
        };
        return j;
    };
    SharedBudget budget;
    // Dependent tasks (expr waits for bass) and duplicates are refused before any job runs.
    auto dep = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                {counted(addJob("bass", "bass_specialist", "Bass", 1, 1, 4)), counted(reviewJob("expr"))}, budget);
    CHECK(!dep.ok() && dep.error().code == "orch.parallel.dependent");
    auto dup = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                {counted(reviewJob("review")), counted(reviewJob("review"))}, budget);
    CHECK(!dup.ok() && dup.error().code == "orch.parallel.duplicate");
    auto unknown = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, {counted(reviewJob("nope"))}, budget);
    CHECK(!unknown.ok() && unknown.error().code == "orch.parallel.unknown_key");
    auto badWorkers = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, {counted(reviewJob("review"))}, budget, ParallelOptions{17});
    CHECK(!badWorkers.ok() && badWorkers.error().code == "orch.parallel.workers");
    CHECK(ran == 0);
    // Empty batch: nothing written.
    const std::size_t before = eventCount(w.store);
    auto empty = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, {}, budget);
    CHECK(empty.ok() && empty.value().jobs.empty() && !empty.value().mergedHash && eventCount(w.store) == before);
    // Disjoint tracks in the same bars merge; same track and bar conflicts; quarantined, failed and thrown results are
    // never merged and do not stop the others.
    RoleJob outOfScope = addJob("lead", "melody_specialist", "Lead", 2, 5, 8);  // bar 2 is outside 5..8 -> quarantined
    RoleJob failing = reviewJob("pads");
    failing.work = [](const ws::Snapshot&, SharedBudget&) -> Result<Json> { return Error{"provider.malformed", "bad"}; };
    RoleJob throwing = reviewJob("note0");
    throwing.work = [](const ws::Snapshot&, SharedBudget&) -> Result<Json> { throw std::runtime_error("boom"); };
    auto mixed = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                  {addJob("bass", "bass_specialist", "Bass", 2, 1, 4), addJob("drums", "rhythm_specialist", "Drums", 2, 1, 4),
                                   outOfScope, failing, throwing, addJob("bass2", "bass_specialist", "Bass", 4, 3, 6)},
                                  budget, overlapping(3));
    CHECK(mixed.ok());
    CHECK(job(mixed.value(), "bass")->outcome == JobOutcome::Merged);
    CHECK(job(mixed.value(), "drums")->outcome == JobOutcome::Merged);  // same bar, other track: disjoint
    CHECK(job(mixed.value(), "lead")->outcome == JobOutcome::Quarantined && !job(mixed.value(), "lead")->candidateRecordHash);
    CHECK(job(mixed.value(), "pads")->outcome == JobOutcome::Failed && job(mixed.value(), "pads")->errorCode == "provider.malformed");
    CHECK(job(mixed.value(), "note0")->outcome == JobOutcome::Failed && job(mixed.value(), "note0")->errorCode == "orch.parallel.exception");
    CHECK(job(mixed.value(), "bass2")->outcome == JobOutcome::Merged);  // Bass@4 vs Bass@2: disjoint cells
    // An analysis job may not change the score.
    RoleJob sneaky = reviewJob("review");
    sneaky.scope = IngestScope::song("reviewer");
    sneaky.work = [](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
        NotePatch p;
        p.add = {NoteAdd{"Bass", 50, 960, 240, 90}};
        return roleResultDocument("sneaky", {}, p);
    };
    auto an = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, {sneaky}, budget);
    CHECK(an.ok() && an.value().jobs[0].outcome == JobOutcome::Quarantined && !an.value().mergedHash);
    // Ten jobs on two workers all complete, in plan order.
    std::vector<RoleJob> ten;
    for (int i = 0; i < 10; ++i) ten.push_back(reviewJob("note" + std::to_string(i)));
    auto many = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, ten, budget, ParallelOptions{2});
    CHECK(many.ok() && many.value().jobs.size() == 10);
    for (int i = 0; i < 10; ++i) CHECK(many.value().jobs[i].key == "note" + std::to_string(i) && many.value().jobs[i].outcome == JobOutcome::Analysis);
    // A manual edit after the base was taken: candidates keep their base, no merged draft for an old base.
    {
        auto person = ws::DocumentBridge::attach(*w.svc).take();
        Composition edited = w.base.envelope.score;
        edited.tracks[0].notes[0].velocity = 70;
        CHECK(person.edit(edited, "manual edit").ok());
        auto moved = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, {addJob("pads", "orchestrator", "Pads", 6, 5, 8)}, budget);
        CHECK(moved.ok() && moved.value().baseMoved && !moved.value().mergedHash);
        CHECK(moved.value().jobs[0].outcome == JobOutcome::Merged && moved.value().jobs[0].candidateRecordHash);
    }
    // The overlap rule for every footprint category (MG-206 cells; whole-song overlaps everything).
    {
        Footprint a, b;
        std::vector<std::string> cells;
        a.cells = {{"Bass", 3}};
        b.cells = {{"Bass", 4}, {"Drums", 3}};
        CHECK(!footprintsOverlap(a, b, &cells) && cells.empty());
        b.cells.insert({"Bass", 3});
        CHECK(footprintsOverlap(a, b, &cells) && cells == std::vector<std::string>{"Bass@3"});
        Footprint tp1, tp2;
        tp1.tracks = {"Pads"};
        tp2.tracks = {"Pads"};
        CHECK(footprintsOverlap(tp1, tp2, &cells) && !cells.empty());
        Footprint c1, c2;
        c1.chordBars = {5};
        c2.chordBars = {5};
        CHECK(footprintsOverlap(c1, c2, &cells) && !cells.empty());
        c2.chordBars = {6};
        CHECK(!footprintsOverlap(c1, c2, &cells));
        Footprint p1, p2;
        p1.planPaths = {"/sections/0"};
        p2.planPaths = {"/sections/0"};
        CHECK(footprintsOverlap(p1, p2, &cells) && !cells.empty());
        Footprint whole;
        whole.whole = true;
        CHECK(footprintsOverlap(whole, c2, &cells) && cells == std::vector<std::string>{"*"});
        CHECK(footprintsOverlap(a, whole, &cells) && cells == std::vector<std::string>{"*"});
    }
    std::printf("conflicts: same-cell conflict, other-track disjoint, quarantined/failed/thrown isolated, dependent/duplicate refused before work\n");
    return 0;
}

// Mock provider: answers with reported usage; counts sends (thread-safe).
class CountingProvider final : public ai::ModelProvider {
public:
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.text = "{}";
        r.usage.inputTokens = 10;
        r.usage.outputTokens = 20;
        r.usage.reported = true;
        return r;
    }
    std::atomic<int> sends{0};
};

// A job that wants `calls` provider calls through the shared budget, then returns findings.
RoleJob callingJob(const std::string& key, CountingProvider& mock, int calls) {
    RoleJob j = reviewJob(key);
    j.work = [&mock, calls](const ws::Snapshot&, SharedBudget& budget) -> Result<Json> {
        SharedBudgetProvider guarded(mock, budget, 100);
        ai::StructuredRequest req;
        req.maxTokens = 50;
        req.turns = {{"user", "analyse"}};
        int ok = 0;
        std::string lastCode;
        for (int i = 0; i < calls; ++i) {
            auto r = guarded.send(req);
            if (!r.ok) {
                lastCode = r.failure.code;
                break;
            }
            ++ok;
        }
        if (ok == 0) return Error{lastCode, "no call was possible"};
        return roleResultDocument("calls " + std::to_string(ok), {Finding{"", 1, "ok"}}, {});
    };
    return j;
}

int checkSharedBudget() {
    World w;
    setup(w);
    for (std::int64_t limit : {1, 2, 5}) {
        CountingProvider mock;
        SharedBudget budget(SharedBudgetLimits{limit, 0, 0});
        std::vector<RoleJob> jobs{callingJob("note0", mock, 3), callingJob("note1", mock, 3), callingJob("note2", mock, 3), callingJob("note3", mock, 3)};
        auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, jobs, budget, ParallelOptions{4});
        CHECK(r.ok());
        CHECK(mock.sends == limit);  // shared, not 4 x limit
        CHECK(r.value().budget.calls == limit && r.value().budget.refused >= 1);
        int exhausted = 0;
        for (const auto& j : r.value().jobs) {
            CHECK(j.outcome == JobOutcome::Analysis || j.outcome == JobOutcome::BudgetExhausted);
            if (j.outcome == JobOutcome::BudgetExhausted) {
                CHECK(j.errorCode == kSharedBudgetExhausted);
                ++exhausted;
            }
        }
        CHECK(exhausted >= (limit < 4 ? 4 - static_cast<int>(limit) : 0));
    }
    // Unlimited: all 12 calls.
    {
        CountingProvider mock;
        SharedBudget budget;
        auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                  {callingJob("note0", mock, 3), callingJob("note1", mock, 3), callingJob("note2", mock, 3), callingJob("note3", mock, 3)},
                                  budget, ParallelOptions{4});
        CHECK(r.ok() && mock.sends == 12 && r.value().budget.tokens == 12 * 30 && r.value().budget.reservedTokens == 0);
    }
    // Tokens: each reservation is 150 worst case; the limit is never exceeded, even transiently.
    {
        CountingProvider mock;
        SharedBudget budget(SharedBudgetLimits{0, 400, 0});
        auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                  {callingJob("note0", mock, 6), callingJob("note1", mock, 6), callingJob("note2", mock, 6), callingJob("note3", mock, 6)},
                                  budget, ParallelOptions{4});
        CHECK(r.ok() && r.value().budget.peakTokens <= 400 && mock.sends >= 2);
    }
    // Time: after the deadline nothing more is started.
    {
        std::atomic<std::int64_t> now{0};
        SharedBudget budget(SharedBudgetLimits{0, 0, 500}, [&now] { return now.load(); });
        CHECK(budget.reserve(10).ok());
        now = 600;
        auto late = budget.reserve(10);
        CHECK(!late.ok() && late.error().code == "orch.parallel.budget_time");
    }
    // Cancel: no further call in any worker; nothing is lost that finished before.
    {
        CountingProvider mock;
        SharedBudget budget;
        budget.cancel();
        auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, {callingJob("note0", mock, 3), reviewJob("review")}, budget);
        CHECK(r.ok() && mock.sends == 0);
        CHECK(job(r.value(), "note0")->outcome == JobOutcome::Cancelled);
        CHECK(job(r.value(), "review")->outcome == JobOutcome::Analysis);
    }
    // The durable MG-485 ledger holds its limit under four concurrent workers too.
    {
        ws::MemoryWorkspaceStore store;
        (void)ws::WorkspaceService::create(store, "ledger").take();
        ws::BudgetLimitValues limits;
        limits.maxRequests = 5;
        CHECK(ws::ProviderBudgetLedger(store).openSession("par", limits).ok());
        auto port = std::make_shared<ws::DirectBudgetPort>(store);
        CountingProvider mock;
        std::vector<std::thread> threads;
        for (int t = 0; t < 4; ++t) {
            threads.emplace_back([&] {
                ws::PersistentBudgetProvider p(mock, *port, ws::BudgetBinding{"par", "melody", "prof_claude_default", "claude-model"});
                ai::StructuredRequest req;
                req.maxTokens = 50;
                req.turns = {{"user", "x"}};
                for (int i = 0; i < 3; ++i) (void)p.send(req);
            });
        }
        for (auto& t : threads) t.join();
        CHECK(mock.sends == 5);
    }
    std::printf("budget: shared call limits 1/2/5 hold over 4 workers (not multiplied); tokens never above the limit; deadline; cancel; durable ledger limit holds\n");
    return 0;
}

Json parsed(const char* s) { return Json::parse(s).take(); }

int checkToolLoopTurns() {
    ai::StructuredResponse first;
    first.ok = true;
    first.stopReason = ai::StopReason::ToolUse;
    first.toolCalls = {{"t1", "song_read", parsed("{}")}};
    first.usage.inputTokens = 100;
    first.usage.outputTokens = 10;
    first.usage.reported = true;
    ai::StructuredResponse second = first;
    second.toolCalls = {{"t2", "song_read", parsed("{}")}};
    ai::StructuredResponse done;
    done.ok = true;
    done.stopReason = ai::StopReason::EndTurn;
    done.text = "finished";
    done.usage.inputTokens = 120;
    done.usage.outputTokens = 30;
    done.usage.reported = true;
    int toolRuns = 0;
    ai::ClientTool read{{"song_read", "read the song", parsed(R"({"type":"object","properties":{},"additionalProperties":false})"), true},
                        [&toolRuns](const Json&) {
                            ++toolRuns;
                            return ai::ToolOutcome{true, "4 tracks, 8 bars"};
                        }};
    ai::StructuredRequest req;
    req.model = "scripted";
    req.maxTokens = 64;
    req.turns = {{"user", "review"}};
    {
        ai::ScriptedModelProvider model("scripted-tools", ai::claudeCapabilities(), {first, second, done});
        SharedBudget budget;
        SharedBudgetProvider guarded(model, budget);
        const auto r = ai::runToolLoop(guarded, req, {read});
        CHECK(r.ok && r.iterations == 3 && toolRuns == 2);
        const auto u = budget.usage();
        CHECK(u.calls == 3 && guarded.sent() == 3);                 // every turn is one charged call
        CHECK(u.tokens == 110 + 110 + 150 && u.reservedTokens == 0);  // tokens of all three turns
    }
    {
        toolRuns = 0;
        ai::ScriptedModelProvider model("scripted-tools", ai::claudeCapabilities(), {first, second, done});
        SharedBudget budget(SharedBudgetLimits{2, 0, 0});
        SharedBudgetProvider guarded(model, budget);
        const auto r = ai::runToolLoop(guarded, req, {read});
        CHECK(!r.ok && r.failure.code == kSharedBudgetExhausted && guarded.sent() == 2 && toolRuns == 2);
    }
    {
        // Two tool-using roles in parallel share a limit of 4 calls (each would need 3).
        SharedBudget budget(SharedBudgetLimits{4, 0, 0});
        std::atomic<int> sent{0};
        auto role = [&] {
            ai::ScriptedModelProvider model("scripted-tools", ai::claudeCapabilities(), {first, second, done});
            SharedBudgetProvider guarded(model, budget);
            ai::ClientTool quiet{read.definition, [](const Json&) { return ai::ToolOutcome{true, "ok"}; }};
            (void)ai::runToolLoop(guarded, req, {quiet});
            sent += guarded.sent();
        };
        std::thread a(role), b(role);
        a.join();
        b.join();
        CHECK(sent == 4 && budget.usage().calls == 4);
    }
    std::printf("tool loop: 3 turns = 3 charged calls with all turn tokens; stops at the shared limit; two roles share 4 calls\n");
    return 0;
}

// MG-3523: per-job shares of the shared budget (specs/3523-mg-3523-unused-role-budget). Mock provider only.
std::int64_t shareField(const Json& block, const char* dim, std::size_t job, const char* field) {
    return block["dimensions"][dim]["jobs"].asArray()[job][field].asInt();
}

bool shareArithmetic(const Json& block, const char* dim) {
    std::int64_t sum = 0;
    for (const auto& e : block["dimensions"][dim]["jobs"].asArray()) {
        if (e["first"].asInt() + e["moved_in"].asInt() - e["moved_out"].asInt() != e["final"].asInt()) return false;
        sum += e["final"].asInt();
    }
    return sum == block["dimensions"][dim]["limit"].asInt();
}

int checkRoleShares() {
    // Calls: 10 over 3 jobs -> 4/3/3; the first ends after 1 call -> its rest 3 goes 2 to b, 1 to c.
    {
        SharedBudget b(SharedBudgetLimits{10, 0, 0});
        CHECK(b.enableRoleShares({"a", "b", "c"}).ok());
        CHECK(!b.enableRoleShares({"a"}).ok());  // twice
        Json j = b.roleSharesJson();
        CHECK(shareField(j, "calls", 0, "first") == 4 && shareField(j, "calls", 1, "first") == 3 && shareField(j, "calls", 2, "first") == 3);
        CHECK(j["dimensions"]["tokens"].isNull() && j["rule"].asString() == kRoleSharesRule);
        {
            SharedBudget::ShareHolderScope s(b, "a");
            auto t = b.reserve(0);
            CHECK(t.ok());
            b.settle(t.value(), 0);
        }
        b.finishShare("a");
        b.finishShare("a");  // no effect
        j = b.roleSharesJson();
        CHECK(shareField(j, "calls", 0, "moved_out") == 3 && shareField(j, "calls", 0, "final") == 1);
        CHECK(shareField(j, "calls", 1, "moved_in") == 2 && shareField(j, "calls", 1, "final") == 5);
        CHECK(shareField(j, "calls", 2, "moved_in") == 1 && shareField(j, "calls", 2, "final") == 4);
        CHECK(shareArithmetic(j, "calls"));
        {
            SharedBudget::ShareHolderScope s(b, "a");  // ended: refused
            auto t = b.reserve(0);
            CHECK(!t.ok() && t.error().code == kRoleShareRefused);
        }
        {
            auto t = b.reserve(0);  // no job named: refused
            CHECK(!t.ok() && t.error().code == kRoleShareRefused);
        }
        {
            SharedBudget::ShareHolderScope s(b, "b");
            for (int i = 0; i < 5; ++i) CHECK(b.reserve(0).ok());  // 5 > its first share of 3
            auto t = b.reserve(0);
            CHECK(!t.ok() && t.error().code == kRoleShareRefused && t.error().message.find("job b (calls): share left 0, request 1") != std::string::npos);
        }
        b.finishShare("b");
        b.finishShare("c");  // nobody left: c's rest of 4 is stranded
        j = b.roleSharesJson();
        CHECK(shareField(j, "calls", 2, "stranded") == 4 && shareField(j, "calls", 2, "final") == 4 && shareArithmetic(j, "calls"));
        CHECK(j["end_order"].asArray().size() == 3 && j["end_order"].asArray()[1].asString() == "b");
        CHECK(b.usage().calls == 6 && b.usage().calls <= 10);
        SharedBudget late(SharedBudgetLimits{10, 0, 0});
        CHECK(late.reserve(0).ok() && !late.enableRoleShares({"a"}).ok());  // after a reservation
        SharedBudget dup(SharedBudgetLimits{10, 0, 0});
        CHECK(!dup.enableRoleShares({"a", "a"}).ok() && !dup.enableRoleShares({}).ok());
        SharedBudget off(SharedBudgetLimits{10, 0, 0});
        CHECK(off.roleSharesJson().isNull() && !off.roleSharesOn());
    }
    // Tokens: 1000 over x, y. Over the share is refused even though the total has room; an open reservation at the end
    // stays charged; a request inside its share but over the total keeps the total's code.
    {
        SharedBudget b(SharedBudgetLimits{0, 1000, 0});
        CHECK(b.enableRoleShares({"x", "y"}).ok());
        SharedBudget::Ticket open;
        {
            SharedBudget::ShareHolderScope s(b, "x");
            auto t = b.reserve(600);
            CHECK(!t.ok() && t.error().code == kRoleShareRefused && b.usage().calls == 0);
            auto u = b.reserve(400);
            CHECK(u.ok());
            open = u.value();
        }
        b.finishShare("x");  // rest 100 -> y (600); the open 400 stays with x
        Json j = b.roleSharesJson();
        CHECK(shareField(j, "tokens", 0, "final") == 400 && shareField(j, "tokens", 1, "final") == 600 && shareArithmetic(j, "tokens"));
        b.settle(open, 900);  // reported above the reservation: charged to x after it ended, nothing moves
        j = b.roleSharesJson();
        CHECK(shareField(j, "tokens", 0, "used") == 900 && shareField(j, "tokens", 0, "final") == 400);
        {
            SharedBudget::ShareHolderScope s(b, "y");
            auto t = b.reserve(200);  // within y's share (600), over the total (900 + 200 > 1000)
            CHECK(!t.ok() && t.error().code == "orch.parallel.budget_tokens");
            CHECK(b.reserve(100).ok());
        }
        CHECK(b.usage().peakTokens <= 1000);
    }
    // Batch on the mock: 10 calls over three jobs, one worker (fixed end order). note0 wants 1 call, note1 and note2 6.
    World w;
    setup(w);
    {
        CountingProvider mock;
        SharedBudget budget(SharedBudgetLimits{10, 0, 0});
        ParallelOptions o{1};
        o.roleShares = true;
        auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                  {callingJob("note0", mock, 1), callingJob("note1", mock, 6), callingJob("note2", mock, 6)}, budget, o);
        CHECK(r.ok() && r.value().roleShares);
        const Json& j = *r.value().roleShares;
        CHECK(mock.sends == 10 && r.value().budget.calls == 10 && r.value().budget.refused == 2);  // refused requests: 0 sends
        CHECK(shareField(j, "calls", 0, "used") == 1 && shareField(j, "calls", 1, "used") == 5 && shareField(j, "calls", 2, "used") == 4);
        CHECK(shareField(j, "calls", 1, "first") == 3);  // note1 made 5 calls on a first share of 3
        CHECK(shareArithmetic(j, "calls") && j["order"].asArray()[2].asString() == "note2" && j["end_order"].asArray()[0].asString() == "note0");
        CHECK(j["dimensions"]["calls"]["jobs"].asArray()[0]["role"].asString() == "reviewer");
        // Shares on, a job refused at its first call: budget_exhausted with the share code.
        CountingProvider mock2;
        SharedBudget tight(SharedBudgetLimits{1, 0, 0});
        auto r2 = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, {callingJob("note3", mock2, 2), callingJob("note4", mock2, 2)}, tight, o);
        CHECK(r2.ok() && mock2.sends == 1);
        CHECK(r2.value().jobs[1].outcome == JobOutcome::BudgetExhausted && r2.value().jobs[1].errorCode == kRoleShareRefused);
    }
    // Off (default): no block; the report is as before.
    {
        CountingProvider mock;
        SharedBudget budget(SharedBudgetLimits{10, 0, 0});
        auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                                  {callingJob("note0", mock, 1), callingJob("note1", mock, 6), callingJob("note2", mock, 6)}, budget, ParallelOptions{1});
        CHECK(r.ok() && !r.value().roleShares && mock.sends == 10 && !budget.roleSharesOn());
    }
    std::printf("role shares: 4/3/3, rest moved 2+1 in plan order, stranded with no receiver, share and total refusals send nothing, report arithmetic holds; off by default\n");
    return 0;
}

}  // namespace

namespace {
int checkOneEarlyNoteTwoTasks() {
    World w;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "parallel").take());
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    Composition c = song();
    Note& early = c.tracks[0].notes[4];
    early.start -= 2;
    const StableId id = early.id;
    CHECK(person.edit(c, "seed").ok());
    w.base = w.svc->snapshot("main").take();
    addPlan(w.plan, "bass", TaskKind::Bass, 3, 6);
    addPlan(w.plan, "bass2", TaskKind::Bass, 5, 8);
    const auto with = [](RoleJob j, IngestScope scope, NotePatch p) {
        j.scope = std::move(scope);
        j.work = [p](const ws::Snapshot&, SharedBudget&) -> Result<Json> { return roleResultDocument("one note", {}, p); };
        return j;
    };
    NotePatch louder, gone;
    louder.modify.push_back(NoteModify{id, std::nullopt, std::nullopt, std::nullopt, 111});
    gone.remove.push_back(id);
    SharedBudget budget;
    auto r = runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base,
                              {with(addJob("bass", "bass_specialist", "Bass", 3, 3, 6), IngestScope::ownedBars("bass_specialist", 3, 6, {"Bass"}), louder),
                               with(addJob("bass2", "bass_specialist", "Bass", 5, 5, 8), IngestScope::ownedBars("bass_specialist", 5, 8, {"Bass"}), gone)},
                              budget, overlapping(1));  // MG-4768: bars 5 and 6 belong to both tasks
    CHECK(r.ok());
    CHECK(job(r.value(), "bass")->outcome == JobOutcome::Merged);
    const JobReport* second = job(r.value(), "bass2");
    CHECK(second->outcome == JobOutcome::Conflict && second->conflictWith == "bass" && second->conflictKind == "overlap");
    CHECK(second->overlapCells == std::vector<std::string>{"Bass@4"});
    return 0;
}
}  // namespace

MG_TEST_MAIN(parallel_roles_core_check) {
    try {
        if (checkMergeAndDeterminism() || checkConflictMatrixAndRefusals() || checkSharedBudget() || checkToolLoopTurns() || checkRoleShares() || checkOneEarlyNoteTwoTasks()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("parallel_roles_check: OK\n");
    return 0;
}
