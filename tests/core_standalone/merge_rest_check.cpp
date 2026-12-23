// MG-4263 (FR-007, SC-002, SC-005): a workspace whose earlier merge limited to bars was recorded as complete by an older
// program (the draft as a merge parent) gets its rest back: the next merge of that draft names each left-over item in
// earlierPartial before anything is written and takes it on apply; an item main changed since is a conflict; a merged
// value that is neither side's is unclear and a conflict. [planted: with the older-workspace check off (today) the next
// merge is refused ws.merge.nothing or takes nothing, and the rest is lost]
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/selective_acceptance.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/merge_record.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

mg::Composition song() {
    mg::Composition c;
    c.title = "Rest";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 960;  // one note every 960 ticks; the limited merge below takes ticks 0-959 (the first note only)
        n.duration = 400;
        n.pitch = 40 + i;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool has(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
MergeScope firstBar() {
    MergeScope bar1;
    bar1.begin = 0;
    bar1.end = 960;
    return bar1;
}
bool named(const std::vector<StagedMerge::EarlierItem>& v, const std::string& item) {
    return std::any_of(v.begin(), v.end(), [&](const StagedMerge::EarlierItem& e) { return e.item == item; });
}

// The older program's record: a merge limited to the first note's tick range, committed with the draft as merge parent.
struct OldStyle {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::string firstKey, restKey, oldMerge;
    bool built = false;
    explicit OldStyle(bool changeMainAfter, bool mixedValue) {
        auto s = WorkspaceService::create(store, "old");
        if (!s.ok()) return;
        svc.emplace(std::move(s).take());
        auto main = DocumentBridge::attach(*svc).take();
        if (!main.edit(song(), "seed").ok()) return;
        if (!svc->createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok()) return;
        auto idea = DocumentBridge::attach(*svc, "idea").take();
        mg::Composition d = idea.score();
        d.tracks[0].notes[0].pitch += 5;
        d.tracks[0].notes[6].pitch += 5;
        firstKey = "note:" + std::to_string(d.tracks[0].notes[0].id);
        restKey = "note:" + std::to_string(d.tracks[0].notes[6].id);
        if (!idea.edit(d, "idea").ok()) return;
        MergeScope bar1;
        bar1.begin = 0;
        bar1.end = 960;
        auto staged = stageMerge(*svc, "main", "idea", bar1);
        if (!staged.ok()) return;
        RevisionEnvelope proposed = staged->proposed;
        if (mixedValue) proposed.score.tracks[0].notes[0].pitch += 1;  // neither main's value nor the draft's
        auto m = main.merge(proposed, staged->currentToken, {staged->incomingRevision}, "old program: bar 1 only", staged->target.id);
        if (!m.ok()) return;
        oldMerge = m->revision.str();
        if (changeMainAfter) {
            mg::Composition c = main.score();
            c.tracks[0].notes[6].pitch -= 3;  // the person changed the left-over note on main since
            if (!main.edit(c, "main since").ok()) return;
        }
        built = true;
    }
};

int checkRestBack() {
    OldStyle f(false, false);
    CHECK(f.built);
    auto staged = stageMerge(*f.svc, "main", "idea", MergeScope{});  // planted: today ws.merge.nothing
    CHECK(staged.ok() && staged->clean());
    CHECK(named(staged->earlierPartial, f.restKey) && !named(staged->earlierPartial, f.firstKey));
    CHECK(std::all_of(staged->earlierPartial.begin(), staged->earlierPartial.end(), [&](const auto& e) { return e.merge == f.oldMerge; }));
    CHECK(has(staged->applied, f.restKey) && !has(staged->applied, f.firstKey));
    auto person = DocumentBridge::attach(*f.svc, "main");
    CHECK(person.ok() && commitMerge(person.value(), staged.value(), "the rest").ok());
    CHECK(f.svc->snapshot("main")->envelope.score.tracks[0].notes[6].pitch == 46 + 5);
    return 0;
}

int checkChangedSinceIsAsked() {
    OldStyle f(true, false);
    CHECK(f.built);
    auto staged = stageMerge(*f.svc, "main", "idea", MergeScope{});
    CHECK(staged.ok() && !staged->clean());
    CHECK(std::any_of(staged->conflicts.begin(), staged->conflicts.end(),
                      [&](const MergeConflict& c) { return "note:" + c.identity == f.restKey; }));
    CHECK(!has(staged->applied, f.restKey));
    return 0;
}

int checkUnclearIsAsked() {
    OldStyle f(false, true);
    CHECK(f.built);
    auto staged = stageMerge(*f.svc, "main", "idea", MergeScope{});
    CHECK(staged.ok());
    CHECK(named(staged->unclear, f.firstKey) && !staged->clean());
    CHECK(named(staged->earlierPartial, f.restKey));
    return 0;
}

// MG-4263 (US3, FR-006, SC-004): a conflict answered keep_current in a limited merge is not asked by the next merge of the
// draft while the draft's value is unchanged (decidedEarlier); merge.decided holds only versions and item names; once the
// draft changes that note again, it is asked. [planted: a stage that ignores merge.decided asks it again]
int checkDecidedStays() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "decided").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    auto idea = DocumentBridge::attach(svc, "idea").take();
    mg::Composition d = idea.score();
    d.tracks[0].notes[0].pitch = 70;  // conflicts with main's 71 below
    d.tracks[0].notes[6].pitch = 80;  // the rest
    const std::string key = "note:" + std::to_string(d.tracks[0].notes[0].id);
    const std::string restKey = "note:" + std::to_string(d.tracks[0].notes[6].id);
    CHECK(idea.edit(d, "idea").ok());
    mg::Composition m = main.score();
    m.tracks[0].notes[0].pitch = 71;
    CHECK(main.edit(m, "main").ok());
    MergeScope bar1;
    bar1.begin = 0;
    bar1.end = 960;
    auto staged = stageMerge(svc, "main", "idea", bar1);
    CHECK(staged.ok() && !staged->clean() && staged->partial());
    auto kept = resolveConflicts(staged.value(), {ConflictResolution{key, ConflictChoice::KeepCurrent, std::nullopt}});
    CHECK(kept.ok() && has(kept->answered, key) && has(kept->settled, key));
    CHECK(commitMerge(main, kept.value(), "bar 1, keep mine").ok());
    const auto& meta = main.score().metadata;
    CHECK(meta.count(kMergeDecidedKey) == 1 && meta.at(kMergeDecidedKey).find("pitch") == std::string::npos);  // no notes
    // FR-012 (T025): the project file keeps the merged versions' numbers and leaves the answers out. [planted: the file as the
    // stored version: merge.decided is in it]
    const std::string file = mg::projectText(main.score());
    CHECK(file.find(kMergeDecidedKey) == std::string::npos && file.find(kMergeNumbersKey) != std::string::npos);
    auto whole = stageMerge(svc, "main", "idea", MergeScope{});
    CHECK(whole.ok() && whole->clean());  // planted: asked again without merge.decided
    CHECK(named(whole->decidedEarlier, key));
    CHECK(has(whole->applied, restKey));
    mg::Composition d2 = idea.score();
    d2.tracks[0].notes[0].pitch = 72;  // the draft changes it again
    CHECK(idea.edit(d2, "idea again").ok());
    auto again = stageMerge(svc, "main", "idea", MergeScope{});
    CHECK(again.ok() && !again->clean());
    return 0;
}

