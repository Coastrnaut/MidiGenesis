// Qt-free MG-456 inline correction check (mg_core only; every preset including core-only): a guided session's
// bass@s01 candidate is corrected with a region instruction aimed at its added note. The correction becomes a child
// candidate of the same task and base (its own draft branch), the parent record, patch and version stay byte-identical
// and approvable, one lineage link parent -> child is recorded, lineageChain returns [parent, child]; corrections
// outside the instruction, touching a locked note, outside the task's bars, empty or equal to the parent are refused
// with nothing stored; only the person requests corrections; native corrections skip locked notes; the person can
// approve the child (main becomes the child) while the parent stays loadable; everything survives reopen; nothing
// creates a provider attempt.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/inline_correction.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
StableId noteAt(const Composition& c, Tick start, int pitch) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.start == start && n.pitch == pitch) return n.id;
    return 0;
}
}  // namespace

MG_TEST_MAIN(inline_correction_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "correct", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    Composition seed = mgtest::modeSong();
    seed.tracks[0].notes[0].locked = true;  // bar 1 root is protected
    CHECK(person.edit(seed, "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
    CHECK(guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
    for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Succeeded, TaskActor::systemActor()).ok());
    }
    CHECK(move("bass@s01", TaskState::Ready, TaskActor::systemActor()).ok());
    CHECK(move("bass@s01", TaskState::Running, TaskActor::agent("bass_specialist")).ok());
    auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();
    CHECK(move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    const ws::TaskId task = parent.record.task;
    const auto parentLoaded = loadCandidate(song, parent.recordHash).take();
    const StableId added = noteAt(parentLoaded.envelope.score, 960, 43);
    CHECK(added != 0);
    const auto mainBefore = song.snapshot("main").take().token.str();

    RegionInstruction in;
    in.text = "Raise the passing tone a whole step.";
    in.fromBar = 1;
    in.toBar = 1;
    in.tracks = {"Bass"};
    in.notes = {added};
    in.role = "bass_specialist";

    // Only the person; instruction checked against the parent's music.
    CHECK(requestCorrection(song, ids, parent.recordHash, in, TaskActor::agent("bass_specialist"), ws::UtcTime{1}).error().code ==
          "orch.correction.not_permitted");
    RegionInstruction badIn = in;
    badIn.tracks = {"Cello"};
    CHECK(requestCorrection(song, ids, parent.recordHash, badIn, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.correction.instruction");
    CHECK(!requestCorrection(song, ids, std::string(64, 'e'), in, TaskActor::user(), ws::UtcTime{1}).ok());
    auto req = requestCorrection(song, ids, parent.recordHash, in, TaskActor::user(), ws::UtcTime{1700000000000});
    CHECK(req.ok() && req.value().parent == parent.recordHash && req.value().task == task);
    CHECK(correctionRequests(song, task).take().size() == 1);

    // Native correction: transpose the chosen note by +2.
    CHECK(nativeCorrectionPatch(parentLoaded.envelope.score, in, NativeCorrection{NativeCorrectionKind::Transpose, 0}).error().code ==
          "orch.correction.amount");
    auto nat = nativeCorrectionPatch(parentLoaded.envelope.score, in, NativeCorrection{NativeCorrectionKind::Transpose, 2}).take();
    CHECK(nat.patch.modify.size() == 1 && nat.patch.modify[0].id == added && nat.patch.modify[0].pitch == 45 && nat.skipped.empty());
    const CandidateProvenance prov{"bass_specialist", "offline", "native-correction:transpose", false};

    // Refusals store nothing.
    const std::size_t before = events(store);
    CHECK(storeCorrectionCandidate(song, ids, "evt_00000000-0000-7000-8000-000000000000", nat.patch, prov, ws::UtcTime{2}).error().code ==
          "orch.correction.unknown_request");
    CHECK(storeCorrectionCandidate(song, ids, req.value().id, NotePatch{}, prov, ws::UtcTime{2}).error().code == "orch.correction.noop");
    NotePatch outside;  // modifies a bar 2 note: outside the instruction
    outside.modify = {NoteModify{parentLoaded.envelope.score.tracks[0].notes[2].id, 50, std::nullopt, std::nullopt, std::nullopt}};
    CHECK(storeCorrectionCandidate(song, ids, req.value().id, outside, prov, ws::UtcTime{2}).error().code == "orch.correction.scope");
    NotePatch unchosen;  // the bar 1 root: not chosen and locked (the lock is reported first)
    unchosen.modify = {NoteModify{parentLoaded.envelope.score.tracks[0].notes[0].id, 41, std::nullopt, std::nullopt, std::nullopt}};
    CHECK(storeCorrectionCandidate(song, ids, req.value().id, unchosen, prov, ws::UtcTime{2}).error().code == "orch.correction.locked");
    NotePatch addOther;  // an addition in bar 1 on another track than the instruction's
    addOther.add = {NoteAdd{"Lead", 70, 480, 240, 90}};
    CHECK(storeCorrectionCandidate(song, ids, req.value().id, addOther, prov, ws::UtcTime{2}).error().code == "orch.correction.scope");
    CandidateProvenance wrongRole = prov;
    wrongRole.role = "melody_specialist";
    CHECK(!storeCorrectionCandidate(song, ids, req.value().id, nat.patch, wrongRole, ws::UtcTime{2}).ok());
    CHECK(events(store) == before);

    // Locked note: an open instruction over bar 1; native skips it, a manual change of it is refused.
    RegionInstruction open = in;
    open.notes.clear();
    auto req2 = requestCorrection(song, ids, parent.recordHash, open, TaskActor::user(), ws::UtcTime{1700000001000}).take();
    auto nat2 = nativeCorrectionPatch(parentLoaded.envelope.score, open, NativeCorrection{NativeCorrectionKind::Velocity, -10}).take();
    CHECK(nat2.skipped.size() == 1 && nat2.skipped[0] == parentLoaded.envelope.score.tracks[0].notes[0].id);
    CHECK(nat2.patch.modify.size() == 1 && nat2.patch.modify[0].id == added);
    // Remove and lengthen act on the unlocked in-scope notes; the length is capped at the end of bar 1 (tick 1920).
    auto rem = nativeCorrectionPatch(parentLoaded.envelope.score, open, NativeCorrection{NativeCorrectionKind::Remove, 0}).take();
    CHECK((rem.patch.remove == std::vector<StableId>{added}) && rem.skipped.size() == 1);
    auto len = nativeCorrectionPatch(parentLoaded.envelope.score, open, NativeCorrection{NativeCorrectionKind::Lengthen, 300}).take();
    CHECK(len.patch.modify.size() == 1 && len.patch.modify[0].id == added && len.patch.modify[0].duration == Tick{1920 - 960});
    CHECK(nativeCorrectionPatch(parentLoaded.envelope.score, open, NativeCorrection{NativeCorrectionKind::Lengthen, 400}).error().code ==
          "orch.correction.amount");
    auto lockedTry = storeCorrectionCandidate(song, ids, req2.id, unchosen, prov, ws::UtcTime{3});
    CHECK(!lockedTry.ok() && lockedTry.error().code == "orch.correction.locked");

    // Outside the task's bars (bass@s01 = bars 1-4) although inside a wider instruction.
    RegionInstruction wide = open;
    wide.toBar = 8;
    auto req3 = requestCorrection(song, ids, parent.recordHash, wide, TaskActor::user(), ws::UtcTime{1700000002000}).take();
    NotePatch bar6;
    bar6.add = {NoteAdd{"Bass", 47, 5 * mgtest::kModeBar, 240, 90}};
    CHECK(storeCorrectionCandidate(song, ids, req3.id, bar6, prov, ws::UtcTime{4}).error().code == "orch.correction.task_scope");

    // The child: new candidate, same task and base, own branch; parent untouched; lineage recorded.
    auto child = storeCorrectionCandidate(song, ids, req.value().id, nat.patch, prov, ws::UtcTime{1700000003000});
    CHECK(child.ok() && child.value().stored.created && child.value().parent == parent.recordHash && child.value().request == req.value().id);
    const auto& crec = child.value().stored.record;
    CHECK(child.value().stored.recordHash != parent.recordHash);
    CHECK(crec.task == task && crec.baseRevision == parent.record.baseRevision && crec.baseToken == parent.record.baseToken);
    CHECK(crec.candidateBranch != parent.record.candidateBranch && crec.candidateRevision != parent.record.candidateRevision);
    auto childLoaded = loadCandidate(song, child.value().stored.recordHash).take();
    CHECK(childLoaded.patch.add.size() == 1 && childLoaded.patch.add[0].pitch == 45 && childLoaded.patch.add[0].start == 960);
    auto parentAgain = loadCandidate(song, parent.recordHash).take();
    CHECK(parentAgain.record == parent.record && parentAgain.patch == parentLoaded.patch);
    CHECK(toJson(parentAgain.envelope.score).dump() == toJson(parentLoaded.envelope.score).dump());
    CHECK(listCandidates(song, task).take().size() == 2);
    auto links = candidateLineage(song, task).take();
    CHECK(links.size() == 1 && links[0].parent == parent.recordHash && links[0].child == child.value().stored.recordHash);
    auto chain = lineageChain(song, task, child.value().stored.recordHash).take();
    CHECK((chain == std::vector<std::string>{parent.recordHash, child.value().stored.recordHash}));
    CHECK(song.snapshot("main").take().token.str() == mainBefore);

    // The same correction again: same child, no second lineage link. Equal-to-parent correction refused.
    auto again = storeCorrectionCandidate(song, ids, req.value().id, nat.patch, prov, ws::UtcTime{1700000004000});
    CHECK(again.ok() && !again.value().stored.created && candidateLineage(song, task).take().size() == 1);
    const StableId childNote = noteAt(childLoaded.envelope.score, 960, 45);
    CHECK(childNote != 0);
    RegionInstruction onChild = in;
    onChild.notes = {childNote};
    auto req4 = requestCorrection(song, ids, child.value().stored.recordHash, onChild, TaskActor::user(), ws::UtcTime{1700000005000}).take();
    NotePatch back;
    back.modify = {NoteModify{childNote, 43, std::nullopt, std::nullopt, std::nullopt}};
    CHECK(storeCorrectionCandidate(song, ids, req4.id, back, prov, ws::UtcTime{6}).error().code == "orch.correction.noop");

    // The person approves the child; the parent stays loadable.
    auto d = guided.decidePatch(sid, person, child.value().stored.recordHash, DecisionChoice::Approve, TaskActor::user(), "the corrected one");
    CHECK(d.ok());
    CHECK(song.snapshot("main").take().revision.envelopeHash == crec.candidateHash);
    CHECK(loadCandidate(song, parent.recordHash).ok());

    // Reopen.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        CHECK(candidateLineage(reopened, task).take().size() == 1);
        CHECK(correctionRequests(reopened, task).take().size() == 4);
        CHECK(lineageChain(reopened, task, child.value().stored.recordHash).take().size() == 2);
        CHECK(store.read().take()->attemptsForSession(sid).take().empty());
    }
    // Read-only refuses new requests and corrections.
    {
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        CHECK(requestCorrection(ro, ids, parent.recordHash, in, TaskActor::user(), ws::UtcTime{7}).error().code == "ws.service.read_only");
        CHECK(storeCorrectionCandidate(ro, ids, req.value().id, nat.patch, prov, ws::UtcTime{7}).error().code == "ws.service.read_only");
        store.setReadOnly(false);
    }
    std::printf("inline_correction_check: OK\n");
    return 0;
}
