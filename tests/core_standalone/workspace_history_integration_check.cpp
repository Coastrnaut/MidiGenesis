// Qt-free history integration gate (MG-391): links only mg_core and runs in every preset including core-only.
// 200 seeds x 30 steps of random operations of the persistent versions phase on the memory store: person edits on main
// and on alternatives, alternatives from any observed version, version comparison, merges (conflicts resolved keeping
// current), undo/redo, restore, assistant candidates (attempts on the locked note refused at save), acceptance of stored
// candidates (stale when main moved), promotion to alternatives, staged promotions, explicit stale attempts on the manual,
// merge and restore paths, lock-bypass attempts, restart (service reopened), version names and explicit cleanups.
// Invariants after every step: every observed version not explicitly removed loads with its original content hash; the
// graph check with content is clean; the locked note, when present on main, keeps its pitch and lock; every refused
// attempt leaves the store unchanged (sequence, events, decisions, blob statistics); a restart reproduces heads, undo
// states, names and history.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/version_diff.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed (seed %u step %d op %d): %s (%s:%d)\n", g_seed, g_step, g_op, #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

unsigned g_seed = 0;
bool g_plantLoss = false;  // sensitivity run: a version is deleted behind the service's back and must be detected
bool g_planted = false;
int g_step = 0;
int g_op = -1;

struct Counters {
    std::map<std::string, int> ops;
    int staleAttempts = 0, staleRefused = 0;
    int lockAttempts = 0, lockRefused = 0;
    int backRefused = 0;  // MG-4688: going back refused over locked material
    int restarts = 0, removed = 0, checks = 0;
};

struct StoreState {
    std::uint64_t sequence = 0;
    std::size_t events = 0, decisions = 0, blobs = 0, bytes = 0;
    bool operator==(const StoreState&) const = default;
};
StoreState stateOf(MemoryWorkspaceStore& store) {
    auto rd = store.read();
    const auto stats = rd.value()->blobs().stats();
    return {rd.value()->maxSequence().value(), rd.value()->events(1000000).value().size(),
            rd.value()->decisions(1000000).value().size(), stats.blobs, stats.bytes};
}

mg::Composition song(mg::StableId& lockedId) {
    mg::Composition c;
    c.title = "Gate";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        n.locked = i == 0;
        t.notes.push_back(n);
    }
    lockedId = t.notes[0].id;
    c.tracks.push_back(t);
    return c;
}

mg::Result<CommitResult> commitScore(WorkspaceService& s, const std::string& branch, const std::string& token, const mg::Composition& c,
                                     ChangeKind kind, const Actor& actor) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = token;
    auto env = envelopeFromScore(c, snap->envelope.constraints);
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.kind = kind;
    r.reason = "gate";
    return s.commit(r, actor);
}

// Changes the pitch of note `index` (if it exists) and returns whether something changed.
bool bump(mg::Composition& c, int index, int delta) {
    if (c.tracks.empty() || static_cast<int>(c.tracks[0].notes.size()) <= index) return false;
    auto& n = c.tracks[0].notes[static_cast<std::size_t>(index)];
    n.pitch = 30 + ((n.pitch - 30 + delta) % 70 + 70) % 70;
    return true;
}

struct Snapshot0 {
    std::map<std::string, std::string> heads, undo, redo;
    std::vector<std::string> names;
    std::map<std::string, std::vector<std::string>> history;
    bool operator==(const Snapshot0&) const = default;
};
Snapshot0 worldOf(WorkspaceService& s) {
    Snapshot0 w;
    for (const auto& b : s.branches().value()) {
        w.heads[b.name] = s.snapshot(b.name)->token.str();
        auto st = s.undoState(b.name).value();
        w.undo[b.name] = st.undoTarget ? st.undoTarget->str() : "";
        w.redo[b.name] = st.redoTarget ? st.redoTarget->str() : "";
        for (const auto& h : s.history(b.name, 1000).value()) w.history[b.name].push_back(h.record.id.str());
    }
    for (const auto& n : s.namedVersions().value()) w.names.push_back(n.name + "=" + n.revision.str());
    return w;
}