// MG-4263 fault 1 (reader C, lead rule 2026-12-23): what a limited merge took counts as merged, with the draft version
// at that merge as the base of those parts. A later change or deletion on main stands; a draft that changed the same note
// after that merge is a conflict when main changed it too, and taken when main did not.
// [planted: today's base (the old common version) takes the reverted note again and brings the deleted note back]
struct Taken {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    mg::StableId a = 0, b = 0, added = 0;
    bool built = false;
    Taken() {
        auto s = WorkspaceService::create(store, "taken");
        if (!s.ok()) return;
        svc.emplace(std::move(s).take());
        auto main = DocumentBridge::attach(*svc).take();
        if (!main.edit(song(), "seed").ok()) return;
        if (!svc->createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok()) return;
        auto idea = DocumentBridge::attach(*svc, "idea").take();
        mg::Composition d = idea.score();
        d.tracks[0].notes[0].pitch = 65;  // A, in bar 1 (was 40)
        d.tracks[0].notes[6].pitch = 80;  // B, the rest
        mg::Note n = d.tracks[0].notes[0];
        n.id = d.allocateId();
        n.start = 480;
        n.pitch = 52;
        d.tracks[0].notes.push_back(n);  // a new note in bar 1
        a = d.tracks[0].notes[0].id;
        b = d.tracks[0].notes[6].id;
        added = n.id;
        if (!idea.edit(d, "idea").ok()) return;
        MergeScope bar1;
        bar1.begin = 0;
        bar1.end = 960;
        auto staged = stageMerge(*svc, "main", "idea", bar1);
        if (!staged.ok() || !staged->clean() || !staged->partial()) return;
        if (!commitMerge(main, staged.value(), "bar 1").ok()) return;
        built = true;
    }
    const mg::Note* noteOn(const std::string& branch, mg::StableId id) {
        static mg::Composition keep;
        keep = svc->snapshot(branch)->envelope.score;
        for (const auto& n : keep.tracks[0].notes)
            if (n.id == id) return &n;
        return nullptr;
    }
    bool editMain(const std::function<void(mg::Composition&)>& f) {
        auto main = DocumentBridge::attach(*svc).take();
        mg::Composition c = main.score();
        f(c);
        return main.edit(c, "main by hand").ok();
    }
    bool editIdea(const std::function<void(mg::Composition&)>& f) {
        auto idea = DocumentBridge::attach(*svc, "idea").take();
        mg::Composition c = idea.score();
        f(c);
        return idea.edit(c, "idea again").ok();
    }
};
mg::Note* findNote(mg::Composition& c, mg::StableId id) {
    for (auto& n : c.tracks[0].notes)
        if (n.id == id) return &n;
    return nullptr;
}

int checkTakenStaysTaken() {
    {  // set back on main: the whole merge brings B only
        Taken f;
        CHECK(f.built && f.noteOn("main", f.a) && f.noteOn("main", f.a)->pitch == 65);
        CHECK(f.editMain([&](mg::Composition& c) { findNote(c, f.a)->pitch = 40; }));
        auto whole = stageMerge(*f.svc, "main", "idea", MergeScope{});
        CHECK(whole.ok() && whole->clean());
        CHECK(!has(whole->applied, "note:" + std::to_string(f.a)) && has(whole->applied, "note:" + std::to_string(f.b)));
        auto person = DocumentBridge::attach(*f.svc, "main");
        CHECK(person.ok() && commitMerge(person.value(), whole.value(), "the rest").ok());
        CHECK(f.noteOn("main", f.a)->pitch == 40 && f.noteOn("main", f.b)->pitch == 80);
    }
    {  // the taken new note deleted on main stays deleted
        Taken f;
        CHECK(f.built && f.noteOn("main", f.added));
        CHECK(f.editMain([&](mg::Composition& c) {
            auto& v = c.tracks[0].notes;
            v.erase(std::remove_if(v.begin(), v.end(), [&](const mg::Note& n) { return n.id == f.added; }), v.end());
        }));
        auto whole = stageMerge(*f.svc, "main", "idea", MergeScope{});
        CHECK(whole.ok() && whole->clean());
        CHECK(!findNote(whole->proposed.score, f.added));
    }
    {  // a third value on main: kept, not asked
        Taken f;
        CHECK(f.built && f.editMain([&](mg::Composition& c) { findNote(c, f.a)->pitch = 70; }));
        auto whole = stageMerge(*f.svc, "main", "idea", MergeScope{});
        CHECK(whole.ok() && whole->clean() && findNote(whole->proposed.score, f.a)->pitch == 70);
    }
    {  // the draft changes A again: taken while main is unchanged, asked when main changed it too
        Taken f;
        CHECK(f.built && f.editIdea([&](mg::Composition& c) { findNote(c, f.a)->pitch = 67; }));
        auto quiet = stageMerge(*f.svc, "main", "idea", MergeScope{});
        CHECK(quiet.ok() && quiet->clean() && findNote(quiet->proposed.score, f.a)->pitch == 67);
        CHECK(f.editMain([&](mg::Composition& c) { findNote(c, f.a)->pitch = 70; }));
        auto asked = stageMerge(*f.svc, "main", "idea", MergeScope{});
        CHECK(asked.ok() && std::any_of(asked->conflicts.begin(), asked->conflicts.end(),
                                        [&](const MergeConflict& c) { return c.identity == std::to_string(f.a); }));
    }
    {  // the same with an older workspace: the old bar-1 merge took note 0; main sets it back; the whole merge keeps that
        OldStyle f(false, false);
        CHECK(f.built);
        auto main = DocumentBridge::attach(*f.svc).take();
        mg::Composition c = main.score();
        c.tracks[0].notes[0].pitch = 40;
        CHECK(main.edit(c, "main by hand").ok());
        auto whole = stageMerge(*f.svc, "main", "idea", MergeScope{});
        CHECK(whole.ok() && whole->clean() && !has(whole->applied, f.firstKey) && has(whole->applied, f.restKey));
        CHECK(whole->proposed.score.tracks[0].notes[0].pitch == 40);
    }
    return 0;
}

// MG-4263 fault 4 (reader C): the draft removed note A, main changed it; the bar-1 merge keeps main's A. The next merge does
// not ask again (a removal is settled as any other answer) and names A as decided earlier.
// [planted: an item that the draft does not have is left out of the record: asked at every merge]
int checkRemovedKept() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "removed").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    auto idea = DocumentBridge::attach(svc, "idea").take();
    mg::Composition d = idea.score();
    const std::string key = "note:" + std::to_string(d.tracks[0].notes[0].id);
    const std::string restKey = "note:" + std::to_string(d.tracks[0].notes[6].id);
    d.tracks[0].notes.erase(d.tracks[0].notes.begin());
    d.tracks[0].notes[5].pitch = 80;  // was notes[6]
    CHECK(idea.edit(d, "idea").ok());
    mg::Composition m = main.score();
    m.tracks[0].notes[0].pitch = 41;
    CHECK(main.edit(m, "main").ok());
    auto staged = stageMerge(svc, "main", "idea", firstBar());
    CHECK(staged.ok() && !staged->clean());
    auto kept = resolveConflicts(staged.value(), {ConflictResolution{key, ConflictChoice::KeepCurrent, std::nullopt}});
    CHECK(kept.ok() && has(kept->answered, key));
    CHECK(commitMerge(main, kept.value(), "bar 1, keep mine").ok());
    const auto records = mergeRecords(main.score());
    CHECK(records.size() == 1 && records[0].gone == std::set<std::string>{key} && !records[0].complete);
    auto whole = stageMerge(svc, "main", "idea", MergeScope{});
    CHECK(whole.ok() && whole->clean() && has(whole->applied, restKey));
    CHECK(named(whole->decidedEarlier, key));
    return 0;
}

