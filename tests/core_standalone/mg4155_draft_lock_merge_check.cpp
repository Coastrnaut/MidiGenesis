// MG-4155: a draft that locks a track, note, chord or section can be merged. A merge never sets or clears a lock; it gives each item the
// current version's flag, merges the rest of the item and names each lock it leaves out (lock:<kind>:<identity>, lock_not_merged), so
// the preview and the apply agree. A lock of the target still protects its notes. The doors: runMergeAction (midigenesis_ws merge and
// studio branch merge), stageMerge + commitMerge on the person's DocumentBridge (the studio window) and a promotion.
// Contract: specs/4155-mg-4155-draft-lock-can-be-merged/contracts/lock-left-out.md. Qt-free: links only mg_core. Planted versions only.
// Planted fault PF-1 ("today's preview"): the staged merge with the draft's lock put back into it is clean in the preview and refused
// at apply; agreesWithApply must report that.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::Json;
using mg::Status;
using mg::StableId;

Composition song() {
    Composition c;
    c.title = "Locks";
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
        t.channel = k;
        for (int i = 0; i < 8; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 1920;
            n.duration = 480;
            n.pitch = 40 + 24 * k + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    for (int i = 0; i < 2; ++i) {
        mg::Section s;
        s.label = i == 0 ? "verse" : "chorus";
        s.type = s.label;
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    mg::ChordEvent ch;
    ch.start = 0;
    ch.duration = 1920;
    ch.symbol = "C";
    ch.root = 0;
    ch.pitchClasses = {0, 4, 7};
    c.chords.push_back(ch);
    return c;
}
RevisionEnvelope env(const Composition& c) { return envelopeFromScore(c).take(); }

bool commitOn(WorkspaceService& svc, const std::string& branch, const Composition& c, ChangeKind kind) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(c).value();
    r.kind = kind;
    r.reason = "fixture";
    auto done = svc.commit(r, Actor::user());
    if (!done.ok()) std::fprintf(stderr, "fixture commit refused: %s %s\n", done.error().code.c_str(), done.error().message.c_str());
    return done.ok();
}

std::string reasonOf(const StagedMerge& s, const std::string& part) {
    for (const auto& l : s.leftOut)
        if (l.part == part) return l.reason;
    return "";
}
std::size_t namedLocks(const StagedMerge& s) {
    return static_cast<std::size_t>(std::count_if(s.leftOut.begin(), s.leftOut.end(), [](const MergeLeftOut& l) { return l.part.rfind("lock:", 0) == 0; }));
}
bool hasLeftOut(const Json& report, const std::string& part, const std::string& reason) {
    for (const auto& l : report["left_out"].asArray())
        if (l["part"].asString() == part && l["reason"].asString() == reason) return true;
    return false;
}

// The fixture: main has Bass and Lead; on the person's draft the Bass is locked (lock_change) and then a Lead note is raised.
struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    StableId bass = 0, leadNote = 0;
    bool built = false;
    Fixture() {
        svc.emplace(WorkspaceService::create(store, "locks").take());
        Composition c = song();
        bass = c.tracks[0].id;
        leadNote = c.tracks[1].notes[3].id;
        if (!commitOn(*svc, "main", c, ChangeKind::ManualEdit)) return;
        if (!svc->createBranch("draft", BranchKind::Draft, "main", Actor::user()).ok()) return;
        Composition locked = svc->snapshot("draft").take().envelope.score;
        locked.tracks[0].locked = true;
        if (!commitOn(*svc, "draft", locked, ChangeKind::LockChange)) return;
        Composition edited = locked;
        edited.tracks[1].notes[3].pitch += 2;
        built = commitOn(*svc, "draft", edited, ChangeKind::ManualEdit);
    }
};

// Whether a staged merge that the preview shows as clean is also stored by the commit (on a copy of the store state: the check runs
// the commit and reports its code). Used for the real merge and for the planted one.
std::string applyOutcome(WorkspaceService& svc, const StagedMerge& staged) {
    if (!staged.clean()) return "conflicts";
    auto person = DocumentBridge::attach(svc, staged.target.name);
    if (!person.ok()) return person.error().code;
    auto done = commitMerge(person.value(), staged, "merge draft");
    return done.ok() ? "stored" : done.error().code;
}

