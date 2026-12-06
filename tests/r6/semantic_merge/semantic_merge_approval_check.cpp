// MG-745 (R6-030) core.r6_semantic_merge_scripted_approval: a merge with semantic findings stores nothing without the
// explicit approval, and a scripted approver (a parameter, never a prompt) stores it with the approval recorded in the
// version (spec US2). In-memory workspace store: main holds a melody; branches add material.
//   1. flagged merge, no approval -> ws.merge.semantic, head and version count unchanged, message lists the keys;
//   2. the same merge with acceptSemantic -> stored; record scope "merge; accept_semantic=<n>: <keys>";
//   3. clean merge without approval -> stored, scope "merge" (no acceptance note);
//   4. approval given for a clean merge -> stored, no acceptance note;
//   5. conflicts plus findings -> ws.merge.conflicts first; findings still reported;
//   6. runMergeAction: stage-only report carries `semantic` and `accept_semantic`; apply without the flag ->
//      ws.merge.semantic with the report and nothing committed; with the flag -> stored, accept_semantic true.
// Offline, Qt-free.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::Tick;

constexpr Tick Q = 480;
constexpr Tick BAR = 4 * Q;

void addNote(Composition& c, std::size_t track, Tick start, int pitch) {
    mg::Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = Q;
    n.pitch = pitch;
    c.tracks[track].notes.push_back(n);
    std::sort(c.tracks[track].notes.begin(), c.tracks[track].notes.end(),
              [](const mg::Note& a, const mg::Note& b) { return a.start < b.start; });
}

