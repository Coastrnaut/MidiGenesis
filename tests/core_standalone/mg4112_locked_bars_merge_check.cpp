// MG-4112 (Qt-free, links only mg_core): merges on a song that has a plan and locked bars. Every case runs for both ways a
// song holds its plan: "compiled" (the plan is attached) and "carried" (a song opened from a project file has the plan only as
// text inside the song until its music is first edited).
//  twoDrafts      two drafts from the same version change different bars; both merge, and both edits, the locked bars and the
//                 plan are in the song afterwards. The bars are not locked, locked before the drafts, or locked on main after.
//  proposal       an assistant's proposal on such a song is promoted (the way of the command line and of MCP).
//  otherPlan      a draft compiled another plan (main its own, or main another one too): one plan question; nothing is written
//                 before it is answered; "keep the current version" keeps main's plan and the locked bars.
//  lockedBarStays a draft that changes a bar main has locked meanwhile is not merged.
//  draftLock      a lock that only the draft has is named and not taken over.
//  textNoPlan     the text inside the song can't be read as a plan: the same text is no question, another text is one.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

enum class Held { Compiled, Carried };
enum class Locked { Never, BeforeDrafts, AfterDrafts };

std::string planText(int tempo) {
    return "MGL 1\nCOMPOSITION \"Locked bars\"\nPPQ 96\nTEMPO " + std::to_string(tempo) +
           "\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
           "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";
}

// The plan a version shows the person, stored or as text inside the song.
std::string planShown(const RevisionEnvelope& e) {
    if (e.plan) return planViewOf(e).planText;
    const auto text = e.score.metadata.find(kPlanMirrorKey);
    return text == e.score.metadata.end() ? std::string("none") : text->second;
}

const mg::Note* firstNoteOf(const mg::Composition& c, int bar) {
    const mg::Note* first = nullptr;
    for (const mg::Note& n : c.tracks.front().notes)
        if (n.start >= c.timeMap.barToTick(bar) && n.start < c.timeMap.barToTick(bar + 1) && (!first || n.start < first->start)) first = &n;
    return first;
}
int velocityOf(const mg::Composition& c, int bar) {
    const mg::Note* n = firstNoteOf(c, bar);
    return n ? n->velocity : -1;
}
mg::Composition withVelocity(mg::Composition c, int bar, int velocity) {
    if (const mg::Note* found = firstNoteOf(c, bar)) {
        const mg::StableId id = found->id;
        for (mg::Note& n : c.tracks.front().notes)
            if (n.id == id) n.velocity = velocity;
    }
    return c;
}
bool lockBar(DocumentBridge& b, int bar) {
    mg::Composition c = b.score();
    mg::RegionLock lock;
    lock.id = "rl1";
    lock.start = c.timeMap.barToTick(bar);
    lock.end = c.timeMap.barToTick(bar + 1);
    lock.tracks = {c.tracks.front().id};
    lock.reason = "keep this bar";
    return mg::setRegionLocks(c, {lock}).ok() && b.edit(c, "lock a bar").ok();
}
bool barIsLocked(const mg::Composition& c, int bar) {
    const auto locks = mg::regionLocksOf(c);
    return locks.ok() && locks.value().size() == 1 && locks.value().front().start == c.timeMap.barToTick(bar);
}
int planQuestions(const StagedMerge& s) {
    return static_cast<int>(std::count_if(s.conflicts.begin(), s.conflicts.end(), [](const MergeConflict& c) { return c.kind == MergeItemKind::Plan; }));
}
int said(const char* what, const mg::Error& e) {
    std::fprintf(stderr, "%s: %s %s\n", what, e.code.c_str(), e.message.c_str());
    return 1;
}

struct Song {
    MemoryWorkspaceStore store;
    WorkspaceService svc;
    DocumentBridge main;
    bool ready = false;
    explicit Song(Held held)
        : svc(WorkspaceService::create(store, "locked bars").take()), main(DocumentBridge::attach(svc).take()) {
        if (!compilePlan(main, {planText(100), 3, main.token(), "plan A"}).ok()) return;
        if (held == Held::Compiled) {
            ready = main.head().envelope.planState == PlanState::Attached;
            return;
        }
        // The same song as a project file brings it in: no stored plan, its text inside the song.
        auto carried = envelopeFromScore(main.score());
        if (!carried.ok()) return;
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = main.token();
        r.proposed = std::move(carried).take();
        r.kind = ChangeKind::ManualEdit;
        r.reason = "opened from a project file";
        if (!svc.commit(r, Actor::user()).ok()) return;
        main = DocumentBridge::attach(svc).take();
        ready = main.head().envelope.planState == PlanState::None &&
                main.score().metadata.count(kPlanMirrorKey) == 1;
    }
    std::optional<DocumentBridge> draft(const char* name) {
        if (!svc.createBranch(name, BranchKind::Draft, "main", Actor::user()).ok()) return std::nullopt;
        auto b = DocumentBridge::attach(svc, name);
        if (!b.ok()) return std::nullopt;
        return std::move(b).take();
    }
};