// MG-4263 fault 5 (reader C): bar 1 with "keep current" for note A, then bars 6-7, which takes everything else. Nothing is
// left: the second merge is complete (two parents), a whole merge finds nothing to merge, and the cleanup has no rest.
// [planted: the whole-song comparison not filtered by the earlier decision: partial again, A named outside_scope]
int checkDecidedOnlyLeft() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "only").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    auto idea = DocumentBridge::attach(svc, "idea").take();
    mg::Composition d = idea.score();
    const std::string key = "note:" + std::to_string(d.tracks[0].notes[0].id);
    d.tracks[0].notes[0].pitch = 70;
    d.tracks[0].notes[6].pitch = 80;
    CHECK(idea.edit(d, "idea").ok());
    mg::Composition m = main.score();
    m.tracks[0].notes[0].pitch = 71;
    CHECK(main.edit(m, "main").ok());
    auto staged = stageMerge(svc, "main", "idea", firstBar());
    CHECK(staged.ok() && !staged->clean());
    auto kept = resolveConflicts(staged.value(), {ConflictResolution{key, ConflictChoice::KeepCurrent, std::nullopt}});
    CHECK(kept.ok() && commitMerge(main, kept.value(), "bar 1, keep mine").ok());
    MergeScope late;
    late.begin = 5 * 960;
    late.end = 7 * 960;
    auto second = stageMerge(svc, "main", "idea", late);
    CHECK(second.ok() && second->clean() && !second->partial());
    CHECK(std::none_of(second->leftOut.begin(), second->leftOut.end(), [&](const MergeLeftOut& l) { return l.part == key; }));
    CHECK(commitMerge(main, second.value(), "bars 6-7").ok());
    const auto records = mergeRecords(main.score());  // a complete merge drops the records of the draft's limited merges
    CHECK(std::all_of(records.begin(), records.end(), [](const MergeRecord& r) { return r.complete && r.items.empty() && r.answered.empty(); }));
    auto whole = stageMerge(svc, "main", "idea", MergeScope{});
    CHECK(!whole.ok() && whole.error().code == "ws.merge.nothing");
    return 0;
}

// MG-4263 fault 6 (reader C): a promotion limited to bar 1 with "keep current" for a conflict remembers the answer, as a
// limited merge does, so the next promotion of the candidate does not ask again.
// [planted: commitPromotion writes no merge.decided: asked again]
int checkPromotionRemembers() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "promo").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    const auto base = svc.snapshot("main").value();
    mg::Composition cand = base.envelope.score;
    const std::string key = "note:" + std::to_string(cand.tracks[0].notes[0].id);
    cand.tracks[0].notes[0].pitch = 70;
    cand.tracks[0].notes[6].pitch = 80;
    auto saved = saveCandidate(svc, base, "candidate/bass", envelopeFromScore(cand).value(), "bass", "test", "notes 1 and 7");
    CHECK(saved.ok());
    mg::Composition m = main.score();
    m.tracks[0].notes[0].pitch = 71;
    CHECK(main.edit(m, "main").ok());
    auto staged = stagePromotion(svc, "main", saved->revision.str(), saved->hash, firstBar());
    CHECK(staged.ok() && !staged->merge.clean() && staged->merge.partial());
    auto kept = resolveConflicts(staged->merge, {ConflictResolution{key, ConflictChoice::KeepCurrent, std::nullopt}});
    CHECK(kept.ok());
    StagedPromotion accepted = staged.value();
    accepted.merge = kept.value();
    CHECK(commitPromotion(main, accepted, "bar 1, keep mine").ok());
    const auto& meta = main.score().metadata;
    CHECK(meta.count(kMergeDecidedKey) == 1 && meta.at(kMergeDecidedKey).find(saved->revision.str()) != std::string::npos);
    auto again = stagePromotion(svc, "main", saved->revision.str(), saved->hash);
    CHECK(again.ok() && again->merge.clean() && named(again->merge.decidedEarlier, key));
    // T016: accepting only some bars (MG-508) has no answer to write, a selection with a question is refused; the answer that
    // was given stays in the song. [planted: a partial acceptance that drops merge.decided: the note is asked again]
    const auto asked = mg::orch::previewSelection(svc, "main", saved->revision.str(), saved->hash, {{}, 1, 1, false, false});
    CHECK(asked.ok() && !asked->safe());  // bar 1 holds only the decided note
    const auto bar4 = mg::orch::previewSelection(svc, "main", saved->revision.str(), saved->hash, {{}, 4, 4, false, false});
    CHECK(bar4.ok() && bar4->safe() && mg::orch::acceptSelection(main, bar4.value(), bar4->previewHash, "bar 4").ok());
    CHECK(main.score().tracks[0].notes[6].pitch == 80 && main.score().tracks[0].notes[0].pitch == 71);
    CHECK(main.score().metadata.count(kMergeDecidedKey) == 1 &&
          main.score().metadata.at(kMergeDecidedKey).find(saved->revision.str()) != std::string::npos);
    const auto later = stagePromotion(svc, "main", saved->revision.str(), saved->hash);
    CHECK(later.ok() ? later->merge.clean() && later->merge.applied.empty() : later.error().code == "ws.merge.nothing");
    return 0;
}

// An older program's merge of `branch` into main under `scope`: the new program's proposal, stored with two parents.
bool oldMerge(WorkspaceService& svc, const MergeScope& scope, const std::string& label, std::string* id = nullptr) {
    auto staged = stageMerge(svc, "main", "idea", scope);
    if (!staged.ok()) return false;
    auto main = DocumentBridge::attach(svc).take();
    auto m = main.merge(staged->proposed, staged->currentToken, {staged->incomingRevision}, label, staged->target.id);
    if (m.ok() && id) *id = m->revision.str();
    return m.ok();
}

// MG-4263 fault 2 (reader C): old program, `bar 1` of N1 (the rest is the note in bar 7), the draft goes on to N2 (bar 1
// again), old program whole merge of N2 (which used N1 as its common version and so did not see the rest). The new program
// still brings N1's rest and names the first merge.
// [planted: only the newest earlier merge is read: "already part of the branch", the rest is lost]
int checkOldChain() {
    MemoryWorkspaceStore store;
    auto s = WorkspaceService::create(store, "chain");
    CHECK(s.ok());
    WorkspaceService svc = std::move(s).take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    auto idea = DocumentBridge::attach(svc, "idea").take();
    mg::Composition d = idea.score();
    d.tracks[0].notes[0].pitch = 65;
    d.tracks[0].notes[6].pitch = 80;
    const std::string restKey = "note:" + std::to_string(d.tracks[0].notes[6].id);
    CHECK(idea.edit(d, "N1").ok());
    std::string first;
    CHECK(oldMerge(svc, firstBar(), "old program: bar 1", &first));
    d = DocumentBridge::attach(svc, "idea").take().score();
    d.tracks[0].notes[0].pitch = 66;
    CHECK(DocumentBridge::attach(svc, "idea").take().edit(d, "N2").ok());
    {  // the old program's whole merge of N2: N2's change only (it compared with N1)
        auto staged = stageMerge(svc, "main", "idea", firstBar());
        CHECK(staged.ok());
        auto m = DocumentBridge::attach(svc).take().merge(staged->proposed, staged->currentToken, {staged->incomingRevision},
                                                          "old program: whole song", staged->target.id);
        CHECK(m.ok());
    }
    auto whole = stageMerge(svc, "main", "idea", MergeScope{});  // planted: ws.merge.nothing
    CHECK(whole.ok() && whole->clean());
    CHECK(has(whole->applied, restKey));
    CHECK(std::any_of(whole->earlierPartial.begin(), whole->earlierPartial.end(),
                      [&](const auto& e) { return e.item == restKey && e.merge == first; }));
    CHECK(!has(whole->applied, "note:" + std::to_string(d.tracks[0].notes[0].id)));
    return 0;
}