// AC-1 with PF-1, then the stored version.
int checkPreviewAgrees() {
    // PF-1: today's merge, i.e. the staged merge with the draft's lock put back, is clean in the preview but refused at apply.
    {
        Fixture f;
        CHECK(f.built);
        auto staged = stageMerge(*f.svc, "main", "draft", {});
        CHECK(staged.ok() && staged->clean());
        StagedMerge planted = staged.value();
        for (auto& t : planted.proposed.score.tracks)
            if (t.id == f.bass) t.locked = true;
        planted.proposed.locks = mg::orch::lockSummaryOf(planted.proposed.score);
        const std::string got = applyOutcome(*f.svc, planted);
        CHECK(got == "ws.service.locked");
        std::printf("PF-1 today's preview: clean preview, apply refused with %s (caught)\n", got.c_str());
    }
    Fixture f;
    CHECK(f.built);
    MergeActionRequest req;
    req.into = "main";
    req.from = "draft";
    const auto preview = runMergeAction(*f.svc, req);
    CHECK(preview.ok() && preview.report.has_value());
    CHECK((*preview.report)["conflicts"].asArray().empty());
    CHECK(hasLeftOut(*preview.report, "lock:track:" + std::to_string(f.bass), "lock_not_merged"));
    req.apply = true;
    req.baseToken = (*preview.report)["target"]["token"].asString();
    req.label = "merge draft";
    const auto applied = runMergeAction(*f.svc, req);
    if (!applied.ok()) std::fprintf(stderr, "apply refused: %s %s\n", applied.error->code.c_str(), applied.error->message.c_str());
    CHECK(applied.ok() && applied.committed.has_value());
    const Composition merged = f.svc->snapshot("main").take().envelope.score;
    CHECK(!merged.tracks[0].locked);
    CHECK(merged.tracks[1].notes[3].id == f.leadNote && merged.tracks[1].notes[3].pitch == song().tracks[1].notes[3].pitch + 2);
    std::printf("AC-1: clean preview, then stored; the bass stays unlocked and the lead note came\n");
    return 0;
}

