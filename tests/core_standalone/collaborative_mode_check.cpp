// Qt-free MG-368 collaborative mode check (mg_core only; every preset including core-only): a full collaborative
// session with two milestones stages every safe candidate on the draft, main's version token is identical after every
// step until the person's merge, and the merge is the only new version of main.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/merge_record.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

// MG-4704: Promote draft commits through the shared merge commit.
namespace {
struct World4704 {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    ws::WorkspaceService song = ws::WorkspaceService::create(store, "promote", ids).take();
    SessionService sessions{store, ids, mgtest::StepClock{}};
    ws::SessionId sid;
    World4704() {
        auto mainPerson = ws::DocumentBridge::attach(song).take();
        (void)mainPerson.edit(mgtest::modeSong(), "seed");
        (void)song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user());
        sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1").take();
    }
    template <class F>
    bool edit(const std::string& branch, F change) {
        auto b = ws::DocumentBridge::attach(song, branch);
        if (!b.ok()) return false;
        Composition c = b->score();
        change(c);
        return b->edit(c, "edit " + branch).ok();
    }
    Result<ModeDecision> promote(const std::string& rationale, PromotionSummary* summary, std::optional<ws::BranchId> branch = std::nullopt,
                                 const AcceptedFindings& accepted = {}, const PromotionShown* shown = nullptr) {
        auto view = sessions.load(sid).take();
        if (branch) view.record.branch = *branch;
        auto mainPerson = ws::DocumentBridge::attach(song).take();
        return promoteDraft(song, ids, ws::UtcTime{1700000500000}, view, mainPerson, TaskActor::user(), rationale, "collab", summary, accepted, shown);
    }
    std::size_t versions() { return song.history("main", 1000).take().size(); }
    std::optional<ws::DecisionRecord> decisionOf(const ws::RevisionId& rev) {
        auto rd = store.read().take();
        for (const auto& d : rd->decisions(100000).take())
            if (d.resultRevision && *d.resultRevision == rev) return d;
        return std::nullopt;
    }
};