// MG-4263 fault 3 (reader C): after the split both sides add notes and so use the same numbers. The old program merges bar
// 1 of the draft (its new note there); the draft's new note in bar 5 is left out. The whole merge brings it.
// [planted: the comparisons without the remembered numbers: the rest is empty, "already part of the branch"]
int checkOldNewNotes() {
    MemoryWorkspaceStore store;
    auto s = WorkspaceService::create(store, "numbers");
    CHECK(s.ok());
    WorkspaceService svc = std::move(s).take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    const auto add = [](mg::Composition& c, mg::Tick start, int pitch) {
        mg::Note n = c.tracks[0].notes[0];
        n.id = c.allocateId();
        n.start = start;
        n.pitch = pitch;
        c.tracks[0].notes.push_back(n);
        return n.id;
    };
    mg::Composition m = main.score();
    add(m, 2400, 70);  // main's own new notes
    add(m, 6240, 71);
    CHECK(main.edit(m, "main adds").ok());
    auto idea = DocumentBridge::attach(svc, "idea").take();
    mg::Composition d = idea.score();
    add(d, 480, 52);           // bar 1: taken by the old merge
    add(d, 4 * 960 + 480, 77); // bar 5: the rest
    CHECK(idea.edit(d, "draft adds").ok());
    CHECK(oldMerge(svc, firstBar(), "old program: bar 1"));
    const auto pitches = [](const mg::Composition& c) {
        std::vector<int> p;
        for (const auto& n : c.tracks[0].notes) p.push_back(n.pitch);
        return p;
    };
    const auto count = [](const std::vector<int>& v, int x) { return std::count(v.begin(), v.end(), x); };
    CHECK(count(pitches(svc.snapshot("main")->envelope.score), 52) == 1 && count(pitches(svc.snapshot("main")->envelope.score), 77) == 0);
    auto whole = stageMerge(svc, "main", "idea", MergeScope{});  // planted: ws.merge.nothing
    CHECK(whole.ok() && whole->clean());
    const auto after = pitches(whole->proposed.score);
    CHECK(count(after, 77) == 1 && count(after, 52) == 1 && count(after, 70) == 1 && count(after, 71) == 1);
    CHECK(!whole->earlierPartial.empty());
    return 0;
}

// MG-4263 T045: the song goes back into its draft (main into the draft) after an older program's limited merge. The draft's
// left-out note is the only copy of that change; it stays, and main's new change arrives.
// [planted: the draft version of the old merge as the common one: main's old note replaces the draft's, without a word]
int checkMainIntoDraftKeepsRest() {
    OldStyle f(false, false);
    CHECK(f.built);
    mg::Composition c = f.svc->snapshot("main")->envelope.score;
    c.tracks[0].notes[3].pitch = 60;
    CHECK(DocumentBridge::attach(*f.svc).take().edit(c, "main since").ok());
    auto back = stageMerge(*f.svc, "idea", "main", MergeScope{});
    CHECK(back.ok() && back->clean());
    CHECK(back->proposed.score.tracks[0].notes[3].pitch == 60);
    CHECK(back->proposed.score.tracks[0].notes[6].pitch == 46 + 5);
    CHECK(!has(back->applied, f.restKey));
    auto idea = DocumentBridge::attach(*f.svc, "idea");
    CHECK(idea.ok() && commitMerge(idea.value(), back.value(), "main into the draft").ok());
    auto whole = stageMerge(*f.svc, "main", "idea", MergeScope{});
    CHECK(whole.ok() && whole->clean() && whole->applied == std::vector<std::string>{f.restKey});
    // The person changed the left-out note on main since: both sides have their own value, so it is asked.
    OldStyle g(true, false);
    CHECK(g.built);
    auto asked = stageMerge(*g.svc, "idea", "main", MergeScope{});
    CHECK(asked.ok() && !asked->clean() && !has(asked->applied, g.restKey));
    return 0;
}

// MG-4263 T045: a new branch made from main after an older limited merge has nothing to do with that draft: its change of a
// note that main also changed since that merge is taken, not asked.
// [planted: every older merge read, also those both versions have: the note is a question]
int checkLaterBranchNotAsked() {
    OldStyle f(false, false);
    CHECK(f.built);
    mg::Composition c = f.svc->snapshot("main")->envelope.score;
    c.tracks[0].notes[0].pitch = 47;
    CHECK(DocumentBridge::attach(*f.svc).take().edit(c, "main since").ok());
    CHECK(f.svc->createBranch("next", BranchKind::Alternative, "main", Actor::user()).ok());
    c.tracks[0].notes[0].pitch = 49;
    CHECK(DocumentBridge::attach(*f.svc, "next").take().edit(c, "next").ok());
    auto staged = stageMerge(*f.svc, "main", "next", MergeScope{});
    CHECK(staged.ok() && staged->clean() && staged->applied == std::vector<std::string>{f.firstKey});
    CHECK(staged->earlierPartial.empty() && staged->unclear.empty());
    return 0;
}

// MG-4263 T046 (edge case "undone"): the limited merge is undone on main; the song then has nothing of the draft, so a
// whole merge brings everything, the part that merge had taken too.
// [planted: the record in the history counts although the song no longer remembers it: A and the new note never arrive]
int checkUndoneMergeBringsAll() {
    Taken f;
    CHECK(f.built);
    auto main = DocumentBridge::attach(*f.svc).take();
    CHECK(main.undo().ok());
    CHECK(f.noteOn("main", f.a)->pitch == 40 && !f.noteOn("main", f.added));
    auto whole = stageMerge(*f.svc, "main", "idea", MergeScope{});
    CHECK(whole.ok() && whole->clean());
    CHECK(findNote(whole->proposed.score, f.a)->pitch == 65 && findNote(whole->proposed.score, f.b)->pitch == 80);
    CHECK(whole->proposed.score.tracks[0].notes.size() == 9);
    return 0;
}

// MG-4263 (FR-008, T020): an item an older merge left behind is made a question; "keep current" is a decision that a complete
// merge remembers. The draft then has nothing left; when the draft changes that note again, it is offered again.
// [planted: a complete merge drops the answer: the note is taken by the next merge]
int checkLeftAgainIsDecided() {
    OldStyle f(false, false);
    CHECK(f.built);
    auto staged = stageMerge(*f.svc, "main", "idea", MergeScope{});
    CHECK(staged.ok() && staged->clean());
    CHECK(askLeftBehind(staged.value()) == std::vector<std::string>{f.restKey} && !staged->clean() && !has(staged->applied, f.restKey));
    auto takenAnyway = resolveConflicts(staged.value(), {ConflictResolution{f.restKey, ConflictChoice::TakeIncoming, std::nullopt}});
    CHECK(takenAnyway.ok() && takenAnyway->proposed.score.tracks[0].notes[6].pitch == 46 + 5);
    auto kept = resolveConflicts(staged.value(), {ConflictResolution{f.restKey, ConflictChoice::KeepCurrent, std::nullopt}});
    CHECK(kept.ok() && !kept->partial());
    auto person = DocumentBridge::attach(*f.svc, "main").take();
    CHECK(commitMerge(person, kept.value(), "leave it").ok());
    CHECK(person.score().tracks[0].notes[6].pitch == 46);
    auto again = stageMerge(*f.svc, "main", "idea", MergeScope{});
    CHECK(!again.ok() && again.error().code == "ws.merge.nothing");
    auto limited = stageMerge(*f.svc, "main", "idea", firstBar());
    CHECK(!limited.ok() && limited.error().code == "ws.merge.nothing");  // no rest is named either
    auto idea = DocumentBridge::attach(*f.svc, "idea").take();
    mg::Composition d = idea.score();
    d.tracks[0].notes[6].pitch = 77;
    CHECK(idea.edit(d, "idea again").ok());
    auto offered = stageMerge(*f.svc, "main", "idea", MergeScope{});
    CHECK(offered.ok() && (has(offered->applied, f.restKey) || !offered->clean()));
    return 0;
}

// MG-4263 (FR-010, T026): main's track is locked after the old merge. The rest is not taken; it is named with "keep current"
// as the only answer; that is no decision, so after unlocking the next merge brings it.
// [planted: the locked item remembered as decided: it never arrives]
int checkLockedRest() {
    OldStyle f(false, false);
    CHECK(f.built);
    auto main = DocumentBridge::attach(*f.svc).take();
    mg::Composition c = main.score();
    c.tracks[0].locked = true;
    CHECK(main.edit(c, "lock").ok());
    auto staged = stageMerge(*f.svc, "main", "idea", MergeScope{});
    CHECK(staged.ok() && !has(staged->applied, f.restKey) && staged->conflicts.size() == 1);
    CHECK(staged->conflicts[0].reason == "locked" && "note:" + staged->conflicts[0].identity == f.restKey);
    CHECK(!resolveConflicts(staged.value(), {ConflictResolution{f.restKey, ConflictChoice::TakeIncoming, std::nullopt}}).ok());
    auto kept = resolveConflicts(staged.value(), {ConflictResolution{f.restKey, ConflictChoice::KeepCurrent, std::nullopt}});
    CHECK(kept.ok() && kept->partial() && kept->answered.empty() && commitMerge(main, kept.value(), "locked: kept").ok());
    c = main.score();
    CHECK(c.tracks[0].notes[6].pitch == 46);
    c.tracks[0].locked = false;
    CHECK(main.edit(c, "unlock").ok());
    auto whole = stageMerge(*f.svc, "main", "idea", MergeScope{});
    CHECK(whole.ok() && whole->clean() && has(whole->applied, f.restKey));
    return 0;
}

