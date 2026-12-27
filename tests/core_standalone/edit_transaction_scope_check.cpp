// Qt-free transaction scope check (MG-2471, extends MG-373; contract
// specs/2471-mg-2471-extends-mg-373-parallel-role-execution/contracts/transaction-scope.md). Proves every claim of
// mg.edit.transaction_scope/1 on the real workspace service: one service per surface over one MemoryWorkspaceStore (the
// way separate processes open one workspace), released together by a start latch. gui = a DocumentBridge (the studio
// window's edit path) attached to the draft head; cli = Actor::cli(); mcp = Actor::agent("bass_specialist") committing an
// agent patch; agent_batch = runParallelBatch. Then a judge is applied to the real observation (must pass) and to planted
// observations (double commit, agent commit on main, merged draft over a moved base, statement claim or surface removed),
// each of which must fail with its named reason. No provider, no network, no file, nothing is sent anywhere.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <exception>
#include <latch>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/orchestration/edit_transaction_scope.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;
constexpr const char* kDraft = "work";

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

// What the check saw; the judge reads only this, so planted observations can be judged the same way.
struct Observation {
    int repetitions = 0;
    int storedPerRepetitionMin = 99, storedPerRepetitionMax = -1;  // versions written by the three concurrent edits
    int staleRefusals = 0, otherRefusals = 0;                     // over all repetitions
    bool historyGrewByStored = true;                              // the draft's history grew exactly by the stored count
    bool retryAfterRefusalStored = false;                        // a refused edit prepared again on the new head
    bool sequenceAllOrNothing = false;                           // failed second request: nothing stored
    std::string agentOnMainCode;                                 // agent commit on main
    bool agentOnMainStored = true;
    bool sameContentStale = false, noopRefused = false, otherBranchUnaffected = false, restoredStillStale = false;
    bool batchBaseMoved = false, batchMergedDraft = true, batchCandidatesKept = false, analysisBatchWritesNothing = false;
    std::vector<std::string> statementDefects;
    std::string statementBytesA, statementBytesB;
};

// Empty = every claim of the statement holds in `o`; else the first broken claim.
std::string judge(const Observation& o) {
    if (!o.statementDefects.empty()) return "statement incomplete: " + o.statementDefects.front();
    if (o.statementBytesA != o.statementBytesB) return "statement not deterministic";
    if (o.repetitions < 20) return "too few repetitions";
    if (o.storedPerRepetitionMin != 1 || o.storedPerRepetitionMax != 1) return "single_writer_head_recheck: not exactly one stored per base";
    if (o.staleRefusals != 2 * o.repetitions || o.otherRefusals != 0) return "stale: refusals are not ws.service.stale";
    if (!o.historyGrewByStored) return "stale: a refused edit stored something";
    if (!o.retryAfterRefusalStored) return "recovery: prepared again on the new head was not stored";
    if (!o.sequenceAllOrNothing) return "unit change_sequence: not all or nothing";
    if (o.agentOnMainStored || o.agentOnMainCode != "ws.service.not_permitted") return "mcp.writes draft_only: agent commit on main";
    if (!o.sameContentStale || !o.restoredStillStale) return "stale: decided by content, not by version";
    if (!o.noopRefused) return "no-change edit stored";
    if (!o.otherBranchUnaffected) return "stale rule not per branch";
    if (!o.batchBaseMoved || o.batchMergedDraft) return "batch.on_base_moved: merged draft over a moved base";
    if (!o.batchCandidatesKept) return "batch.on_base_moved: candidates not kept";
    if (!o.analysisBatchWritesNothing) return "analysis-only batch wrote a version";
    return {};
}

ws::ChangeRequest request(const ws::Snapshot& head, Composition score, ws::ChangeKind kind, std::string reason) {
    ws::ChangeRequest r;
    r.branch = head.branch.name;
    r.baseToken = head.token.str();
    r.proposed = head.envelope;
    r.proposed.score = std::move(score);
    r.kind = kind;
    r.reason = std::move(reason);
    return r;
}

std::size_t historySize(ws::WorkspaceService& s, const std::string& branch) { return s.history(branch, 1000).take().size(); }

Composition withVelocity(const Composition& base, std::size_t track, int velocity) {
    Composition c = base;
    c.tracks[track].notes[0].velocity = velocity;
    return c;
}