int checkPartialPromotion() {
    World4704 w;
    const StableId n = w.song.snapshot("main").take().envelope.score.tracks[0].notes[2].id;
    CHECK(w.edit("draft-1", [](Composition& c) { c.tracks[0].notes[2].pitch = 50; c.tracks[0].notes[5].pitch = 52; }));
    CHECK(w.edit("main", [](Composition& c) { c.tracks[0].notes[2].locked = true; }));  // main moved: N locked
    const auto mainHead = w.song.snapshot("main").take();
    PromotionSummary sum;
    auto r = w.promote("take the draft", &sum);
    if (!r.ok()) std::fprintf(stderr, "promote: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    const auto head = w.song.snapshot("main").take();
    CHECK(head.revision.parents.size() == 1 && head.revision.parents[0] == mainHead.revision.id);  // FR-001: one parent
    CHECK(head.envelope.score.tracks[0].notes[2].pitch == mainHead.envelope.score.tracks[0].notes[2].pitch);  // N unchanged
    CHECK(head.envelope.score.tracks[0].notes[5].pitch == 52);  // the rest is taken
    CHECK(sum.partial && !sum.fastForward);
    // FR-002: named once, by track and bar, with the words of Edit > Merge from branch; never by an internal number.
    const Track& t0 = mainHead.envelope.score.tracks[0];
    const std::string place = "track " + std::to_string(t0.id) + " (" + t0.name + ") bar " +
                              std::to_string(mainHead.envelope.score.timeMap.tickToBar(t0.notes[2].start).bar + 1) + ", 1 change (locked)";
    if (sum.leftOut.size() != 1 || sum.leftOut[0] != place) std::fprintf(stderr, "left out: %s\n", sum.leftOut.empty() ? "" : sum.leftOut[0].c_str());
    CHECK(sum.leftOut.size() == 1 && sum.leftOut[0] == place);
    auto d = w.decisionOf(head.revision.id);  // FR-004: still a promotion with the person's rationale
    CHECK(d && d->kind == ws::DecisionKind::Promote && d->rationale == "take the draft");
    // FR-005: after unlocking, merging the draft again offers only what was left out.
    CHECK(w.edit("main", [](Composition& c) { c.tracks[0].notes[2].locked = false; }));
    auto again = ws::stageMerge(w.song, "main", "draft-1", {});
    CHECK(again.ok());
    CHECK(again->applied.size() == 1 && again->applied[0] == "note:" + std::to_string(n));
    return 0;
}

// SC-002: the person's Edit > Merge from branch of the same two versions, main kept at the lock, gives the same music.
int checkSameAsMergeFromBranch() {
    World4704 promoted, merged;
    for (World4704* w : {&promoted, &merged}) {
        CHECK(w->edit("draft-1", [](Composition& c) { c.tracks[0].notes[2].pitch = 50; c.tracks[0].notes[5].pitch = 52; }));
        CHECK(w->edit("main", [](Composition& c) { c.tracks[0].notes[2].locked = true; }));
        CHECK(w->edit("main", [](Composition& c) { c.tracks[0].notes[7].velocity = 70; }));
    }
    PromotionSummary sum;
    CHECK(promoted.promote("take the draft", &sum).ok() && sum.partial);
    auto staged = ws::stageMerge(merged.song, "main", "draft-1", {});
    CHECK(staged.ok());
    std::vector<ws::ConflictResolution> keep;
    for (const auto& row : ws::conflictRows(staged.value())) keep.push_back({row.key, ws::ConflictChoice::KeepCurrent, std::nullopt});
    auto resolved = ws::resolveConflicts(staged.value(), keep);
    CHECK(resolved.ok());
    auto person = ws::DocumentBridge::attach(merged.song).take();
    CHECK(ws::commitMerge(person, resolved.value(), "merge").ok());
    auto a = promoted.song.snapshot("main").take(), b = merged.song.snapshot("main").take();
    // Both songs remember what this merge settled, by the numbers of their own versions; the music is compared without them.
    CHECK(ws::mergeRecords(a.envelope.score).size() == 1 && ws::mergeRecords(b.envelope.score).size() == 1);
    CHECK(ws::mergeRecords(a.envelope.score)[0].items == ws::mergeRecords(b.envelope.score)[0].items);
    const auto na = ws::rememberedNumbers(a.envelope.score), nb = ws::rememberedNumbers(b.envelope.score);
    CHECK(na.size() == nb.size() && std::equal(na.begin(), na.end(), nb.begin(), [](const auto& x, const auto& y) { return x.second == y.second; }));
    for (auto* score : {&a.envelope.score, &b.envelope.score}) {
        ws::setMergeRecords(*score, {});
        ws::rememberNumbers(*score, {});
    }
    const std::string one = toJson(a.envelope.score).dump(), other = toJson(b.envelope.score).dump();
    if (one != other) {
        std::size_t at = 0;
        while (at < one.size() && at < other.size() && one[at] == other[at]) ++at;
        const std::size_t from = at > 80 ? at - 80 : 0;
        std::fprintf(stderr, "promoted: %s\nmerged: %s\n", one.substr(from, 300).c_str(), other.substr(from, 300).c_str());
    }
    CHECK(one == other);
    CHECK(a.envelope.score.tracks[0].notes[5].pitch == 52 && a.envelope.score.tracks[0].notes[7].velocity == 70);
    CHECK(a.revision.parents.size() == b.revision.parents.size());
    return 0;
}

int checkFastForwardPromotion() {
    World4704 w;
    CHECK(w.edit("draft-1", [](Composition& c) { c.tracks[0].notes[3].pitch = 49; }));
    PromotionSummary sum;
    CHECK(w.promote("all of it", &sum).ok());
    const auto head = w.song.snapshot("main").take();
    CHECK(head.revision.envelopeHash == w.song.snapshot("draft-1").take().revision.envelopeHash);
    CHECK(head.revision.parents.size() == 2 && sum.fastForward && sum.leftOut.empty() && !sum.partial);
    auto d = w.decisionOf(head.revision.id);
    CHECK(d && d->kind == ws::DecisionKind::Promote && d->rationale == "all of it");
    return 0;
}

int checkSemanticHolds() {
    World4704 w;
    const auto addFifths = [](Composition& c) {  // a part in parallel fifths over the bass
        Track t;
        t.id = c.allocateId();
        t.name = "Fifths";
        t.channel = 1;
        for (const Note& b : c.tracks[0].notes) {
            Note x = b;
            x.id = c.allocateId();
            x.pitch = b.pitch + 7;
            t.notes.push_back(x);
        }
        c.tracks.push_back(t);
    };
    CHECK(w.edit("draft-1", addFifths));
    {  // T018: a fast-forward with the same findings is held too
        const auto before = w.song.snapshot("main").take().revision.id;
        auto ff = w.promote("fifths", nullptr);
        CHECK(!ff.ok() && ff.error().code == "ws.merge.semantic");
        CHECK(w.song.snapshot("main").take().revision.id == before);
    }
    CHECK(w.edit("main", [](Composition& c) { c.title = "Moved"; }));  // main moved
    auto staged = ws::stageMerge(w.song, "main", "draft-1", {});
    CHECK(staged.ok() && !ws::semanticFindings(staged.value()).empty());
    const auto before = w.song.snapshot("main").take().revision.id;
    const std::size_t versions = w.versions();
    auto r = w.promote("fifths", nullptr);
    CHECK(!r.ok() && r.error().code == "ws.merge.semantic");  // FR-003
    CHECK(w.song.snapshot("main").take().revision.id == before && w.versions() == versions);
    // FR-011: the summary names every finding; only a yes to all of them stores the draft, and the version says so.
    PromotionSummary held;
    CHECK(!w.promote("fifths", &held).ok());
    CHECK(held.held.keys.size() > 1 && held.held.keys.size() == held.findingTexts.size() && held.held.draft);
    auto some = held.held;
    some.keys.pop_back();
    auto partly = w.promote("fifths", nullptr, std::nullopt, some);
    CHECK(!partly.ok() && partly.error().code == "ws.merge.semantic");  // one finding that the person was not shown
    CHECK(w.song.snapshot("main").take().revision.id == before && w.versions() == versions);
    auto otherDraft = held.held;  // the same findings, but the yes was for another version of the draft
    CHECK(w.edit("draft-1", [](Composition& c) { c.tracks[0].notes[0].velocity = 71; }));
    auto changed = w.promote("fifths", &held, std::nullopt, otherDraft);
    CHECK(!changed.ok() && changed.error().code == "ws.merge.semantic");
    CHECK(held.held.keys == otherDraft.keys && held.held.draft != otherDraft.draft);
    CHECK(w.song.snapshot("main").take().revision.id == before && w.versions() == versions);
    CHECK(w.promote("fifths", nullptr, std::nullopt, held.held).ok());
    CHECK(w.versions() == versions + 1);
    CHECK(w.song.snapshot("main").take().revision.scope.find("accept_semantic=" + std::to_string(held.held.keys.size())) != std::string::npos);
    // The same onto a main that has not moved: main equals the draft exactly.
    World4704 u;
    CHECK(u.edit("draft-1", addFifths));
    PromotionSummary uh;
    CHECK(!u.promote("fifths", &uh).ok() && !uh.held.keys.empty());
    CHECK(u.promote("fifths", &uh, std::nullopt, AcceptedFindings(uh.held)).ok() && uh.fastForward);
    CHECK(u.song.snapshot("main").take().revision.envelopeHash == u.song.snapshot("draft-1").take().revision.envelopeHash);
    CHECK(u.song.snapshot("main").take().revision.scope.find("accept_semantic=") != std::string::npos);
    return 0;
}

// FR-008: a partial promotion still refuses a rejected draft candidate, in the same save.
// Research sweep AC-1: main's new version and the session's record of the promotion are one commit. (a) A failure where
// the record used to be written second (the second commit) no longer exists: the promotion is stored whole. (b) A failed
// commit leaves main unchanged and nothing recorded, and trying again promotes once.
int checkPromotionRecordedWithTheVersion() {
    {
        World4704 w;
        CHECK(w.edit("draft-1", [](Composition& c) { c.tracks[0].notes[3].pitch = 47; }));
        const std::size_t n0 = w.versions();
        w.store.failCommitAfterForTest(1);  // planted: the commit after the merge's fails
        auto r = w.promote("one step", nullptr);
        if (!r.ok()) std::fprintf(stderr, "promote: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
        CHECK(r.ok());
        const auto head = w.song.snapshot("main").take();
        CHECK(w.versions() == n0 + 1);
        CHECK(r->resultRevision && *r->resultRevision == head.revision.id);
        CHECK(!r->id.str().empty());
    }
    {
        World4704 w;
        CHECK(w.edit("draft-1", [](Composition& c) { c.tracks[0].notes[3].pitch = 47; }));
        const std::size_t n0 = w.versions();
        const auto before = w.song.snapshot("main").take().revision.id;
        w.store.failNextCommitForTest();
        auto f = w.promote("one step", nullptr);
        CHECK(!f.ok() && f.error().code != kPromotedUnrecordedCode);
        CHECK(w.versions() == n0 && w.song.snapshot("main").take().revision.id == before);  // main unchanged
        auto again = w.promote("one step", nullptr);
        CHECK(again.ok() && w.versions() == n0 + 1);
    }
    return 0;
}

int checkPartialRejected() {
    World4704 w;
    const auto base = w.song.snapshot("main").take();
    Composition c = base.envelope.score;
    c.tracks[0].notes[2].pitch = 50;
    c.tracks[0].notes[5].pitch = 52;
    auto cand = ws::saveCandidate(w.song, base, "candidate/bass", ws::envelopeFromScore(c).value(), "bass_specialist", "bass idea");
    CHECK(cand.ok());
    CHECK(w.edit("main", [](Composition& x) { x.tracks[0].notes[2].locked = true; }));
    auto rej = rejectCandidate(w.song, w.ids, {cand->revision.str(), cand->hash}, "not this", ws::Actor::user(), ws::UtcTime{1700000100000});
    CHECK(rej.ok() && rej->rejected);
    const auto branch = w.song.snapshot(cand->branch).take().branch.id;
    const auto before = w.song.snapshot("main").take().revision.id;
    auto r = w.promote("take it", nullptr, branch);
    CHECK(!r.ok() && r.error().code == "ws.promote.rejected");
    CHECK(w.song.snapshot("main").take().revision.id == before);
    CHECK(reinstateCandidate(w.song, w.ids, cand->revision, "after all", ws::Actor::user(), ws::UtcTime{1700000200000}).ok());
    PromotionSummary sum;
    CHECK(w.promote("take it", &sum, branch).ok() && sum.partial);
    return 0;
}

// MG-4737 FR-010: only the versions that a question was about are promoted; the refusal names the one that moved and writes nothing.
int checkShownVersions() {
    World4704 w;
    const auto head = [&](const char* branch) { return w.song.snapshot(branch).take().revision.id; };
    CHECK(w.edit("draft-1", [](Composition& c) { c.tracks[0].notes[5].pitch = 52; }));
    const auto about = draftChanges(w.song, w.sessions.load(w.sid).take());
    CHECK(about.ok() && about->shown.draft == head("draft-1") && about->shown.main == head("main"));
    CHECK(w.edit("draft-1", [](Composition& c) { c.tracks[0].notes[6].velocity = 41; }));
    const auto before = head("main");
    auto r = w.promote("yes", nullptr, std::nullopt, {}, &about->shown);
    CHECK(!r.ok() && r.error().code == "ws.service.stale" && r.error().message.rfind("the draft has changed", 0) == 0);
    CHECK(head("main") == before);
    auto now = about->shown;
    now.draft = head("draft-1");
    CHECK(w.edit("main", [](Composition& c) { c.tracks[0].notes[0].velocity = 42; }));
    const auto moved = head("main");
    r = w.promote("yes", nullptr, std::nullopt, {}, &now);
    CHECK(!r.ok() && r.error().code == "ws.service.stale" && r.error().message.rfind("the song has changed", 0) == 0);
    CHECK(head("main") == moved);
    now.main = moved;
    PromotionSummary sum;
    CHECK(w.promote("yes", &sum, std::nullopt, {}, &now).ok() && sum.changed.empty());
    return 0;
}
}  // namespace

MG_TEST_MAIN(collaborative_mode_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "collab", ids).take();
    auto mainPerson = ws::DocumentBridge::attach(song).take();
    CHECK(mainPerson.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    CollaborativeMode collab(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1").take();
    const auto mainToken = song.snapshot("main").take().token.str();
    auto mainUnchanged = [&] { return song.snapshot("main").take().token.str() == mainToken; };
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = collab.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& k, TaskState to) { return mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor(), gated); };

    CHECK(collab.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "").ok());
    std::vector<Milestone> ms = {{"Foundation", {"form@song", "harmony@song", "motif@song"}}, {"Rest", {}}};
    const auto planned = sessions.load(sid).take();
    for (const auto& t : planned.tasks)
        if (t.key != "form@song" && t.key != "harmony@song" && t.key != "motif@song") ms[1].tasks.push_back(t.key);
    CHECK(collab.defineMilestones(sid, ms, TaskActor::user()).ok());
    for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
        CHECK(move(k, TaskState::Ready).ok() && move(k, TaskState::Running).ok() && move(k, TaskState::Succeeded).ok());
        CHECK(mainUnchanged());
    }
    CHECK(!move("bass@s01", TaskState::Ready).ok());  // "Rest" is locked until "Foundation" is approved
    CHECK(collab.decideMilestone(sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "").ok());
    int pitch = 43;
    std::size_t staged = 0;
    for (const auto& k : ms[1].tasks) {
        CHECK(move(k, TaskState::Ready).ok() && move(k, TaskState::Running).ok());
        const bool musical = k.rfind("bass@", 0) == 0 || k.rfind("rhythm@", 0) == 0;
        if (musical) {
            auto c = mgtest::produceCandidate(song, sessions, sid, k, "draft-1", pitch++);
            CHECK(c.ok());
            auto s = collab.stage(sid, c.value().recordHash);
            CHECK(s.ok() && s.value().outcome == StagingOutcome::Staged);
            ++staged;
        } else {
            CHECK(move(k, TaskState::Succeeded).ok());
        }
        CHECK(mainUnchanged());
    }
    CHECK(collab.status(sid).take().staged.size() == staged);
    CHECK(!collab.promote(sid, mainPerson, TaskActor::user(), "").ok());  // "Rest" not approved
    CHECK(collab.decideMilestone(sid, "Rest", DecisionChoice::Approve, TaskActor::user(), "").ok());
    CHECK(!collab.promote(sid, mainPerson, TaskActor::systemActor(), "").ok());
    CHECK(mainUnchanged());
    auto merged = collab.promote(sid, mainPerson, TaskActor::user(), "merge");
    CHECK(merged.ok());
    CHECK(song.history("main", 10).take()[1].token.str() == mainToken);
    CHECK(song.snapshot("main").take().revision.envelopeHash == song.snapshot("draft-1").take().revision.envelopeHash);
    if (checkPartialPromotion() || checkSameAsMergeFromBranch() || checkFastForwardPromotion() || checkSemanticHolds() || checkPartialRejected() || checkPromotionRecordedWithTheVersion() || checkShownVersions()) return 1;
    std::printf("collaborative_mode_check: OK\n");
    return 0;
}