// AC-2 on mergeEnvelopes: every lock kind, unlock, new locked note, the same lock on both sides, a lock-only draft.
int checkNamed() {
    const Composition base = song();
    Composition inc = base;
    inc.tracks[1].notes[1].locked = true;
    inc.tracks[1].notes[1].pitch += 1;  // the note's other change still comes
    inc.chords[0].locked = true;
    inc.sections[1].locked = true;
    inc.tracks[0].locked = true;
    mg::Note added;
    added.id = inc.allocateId();
    added.start = 960;
    added.duration = 240;
    added.pitch = 50;
    added.locked = true;
    inc.tracks[0].notes.insert(inc.tracks[0].notes.begin() + 1, added);
    const RevisionEnvelope b = env(base);
    const auto s = mergeEnvelopes(&b, env(base), env(inc), {});
    CHECK(s.ok() && s->conflicts.empty());
    const Composition& m = s->proposed.score;
    CHECK(reasonOf(s.value(), "lock:track:" + std::to_string(base.tracks[0].id)) == "lock_not_merged");
    CHECK(reasonOf(s.value(), "lock:note:" + std::to_string(base.tracks[1].notes[1].id)) == "lock_not_merged");
    CHECK(reasonOf(s.value(), "lock:chord:0") == "lock_not_merged");
    CHECK(reasonOf(s.value(), "lock:section:4") == "lock_not_merged");
    CHECK(namedLocks(s.value()) == 5);  // the four kinds and the new note
    CHECK(!m.tracks[0].locked && !m.chords[0].locked && !m.sections[1].locked);
    CHECK(m.tracks[1].notes[1].pitch == base.tracks[1].notes[1].pitch + 1 && !m.tracks[1].notes[1].locked);
    bool newNote = false;
    for (const auto& n : m.tracks[0].notes)
        if (n.start == 960 && n.pitch == 50) newNote = !n.locked;
    CHECK(newNote);
    CHECK(s->proposed.locks.tracks.empty() && s->proposed.locks.notes.empty() && s->proposed.locks.chords.empty() && s->proposed.locks.sections.empty());

    // The draft unlocks a track that the song (and the common version) has locked: the lock stays and is named; a note change of that
    // track is still a "locked" conflict.
    Composition lockedBase = base;
    lockedBase.tracks[0].locked = true;
    Composition unlock = lockedBase;
    unlock.tracks[0].locked = false;
    const RevisionEnvelope lb = env(lockedBase);
    const auto u = mergeEnvelopes(&lb, env(lockedBase), env(unlock), {});
    CHECK(u.ok() && u->conflicts.empty() && u->proposed.score.tracks[0].locked);
    CHECK(reasonOf(u.value(), "lock:track:" + std::to_string(base.tracks[0].id)) == "lock_not_merged");
    unlock.tracks[0].notes[2].pitch += 3;
    const auto un = mergeEnvelopes(&lb, env(lockedBase), env(unlock), {});
    CHECK(un.ok() && un->conflicts.size() == 1 && un->conflicts[0].reason == "locked");

    // Both versions locked the same track: nothing new, nothing named.
    Composition both = base;
    both.tracks[0].locked = true;
    const auto same = mergeEnvelopes(&b, env(both), env(both), {});
    CHECK(same.ok() && namedLocks(same.value()) == 0);
    // The song locked it, the draft has the common flag: nothing named, the song's lock stays.
    const auto kept = mergeEnvelopes(&b, env(both), env(base), {});
    CHECK(kept.ok() && namedLocks(kept.value()) == 0 && kept->proposed.score.tracks[0].locked);
    // A lock-only draft: nothing taken, the lock named.
    const auto only = mergeEnvelopes(&b, env(base), env(both), {});
    CHECK(only.ok() && only->applied.empty() && namedLocks(only.value()) == 1 && !only->proposed.score.tracks[0].locked);
    std::printf("AC-2: five locks named, every other change taken; unlock, same lock and lock-only cases as specified\n");
    return 0;
}

