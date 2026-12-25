// MG-655 (R6-029) Qt-free check core.r6_declared_scope: a change may declare the notes it touches (tracks and a tick
// range); the workspace service refuses a change that adds, removes, moves or alters a note outside it with
// ws.service.out_of_scope (listing at most 20 ids plus a count) and stores nothing, refuses malformed scopes with
// ws.service.scope, and keeps the old behaviour without a declared scope. The selective merge uses the same shared check
// with its merge scope.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>

#include "midigenesis/workspace/scope_check.h"
#include "midigenesis/workspace/selective_merge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))
#define HAS(r, text) ([&](const auto& res_) { return !res_.ok() && res_.error().message.find(text) != std::string::npos; }(r))

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::StableId;

Composition song() {
    Composition c;
    c.title = "Scope";
    const mg::Tick bar = c.timeMap.barToTick(1);
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
        t.channel = k;
        for (int i = 0; i < 8; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * bar;
            n.duration = bar / 2;
            n.pitch = 40 + 24 * k + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
mg::Note& at(Composition& c, int k, int b) { return c.tracks[static_cast<std::size_t>(k)].notes[static_cast<std::size_t>(b)]; }
void sortNotes(Composition& c) {
    for (auto& t : c.tracks)
        std::sort(t.notes.begin(), t.notes.end(), [](const mg::Note& a, const mg::Note& b) { return a.start < b.start; });
}

int checkCommitPath() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "scope").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    const mg::Tick bar = main.score().timeMap.barToTick(1);
    CHECK(bar == 1920);
    const StableId bass = main.score().tracks[0].id, lead = main.score().tracks[1].id;
    DeclaredScope scope;
    scope.tracks = {bass};
    scope.begin = 4 * bar;  // [7680, 15360): bars 5-8
    scope.end = 8 * bar;
    CHECK(*scope.begin == 7680 && *scope.end == 15360);

    auto request = [&](const Composition& c, std::optional<DeclaredScope> s) {
        auto head = svc.snapshot("main").take();
        ChangeRequest q;
        q.branch = "main";
        q.baseToken = head.token.str();
        q.kind = ChangeKind::ManualEdit;
        q.reason = "scoped edit";
        q.scope = "bass bars 5-8";
        q.proposed = envelopeFromScore(c).take();
        q.declaredScope = std::move(s);
        return q;
    };
    auto head = [&] { return svc.snapshot("main").take().token.str(); };

    // 1. Inside the scope: commits.
    Composition c = svc.snapshot("main").take().envelope.score;
    at(c, 0, 5).pitch += 1;
    at(c, 0, 6).velocity = 30;
    CHECK(svc.commit(request(c, scope), Actor::user()).ok());
    // 2. Also a Lead note, or a Bass note at tick 0: refused, ids listed, nothing stored.
    const std::string before = head();
    Composition base = svc.snapshot("main").take().envelope.score;
    c = base;
    at(c, 0, 5).pitch += 1;
    at(c, 1, 5).pitch += 1;
    auto r = svc.commit(request(c, scope), Actor::user());
    CHECK(CODE(r, "ws.service.out_of_scope") && HAS(r, std::to_string(at(c, 1, 5).id)));
    CHECK(head() == before);
    c = base;
    at(c, 0, 0).pitch += 1;
    r = svc.commit(request(c, scope), Actor::user());
    CHECK(CODE(r, "ws.service.out_of_scope") && HAS(r, std::to_string(at(c, 0, 0).id)));
    // 3. Addition or deletion outside: refused.
    c = base;
    mg::Note n;
    n.id = c.allocateId();
    n.start = 5 * bar + 240;
    n.duration = 120;
    n.pitch = 90;
    c.tracks[1].notes.push_back(n);  // Lead, inside the range but not a declared track
    sortNotes(c);
    r = svc.commit(request(c, scope), Actor::user());
    CHECK(CODE(r, "ws.service.out_of_scope") && HAS(r, std::to_string(n.id)));
    c = base;
    const StableId gone = at(c, 0, 1).id;
    c.tracks[0].notes.erase(c.tracks[0].notes.begin() + 1);
    r = svc.commit(request(c, scope), Actor::user());
    CHECK(CODE(r, "ws.service.out_of_scope") && HAS(r, std::to_string(gone)));
    CHECK(head() == before);
    // 4. Malformed scopes: ws.service.scope.
    c = base;
    at(c, 0, 5).pitch += 2;
    DeclaredScope bad = scope;
    bad.end.reset();
    CHECK(CODE(svc.commit(request(c, bad), Actor::user()), "ws.service.scope"));
    bad = scope;
    bad.begin = -1;
    CHECK(CODE(svc.commit(request(c, bad), Actor::user()), "ws.service.scope"));
    bad = scope;
    bad.end = *bad.begin;
    CHECK(CODE(svc.commit(request(c, bad), Actor::user()), "ws.service.scope"));
    bad = scope;
    bad.tracks.assign(257, bass);
    CHECK(CODE(svc.commit(request(c, bad), Actor::user()), "ws.service.scope"));
    bad = scope;
    bad.tracks = {bass, bass};
    CHECK(CODE(svc.commit(request(c, bad), Actor::user()), "ws.service.scope"));
    bad = scope;
    bad.tracks = {999999};
    CHECK(CODE(svc.commit(request(c, bad), Actor::user()), "ws.service.scope"));
    CHECK(head() == before);
    // 5. No declared scope: the old behaviour (any unlocked change commits).
    c = base;
    at(c, 0, 0).pitch += 1;
    at(c, 1, 7).pitch += 1;
    CHECK(svc.commit(request(c, std::nullopt), Actor::user()).ok());
    // 6. A move across the boundary is in scope (its version before the change is in scope).
    base = svc.snapshot("main").take().envelope.score;
    c = base;
    at(c, 0, 5).start = 1 * bar + 960;
    sortNotes(c);
    CHECK(svc.commit(request(c, scope), Actor::user()).ok());
    // 7. More than 20 out-of-scope notes: 20 ids and a count.
    base = svc.snapshot("main").take().envelope.score;
    c = base;
    for (int i = 0; i < 25; ++i) {
        mg::Note m;
        m.id = c.allocateId();
        m.start = i * 60;
        m.duration = 30;
        m.pitch = 100;
        c.tracks[1].notes.push_back(m);
    }
    sortNotes(c);
    r = svc.commit(request(c, scope), Actor::user());
    CHECK(CODE(r, "ws.service.out_of_scope") && HAS(r, "(+5 more)"));
    // Whole-track scope without a range; an empty track list means every track.
    c = base;
    at(c, 1, 0).pitch += 1;
    DeclaredScope leadOnly;
    leadOnly.tracks = {lead};
    CHECK(svc.commit(request(c, leadOnly), Actor::user()).ok());
    base = svc.snapshot("main").take().envelope.score;
    c = base;
    at(c, 0, 7).pitch += 1;
    at(c, 1, 7).pitch += 1;
    DeclaredScope lateBars;
    lateBars.begin = 7 * bar;
    lateBars.end = 8 * bar;
    CHECK(svc.commit(request(c, lateBars), Actor::user()).ok());
    return 0;
}