// MG-4263 (FR-011, T029): a limited merge is stored as any version: one parent, the schema and the envelope as before, and
// its memory is plain song metadata that a program without MG-4263 keeps unread. The store files did not change (T029's note).
int checkPlainRecord() {
    Taken f;
    static_assert(kSchemaVersion == 12, "MG-4263 adds no migration; a later one updates this line");  // 12: MG-2529
    CHECK(f.built && std::string(kEnvelopeSchema) == "mg.revision.envelope/1");
    const auto head = f.svc->snapshot("main");
    CHECK(head.ok() && head->revision.parents.size() == 1 && head->revision.scope.rfind("partial-merge ", 0) == 0);
    CHECK(envelopeHash(head->envelope) == head->revision.envelopeHash);  // stored and read back by the code every version uses
    CHECK(head->envelope.score.metadata.count("merge.numbers") == 1);
    return 0;
}

// MG-4263 (SC-002, T042): an old program's track merge, a new program's bars merge, then a newer draft: every change arrives
// once. [planted: only one kind of record read: the Lead note or the Bass note of bar 7 is missing, or a change comes twice]
int checkMixedChain() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "mixed").take();
    auto main = DocumentBridge::attach(svc).take();
    mg::Composition two = song();
    mg::Track lead = two.tracks[0];
    lead.id = two.allocateId();
    lead.name = "Lead";
    lead.channel = 1;
    for (auto& n : lead.notes) {
        n.id = two.allocateId();
        n.pitch += 20;
    }
    two.tracks.push_back(lead);
    CHECK(main.edit(two, "seed").ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    auto idea = DocumentBridge::attach(svc, "idea").take();
    mg::Composition d = idea.score();
    d.tracks[0].notes[0].pitch = 30;  // Bass: the old track merge
    d.tracks[1].notes[0].pitch = 90;  // Lead, first note: the new bars merge
    d.tracks[1].notes[6].pitch = 96;  // Lead, later: the last merge
    CHECK(idea.edit(d, "N1").ok());
    MergeScope bass;
    bass.tracks = {d.tracks[0].id};
    CHECK(oldMerge(svc, bass, "old program: Bass"));
    main = DocumentBridge::attach(svc).take();
    auto bars = stageMerge(svc, "main", "idea", firstBar());
    CHECK(bars.ok() && bars->clean() && bars->partial() && bars->applied == std::vector<std::string>{"note:" + std::to_string(d.tracks[1].notes[0].id)});
    CHECK(commitMerge(main, bars.value(), "new program: bar 1").ok());
    d = idea.score();
    d.tracks[0].notes[6].pitch = 36;  // Bass again, a newer draft
    mg::Note fresh = d.tracks[1].notes[7];
    fresh.id = d.allocateId();
    fresh.start += 480;
    fresh.pitch = 99;
    d.tracks[1].notes.push_back(fresh);
    CHECK(idea.edit(d, "N2").ok());
    auto whole = stageMerge(svc, "main", "idea", MergeScope{});
    CHECK(whole.ok() && whole->clean());
    CHECK(whole->applied.size() == 3);  // the Lead note, the Bass note, the new note
    CHECK(commitMerge(main, whole.value(), "all").ok());
    const mg::Composition end = main.score();
    CHECK(end.tracks[0].notes[0].pitch == 30 && end.tracks[0].notes[6].pitch == 36 && end.tracks[0].notes.size() == 8);
    CHECK(end.tracks[1].notes[0].pitch == 90 && end.tracks[1].notes[6].pitch == 96 && end.tracks[1].notes.size() == 9);
    auto none = stageMerge(svc, "main", "idea", MergeScope{});
    CHECK(!none.ok() && none.error().code == "ws.merge.nothing");
    return 0;
}

// MG-4263: main and the draft "idea" from one song with the tracks Bass and Lead (a note every 960 ticks), for merges in any order.
struct TwoTracks {
    using Edit = std::function<void(mg::Composition&)>;
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    mg::StableId bass = 0, lead = 0;
    bool built = false;
    explicit TwoTracks(const Edit& draft, const Edit& mine = {}) {
        auto s = WorkspaceService::create(store, "two");
        if (!s.ok()) return;
        svc.emplace(std::move(s).take());
        mg::Composition c = song();
        mg::Track second = c.tracks[0];
        second.id = c.allocateId();
        second.name = "Lead";
        second.channel = 1;
        for (auto& n : second.notes) {
            n.id = c.allocateId();
            n.pitch += 20;
        }
        c.tracks.push_back(second);
        bass = c.tracks[0].id;
        lead = c.tracks[1].id;
        auto main = DocumentBridge::attach(*svc).take();
        if (!main.edit(c, "seed").ok() || !svc->createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok()) return;
        built = edit("idea", draft) && (!mine || edit("main", mine));
    }
    mg::Composition songOf(const std::string& branch) { return svc->snapshot(branch)->envelope.score; }
    bool edit(const std::string& branch, const Edit& f) {
        mg::Composition c = songOf(branch);
        f(c);
        return DocumentBridge::attach(*svc, branch).take().edit(c, "by hand").ok();
    }
    mg::Result<StagedMerge> stage(const MergeScope& scope = {}, const std::string& target = "main", const std::string& source = "idea") {
        return stageMerge(*svc, target, source, scope);
    }
    // Merges; every question gets `answer`.
    bool merge(const MergeScope& scope, ConflictChoice answer = ConflictChoice::KeepCurrent, const std::optional<MergeValue>& typed = std::nullopt,
               const std::string& target = "main", const std::string& source = "idea") {
        auto staged = stage(scope, target, source);
        if (!staged.ok()) return false;
        if (!staged->clean()) {
            std::vector<ConflictResolution> answers;
            for (const ConflictRow& row : conflictRows(staged.value())) answers.push_back({row.key, answer, typed});
            staged = resolveConflicts(staged.value(), answers);
            if (!staged.ok()) return false;
        }
        auto person = DocumentBridge::attach(*svc, target).take();
        return commitMerge(person, staged.value(), "merge", MergeCommitOptions{true}).ok();
    }
    // A limited merge as it was written before the records: the scope text and the numbers, no record.
    bool mergeWithoutRecord(const MergeScope& scope) {
        const auto staged = stage(scope);
        if (!staged.ok() || !staged->clean() || !staged->partial()) return false;
        RevisionEnvelope merged = staged->proposed;
        RememberedNumbers numbers = rememberedNumbers(merged.score);
        numbers.emplace(staged->incomingRevision.str(), ItemNumbers{});
        rememberNumbers(merged.score, numbers);
        auto person = DocumentBridge::attach(*svc).take();
        return person.partialMerge(std::move(merged), staged->currentToken, staged->incomingRevision, partialScopeText(staged->scope), "before the records",
                                   staged->target.id).ok();
    }
    bool undo() { return DocumentBridge::attach(*svc).take().undo().ok(); }
    std::vector<std::string> leftInDraft() {
        const auto reader = store.read();
        const auto graph = svc->graph();
        if (!reader.ok() || !graph.ok()) return {"unreadable"};
        return draftRest(*reader.value(), graph.value(), svc->snapshot("main")->revision.id, svc->snapshot("idea")->revision.id).items;
    }
};
MergeScope onlyTrack(mg::StableId track) {
    MergeScope scope;
    scope.tracks = {track};
    return scope;
}
std::string noteKey(const mg::Composition& c, std::size_t track, std::size_t note) { return "note:" + std::to_string(c.tracks[track].notes[note].id); }