// T011/T013 (FR-002, the answer clause): an answer to a conflict comes with the song's lock flag. The common version has a Lead
// note locked; the song unlocked it; the draft unlocked it too, raised it and raised another note. The note is a both_changed
// conflict. Both answers that bring a value from elsewhere, "take the draft's" (T011) and "take the common version's" (T013, found
// by the reader: the common value carries the common lock), are stored through the studio window's commit, and the note stays
// unlocked. Planted fault PF-2: the answer with the common version's flag (what keepLocksOfCommon and resolveConflicts did before) is
// refused at apply.
int checkAnswerKeepsSongFlag() {
    for (const ConflictChoice choice : {ConflictChoice::TakeIncoming, ConflictChoice::TakeBase}) {
        const bool incoming = choice == ConflictChoice::TakeIncoming;
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "answer flag").take();
        Composition c = song();
        const StableId note = c.tracks[1].notes[2].id;
        CHECK(commitOn(svc, "main", c, ChangeKind::ManualEdit));
        c.tracks[1].notes[2].locked = true;
        CHECK(commitOn(svc, "main", c, ChangeKind::LockChange));
        CHECK(svc.createBranch("draft", BranchKind::Draft, "main", Actor::user()).ok());
        c.tracks[1].notes[2].locked = false;
        CHECK(commitOn(svc, "main", c, ChangeKind::LockChange));
        CHECK(commitOn(svc, "draft", c, ChangeKind::LockChange));
        Composition raised = c;
        raised.tracks[1].notes[2].pitch += 1;
        raised.tracks[1].notes[5].pitch += 1;  // so the merge takes something whichever answer is given
        CHECK(commitOn(svc, "draft", raised, ChangeKind::ManualEdit));
        auto staged = stageMerge(svc, "main", "draft", {});
        CHECK(staged.ok());
        const auto rows = conflictRows(staged.value());
        CHECK(rows.size() == 1 && rows[0].key == "note:" + std::to_string(note));
        CHECK(std::find(rows[0].options.begin(), rows[0].options.end(), choice) != rows[0].options.end());
        auto resolved = resolveConflicts(staged.value(), {ConflictResolution{rows[0].key, choice, std::nullopt}});
        if (!resolved.ok()) std::fprintf(stderr, "answer refused: %s %s\n", resolved.error().code.c_str(), resolved.error().message.c_str());
        CHECK(resolved.ok() && resolved->clean());
        {
            StagedMerge planted = resolved.value();
            for (auto& t : planted.proposed.score.tracks)
                for (auto& n : t.notes)
                    if (n.id == note) n.locked = true;
            planted.proposed.locks = mg::orch::lockSummaryOf(planted.proposed.score);
            const std::string got = applyOutcome(svc, planted);
            CHECK(got != "stored");
            std::printf("PF-2 %s with the common flag: apply refused with %s (caught)\n", incoming ? "take_incoming" : "take_base", got.c_str());
        }
        const std::string got = applyOutcome(svc, resolved.value());
        if (got != "stored") std::fprintf(stderr, "%s: apply gave %s\n", incoming ? "take_incoming" : "take_base", got.c_str());
        CHECK(got == "stored");
        const Composition merged = svc.snapshot("main").take().envelope.score;
        CHECK(merged.tracks[1].notes[2].id == note && !merged.tracks[1].notes[2].locked);
        CHECK(merged.tracks[1].notes[2].pitch == c.tracks[1].notes[2].pitch + (incoming ? 1 : 0));
        CHECK(merged.tracks[1].notes[5].pitch == c.tracks[1].notes[5].pitch + 1);
        std::printf("%s: the answer is stored with the song's lock flag (unlocked)\n", incoming ? "T011 take_incoming" : "T013 take_base");
    }
    return 0;
}

// A lock-only draft through the action: never refused with ws.service.locked.
int checkLockOnly() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "lock only").take();
    CHECK(commitOn(svc, "main", song(), ChangeKind::ManualEdit));
    CHECK(svc.createBranch("draft", BranchKind::Draft, "main", Actor::user()).ok());
    Composition locked = svc.snapshot("draft").take().envelope.score;
    locked.tracks[0].locked = true;
    CHECK(commitOn(svc, "draft", locked, ChangeKind::LockChange));
    MergeActionRequest req;
    req.into = "main";
    req.from = "draft";
    req.apply = true;
    req.baseToken = svc.snapshot("main").take().token.str();
    req.label = "merge lock only";
    const auto out = runMergeAction(svc, req);
    CHECK(out.ok() || out.error->code != "ws.service.locked");
    CHECK(!svc.snapshot("main").take().envelope.score.tracks[0].locked);
    std::printf("lock-only draft: %s\n", out.ok() ? "stored" : out.error->code.c_str());
    return 0;
}

