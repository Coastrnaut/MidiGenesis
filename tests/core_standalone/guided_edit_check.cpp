// Qt-free MG-2468 check (mg_core only): the person edits a waiting guided candidate and approves the edit
// (specs/2468-mg-2468-extends-mg-367-guided-mode, contracts/edited-candidate.md).
//   guided_edit_check        every case below (core.guided_edit)
//   guided_edit_check ac01   the edit-and-approve scenario only (backlog.r8_195.ac01)
//   guided_edit_check ac04   the main-token guard only (backlog.r8_195.ac04)
// Planted faults this program catches: PF-1 (an edited record cannot be approved), PF-4 (the edit is written on the
// target branch) and PF-6 (`edited_from` written on ordinary records, so their bytes and hashes change). Offline:
// scripted mock candidates, no provider, no dispatch intent, no request attempt.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <string>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/content_hash.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

// One workspace with a guided session whose task bass@s01 waits approval with one scripted mock candidate.
struct World {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<ws::DocumentBridge> person;
    std::optional<SessionService> sessions;
    std::optional<GuidedMode> guided;
    ws::SessionId sid;
    StoredCandidate cand;

    // Seeds the song (its first note locked), approves the plan and stores the candidate.
    Status init() {
        auto s = ws::WorkspaceService::create(store, "guided edit", ids);
        if (!s.ok()) return s.error();
        song.emplace(std::move(s).take());
        auto p = ws::DocumentBridge::attach(*song);
        if (!p.ok()) return p.error();
        person.emplace(std::move(p).take());
        Composition seed = mgtest::modeSong();
        seed.tracks[0].notes[0].locked = true;
        if (auto e = person->edit(seed, "seed"); !e.ok()) return e.error();
        sessions.emplace(store, ids, mgtest::StepClock{});
        guided.emplace(*song, *sessions, ids, mgtest::StepClock{});
        auto id = mgtest::createModeSession(*sessions, ws::SessionMode::Guided, "main");
        if (!id.ok()) return id.error();
        sid = id.value();
        if (auto d = guided->decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok"); !d.ok()) return d.error();
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (TaskState to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded})
                if (auto m = move(k, to, TaskActor::systemActor()); !m.ok()) return m;
        if (auto m = move("bass@s01", TaskState::Ready, TaskActor::systemActor()); !m.ok()) return m;
        if (auto m = move("bass@s01", TaskState::Running, TaskActor::agent("bass_specialist")); !m.ok()) return m;
        auto c = mgtest::produceCandidate(*song, *sessions, sid, "bass@s01", "main");
        if (!c.ok()) return c.error();
        cand = c.value();
        return move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist"));
    }
    Status move(const std::string& key, TaskState to, const TaskActor& a) {
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState next, const TaskActor& who) -> Status {
            auto r = guided->transition(t, from, n, next, who, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        return mgtest::moveTask(*sessions, sid, key, to, a, gated);
    }
    // The candidate's song with its added (off-beat) Bass note moved to `pitch`; `locked` changes the locked note instead.
    Result<Composition> edited(const StoredCandidate& from, int pitch, bool locked = false) {
        auto loaded = loadCandidate(*song, from.recordHash);
        if (!loaded.ok()) return loaded.error();
        Composition c = loaded.value().envelope.score;
        for (auto& n : c.tracks[0].notes) {
            if (locked ? n.locked : n.start % mgtest::kModeBar != 0) {
                n.pitch = pitch;
                return c;
            }
        }
        return Error{"test.missing", "no note to edit"};
    }
    TaskState bassState() { return sessions->load(sid).value().task("bass@s01")->state; }
    std::string mainToken() { return song->snapshot("main").value().token.str(); }
    // Head token of every branch that is not a candidate draft (main and the session's target branch).
    std::map<std::string, std::string> fixedHeads() {
        std::map<std::string, std::string> out;
        for (const auto& b : song->branches().value())
            if (b.kind != ws::BranchKind::Draft) out[b.name] = b.head ? b.head->str() : std::string();
        return out;
    }
};

std::string recordBytes(ws::WorkspaceService& song, const std::string& hash) {
    auto rd = song.store().read().take();
    return rd->blobs().get(hash, ws::BlobKind::Candidate).value();
}

// US1 (AC-1): edit, edit again, discard, approve; and every refusal.
int editAndApprove() {
    auto w = std::make_unique<World>();
    CHECK(w->init().ok());
    const std::string originalBytes = recordBytes(*w->song, w->cand.recordHash);
    const std::string before = w->mainToken();
    const std::size_t versions = w->song->history("main", 100).value().size();
    const ws::UtcTime at{1700000100000};

    // Only the person edits (FR-005).
    auto e45 = w->edited(w->cand, 45);
    CHECK(e45.ok());
    for (const TaskActor& a : {TaskActor::agent("bass_specialist"), TaskActor::systemActor()}) {
        auto r = storeEditedCandidate(*w->song, w->ids, a, w->cand.recordHash, e45.value(), at);
        CHECK(!r.ok() && r.error().code == "orch.guided.not_permitted");
    }
    // An edit equal to the original is the original.
    auto same = storeEditedCandidate(*w->song, w->ids, TaskActor::user(), w->cand.recordHash,
                                     loadCandidate(*w->song, w->cand.recordHash).value().envelope.score, at);
    CHECK(same.ok() && !same.value().created && same.value().recordHash == w->cand.recordHash);
    // A locked note changed: refused with the lock named; nothing stored (FR-002).
    auto lockEdit = w->edited(w->cand, 50, true);
    CHECK(lockEdit.ok());
    auto locked = storeEditedCandidate(*w->song, w->ids, TaskActor::user(), w->cand.recordHash, lockEdit.value(), at);
    CHECK(!locked.ok() && locked.error().code == "cand.edit.lock");
    // A note outside the MIDI range: refused as invalid; nothing stored.
    auto wild = w->edited(w->cand, 200);
    CHECK(wild.ok());
    auto invalid = storeEditedCandidate(*w->song, w->ids, TaskActor::user(), w->cand.recordHash, wild.value(), at);
    CHECK(!invalid.ok() && invalid.error().code == "cand.edit.invalid");
    CHECK(listCandidates(*w->song, w->cand.record.task).value().size() == 1);

    // The person's edit: a new record naming the original, the role's provenance kept, main untouched.
    auto edit = storeEditedCandidate(*w->song, w->ids, TaskActor::user(), w->cand.recordHash, e45.value(), at);
    CHECK(edit.ok() && edit.value().created);
    const CandidateRecord& er = edit.value().record;
    CHECK(er.editedFrom && *er.editedFrom == w->cand.recordHash);
    CHECK(er.task == w->cand.record.task && er.provenance == w->cand.record.provenance);
    CHECK(er.baseRevision == w->cand.record.baseRevision && er.baseToken == w->cand.record.baseToken);
    CHECK(er.candidateBranch == w->cand.record.candidateBranch && er.candidateRevision != w->cand.record.candidateRevision);
    CHECK(recordBytes(*w->song, edit.value().recordHash).find("\"edited_from\"") != std::string::npos);
    CHECK(w->mainToken() == before);
    CHECK(recordBytes(*w->song, w->cand.recordHash) == originalBytes);
    // The same edit again is the stored edit.
    auto again = storeEditedCandidate(*w->song, w->ids, TaskActor::user(), w->cand.recordHash, e45.value(), at);
    CHECK(again.ok() && !again.value().created && again.value().recordHash == edit.value().recordHash);

    // An edit of the edit names the role's original, never the first edit; discarding it rejects it (MG-509) and moves
    // no task.
    auto e47 = w->edited(edit.value(), 47);
    CHECK(e47.ok());
    auto second = storeEditedCandidate(*w->song, w->ids, TaskActor::user(), edit.value().recordHash, e47.value(), at);
    CHECK(second.ok() && second.value().created && second.value().record.editedFrom == std::optional<std::string>(w->cand.recordHash));
    CHECK(listCandidates(*w->song, w->cand.record.task).value().size() == 3);
    auto discarded = rejectCandidate(*w->song, w->ids, CandidateSelection{second.value().recordHash, second.value().record.candidateHash},
                                     "edit discarded", ws::Actor::user(), at);
    CHECK(discarded.ok() && discarded.value().rejected);
    CHECK(w->bassState() == TaskState::WaitingApproval);
    CHECK(w->mainToken() == before);
    auto ofDiscarded = storeEditedCandidate(*w->song, w->ids, TaskActor::user(), w->cand.recordHash, e47.value(), at);
    CHECK(ofDiscarded.ok() && !ofDiscarded.value().created);  // the discarded edit is still the stored one for these notes

    // Approving the edit (PF-1): main gains exactly one version, the edited content; the decision names both records.
    auto d = w->guided->decidePatch(w->sid, *w->person, edit.value().recordHash, DecisionChoice::Approve, TaskActor::user(), "fixed the note");
    CHECK(d.ok() && d.value().resultRevision.has_value());
    CHECK(d.value().candidate == edit.value().recordHash && d.value().editedFrom == w->cand.recordHash && d.value().actor == "user");
    const auto head = w->song->snapshot("main").take();
    CHECK(head.revision.envelopeHash == er.candidateHash);
    CHECK(w->song->history("main", 100).value().size() == versions + 1);
    CHECK(w->bassState() == TaskState::Succeeded);
    CHECK(recordBytes(*w->song, w->cand.recordHash) == originalBytes);
    auto st = w->guided->status(w->sid).take();
    CHECK(!st.decisions.empty() && st.decisions.back().editedFrom == w->cand.recordHash);
    // A decided task's candidates can no longer be edited.
    auto late = storeEditedCandidate(*w->song, w->ids, TaskActor::user(), w->cand.recordHash, e47.value(), at);
    CHECK(!late.ok() && late.error().code == "cand.edit.not_waiting");
    // FR-014: no provider work was ever recorded.
    for (const auto& t : w->sessions->load(w->sid).take().tasks) CHECK(!t.dispatchIntent);
    CHECK(w->store.read().take()->attemptsForSession(w->sid).take().empty());
    return 0;
}

// US1 scenario 3: an edit whose base is no longer the head is refused as stale; nothing is written, the edit is kept.
int staleEdit() {
    auto w = std::make_unique<World>();
    CHECK(w->init().ok());
    auto e45 = w->edited(w->cand, 45);
    CHECK(e45.ok());
    auto edit = storeEditedCandidate(*w->song, w->ids, TaskActor::user(), w->cand.recordHash, e45.value(), ws::UtcTime{1700000100000});
    CHECK(edit.ok());
    Composition moved = w->song->snapshot("main").value().envelope.score;
    Note extra;
    extra.id = moved.allocateId();
    extra.start = 19 * mgtest::kModeBar + mgtest::kModeBar / 2;
    extra.duration = mgtest::kModeBar / 4;
    extra.pitch = 48;
    moved.tracks[0].notes.push_back(extra);
    CHECK(w->person->edit(moved, "a person's note in the last bar").ok());
    const std::string head = w->mainToken();
    auto d = w->guided->decidePatch(w->sid, *w->person, edit.value().recordHash, DecisionChoice::Approve, TaskActor::user(), "");
    CHECK(!d.ok() && d.error().code.rfind("ws.", 0) == 0);
    CHECK(w->mainToken() == head);
    CHECK(w->bassState() == TaskState::WaitingApproval);
    CHECK(listCandidates(*w->song, w->cand.record.task).value().size() == 2);
    return 0;
}

// FR-011 and PF-6: ordinary records and decisions carry no new member and read back unchanged.
int oldRecords() {
    auto w = std::make_unique<World>();
    CHECK(w->init().ok());
    const Json j = candidateRecordToJson(w->cand.record);
    CHECK(!j.contains("edited_from"));
    CHECK(ws::contentHash(ws::BlobKind::Candidate, j.dump()) == w->cand.recordHash);
    auto back = candidateRecordFromJson(j);
    CHECK(back.ok() && !back.value().editedFrom && back.value() == w->cand.record);
    ModeDecision d;
    d.id = w->ids.next<ws::IdKind::Decision>().take();
    d.subject = DecisionSubject::Patch;
    d.actor = "user";
    d.planDigest = "p";
    d.task = w->cand.record.task;
    d.candidate = w->cand.recordHash;
    d.baseRevision = w->cand.record.baseRevision;
    CHECK(!modeDecisionToJson(d).contains("edited_from"));
    auto ev = w->ids.next<ws::IdKind::Event>().take();
    auto plain = modeDecisionFromJson(modeDecisionToJson(d), ev, ws::UtcTime{1});
    CHECK(plain.ok() && plain.value().editedFrom.empty());
    d.editedFrom = "abc";
    auto withEdit = modeDecisionFromJson(modeDecisionToJson(d), ev, ws::UtcTime{1});
    CHECK(withEdit.ok() && withEdit.value().editedFrom == "abc");
    return 0;
}

// US4 (AC-4, PF-4): ingesting three candidates, building the inbox and editing one leave main and the target branch
// exactly as they were.
int mainTokenGuard() {
    auto w = std::make_unique<World>();
    CHECK(w->init().ok());
    const auto heads = w->fixedHeads();
    const std::string token = w->mainToken();
    for (int pitch : {44, 46}) CHECK(mgtest::produceCandidate(*w->song, *w->sessions, w->sid, "bass@s01", "main", pitch).ok());
    CHECK(w->fixedHeads() == heads && w->mainToken() == token);
    CHECK(buildApprovalInbox(*w->song, *w->sessions).ok());
    CHECK(w->fixedHeads() == heads && w->mainToken() == token);
    auto e45 = w->edited(w->cand, 45);
    CHECK(e45.ok());
    CHECK(storeEditedCandidate(*w->song, w->ids, TaskActor::user(), w->cand.recordHash, e45.value(), ws::UtcTime{1700000100000}).ok());
    CHECK(buildApprovalInbox(*w->song, *w->sessions).ok());
    CHECK(w->fixedHeads() == heads && w->mainToken() == token);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(guided_edit_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int fails = 0;
    if (mode.empty() || mode == "ac01") fails += editAndApprove() + staleEdit();
    if (mode.empty()) fails += oldRecords();
    if (mode.empty() || mode == "ac04") fails += mainTokenGuard();
    if (fails) return 1;
    if (mode.empty()) std::printf("guided_edit_check: OK\n");
    else std::printf("guided_edit_check %s: OK\n", mode.c_str());
    return 0;
}