int observeConcurrent(ws::MemoryWorkspaceStore& store, Observation& o) {
    for (int rep = 0; rep < 20; ++rep) {
        auto gui = ws::WorkspaceService::open(store).take();
        auto cli = ws::WorkspaceService::open(store).take();
        auto mcp = ws::WorkspaceService::open(store).take();
        const ws::Snapshot head = gui.snapshot(kDraft).take();
        const std::size_t before = historySize(gui, kDraft);
        auto bridge = ws::DocumentBridge::attach(gui, kDraft).take();  // prepared against the same head
        CHECK(bridge.token() == head.token.str());
        const Composition& s = head.envelope.score;
        const int v = 20 + rep * 3;
        Composition guiScore = withVelocity(s, 0, v);
        ws::ChangeRequest cliReq = request(head, withVelocity(s, 1, v + 1), ws::ChangeKind::ManualEdit, "cli tempo edit");
        ws::ChangeRequest mcpReq = request(head, withVelocity(s, 2, v + 2), ws::ChangeKind::AgentPatch, "bass proposal");
        std::optional<Result<ws::CommitResult>> rg, rc, rm;
        std::latch start(3);
        std::thread tg([&] { start.arrive_and_wait(); rg.emplace(bridge.edit(guiScore, "gui edit")); });
        std::thread tc([&] { start.arrive_and_wait(); rc.emplace(cli.commit(cliReq, ws::Actor::cli())); });
        std::thread tm([&] { start.arrive_and_wait(); rm.emplace(mcp.commit(mcpReq, ws::Actor::agent("bass_specialist"))); });
        tg.join();
        tc.join();
        tm.join();
        int stored = 0;
        for (const auto* r : {&*rg, &*rc, &*rm}) {
            if (r->ok()) {
                ++stored;
            } else if (r->error().code == "ws.service.stale") {
                ++o.staleRefusals;
            } else {
                ++o.otherRefusals;
                std::fprintf(stderr, "unexpected refusal %s: %s\n", r->error().code.c_str(), r->error().message.c_str());
            }
        }
        o.storedPerRepetitionMin = std::min(o.storedPerRepetitionMin, stored);
        o.storedPerRepetitionMax = std::max(o.storedPerRepetitionMax, stored);
        if (historySize(gui, kDraft) != before + static_cast<std::size_t>(stored)) o.historyGrewByStored = false;
        ++o.repetitions;
        // Recovery once: the cli edit, if refused, prepared again against the new head, is stored.
        if (rep == 0) {
            const ws::Snapshot now = cli.snapshot(kDraft).take();
            auto again = cli.commit(request(now, withVelocity(now.envelope.score, 3, 99), ws::ChangeKind::ManualEdit, "cli again"),
                                    ws::Actor::cli());
            o.retryAfterRefusalStored = again.ok();
        }
    }
    return 0;
}

int observeRules(ws::WorkspaceService& svc, Observation& o) {
    // A sequence whose second request fails stores nothing.
    {
        const ws::Snapshot head = svc.snapshot(kDraft).take();
        const std::size_t before = historySize(svc, kDraft);
        auto a = request(head, withVelocity(head.envelope.score, 0, 11), ws::ChangeKind::ManualEdit, "first");
        auto b = request(head, withVelocity(head.envelope.score, 0, 12), ws::ChangeKind::ManualEdit, std::string(ws::kMaxReasonBytes + 1, 'x'));
        auto seq = svc.commitSequence({a, b}, ws::Actor::user());
        o.sequenceAllOrNothing = !seq.ok() && historySize(svc, kDraft) == before && svc.snapshot(kDraft).take().token.str() == head.token.str();
    }
    // An agent may not write main.
    {
        const ws::Snapshot main = svc.snapshot("main").take();
        const std::size_t before = historySize(svc, "main");
        auto r = svc.commit(request(main, withVelocity(main.envelope.score, 0, 13), ws::ChangeKind::AgentPatch, "agent on main"),
                            ws::Actor::agent("bass_specialist"));
        o.agentOnMainCode = r.ok() ? "" : r.error().code;
        o.agentOnMainStored = r.ok() || historySize(svc, "main") != before;
    }
    // Same content prepared on the old head is still stale; a no-change edit is refused; other branches are unaffected.
    {
        const ws::Snapshot head = svc.snapshot(kDraft).take();
        Composition same = withVelocity(head.envelope.score, 1, 14);
        auto first = svc.commit(request(head, same, ws::ChangeKind::ManualEdit, "first"), ws::Actor::user());
        CHECK(first.ok());
        auto second = svc.commit(request(head, same, ws::ChangeKind::ManualEdit, "same content"), ws::Actor::user());
        o.sameContentStale = !second.ok() && second.error().code == "ws.service.stale";
        const ws::Snapshot now = svc.snapshot(kDraft).take();
        auto noop = svc.commit(request(now, now.envelope.score, ws::ChangeKind::ManualEdit, "nothing"), ws::Actor::user());
        o.noopRefused = !noop.ok() && noop.error().code == "ws.service.noop" && svc.snapshot(kDraft).take().token.str() == now.token.str();
        // Restore the version before `first` (same content as `head`): the old token is still stale.
        auto restored = svc.restore(kDraft, now.token.str(), head.revision.id.str(), ws::ChangeKind::Restore, "restore", ws::Actor::user());
        CHECK(restored.ok());
        auto old = svc.commit(request(head, withVelocity(head.envelope.score, 2, 15), ws::ChangeKind::ManualEdit, "old token"), ws::Actor::user());
        o.restoredStillStale = !old.ok() && old.error().code == "ws.service.stale";
        const ws::Snapshot main = svc.snapshot("main").take();
        auto onMain = svc.commit(request(main, withVelocity(main.envelope.score, 3, 16), ws::ChangeKind::ManualEdit, "main edit"), ws::Actor::user());
        o.otherBranchUnaffected = onMain.ok();
    }
    return 0;
}