int checkSharedCheck() {
    const Composition base = song();
    const mg::Tick bar = base.timeMap.barToTick(1);
    DeclaredScope s;
    s.tracks = {base.tracks[0].id};
    s.begin = 4 * bar;
    s.end = 8 * bar;
    Composition after = base;
    at(after, 0, 5).pitch += 1;
    at(after, 1, 2).pitch += 1;  // outside
    at(after, 0, 1).start = 5 * bar;  // moved into the scope: in scope
    CHECK(changedNoteIds(base, after).size() == 3);
    CHECK(outOfScopeNoteIds(base, after, s) == std::vector<StableId>{at(after, 1, 2).id});
    CHECK(validateDeclaredScope(s, base, after).ok());
    std::vector<StableId> many;
    for (StableId i = 1; i <= 21; ++i) many.push_back(i);
    CHECK(describeNoteIds(many).find("(+1 more)") != std::string::npos);
    CHECK(describeNoteIds({7, 9}) == "7, 9");
    return 0;
}

// The merge scope is the merge's declared scope: a staged result changes no note outside it.
int checkMergePath() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "merge-scope").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto alt = DocumentBridge::attach(svc, "alt").take();
    const mg::Tick bar = main.score().timeMap.barToTick(1);
    Composition a = alt.score();
    for (int b = 0; b < 8; ++b) {
        at(a, 0, b).pitch -= 1;
        at(a, 1, b).pitch -= 1;
    }
    CHECK(alt.edit(a, "alt everywhere").ok());
    MergeScope ms;
    ms.tracks = {main.score().tracks[0].id};
    ms.begin = 4 * bar;
    ms.end = 8 * bar;
    auto staged = stageMerge(svc, "main", "alt", ms);
    CHECK(staged.ok() && staged->clean());
    CHECK(staged->applied.size() == 4);
    DeclaredScope same{ms.tracks, ms.begin, ms.end};
    CHECK(outOfScopeNoteIds(staged->current.score, staged->proposed.score, same).empty());
    CHECK(changedNoteIds(staged->current.score, staged->proposed.score).size() == 4);
    CHECK(commitMerge(main, staged.value(), "merge bass bars 5-8").ok());
    // A result that reached outside the merge scope would be named by the shared check.
    Composition outside = staged->proposed.score;
    at(outside, 1, 0).pitch += 7;
    CHECK(outOfScopeNoteIds(staged->current.score, outside, same) == std::vector<StableId>{at(outside, 1, 0).id});
    return 0;
}