// MG-4263 way 1: Bass, then Lead, then the second merge is undone. Each limited merge is remembered by itself, so the whole merge
// brings the Lead note again, the first merge's note stays taken (main set it back since), and the cleanup knows that the draft still
// holds the Lead note. The same for merges written before the records.
// [planted: the records known by the draft's version only: the Lead note never arrives and nothing is said]
int checkSecondMergeUndone(bool withoutRecord) {
    TwoTracks f([](mg::Composition& c) {
        c.tracks[0].notes[0].pitch = 30;
        c.tracks[1].notes[0].pitch = 90;
        c.metadata["mood"] = "dark";  // keeps both merges limited
    });
    CHECK(f.built);
    const std::string bassKey = noteKey(f.songOf("idea"), 0, 0), leadKey = noteKey(f.songOf("idea"), 1, 0);
    for (const mg::StableId track : {f.bass, f.lead}) CHECK(withoutRecord ? f.mergeWithoutRecord(onlyTrack(track)) : f.merge(onlyTrack(track)));
    CHECK(f.songOf("main").tracks[1].notes[0].pitch == 90 && !has(f.leftInDraft(), leadKey));
    CHECK(f.undo());
    CHECK(f.songOf("main").tracks[1].notes[0].pitch == 60);
    CHECK(has(f.leftInDraft(), leadKey) && !has(f.leftInDraft(), bassKey));
    CHECK(f.edit("main", [](mg::Composition& c) { c.tracks[0].notes[0].pitch = 40; }));  // as it was before the first merge
    const auto whole = f.stage();
    CHECK(whole.ok() && whole->clean() && has(whole->applied, leadKey) && !has(whole->applied, bassKey));
    CHECK(f.merge({}));
    const mg::Composition end = f.songOf("main");
    CHECK(end.tracks[1].notes[0].pitch == 90 && end.tracks[0].notes[0].pitch == 40 && end.metadata.at("mood") == "dark");
    return 0;
}

// MG-4263 way 2: a taken note is set back on main and a taken new note deleted there; then main goes into the draft, then the whole
// draft into main. Main's later change stands in both merges. When the draft changed the note too, it is a question.
// [planted: the records of the other song not read: the draft's old values come back without a word]
int checkSetBackThroughTheDraft() {
    const auto draft = [](mg::Composition& c) {
        c.tracks[0].notes[0].pitch = 65;
        c.tracks[0].notes[6].pitch = 80;
        mg::Note n = c.tracks[0].notes[0];
        n.id = c.allocateId();
        n.start = 480;
        n.pitch = 52;
        c.tracks[0].notes.push_back(n);
    };
    const auto back = [](mg::Composition& c) {
        std::erase_if(c.tracks[0].notes, [](const mg::Note& n) { return n.start == 480; });
        c.tracks[0].notes[0].pitch = 40;
    };
    const auto pitches = [](const mg::Composition& c) { return std::pair(c.tracks[0].notes[0].pitch, c.tracks[0].notes.size()); };
    TwoTracks f(draft);
    CHECK(f.built && f.merge(firstBar()));
    CHECK(pitches(f.songOf("main")) == std::pair(65, std::size_t(9)));
    CHECK(f.edit("main", back));
    const auto into = f.stage({}, "idea", "main");
    CHECK(into.ok() && into->clean());
    CHECK(f.merge({}, ConflictChoice::KeepCurrent, std::nullopt, "idea", "main"));
    CHECK(pitches(f.songOf("idea")) == std::pair(40, std::size_t(8)) && f.songOf("idea").tracks[0].notes[6].pitch == 80);
    const auto whole = f.stage();
    CHECK(whole.ok() && whole->clean() && whole->applied == std::vector<std::string>{noteKey(f.songOf("idea"), 0, 6)});
    CHECK(f.merge({}) && pitches(f.songOf("main")) == std::pair(40, std::size_t(8)));

    TwoTracks g(draft);
    CHECK(g.built && g.merge(firstBar()) && g.edit("main", back));
    CHECK(g.edit("idea", [](mg::Composition& c) { c.tracks[0].notes[0].pitch = 66; }));
    const std::string key = noteKey(g.songOf("idea"), 0, 0);
    const auto asked = g.stage({}, "idea", "main");
    CHECK(asked.ok() && asked->conflicts.size() == 1 && "note:" + asked->conflicts[0].identity == key);
    return 0;
}

// MG-4263 way 3: every answer of a limited merge is remembered, not only "keep current". Main's note is 71, the draft's 70, before 40.
// [planted: only "keep current" makes an item settled: the draft's 70 is asked or taken again]
int checkEveryAnswerStays() {
    for (const ConflictChoice answer : {ConflictChoice::KeepCurrent, ConflictChoice::TakeBase, ConflictChoice::Manual, ConflictChoice::TakeIncoming}) {
        TwoTracks f(
            [](mg::Composition& c) {
                c.tracks[0].notes[0].pitch = 70;
                c.tracks[0].notes[6].pitch = 80;
            },
            [](mg::Composition& c) { c.tracks[0].notes[0].pitch = 71; });
        CHECK(f.built);
        const std::string key = noteKey(f.songOf("idea"), 0, 0), restKey = noteKey(f.songOf("idea"), 0, 6);
        std::optional<MergeValue> typed;
        if (answer == ConflictChoice::Manual) {
            typed.emplace();
            typed->note = f.songOf("main").tracks[0].notes[0];
            typed->note->pitch = 73;
            typed->noteTrack = f.bass;
        }
        CHECK(f.merge(firstBar(), answer, typed));
        int stands = answer == ConflictChoice::KeepCurrent ? 71 : answer == ConflictChoice::TakeBase ? 40 : answer == ConflictChoice::Manual ? 73 : 70;
        CHECK(f.songOf("main").tracks[0].notes[0].pitch == stands);
        if (answer == ConflictChoice::TakeIncoming) {  // taken, then main goes back to its own value
            stands = 71;
            CHECK(f.edit("main", [](mg::Composition& c) { c.tracks[0].notes[0].pitch = 71; }));
        }
        const auto whole = f.stage();
        CHECK(whole.ok() && whole->clean() && whole->applied == std::vector<std::string>{restKey});
        CHECK(named(whole->decidedEarlier, key) == (answer != ConflictChoice::TakeIncoming));
        CHECK(f.merge({}) && f.songOf("main").tracks[0].notes[0].pitch == stands);
        const auto done = f.stage();
        CHECK(!done.ok() && done.error().code == "ws.merge.nothing");
        // The draft changes it once more: main has its own value, so it is asked.
        CHECK(f.edit("idea", [](mg::Composition& c) { c.tracks[0].notes[0].pitch = 68; }));
        const auto later = f.stage();
        CHECK(later.ok() && later->conflicts.size() == 1 && "note:" + later->conflicts[0].identity == key);
    }
    return 0;
}