int twoDrafts(Held held, Locked when) {
    Song s(held);
    CHECK(s.ready);
    const std::string plan = planShown(s.main.head().envelope);
    CHECK(plan != "none");
    if (when == Locked::BeforeDrafts) CHECK(lockBar(s.main, 1));
    auto a = s.draft("a");
    auto b = s.draft("b");
    CHECK(a && b);
    if (when == Locked::AfterDrafts) CHECK(lockBar(s.main, 1));
    const int lockedVelocity = velocityOf(s.main.score(), 1);
    CHECK(lockedVelocity > 0);
    CHECK(a->edit(withVelocity(a->score(), 2, 41), "third bar softer").ok());
    CHECK(b->edit(withVelocity(b->score(), 3, 42), "fourth bar softer").ok());
    for (const char* from : {"a", "b"}) {
        auto staged = stageMerge(s.svc, "main", from, {});
        if (!staged.ok()) return said("merge refused", staged.error());
        CHECK(planQuestions(staged.value()) == 0);
        CHECK(staged->conflicts.empty());
        auto done = commitMerge(s.main, staged.value(), "take the draft");
        if (!done.ok()) return said("merge not written", done.error());
    }
    CHECK(velocityOf(s.main.score(), 2) == 41);
    CHECK(velocityOf(s.main.score(), 3) == 42);
    CHECK(velocityOf(s.main.score(), 1) == lockedVelocity);
    CHECK(when == Locked::Never || barIsLocked(s.main.score(), 1));
    CHECK(s.main.head().envelope.planState == PlanState::Detached);
    CHECK(planShown(s.main.head().envelope) == plan);
    return 0;
}

int proposal(Held held, bool lock) {
    Song s(held);
    CHECK(s.ready);
    const std::string plan = planShown(s.main.head().envelope);
    if (lock) CHECK(lockBar(s.main, 1));
    auto head = s.svc.snapshot("main");
    CHECK(head.ok());
    auto changed = envelopeWithScore(head->envelope, withVelocity(head->envelope.score, 2, 41), "assistant change");
    CHECK(changed.ok());
    auto saved = saveCandidate(s.svc, head.value(), "assistant/c", changed.value(), "assistant", "third bar softer");
    if (!saved.ok()) return said("proposal not stored", saved.error());
    MergeActionRequest r;
    r.promote = true;
    r.into = "main";
    r.candidate = saved->revision.str();
    r.candidateHash = saved->hash;
    r.apply = true;
    r.baseToken = head->token.str();
    r.label = "accept the proposal";
    const auto done = runMergeAction(s.svc, r);
    if (!done.ok()) return said("proposal refused", *done.error);
    s.main = DocumentBridge::attach(s.svc).take();
    CHECK(velocityOf(s.main.score(), 2) == 41);
    CHECK(!lock || barIsLocked(s.main.score(), 1));
    CHECK(planShown(s.main.head().envelope) == plan);
    return 0;
}

int otherPlan(Held held, bool mainToo) {
    Song s(held);
    CHECK(s.ready);
    auto alt = s.draft("alt");
    CHECK(alt.has_value());
    if (mainToo) CHECK(compilePlan(s.main, {planText(90), 3, s.main.token(), "plan C"}).ok());
    CHECK(lockBar(s.main, 1));
    CHECK(compilePlan(*alt, {planText(120), 3, alt->token(), "plan B"}).ok());
    const std::string plan = planShown(s.main.head().envelope);
    const std::string before = s.main.token();
    auto staged = stageMerge(s.svc, "main", "alt", {});
    if (!staged.ok()) return said("merge refused", staged.error());
    CHECK(planQuestions(staged.value()) == 1);
    auto open = commitMerge(s.main, staged.value(), "with an open plan question");
    CHECK(!open.ok() && open.error().code == "ws.merge.conflicts");
    CHECK(s.main.token() == before);
    std::vector<ConflictResolution> keep;
    for (const auto& row : conflictRows(staged.value())) keep.push_back({row.key, ConflictChoice::KeepCurrent});
    auto answered = resolveConflicts(staged.value(), keep);
    if (!answered.ok()) return said("answers refused", answered.error());
    CHECK(planShown(answered->proposed) == plan);
    CHECK(barIsLocked(answered->proposed.score, 1));
    return 0;
}