// MG-1375 (CAP-0089 AC-2, `planted-count`): a count-only comparator (the number of notes per track outside the declared
// scope) misses a pitch move outside the scope that keeps the count; the real rule refuses it and stores nothing.
int checkPlantedCount() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "scope-count").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    const mg::Tick bar = main.score().timeMap.barToTick(1);
    DeclaredScope scope;
    scope.tracks = {main.score().tracks[0].id};
    scope.begin = 4 * bar;
    scope.end = 8 * bar;
    const auto inScope = [&](const mg::Track& t, const mg::Note& n) {
        return std::find(scope.tracks.begin(), scope.tracks.end(), t.id) != scope.tracks.end() && n.start >= *scope.begin && n.start < *scope.end;
    };
    const auto countOnlyAccepts = [&](const Composition& before, const Composition& after) {
        if (before.tracks.size() != after.tracks.size()) return false;
        for (std::size_t k = 0; k < before.tracks.size(); ++k) {
            const auto outside = [&](const mg::Track& t) {
                return std::count_if(t.notes.begin(), t.notes.end(), [&](const mg::Note& n) { return !inScope(t, n); });
            };
            if (outside(before.tracks[k]) != outside(after.tracks[k])) return false;
        }
        return true;
    };
    auto head = svc.snapshot("main").take();
    Composition c = head.envelope.score;
    at(c, 1, 5).pitch += 3;  // a Lead note outside the scope: same note count, different content
    ChangeRequest q;
    q.branch = "main";
    q.baseToken = head.token.str();
    q.kind = ChangeKind::ManualEdit;
    q.reason = "count-only plant";
    q.scope = "bass bars 5-8";
    q.proposed = envelopeFromScore(c).take();
    q.declaredScope = scope;
    auto r = svc.commit(q, Actor::user());
    CHECK(CODE(r, "ws.service.out_of_scope") && HAS(r, std::to_string(at(c, 1, 5).id)));
    CHECK(svc.snapshot("main").take().token.str() == head.token.str());
    CHECK(countOnlyAccepts(head.envelope.score, c));  // the planted comparator misses the change
    std::printf("planted count-only comparator accepted the pitch move; the declared-scope rule refused it\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_declared_scope_check, int argc, char** argv) {
    if (checkCommitPath()) return 1;
    if (checkSharedCheck()) return 1;
    if (checkMergePath()) return 1;
    if (argc > 1 && std::string(argv[1]) == "planted-count" && checkPlantedCount()) return 1;
    std::printf("r6_declared_scope_check: OK\n");
    return 0;
}