// AC-3: the same version through each door.
int checkDoors() {
    std::string action, window, promoted;
    Composition actionScore;
    {
        Fixture f;
        CHECK(f.built);
        MergeActionRequest req;
        req.into = "main";
        req.from = "draft";
        req.apply = true;
        req.baseToken = f.svc->snapshot("main").take().token.str();
        req.label = "merge draft";
        const auto out = runMergeAction(*f.svc, req);
        CHECK(out.ok() && out.report.has_value());
        CHECK(hasLeftOut(*out.report, "lock:track:" + std::to_string(f.bass), "lock_not_merged"));
        action = (*out.report)["result"]["score_hash"].asString();
        actionScore = f.svc->snapshot("main").take().envelope.score;
    }
    {
        Fixture f;
        CHECK(f.built);
        auto staged = stageMerge(*f.svc, "main", "draft", {});
        CHECK(staged.ok() && staged->clean() && reasonOf(staged.value(), "lock:track:" + std::to_string(f.bass)) == "lock_not_merged");
        CHECK(applyOutcome(*f.svc, staged.value()) == "stored");
        window = f.svc->snapshot("main").take().revision.scoreHash;
    }
    {
        Fixture f;
        CHECK(f.built);
        // An assistant candidate made on the draft's head, with one more note change; promoted into main.
        auto head = f.svc->snapshot("draft").take();
        Composition cand = head.envelope.score;
        cand.tracks[1].notes[5].velocity = 70;
        auto saved = saveCandidate(*f.svc, head, "assistant/lock", env(cand), "assistant", "candidate on the draft");
        CHECK(saved.ok());
        MergeActionRequest req;
        req.promote = true;
        req.into = "main";
        req.candidate = saved->revision.str();
        req.candidateHash = saved->hash;
        req.apply = true;
        req.baseToken = f.svc->snapshot("main").take().token.str();
        req.label = "promote";
        const auto out = runMergeAction(*f.svc, req);
        if (!out.ok()) std::fprintf(stderr, "promotion refused: %s %s\n", out.error->code.c_str(), out.error->message.c_str());
        CHECK(out.ok() && out.report.has_value());
        CHECK(hasLeftOut(*out.report, "lock:track:" + std::to_string(f.bass), "lock_not_merged"));
        const Composition got = f.svc->snapshot("main").take().envelope.score;
        CHECK(!got.tracks[0].locked);
        // T012 (SC-003): the promotion stores the other doors' score plus the candidate's one velocity change.
        Composition expected = actionScore;
        expected.tracks[1].notes[5].velocity = 70;
        CHECK(got.tracks == expected.tracks && got.chords == expected.chords && got.sections == expected.sections);
        promoted = (*out.report)["result"]["score_hash"].asString();
    }
    CHECK(!action.empty() && action == window);
    CHECK(!promoted.empty());
    std::printf("AC-3: action and studio window store score %s; the promotion stores the same plus its own change and names the lock\n",
                action.c_str());
    return 0;
}

// AC-4: a lock of the target still protects its notes.
int checkTargetLock() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "target lock").take();
    CHECK(commitOn(svc, "main", song(), ChangeKind::ManualEdit));
    CHECK(svc.createBranch("draft", BranchKind::Draft, "main", Actor::user()).ok());
    Composition lockedMain = svc.snapshot("main").take().envelope.score;
    lockedMain.tracks[0].locked = true;
    CHECK(commitOn(svc, "main", lockedMain, ChangeKind::LockChange));
    Composition edit = svc.snapshot("draft").take().envelope.score;
    edit.tracks[0].notes[2].pitch += 5;
    CHECK(commitOn(svc, "draft", edit, ChangeKind::ManualEdit));
    const std::string before = svc.snapshot("main").take().revision.id.str();
    MergeActionRequest req;
    req.into = "main";
    req.from = "draft";
    const auto preview = runMergeAction(svc, req);
    CHECK(preview.report.has_value());
    bool locked = false;
    for (const auto& c : (*preview.report)["conflicts"].asArray()) locked = locked || c["reason"].asString() == "locked";
    CHECK(locked);
    req.apply = true;
    req.baseToken = svc.snapshot("main").take().token.str();
    const auto applied = runMergeAction(svc, req);
    CHECK(!applied.ok() && applied.error->code == "ws.merge.conflicts");
    CHECK(svc.snapshot("main").take().revision.id.str() == before);
    std::printf("AC-4: the target's lock still gives a locked conflict and keeps main as it was\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4155_draft_lock_merge_check) {
    if (checkPreviewAgrees()) return 1;
    if (checkNamed()) return 1;
    if (checkAnswerKeepsSongFlag()) return 1;
    if (checkLockOnly()) return 1;
    if (checkDoors()) return 1;
    if (checkTargetLock()) return 1;
    std::printf("mg4155_draft_lock_merge_check: OK\n");
    return 0;
}