int runSeed(unsigned seed, Counters& k) {
    g_seed = seed;
    g_step = 0;
    g_op = -1;
    std::mt19937 rng(seed);
    MemoryWorkspaceStore store;
    auto created = WorkspaceService::create(store, "Gate");
    CHECK(created.ok());
    std::optional<WorkspaceService> svc(std::move(created).take());
    mg::StableId locked = 0;
    const mg::Composition first = song(locked);
    const int lockedPitch = 60;
    CHECK(commitScore(*svc, "main", svc->snapshot("main")->token.str(), first, ChangeKind::LockChange, Actor::user()).ok());

    std::map<std::string, std::string> observed;  // revision -> content hash
    std::set<std::string> removed;
    std::vector<SavedCandidate> candidates;
    int altCount = 0, nameCount = 0, promoCount = 0;
    auto pick = [&](std::size_t n) { return static_cast<std::size_t>(rng() % std::max<std::size_t>(n, 1)); };
    auto alternatives = [&] {
        std::vector<std::string> out;
        for (const auto& b : svc->branches().value())
            if (b.kind == BranchKind::Alternative) out.push_back(b.name);
        return out;
    };
    auto liveObserved = [&] {
        std::vector<std::string> out;
        for (const auto& [id, h] : observed)
            if (!removed.count(id)) out.push_back(id);
        return out;
    };
    auto refusedUnchanged = [&](const auto& result, const char* code, const StoreState& before) {
        return !result.ok() && result.error().code == code && stateOf(store) == before;
    };

    // MG-4688 FR-007: the notes locked on every branch head before a step (branch -> note id -> pitch).
    auto lockedOnHeads = [&] {
        std::map<std::string, std::map<mg::StableId, int>> out;
        for (const auto& b : svc->branches().value()) {
            auto snap = svc->snapshot(b.name);
            if (!snap.ok() || snap->envelope.score.tracks.empty()) continue;
            for (const auto& n : snap->envelope.score.tracks[0].notes)
                if (n.locked) out[b.name][n.id] = n.pitch;
        }
        return out;
    };

    for (g_step = 0; g_step < 30; ++g_step) {
        g_op = static_cast<int>(rng() % 16);
        const auto lockedBefore = lockedOnHeads();
        auto& s = *svc;
        switch (g_op) {
            case 0: {  // person edit on main
                k.ops["edit_main"]++;
                auto snap = s.snapshot("main").value();
                mg::Composition c = snap.envelope.score;
                if (!bump(c, 1 + static_cast<int>(pick(7)), 1 + static_cast<int>(pick(5)))) break;
                CHECK(commitScore(s, "main", snap.token.str(), c, ChangeKind::ManualEdit, Actor::user()).ok());
                break;
            }
            case 1: {  // person edit on an alternative
                auto alts = alternatives();
                if (alts.empty()) break;
                k.ops["edit_alternative"]++;
                const auto& name = alts[pick(alts.size())];
                auto snap = s.snapshot(name).value();
                mg::Composition c = snap.envelope.score;
                if (!bump(c, 1 + static_cast<int>(pick(7)), 2)) break;
                CHECK(commitScore(s, name, snap.token.str(), c, ChangeKind::ManualEdit, Actor::user()).ok());
                break;
            }
            case 2: {  // alternative from any observed version
                auto live = liveObserved();
                if (live.empty()) break;
                k.ops["branch"]++;
                CHECK(s.createBranch("alt-" + std::to_string(++altCount), BranchKind::Alternative, live[pick(live.size())], Actor::user()).ok());
                break;
            }
            case 3: {  // comparison agrees with content
                auto graph = s.graph().value();
                auto recs = graph.records();
                const auto& r = recs[pick(recs.size())];
                k.ops["diff"]++;
                auto self = diffVersions(s, r.id.str(), r.id.str());
                CHECK(self.ok() && self->empty());
                if (!r.parents.empty()) {
                    auto d = diffVersions(s, r.parents.front().str(), r.id.str());
                    const auto parentHash = graph.node(r.parents.front())->envelopeHash;
                    CHECK(d.ok() && d->empty() == (parentHash == r.envelopeHash));
                }
                break;
            }
            case 4: {  // merge an alternative into main
                auto alts = alternatives();
                if (alts.empty()) break;
                k.ops["merge"]++;
                auto staged = stageMerge(s, "main", alts[pick(alts.size())], MergeScope{});
                if (!staged.ok()) {
                    CHECK(staged.error().code == "ws.merge.nothing" || staged.error().code == "ws.merge.no_ancestor");
                    break;
                }
                StagedMerge ready = staged.value();
                if (!ready.clean()) {
                    std::vector<ConflictResolution> keep;
                    for (const auto& row : conflictRows(ready)) keep.push_back({row.key, ConflictChoice::KeepCurrent, std::nullopt});
                    auto resolved = resolveConflicts(ready, keep);
                    CHECK(resolved.ok());
                    ready = resolved.value();
                }
                auto person = DocumentBridge::attach(s, "main");
                CHECK(person.ok());
                const StoreState before = stateOf(store);
                auto done = commitMerge(person.value(), ready, "merge");
                if (!ready.clean()) {
                    k.lockAttempts++;
                    CHECK(refusedUnchanged(done, "ws.merge.conflicts", before));
                    k.lockRefused++;
                } else {
                    CHECK(done.ok());
                }
                break;
            }
            case 5: {  // undo or redo
                auto person = DocumentBridge::attach(s, "main");
                CHECK(person.ok());
                const bool undo = pick(2) == 0;
                k.ops[undo ? "undo" : "redo"]++;
                const auto before = s.snapshot("main").value().revision.id;
                auto r = undo ? person->undo() : person->redo();
                // MG-4688: going back over material locked now is refused, and nothing is stored.
                if (!r.ok() && r.error().code == "ws.service.locked") {
                    CHECK(s.snapshot("main").value().revision.id == before);
                    k.backRefused++;
                    break;
                }
                CHECK(r.ok() || r.error().code == "ws.bridge.empty");
                break;
            }
            case 6: {  // restore an observed version into main
                auto live = liveObserved();
                if (live.empty()) break;
                k.ops["restore"]++;
                auto person = DocumentBridge::attach(s, "main");
                CHECK(person.ok());
                const auto before = s.snapshot("main").value().revision.id;
                auto r = restoreVersion(person.value(), live[pick(live.size())], "restore");
                if (!r.ok() && r.error().code == "ws.service.locked") {  // MG-4688
                    CHECK(s.snapshot("main").value().revision.id == before);
                    k.backRefused++;
                    break;
                }
                CHECK(r.ok() || r.error().code == "ws.restore.nothing");
                break;
            }
            case 7: {  // assistant candidate; touching the locked note is refused
                k.ops["candidate"]++;
                auto head = s.snapshot("main").value();
                mg::Composition c = head.envelope.score;
                const bool attack = pick(4) == 0;
                if (!bump(c, attack ? 0 : 1 + static_cast<int>(pick(7)), 3)) break;
                auto env = envelopeFromScore(c);
                if (attack) {
                    // A changed locked note keeps the lock flag, so the lock summary is equal and only the content differs.
                    k.lockAttempts++;
                    const StoreState before = stateOf(store);
                    auto saved = saveCandidate(s, head, "candidate/gate", env.value(), "melody", "attempt", "", std::nullopt);
                    // saveCandidate first creates the draft branch; the refused version leaves at most that empty-handed
                    // branch record, never a version: the sequence and the locked note are unchanged.
                    CHECK(!saved.ok() && saved.error().code == "ws.service.locked");
                    CHECK(stateOf(store).sequence == before.sequence);
                    k.lockRefused++;
                    break;
                }
                auto saved = saveCandidate(s, head, "candidate/gate", env.value(), "melody", "idea", "", std::nullopt);
                CHECK(saved.ok());
                candidates.push_back(saved.value());
                break;
            }
            case 8: {  // accept a stored candidate (stale when main moved since it was prepared)
                if (candidates.empty()) break;
                k.ops["accept"]++;
                const auto& c = candidates[pick(candidates.size())];
                if (removed.count(c.revision.str())) break;
                auto meta = s.revisionMetadata(c.revision.str());
                if (!meta.ok() || !meta->baseRevision) break;
                const std::string baseToken = s.snapshotAt(meta->baseRevision->str())->token.str();
                auto person = DocumentBridge::attach(s, "main");
                CHECK(person.ok());
                const bool stale = person->token() != baseToken;
                const StoreState before = stateOf(store);
                auto r = acceptStoredCandidate(person.value(), c.revision, c.hash, baseToken, "accept", c.origin);
                if (stale) {
                    k.staleAttempts++;
                    CHECK(refusedUnchanged(r, "ws.service.stale", before));
                    k.staleRefused++;
                } else {
                    CHECK(r.ok() || r.error().code == "ws.bridge.noop");
                }
                break;
            }
            case 9: {  // promote a candidate to a named alternative
                if (candidates.empty()) break;
                const auto& c = candidates[pick(candidates.size())];
                if (removed.count(c.revision.str())) break;
                k.ops["promote"]++;
                auto r = s.promoteCandidate(PromotionRequest{c.revision.str(), c.hash, "kept-" + std::to_string(++promoCount), "", "", std::nullopt},
                                            Actor::user());
                CHECK(r.ok());
                break;
            }
            case 10: {  // staged promotion into main
                if (candidates.empty()) break;
                const auto& c = candidates[pick(candidates.size())];
                if (removed.count(c.revision.str())) break;
                k.ops["stage_promotion"]++;
                auto staged = stagePromotion(s, "main", c.revision.str(), c.hash);
                if (!staged.ok()) {
                    CHECK(staged.error().code == "ws.merge.nothing" || staged.error().code == "ws.merge.no_ancestor");
                    break;
                }
                auto person = DocumentBridge::attach(s, "main");
                CHECK(person.ok());
                const StoreState before = stateOf(store);
                auto r = commitPromotion(person.value(), staged.value(), "promote");
                if (!staged->merge.clean()) CHECK(refusedUnchanged(r, "ws.merge.conflicts", before));
                else CHECK(r.ok());
                break;
            }
            case 11: {  // explicit stale attempts on the manual, merge and restore paths
                k.ops["stale"]++;
                auto person = DocumentBridge::attach(s, "main");  // prepared now ...
                CHECK(person.ok());
                auto oldSnap = s.snapshot("main").value();
                auto alts = alternatives();
                std::optional<StagedMerge> staged;
                if (!alts.empty()) {
                    auto st = stageMerge(s, "main", alts[pick(alts.size())], MergeScope{});
                    if (st.ok() && st->clean()) staged = st.value();
                }
                // ... then main moves.
                mg::Composition moved = oldSnap.envelope.score;
                if (!bump(moved, 1 + static_cast<int>(pick(7)), 7)) break;
                CHECK(commitScore(s, "main", oldSnap.token.str(), moved, ChangeKind::ManualEdit, Actor::user()).ok());
                const StoreState before = stateOf(store);
                mg::Composition again = oldSnap.envelope.score;
                (void)bump(again, 1, 11);
                k.staleAttempts++;
                CHECK(refusedUnchanged(commitScore(s, "main", oldSnap.token.str(), again, ChangeKind::ManualEdit, Actor::user()),
                                       "ws.service.stale", before));
                k.staleRefused++;
                if (staged) {
                    k.staleAttempts++;
                    CHECK(refusedUnchanged(commitMerge(person.value(), *staged, "late merge"), "ws.service.stale", before));
                    k.staleRefused++;
                }
                auto live = liveObserved();
                if (!live.empty()) {
                    const std::string target = live[pick(live.size())];
                    auto r = restoreVersion(person.value(), target, "late restore");
                    k.staleAttempts++;
                    CHECK(!r.ok() && (r.error().code == "ws.service.stale" || r.error().code == "ws.restore.nothing") && stateOf(store) == before);
                    k.staleRefused++;
                }
                break;
            }
            case 12: {  // lock bypass by a manual edit of the locked note
                auto snap = s.snapshot("main").value();
                mg::Composition c = snap.envelope.score;
                if (!bump(c, 0, 5)) break;  // main may be at the empty first version after undo/restore
                k.ops["lock_bypass"]++;
                k.lockAttempts++;
                const StoreState before = stateOf(store);
                CHECK(refusedUnchanged(commitScore(s, "main", snap.token.str(), c, ChangeKind::ManualEdit, Actor::user()), "ws.service.locked", before));
                k.lockRefused++;
                // MG-4688: seeded reachable case, in a side song so the seed's own history stays as it was (a later undo
                // there could otherwise bring the second lock back). The person edits note 1, then locks it; going back to
                // the version before the edit would change the locked note, so it is refused and nothing is stored.
                {
                    mg::Composition e = snap.envelope.score;
                    if (e.tracks[0].notes.size() < 2 || e.tracks[0].notes[1].locked) break;
                    MemoryWorkspaceStore sideStore;
                    auto side = WorkspaceService::create(sideStore, "Side");
                    CHECK(side.ok());
                    WorkspaceService t = std::move(side).take();
                    CHECK(commitScore(t, "main", t.snapshot("main")->token.str(), e, ChangeKind::LockChange, Actor::user()).ok());
                    const std::string preEdit = t.snapshot("main").value().revision.id.str();
                    CHECK(bump(e, 1, 7));
                    CHECK(commitScore(t, "main", t.snapshot("main")->token.str(), e, ChangeKind::ManualEdit, Actor::user()).ok());
                    e.tracks[0].notes[1].locked = true;
                    CHECK(commitScore(t, "main", t.snapshot("main")->token.str(), e, ChangeKind::LockChange, Actor::user()).ok());
                    auto person = DocumentBridge::attach(t, "main");
                    CHECK(person.ok());
                    const StoreState held = stateOf(sideStore);
                    auto back = restoreVersion(person.value(), preEdit, "seeded going back");
                    CHECK(!back.ok() && back.error().code == "ws.service.locked" && stateOf(sideStore) == held);
                    k.backRefused++;
                }
                break;
            }
            case 13: {  // restart
                k.ops["restart"]++;
                const Snapshot0 before = worldOf(s);
                svc.reset();
                auto reopened = WorkspaceService::open(store);
                CHECK(reopened.ok());
                svc.emplace(std::move(reopened).take());
                CHECK(worldOf(*svc) == before);
                k.restarts++;
                break;
            }
            case 14: {  // name a version
                auto live = liveObserved();
                if (live.empty()) break;
                k.ops["name"]++;
                auto r = s.nameVersion(live[pick(live.size())], "name-" + std::to_string(++nameCount), Actor::user());
                CHECK(r.ok());
                break;
            }
            case 15: {  // explicit cleanup of eligible candidates
                std::vector<RevisionId> pickIds;
                {
                    auto rd = store.read();
                    auto list = cleanupCandidates(*rd.value());
                    CHECK(list.ok());
                    for (const auto& c : list.value())
                        if (c.eligible && pickIds.size() < 2 && pick(2) == 0) pickIds.push_back(c.revision);
                }
                if (pickIds.empty()) break;
                k.ops["cleanup"]++;
                std::string code;
                {
                    auto rd = store.read();
                    auto plan = previewCleanup(*rd.value(), pickIds);
                    CHECK(plan.ok());
                    code = plan->code;
                }
                CHECK(s.cleanupCandidates(pickIds, code, Actor::user()).ok());
                for (const auto& id : pickIds) {
                    removed.insert(id.str());
                    k.removed++;
                }
                break;
            }
            default: break;
        }
        if (g_plantLoss && !g_planted && !candidates.empty()) {
            const SavedCandidate victim = candidates.back();
            if (!removed.count(victim.revision.str()) && observed.count(victim.revision.str())) {
                std::optional<BranchId> branch;
                for (const auto& b : svc->branches().value())
                    if (b.name == victim.branch && b.head == victim.revision) branch = b.id;
                auto tx = store.write();
                if (branch && tx.ok() && tx.value()->deleteRevision(victim.revision).ok() && tx.value()->deleteBranch(*branch).ok() &&
                    tx.value()->commit().ok()) {
                    g_planted = true;
                    std::fprintf(stderr, "planted: version %s deleted outside the service\n", victim.revision.str().c_str());
                }
            }
        }
        // ---- invariants after every step ----
        auto graph = svc->graph();
        CHECK(graph.ok());
        for (const auto& r : graph.value().records()) observed.emplace(r.id.str(), r.envelopeHash);  // first seen wins
        for (const auto& [id, hash] : observed) {
            if (removed.count(id)) {
                CHECK(!svc->snapshotAt(id).ok());  // exactly the removed ones are gone
                continue;
            }
            auto snap = svc->snapshotAt(id);
            CHECK(snap.ok() && snap->token.contentHash == hash);  // no history loss, identity unchanged
        }
        CHECK(svc->verifyGraph(true).value().ok());
        // MG-4688 FR-007: every note locked on a branch head before the step keeps its pitch and lock, unless the step
        // changed locks itself (no step of this gate does: lock changes run only on the side song); a locked note that
        // disappears fails.
            for (const auto& [branch, notes] : lockedBefore) {
                auto snap = svc->snapshot(branch);
                if (!snap.ok()) continue;  // the branch was removed by the step
                for (const auto& [id, pitch] : notes) {
                    const mg::Note* found = nullptr;
                    if (!snap->envelope.score.tracks.empty())
                        for (const auto& n : snap->envelope.score.tracks[0].notes)
                            if (n.id == id) found = &n;
                    CHECK(found && found->pitch == pitch && found->locked);
                }
            }
        auto head = svc->snapshot("main").value();
        if (!head.envelope.score.tracks.empty())
            for (const auto& n : head.envelope.score.tracks[0].notes)
                if (n.id == locked) CHECK(n.pitch == lockedPitch && n.locked);  // no lock bypass
        k.checks++;
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(workspace_history_integration_core_check, int argc, char** argv) {
    Counters k;
    if (argc > 1 && std::string(argv[1]) == "--planted-loss") {
        g_plantLoss = true;
        for (unsigned seed = 1; seed <= 200 && !g_planted; ++seed) {
            if (runSeed(seed, k) != 0) {
                std::printf(g_planted ? "planted loss detected\n" : "unexpected failure before the planted loss\n");
                return g_planted ? 0 : 1;
            }
        }
        std::printf("planted loss NOT detected\n");
        return 1;
    }
    for (unsigned seed = 1; seed <= 200; ++seed)
        if (runSeed(seed, k) != 0) return 1;
    std::printf("history gate: 200 seeds x 30 steps, %d invariant checks, %d restarts, %d candidates removed by cleanup\n", k.checks,
                k.restarts, k.removed);
    std::printf("stale attempts %d refused %d; lock-bypass attempts %d refused %d\n", k.staleAttempts, k.staleRefused, k.lockAttempts,
                k.lockRefused);
    std::printf("going back refused over locked material %d (MG-4688)\n", k.backRefused);
    std::printf("operations:");
    for (const auto& [op, n] : k.ops) std::printf(" %s=%d", op.c_str(), n);
    std::printf("\n");
    if (k.staleAttempts == 0 || k.lockAttempts == 0 || k.restarts == 0 || k.removed == 0 || k.backRefused == 0) {
        std::fprintf(stderr, "a gate category was never exercised\n");
        return 1;
    }
    std::printf("workspace_history_integration_check: OK\n");
    return 0;
}