int lockedBarStays(Held held) {
    Song s(held);
    CHECK(s.ready);
    auto a = s.draft("a");
    CHECK(a.has_value());
    CHECK(a->edit(withVelocity(a->score(), 1, 41), "second bar softer").ok());
    CHECK(lockBar(s.main, 1));
    const int kept = velocityOf(s.main.score(), 1);
    CHECK(kept != 41);
    const std::string before = s.main.token();
    auto staged = stageMerge(s.svc, "main", "a", {});
    if (staged.ok()) {
        CHECK(planQuestions(staged.value()) == 0);
        CHECK(std::any_of(staged->conflicts.begin(), staged->conflicts.end(), [](const MergeConflict& c) { return c.reason == "locked"; }));
        auto done = commitMerge(s.main, staged.value(), "into a locked bar");
        CHECK(!done.ok());
    } else {
        CHECK(staged.error().code == "ws.merge.locked");
    }
    CHECK(s.main.token() == before);
    CHECK(velocityOf(s.main.score(), 1) == kept);
    // A draft made after the lock can't change the bar either.
    auto late = s.draft("late");
    CHECK(late.has_value());
    CHECK(!late->edit(withVelocity(late->score(), 1, 41), "second bar softer").ok());
    return 0;
}

int draftLock(Held held) {
    Song s(held);
    CHECK(s.ready);
    auto a = s.draft("a");
    CHECK(a.has_value());
    CHECK(lockBar(*a, 1));
    CHECK(a->edit(withVelocity(a->score(), 2, 41), "third bar softer").ok());
    auto staged = stageMerge(s.svc, "main", "a", {});
    if (!staged.ok()) return said("merge refused", staged.error());
    CHECK(staged->conflicts.empty());
    CHECK(std::any_of(staged->leftOut.begin(), staged->leftOut.end(),
                      [](const auto& l) { return l.part == "region_lock:rl1" && l.reason == "lock_not_merged"; }));
    auto done = commitMerge(s.main, staged.value(), "take the draft");
    if (!done.ok()) return said("merge not written", done.error());
    CHECK(velocityOf(s.main.score(), 2) == 41);
    const auto locks = mg::regionLocksOf(s.main.score());
    CHECK(locks.ok() && locks->empty());
    return 0;
}

int textNoPlan() {
    Song s(Held::Carried);
    CHECK(s.ready);
    const auto withText = [](mg::Composition c, const char* text) {
        c.metadata[kPlanMirrorKey] = text;
        return c;
    };
    CHECK(s.main.edit(withText(s.main.score(), "not a plan"), "text that is no plan").ok());
    auto same = s.draft("same");
    auto other = s.draft("other");
    CHECK(same && other);
    CHECK(same->edit(withVelocity(same->score(), 2, 41), "third bar softer").ok());
    CHECK(other->edit(withText(withVelocity(other->score(), 3, 42), "no plan either"), "another text").ok());
    auto one = stageMerge(s.svc, "main", "same", {});
    if (!one.ok()) return said("merge refused", one.error());
    CHECK(one->conflicts.empty());
    auto done = commitMerge(s.main, one.value(), "take the draft");
    if (!done.ok()) return said("merge not written", done.error());
    CHECK(velocityOf(s.main.score(), 2) == 41);
    CHECK(planShown(s.main.head().envelope) == "not a plan");
    auto two = stageMerge(s.svc, "main", "other", {});
    if (!two.ok()) return said("merge refused", two.error());
    CHECK(planQuestions(two.value()) == 1);
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg4112_locked_bars_merge_check) {
    int bad = 0;
    const auto run = [&bad](const std::string& name, int result) {
        std::printf("%s: %s\n", name.c_str(), result ? "FAILED" : "ok");
        bad += result;
    };
    for (const Held held : {Held::Compiled, Held::Carried}) {
        const std::string song = held == Held::Compiled ? "compiled " : "carried ";
        run(song + "two drafts, no lock", twoDrafts(held, Locked::Never));
        run(song + "two drafts, bar locked before", twoDrafts(held, Locked::BeforeDrafts));
        run(song + "two drafts, bar locked after", twoDrafts(held, Locked::AfterDrafts));
        run(song + "proposal, no lock", proposal(held, false));
        run(song + "proposal, bar locked", proposal(held, true));
        run(song + "draft with another plan", otherPlan(held, false));
        run(song + "both with another plan", otherPlan(held, true));
        run(song + "edit in a locked bar", lockedBarStays(held));
        run(song + "lock only in the draft", draftLock(held));
    }
    run("text that is no plan", textNoPlan());
    if (bad) return 1;
    std::puts("mg4112_locked_bars_merge: OK");
    return 0;
}