// MG-4263 way 4: main and the draft both made a new track, so the draft's Pad has another number on main. The limited merge took it;
// main changed a note of it since. The record names it by the draft's number, so main's change stands and no track comes twice.
// [planted: the numbers of main read as those of the draft: Pad's note is asked or taken again]
int checkTrackWithTwoNumbers() {
    const auto addTrack = [](const char* name, int channel, int pitch) {
        return [name, channel, pitch](mg::Composition& c) {
            mg::Track t;
            t.id = c.allocateId();
            t.name = name;
            t.channel = channel;
            for (int k = 0; k < 2; ++k) {
                mg::Note n = c.tracks[0].notes[static_cast<std::size_t>(k)];
                n.id = c.allocateId();
                n.pitch = pitch + k;
                t.notes.push_back(n);
            }
            c.tracks.push_back(t);
        };
    };
    TwoTracks f(
        [&](mg::Composition& c) {
            addTrack("Pad", 3, 50)(c);
            c.tracks[0].notes[6].pitch = 80;
        },
        addTrack("Own", 2, 30));
    CHECK(f.built);
    const mg::StableId pad = f.songOf("idea").tracks[2].id;
    CHECK(pad == f.songOf("main").tracks[2].id);  // one number, two tracks
    CHECK(f.merge(onlyTrack(pad)));
    mg::Composition c = f.songOf("main");
    CHECK(c.tracks.size() == 4 && c.tracks[2].name == "Own" && c.tracks[3].name == "Pad" && c.tracks[3].id != pad);
    CHECK(f.edit("main", [](mg::Composition& m) {
        m.tracks[3].notes[0].pitch = 55;
        m.tracks[3].notes.pop_back();
        m.tracks[3].name = "Warm pad";
    }));
    const auto whole = f.stage();
    CHECK(whole.ok() && whole->clean() && whole->applied == std::vector<std::string>{noteKey(f.songOf("idea"), 0, 6)});
    CHECK(f.merge({}));
    c = f.songOf("main");
    CHECK(c.tracks.size() == 4 && c.tracks[3].name == "Warm pad" && c.tracks[3].notes.size() == 1 && c.tracks[3].notes[0].pitch == 55);
    CHECK(c.tracks[2].name == "Own" && c.tracks[2].notes[0].pitch == 30);

    // The draft makes one more track, and it gets the number that Pad has on main. A second merge of Pad does not take it: it is named
    // and comes with the whole draft.
    TwoTracks g(addTrack("Pad", 3, 50), addTrack("Own", 2, 30));
    CHECK(g.built && g.merge(onlyTrack(pad)) && g.songOf("main").tracks.size() == 4);
    const mg::StableId padOnMain = g.songOf("main").tracks[3].id;
    CHECK(g.edit("idea", [&](mg::Composition& m) {
        m.tracks[2].notes[0].pitch = 57;
        m.nextId = std::max(m.nextId, padOnMain);
        addTrack("Strings", 4, 70)(m);
        m.tracks[3].id = padOnMain;
    }));
    const auto part = g.stage(onlyTrack(pad));
    CHECK(part.ok() && part->clean() && part->applied.size() == 1 && part->partial() && part->rest.size() == 3);  // the track and its two notes
    CHECK(g.merge(onlyTrack(pad)) && g.songOf("main").tracks.size() == 4 && g.songOf("main").tracks[3].notes[0].pitch == 57);
    CHECK(g.merge({}));
    c = g.songOf("main");
    CHECK(c.tracks.size() == 5 && c.tracks[4].name == "Strings" && c.tracks[4].notes.size() == 2 && c.tracks[3].name == "Pad");
    return 0;
}

// MG-4263 way 7 (AC-3): a merge of the whole draft is finished, whatever the answer was and when the draft also set a lock.
// [planted: a complete merge does not say that it is complete: the note is asked or taken again]
int checkFinishedIsFinished() {
    for (const bool lock : {false, true})
        for (const ConflictChoice answer : {ConflictChoice::KeepCurrent, ConflictChoice::TakeIncoming, ConflictChoice::TakeBase, ConflictChoice::Manual}) {
            TwoTracks f(
                [&](mg::Composition& c) {
                    c.tracks[0].notes[0].pitch = 70;
                    c.tracks[0].notes[6].pitch = 80;
                    c.tracks[0].notes[6].locked = lock;
                    c.tracks[1].locked = lock;
                },
                [](mg::Composition& c) { c.tracks[0].notes[0].pitch = 71; });
            CHECK(f.built);
            std::optional<MergeValue> typed;
            if (answer == ConflictChoice::Manual) {
                typed.emplace();
                typed->note = f.songOf("main").tracks[0].notes[0];
                typed->note->pitch = 73;
                typed->noteTrack = f.bass;
            }
            CHECK(f.merge({}, answer, typed));
            CHECK(f.songOf("main").tracks[0].notes[6].pitch == 80);
            const auto again = f.stage();
            CHECK(!again.ok() && again.error().code == "ws.merge.nothing");
            CHECK(f.leftInDraft().empty());
        }
    return 0;
}

// MG-4263: what an older song says. A limited merge written before the records has its scope and the numbers only, or also the old list
// of kept items; the record is worked out from the versions of that merge. A song that went through a project file is in the same place.
// [planted: a limited merge without a record is not worked out again: the note that main set back is taken]
int checkMergeWithoutRecord() {
    const auto draft = [](mg::Composition& c) {
        c.tracks[0].notes[0].pitch = 70;
        c.tracks[0].notes[6].pitch = 80;
    };
    {
        TwoTracks f(draft);
        CHECK(f.built && f.mergeWithoutRecord(firstBar()));
        CHECK(f.songOf("main").metadata.count(kMergeDecidedKey) == 0 && f.songOf("main").tracks[0].notes[0].pitch == 70);
        CHECK(f.edit("main", [](mg::Composition& c) { c.tracks[0].notes[0].pitch = 40; }));
        const auto whole = f.stage();
        CHECK(whole.ok() && whole->clean() && whole->applied == std::vector<std::string>{noteKey(f.songOf("idea"), 0, 6)});
    }
    for (const bool oldList : {false, true}) {
        TwoTracks f(draft, [](mg::Composition& c) { c.tracks[0].notes[0].pitch = 71; });
        CHECK(f.built && f.merge(firstBar(), ConflictChoice::KeepCurrent));
        const std::string key = noteKey(f.songOf("idea"), 0, 0), version = f.svc->snapshot("idea")->revision.id.str();
        CHECK(f.edit("main", [&](mg::Composition& c) {
            c.metadata.erase(kMergeDecidedKey);
            if (oldList) c.metadata[kMergeDecidedKey] = "{\"" + version + "\":{\"" + key + "\":\"" + std::string(64, 'a') + "\"}}";
            c.title = "Through a file";
        }));
        const auto whole = f.stage();
        CHECK(whole.ok() && whole->clean() && whole->applied == std::vector<std::string>{noteKey(f.songOf("idea"), 0, 6)});
        CHECK(!oldList || named(whole->decidedEarlier, key));
    }
    {
        // The song's version before that merge can't be read any more: nobody can tell what the merge took, so it is named.
        TwoTracks f(draft, [](mg::Composition& c) { c.tracks[1].notes[3].pitch = 91; });
        CHECK(f.built);
        const std::string before = f.svc->snapshot("main")->revision.scoreHash;
        CHECK(f.mergeWithoutRecord(firstBar()));
        const std::string merge = f.svc->snapshot("main")->revision.id.str();
        CHECK(f.stage().ok() && f.stage()->unclear.empty());
        CHECK(f.store.corruptBlobForTest(before, "not the music"));
        const auto whole = f.stage();
        CHECK(whole.ok());
        const StagedMerge::EarlierItem unreadable{"version:" + merge, "unreadable", merge};
        CHECK(std::find(whole->unclear.begin(), whole->unclear.end(), unreadable) != whole->unclear.end());
        CHECK(std::any_of(whole->leftOut.begin(), whole->leftOut.end(), [&](const MergeLeftOut& l) { return l.part == unreadable.item && l.reason == "unclear"; }));
    }
    return 0;
}