void addPlan(TaskGraph& g, const std::string& key, TaskKind kind, int from, int to) {
    PlannedTask t;
    t.key = key;
    t.kind = kind;
    t.region = from == 0 ? TaskRegion::wholeSong() : TaskRegion::section("A", from, to);
    t.role = std::string(roleForTaskKind(kind));
    if (!g.addTask(t).ok()) std::fprintf(stderr, "plan task %s refused\n", key.c_str());
}

RoleJob addJob(const std::string& key, const std::string& role, const std::string& track, int bar, int from, int to,
               std::function<void()> during = {}) {
    RoleJob j;
    j.key = key;
    j.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    j.role = role;
    j.kind = JobKind::Generation;
    j.scope = IngestScope::bars(role, from, to, {track});
    j.work = [track, bar, during](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
        if (during) during();
        NotePatch p;
        p.add = {NoteAdd{track, 60 + bar, (bar - 1) * kBar + 960, 240, 90}};
        return roleResultDocument("adds one note", {}, p);
    };
    return j;
}

int observeBatch(ws::MemoryWorkspaceStore& store, ws::WorkspaceService& svc, Observation& o) {
    TaskGraph plan;
    addPlan(plan, "bass", TaskKind::Bass, 1, 4);
    addPlan(plan, "pads", TaskKind::Orchestration, 5, 8);
    addPlan(plan, "review", TaskKind::Review, 0, 0);
    const ws::Snapshot base = svc.snapshot("main").take();
    const std::size_t mainBefore = historySize(svc, "main");
    // A person edits main in the studio window while the bass worker runs (its own service on the same store).
    auto during = [&store]() {
        auto gui = ws::WorkspaceService::open(store).take();
        auto bridge = ws::DocumentBridge::attach(gui, "main").take();
        Composition c = gui.snapshot("main").take().envelope.score;
        c.tracks[3].notes[1].velocity = 33;
        (void)bridge.edit(c, "gui edit during the batch");
    };
    SharedBudget budget;
    auto r = runParallelBatch(svc, ws::processIdGenerator(), plan, base,
                              {addJob("bass", "bass_specialist", "Bass", 2, 1, 4, during), addJob("pads", "orchestrator", "Pads", 6, 5, 8)},
                              budget, ParallelOptions{2});
    CHECK(r.ok());
    o.batchBaseMoved = r.value().baseMoved;
    o.batchMergedDraft = r.value().mergedHash.has_value() || r.value().mergedRevision.has_value();
    o.batchCandidatesKept = true;
    for (const auto& j : r.value().jobs)
        if (j.outcome != JobOutcome::Merged || !j.candidateRecordHash) o.batchCandidatesKept = false;
    CHECK(historySize(svc, "main") == mainBefore + 1);  // only the person's edit reached main
    // An analysis-only batch writes no version.
    RoleJob review;
    review.key = "review";
    review.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    review.role = "reviewer";
    review.kind = JobKind::Analysis;
    review.scope = IngestScope::song("reviewer");
    review.work = [](const ws::Snapshot&, SharedBudget&) -> Result<Json> { return roleResultDocument("one observation", {Finding{"Bass", 2, "repeated pitch"}}, {}); };
    const std::size_t events = store.read().value()->events(100000).value().size();
    auto a = runParallelBatch(svc, ws::processIdGenerator(), plan, base, {review}, budget);
    o.analysisBatchWritesNothing = a.ok() && !a.value().mergedHash && store.read().value()->events(100000).value().size() == events;
    return 0;
}