Composition melody() {
    Composition c;
    c.title = "Approval";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    c.tracks.push_back(t);
    const int ps[] = {72, 74, 76, 77};
    for (int i = 0; i < 4; ++i) addNote(c, 0, i * Q, ps[i]);
    for (int b = 0; b < 4; ++b) {
        mg::ChordEvent ch;
        ch.start = b * BAR;
        ch.duration = BAR;
        ch.symbol = "C";
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    return c;
}

// A harmony part `below` semitones under the bar-1 melody (fifths with 7).
void addHarmony(Composition& c, const std::string& name, int below, Tick offset = 0) {
    mg::Track t;
    t.id = c.allocateId();
    t.name = name;
    t.channel = static_cast<int>(c.tracks.size());
    c.tracks.push_back(t);
    const int ps[] = {72, 74, 76, 77};
    for (int i = 0; i < 4; ++i) addNote(c, c.tracks.size() - 1, offset + i * Q, ps[i] - below);
}

std::size_t versions(WorkspaceService& svc) { return svc.history("main", 1000)->size(); }
std::string headScope(WorkspaceService& svc) { return svc.snapshot("main")->revision.scope; }

// Branch `name` from main's head with `edit` applied.
template <class F>
bool branchWith(WorkspaceService& svc, const std::string& name, F edit) {
    if (!svc.createBranch(name, BranchKind::Alternative, "main", Actor::user()).ok()) return false;
    auto b = DocumentBridge::attach(svc, name);
    if (!b.ok()) return false;
    Composition c = b->score();
    edit(c);
    return b->edit(c, name + " edit").ok();
}

int run() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "semantic-approval").take();
    {
        auto main = DocumentBridge::attach(svc).take();
        CHECK(main.edit(melody(), "seed").ok());
    }

    // 1-2. Flagged merge: held, then stored by the scripted approver.
    CHECK(branchWith(svc, "fifths", [](Composition& c) { addHarmony(c, "Harmony", 7); }));
    auto staged = stageMerge(svc, "main", "fifths", {});
    CHECK(staged.ok() && staged->clean());
    const auto findings = semanticFindings(staged.value());
    CHECK(findings.size() == 3);
    const std::size_t before = versions(svc);
    const auto headBefore = svc.snapshot("main")->revision.id;
    {
        auto main = DocumentBridge::attach(svc, "main").take();
        auto held = commitMerge(main, staged.value(), "merge fifths");
        CHECK(CODE(held, "ws.merge.semantic"));
        CHECK(held.error().message.find(findings.front().key) != std::string::npos);
        CHECK(versions(svc) == before);
        CHECK(svc.snapshot("main")->revision.id == headBefore);
        auto ok = commitMerge(main, staged.value(), "merge fifths (approved)", MergeCommitOptions{true});
        CHECK(ok.ok());
    }
    CHECK(versions(svc) == before + 1);
    const std::string scope = headScope(svc);
    CHECK(scope.rfind("merge; accept_semantic=3: ", 0) == 0);
    for (const auto& f : findings) CHECK(scope.find(f.key) != std::string::npos);
    CHECK(scope.size() <= kMaxScopeBytes);

    // 3. Clean merge without approval.
    CHECK(branchWith(svc, "clean", [](Composition& c) { addNote(c, 0, 2 * BAR, 79); }));
    {
        auto main = DocumentBridge::attach(svc, "main").take();
        auto s = stageMerge(svc, "main", "clean", {});
        CHECK(s.ok() && semanticFindings(s.value()).empty());
        CHECK(commitMerge(main, s.value(), "merge clean").ok());
    }
    CHECK(headScope(svc) == "merge");

    // 4. Approval on a clean merge: no acceptance note.
    CHECK(branchWith(svc, "clean2", [](Composition& c) { addNote(c, 0, 3 * BAR, 72); }));
    {
        auto main = DocumentBridge::attach(svc, "main").take();
        auto s = stageMerge(svc, "main", "clean2", {});
        CHECK(s.ok() && semanticFindings(s.value()).empty());
        CHECK(commitMerge(main, s.value(), "merge clean2", MergeCommitOptions{true}).ok());
    }
    CHECK(headScope(svc) == "merge");

    // 5. Conflicts and findings: the conflicts refuse first; the findings are still reported.
    const mg::StableId firstLead = svc.snapshot("main")->envelope.score.tracks[0].notes[0].id;
    auto setFirst = [&](Composition& c, int pitch) {
        for (auto& n : c.tracks[0].notes)
            if (n.id == firstLead) n.pitch = pitch;
    };
    CHECK(branchWith(svc, "both", [&](Composition& c) {
        setFirst(c, 60);
        addHarmony(c, "Under", 12, 0);  // a new part an octave under the bar-1 melody
    }));
    {
        auto main = DocumentBridge::attach(svc, "main").take();
        Composition m = main.score();
        setFirst(m, 64);
        CHECK(main.edit(m, "main edits the first note").ok());
    }
    {
        auto main = DocumentBridge::attach(svc, "main").take();
        auto s = stageMerge(svc, "main", "both", {});
        CHECK(s.ok() && !s->clean());
        CHECK(!semanticFindings(s.value()).empty());
        const std::size_t n = versions(svc);
        CHECK(CODE(commitMerge(main, s.value(), "x", MergeCommitOptions{true}), "ws.merge.conflicts"));
        CHECK(CODE(commitMerge(main, s.value(), "x"), "ws.merge.conflicts"));
        CHECK(versions(svc) == n);
    }

    // 6. The one merge action (studio branch merge, midigenesis_ws merge, MCP song.merge).
    // A new part two octaves under the bar-1 melody.
    CHECK(branchWith(svc, "action", [](Composition& c) { addHarmony(c, "Action", 24, 0); }));
    MergeActionRequest req;
    req.into = "main";
    req.from = "action";
    req.label = "merge action";
    auto staging = runMergeAction(svc, req);  // stage only
    CHECK(staging.ok() && staging.report);
    CHECK((*staging.report)["semantic"].isArray() && !(*staging.report)["semantic"].asArray().empty());
    CHECK((*staging.report)["accept_semantic"].asBool(true) == false);
    const std::size_t n6 = versions(svc);
    req.apply = true;
    req.baseToken = svc.snapshot("main")->token.str();
    auto refused = runMergeAction(svc, req);
    CHECK(refused.error && refused.error->code == "ws.merge.semantic");
    CHECK(refused.report && !refused.committed);
    CHECK(!(*refused.report)["semantic"].asArray().empty());
    CHECK(versions(svc) == n6);
    req.acceptSemantic = true;
    auto accepted = runMergeAction(svc, req);
    CHECK(accepted.ok() && accepted.committed);
    CHECK((*accepted.report)["accept_semantic"].asBool(false) == true);
    CHECK((*accepted.report)["applied"].asBool(false) == true);
    CHECK(versions(svc) == n6 + 1);
    CHECK(headScope(svc).rfind("merge; accept_semantic=", 0) == 0);
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_semantic_merge_approval_check) {
    if (run()) return 1;
    std::printf("r6_semantic_merge_approval_check: OK (held without approval, stored with the scripted approval, clean merges unchanged)\n");
    return 0;
}