// MG-4263 (FR-002, FR-003, FR-007): both songs add a note, so main's note gets another number in the draft when main is merged into it, and
// from then on one number means two notes. A complete merge afterwards is finished. A limited merge by an older program (two parents, no
// record) keeps the rest of the draft and leaves main's own notes alone.
// [planted: older merges are compared by the plain numbers: the finished merge is offered again]
int checkOneNumberTwoNotes() {
    const auto addNote = [](mg::Composition& c, mg::Tick start, int pitch) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = start;
        n.duration = 200;
        n.pitch = pitch;
        c.tracks[0].notes.push_back(n);
    };
    const auto pitchAt = [](const mg::Composition& c, mg::Tick start) {
        int pitch = 0;
        for (const auto& n : c.tracks[0].notes)
            if (n.start == start) pitch = pitch ? -1 : n.pitch;  // -1: twice
        return pitch;
    };
    for (const bool older : {false, true}) {
        TwoTracks f([&](mg::Composition& c) { addNote(c, 480, 71); }, [&](mg::Composition& c) { addNote(c, 4320, 72); });
        CHECK(f.built && f.merge({}, ConflictChoice::KeepCurrent, std::nullopt, "idea", "main"));
        CHECK(pitchAt(f.songOf("idea"), 480) == 71 && pitchAt(f.songOf("idea"), 4320) == 72);
        if (older) {
            CHECK(f.edit("idea", [](mg::Composition& c) { c.tracks[1].notes[6].pitch = 80; }));
            const std::string rest = noteKey(f.songOf("idea"), 1, 6);
            const auto part = f.stage(onlyTrack(f.bass));
            CHECK(part.ok() && part->clean() && part->partial());
            auto person = DocumentBridge::attach(*f.svc).take();
            CHECK(person.merge(part->proposed, part->currentToken, {part->incomingRevision}, "older program", part->target.id, "merge").ok());
            CHECK(f.edit("main", [&](mg::Composition& c) {
                for (auto& n : c.tracks[0].notes)
                    if (n.start == 480 || n.start == 4320) n.pitch += 10;
            }));
            const auto whole = f.stage();
            CHECK(whole.ok() && whole->clean() && whole->applied == std::vector<std::string>{rest});
            CHECK(whole->earlierPartial.size() == 1 && whole->earlierPartial[0].item == rest);
            // The draft changes both notes too: two questions, each about its own note.
            CHECK(f.edit("idea", [&](mg::Composition& c) {
                for (auto& n : c.tracks[0].notes)
                    if (n.start == 480 || n.start == 4320) n.pitch += 20;
            }));
            const auto asked = f.stage();
            CHECK(asked.ok() && asked->conflicts.size() == 2);
            for (const auto& c : asked->conflicts)
                CHECK(c.base.note && c.current.note && c.incoming.note && c.base.note->start == c.current.note->start && c.base.note->start == c.incoming.note->start &&
                      c.current.note->pitch == c.base.note->pitch + 10 && c.incoming.note->pitch == c.base.note->pitch + 20);
        } else {
            CHECK(f.edit("main", [](mg::Composition& c) { std::erase_if(c.tracks[0].notes, [](const mg::Note& n) { return n.start == 4320; }); }));
        }
        CHECK(f.merge({}));
        const mg::Composition end = f.songOf("main");
        CHECK(pitchAt(end, 480) == (older ? 81 : 71) && pitchAt(end, 4320) == (older ? 82 : 0));
        const auto again = f.stage();
        CHECK(!again.ok() && again.error().code == "ws.merge.nothing");
    }
    return 0;
}

// MG-4263 (FR-010): a merge of the whole draft while a track of main is locked. What the lock keeps out is no decision: it stays in the
// draft and is named, and after unlocking the next merge brings it and nothing else. Also when the song lost its record of the merge, and
// when an older program wrote it with two parents.
// [planted: a merge with a locked item counts as complete: after unlocking there is "nothing to merge" and the change is lost]
int checkLockedInWholeMerge() {
    enum class Written { Now, RecordLost, OlderProgram };
    for (const Written written : {Written::Now, Written::RecordLost, Written::OlderProgram}) {
        TwoTracks f(
            [](mg::Composition& c) {
                c.tracks[0].notes[0].pitch = 70;
                c.tracks[1].notes[6].pitch = 80;
            },
            [](mg::Composition& c) { c.tracks[1].locked = true; });
        CHECK(f.built);
        const std::string locked = noteKey(f.songOf("idea"), 1, 6), taken = noteKey(f.songOf("idea"), 0, 0);
        const int kept = f.songOf("main").tracks[1].notes[6].pitch;
        if (written == Written::OlderProgram) {
            const auto staged = f.stage();
            CHECK(staged.ok() && staged->conflicts.size() == 1);
            const auto answered = resolveConflicts(staged.value(), {ConflictResolution{locked, ConflictChoice::KeepCurrent, std::nullopt}});
            CHECK(answered.ok());
            auto person = DocumentBridge::attach(*f.svc).take();
            CHECK(person.merge(answered->proposed, answered->currentToken, {answered->incomingRevision}, "older program", answered->target.id, "merge").ok());
        } else {
            CHECK(f.merge({}));
            CHECK(f.svc->snapshot("main")->revision.parents.size() == 1);
        }
        CHECK(f.songOf("main").tracks[0].notes[0].pitch == 70 && f.songOf("main").tracks[1].notes[6].pitch == kept);
        CHECK(f.leftInDraft() == std::vector<std::string>{locked});  // the cleanup doesn't offer the draft
        if (written == Written::RecordLost)
            CHECK(f.edit("main", [](mg::Composition& c) {
                c.metadata.erase(kMergeDecidedKey);
                c.title = "Through a file";
            }));
        CHECK(f.edit("main", [](mg::Composition& c) { c.tracks[0].notes[0].pitch = 40; }));  // main's own later change stands
        const auto still = f.stage();
        CHECK(still.ok() && still->applied.empty() && still->conflicts.size() == 1 && still->conflicts[0].reason == "locked");
        CHECK(f.edit("main", [](mg::Composition& c) { c.tracks[1].locked = false; }));
        const auto open = f.stage();
        CHECK(open.ok() && open->clean() && !open->partial() && open->applied == std::vector<std::string>{locked});
        CHECK(!has(open->applied, taken) && f.merge({}));
        CHECK(f.songOf("main").tracks[1].notes[6].pitch == 80 && f.songOf("main").tracks[0].notes[0].pitch == 40);
        const auto again = f.stage();
        CHECK(!again.ok() && again.error().code == "ws.merge.nothing");
    }
    // The key can't be asked, only named; a locked section keeps it out as well, and it comes after unlocking.
    TwoTracks f([](mg::Composition& c) { c.tracks[0].notes[7].pitch = 70; },  // after the section
                [](mg::Composition& c) {
                    mg::Section verse;
                    verse.label = "Verse";
                    verse.type = "verse";
                    verse.bars = 2;
                    c.sections.push_back(verse);
                });
    CHECK(f.built && f.merge({}, ConflictChoice::KeepCurrent, std::nullopt, "idea", "main") && f.songOf("idea").sections.size() == 1);
    CHECK(f.edit("idea", [](mg::Composition& c) { c.key.tonic = 2; }));
    CHECK(f.edit("main", [](mg::Composition& c) { c.sections[0].locked = true; }));
    const auto staged = f.stage();
    CHECK(staged.ok() && staged->clean() && staged->rest == std::vector<std::string>{"key"});
    CHECK(f.merge({}) && f.songOf("main").key.tonic != 2);
    CHECK(f.edit("main", [](mg::Composition& c) { c.sections[0].locked = false; }));
    const auto open = f.stage();
    CHECK(open.ok() && open->clean() && open->applied == std::vector<std::string>{"key"});
    CHECK(f.merge({}) && f.songOf("main").key.tonic == 2);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4263_merge_rest_core_check) {
    int fails = 0;
    fails += checkRestBack();
    fails += checkChangedSinceIsAsked();
    fails += checkUnclearIsAsked();
    fails += checkDecidedStays();
    fails += checkTakenStaysTaken();
    fails += checkOldChain();
    fails += checkOldNewNotes();
    fails += checkRemovedKept();
    fails += checkDecidedOnlyLeft();
    fails += checkPromotionRemembers();
    fails += checkMainIntoDraftKeepsRest();
    fails += checkLaterBranchNotAsked();
    fails += checkUndoneMergeBringsAll();
    fails += checkLeftAgainIsDecided();
    fails += checkLockedRest();
    fails += checkPlainRecord();
    fails += checkMixedChain();
    fails += checkSecondMergeUndone(false);
    fails += checkSecondMergeUndone(true);
    fails += checkSetBackThroughTheDraft();
    fails += checkEveryAnswerStays();
    fails += checkTrackWithTwoNumbers();
    fails += checkFinishedIsFinished();
    fails += checkMergeWithoutRecord();
    fails += checkOneNumberTwoNotes();
    fails += checkLockedInWholeMerge();
    if (fails) {
        std::fprintf(stderr, "merge_rest_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("merge_rest_check: OK\n");
    return 0;
}