int checkStatementShape() {
    const Json doc = editTransactionScope();
    CHECK(doc["schema"].asString() == "mg.edit.transaction_scope/1");
    const auto& s = doc["surfaces"].asArray();
    CHECK(s.size() == 4);
    const char* names[] = {"gui", "cli", "mcp", "agent_batch"};
    const char* writes[] = {"any_branch", "any_branch", "draft_only", "draft_only"};
    for (std::size_t i = 0; i < 4; ++i) {
        CHECK(s[i]["name"].asString() == names[i]);
        CHECK(s[i]["writes"].asString() == writes[i]);
        CHECK(s[i]["serialization"].asString() == "single_writer_head_recheck");
    }
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(s[i]["stale"]["code"].asString() == "ws.service.stale");
        CHECK(!s[i]["stale"]["stored"].asBool(true) && !s[i]["stale"]["retried"].asBool(true) && !s[i]["stale"]["rebased"].asBool(true));
    }
    CHECK(s[3]["stale"]["code"].asString() == "base_moved" && s[3]["stale"]["candidates_kept"].asBool());
    CHECK(doc["batch"]["order"].asString() == "plan" && doc["batch"]["writer"].asString() == "single");
    CHECK(checkScopeStatement(doc).empty());
    return 0;
}

int checkPlanted(const Observation& real) {
    struct Plant {
        const char* name;
        std::function<void(Observation&)> apply;
        const char* expectPrefix;
    };
    const std::vector<Plant> plants{
        {"double commit from one base (rebase)", [](Observation& o) { o.storedPerRepetitionMax = 2; o.staleRefusals -= 1; },
         "single_writer_head_recheck"},
        {"agent commit on main stored", [](Observation& o) { o.agentOnMainStored = true; o.agentOnMainCode.clear(); }, "mcp.writes"},
        {"merged draft over a moved base", [](Observation& o) { o.batchMergedDraft = true; }, "batch.on_base_moved"},
        {"statement claim removed", [](Observation& o) {
             Json doc = editTransactionScope();
             doc["batch"].mutObject().erase("on_base_moved");
             o.statementDefects = checkScopeStatement(doc);
         }, "statement incomplete: batch.on_base_moved"},
        {"statement surface removed", [](Observation& o) {
             Json doc = editTransactionScope();
             auto& arr = doc["surfaces"].mutArray();
             arr.erase(arr.begin() + 2);
             o.statementDefects = checkScopeStatement(doc);
         }, "statement incomplete: surfaces"},
    };
    for (const auto& p : plants) {
        Observation o = real;
        p.apply(o);
        const std::string verdict = judge(o);
        std::printf("planted %-40s -> %s\n", p.name, verdict.c_str());
        CHECK(verdict.rfind(p.expectPrefix, 0) == 0);
    }
    // The surface-removed statement also names the missing surface.
    Json doc = editTransactionScope();
    doc["surfaces"].mutArray().erase(doc["surfaces"].mutArray().begin() + 2);
    const auto defects = checkScopeStatement(doc);
    CHECK(defects.size() >= 2 && defects[0] == "surfaces" && defects[1] == "mcp");
    return 0;
}

int run() {
    if (checkStatementShape()) return 1;
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "scope").take();
    {
        auto person = ws::DocumentBridge::attach(svc).take();
        CHECK(person.edit(song(), "seed").ok());
    }
    CHECK(svc.createBranch(kDraft, ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    Observation o;
    o.statementDefects = checkScopeStatement(editTransactionScope());
    o.statementBytesA = editTransactionScope().dump();
    o.statementBytesB = editTransactionScope().dump();
    if (observeConcurrent(store, o) || observeRules(svc, o) || observeBatch(store, svc, o)) return 1;
    const std::string verdict = judge(o);
    if (!verdict.empty()) {
        std::fprintf(stderr, "real observation broke a claim: %s\n", verdict.c_str());
        return 1;
    }
    std::printf("concurrent: %d repetitions, 1 stored and 2 ws.service.stale each; rules, batch and statement claims hold\n", o.repetitions);
    return checkPlanted(o);
}

}  // namespace

MG_TEST_MAIN(edit_transaction_scope_check) {
    try {
        if (run()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("edit_transaction_scope_check: OK\n");
    return 0;
}
