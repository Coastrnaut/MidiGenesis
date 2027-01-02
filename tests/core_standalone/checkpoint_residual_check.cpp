// MG-2454 (extends MG-343; tests backlog.r8_181.ac01..ac03): the residual of the periodic checkpoint after MG-343.
// Qt-free; links only mg_core; memory workspaces, injected clocks; no provider, nothing sent.
//   ac01  the recovery scan reports the saved score's time (head) apart from the draft's checkpoint time, with the age
//         class newer / older / same and whole seconds; no checkpoint: no draft time (the old route, condition and
//         reasons as before). Planted `planted-no-draft-time` (MG-343 as passed: the draft time cleared) is rejected.
//   ac02  every draft key of the latest checkpoint is listed with that checkpoint's id and time (keys only, never the
//         text); a checkpoint without drafts hides nothing. Planted `planted-no-item-time` (items without id and time)
//         is rejected.
//   ac03  the person's resume of a paused or pausing session writes a stage checkpoint at once, carrying the latest
//         drafts forward; it is the branch's latest checkpoint and named in the report; refused resumes (not the person,
//         running, read-only) write none. Planted `planted-no-resume-checkpoint` (the MG-370 resume sequence without the
//         checkpoint) is rejected.
// Prints "checkpoint_residual_check: OK" only when the feature passes and the planted case is rejected.
#include "mg_test_main.h"

#include <cstdio>
#include <cstring>
#include <optional>
#include <string>

#include "midigenesis/orchestration/pause_resume.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "session_mode_fixture.h"
#include "raw_checkpoint.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
using mg::orch::PauseControl;
using mg::orch::TaskActor;
using mg::orch::TaskState;

struct Song {
    MemoryWorkspaceStore store;
    std::int64_t now = 1'800'000'000'000;
    std::optional<WorkspaceService> svc;
    Song() {
        auto s = WorkspaceService::create(store, "residual", processIdGenerator(), [this] { return UtcTime{now}; });
        if (s.ok()) svc.emplace(std::move(s).take());
    }
    Status edit(int pitch) {
        auto snap = svc->snapshot("main");
        if (!snap.ok()) return snap.error();
        Composition c = snap->envelope.score;
        if (c.tracks.empty()) {
            Track t;
            t.id = c.allocateId();
            t.name = "Keys";
            c.tracks.push_back(t);
        }
        Note n;
        n.id = c.allocateId();
        n.start = static_cast<Tick>(c.tracks[0].notes.size()) * 480;
        n.duration = 240;
        n.pitch = pitch;
        c.tracks[0].notes.push_back(n);
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = snap->token.str();
        auto env = envelopeFromScore(c);
        if (!env.ok()) return env.error();
        r.proposed = std::move(env).take();
        r.kind = ChangeKind::ManualEdit;
        r.reason = "edit";
        auto done = svc->commit(r, Actor::user());
        if (!done.ok()) return done.error();
        return okStatus();
    }
};

// The ac01 assertions: head time, draft time and age as a direct comparison of the stored times gives them.
bool ageOk(const RecoveryScan& s, DraftAgeClass cls, std::int64_t seconds, UtcTime draftTime) {
    return s.draftAge && s.draftAge->cls == cls && s.draftAge->seconds == seconds && s.draftAge->draftTime == draftTime &&
           s.headTime == s.head.revision.createdAt;
}

int ac01() {
    // Newer: head at T1, draft at T1 + 30 s.
    Song a;
    CHECK(a.svc.has_value());
    a.now += 1000;
    CHECK(a.edit(60).ok());
    const UtcTime t1{a.now};
    a.now += 30'000;
    CHECK(a.svc->checkpoint("main", CheckpointReason::Timer, std::nullopt, Actor::user()).ok());
    auto newer = scanRecovery(*a.svc);
    CHECK(newer.ok());
    CHECK(newer->headTime == t1);
    CHECK(ageOk(newer.value(), DraftAgeClass::Newer, 30, UtcTime{t1.ms + 30'000}));
    CHECK(draftAgeClassName(newer->draftAge->cls) == "newer");
    // Planted MG-343-as-passed: the draft time cleared; the same assertions must reject it.
    RecoveryScan planted = newer.value();
    planted.draftAge.reset();
    CHECK(!ageOk(planted, DraftAgeClass::Newer, 30, UtcTime{t1.ms + 30'000}));
    // Older: versions stored 10.5 s after the checkpoint (truncated toward zero: -10).
    a.now += 10'500;
    CHECK(a.edit(62).ok());
    auto older = scanRecovery(*a.svc);
    CHECK(older.ok());
    CHECK(ageOk(older.value(), DraftAgeClass::Older, -10, UtcTime{t1.ms + 30'000}));
    // Same second.
    a.now += 400;
    CHECK(a.svc->checkpoint("main", CheckpointReason::Timer, std::nullopt, Actor::user()).ok());
    auto same = scanRecovery(*a.svc);
    CHECK(same.ok());
    CHECK(ageOk(same.value(), DraftAgeClass::Same, 0, UtcTime{a.now}));
    // No checkpoint: the old route.
    Song b;
    CHECK(b.svc.has_value());
    b.now += 1000;
    CHECK(b.edit(64).ok());
    auto none = scanRecovery(*b.svc);
    CHECK(none.ok());
    CHECK(!none->draftAge.has_value());
    CHECK(none->restoredItems.empty());
    CHECK(none->headTime == UtcTime{b.now});
    CHECK(none->condition == SessionCondition::Clean);
    CHECK(none->reasons.size() == 1 && none->reasons[0].find("no close record exists yet") == 0);
    return 0;
}

bool itemsOk(const RecoveryScan& s, const CheckpointId& id, UtcTime at) {
    if (s.restoredItems.size() != 2) return false;
    const char* keys[] = {"mgl.source", "session.view"};
    for (std::size_t i = 0; i < 2; ++i) {
        const RestoredItem& it = s.restoredItems[i];
        if (it.key != keys[i] || !(it.checkpoint == id) || !(it.time == at)) return false;
    }
    return true;
}

int ac02() {
    Song a;
    CHECK(a.svc.has_value());
    a.now += 1000;
    CHECK(a.edit(60).ok());
    a.now += 5000;
    DraftBundle bundle;
    CHECK(bundle.set("session.view", "{\"zoom\":2}").ok());
    CHECK(bundle.set("mgl.source", "MGL 1\nCOMPOSITION \"Draft\"").ok());
    auto cp = a.svc->checkpoint("main", CheckpointReason::Timer, bundle.dump(), Actor::user());
    CHECK(cp.ok());
    auto scan = scanRecovery(*a.svc);
    CHECK(scan.ok());
    CHECK(itemsOk(scan.value(), cp->id, UtcTime{a.now}));
    for (const auto& it : scan->restoredItems) CHECK(it.key.find("MGL") == std::string::npos);  // keys only
    // Planted: items without the checkpoint id and time.
    RecoveryScan planted = scan.value();
    for (auto& it : planted.restoredItems) it = RestoredItem{it.key, CheckpointId{}, UtcTime{}};
    CHECK(!itemsOk(planted, cp->id, UtcTime{a.now}));
    // A checkpoint without drafts hides nothing: the items of the older one are listed with its id and time (MG-4387).
    const UtcTime textTime{a.now};
    a.now += 1000;
    CHECK(a.svc->checkpoint("main", CheckpointReason::Timer, std::nullopt, Actor::user()).ok());
    auto later = scanRecovery(*a.svc);
    CHECK(later.ok() && itemsOk(later.value(), cp->id, textTime) && later->draftAge.has_value());
    CHECK(later->draftAge->draftTime == UtcTime{a.now});
    // Nor does a bundle without any text, which is all a window writes that found none (MG-5220).
    a.now += 1000;
    CHECK(a.svc->checkpoint("main", CheckpointReason::Timer, DraftBundle{}.dump(), Actor::user()).ok());
    auto empty = scanRecovery(*a.svc);
    CHECK(empty.ok() && itemsOk(empty.value(), cp->id, textTime) && empty->draftAge.has_value());
    return 0;
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<orch::SessionService> sessions;
    std::optional<RequestJournal> journal;
    std::optional<PauseControl> pause;
    SessionId sid;
    bool ready = false;
    World() {
        auto s = WorkspaceService::create(store, "resume", ids, mgtest::StepClock{});
        if (!s.ok()) return;
        song.emplace(std::move(s).take());
        auto person = DocumentBridge::attach(*song);
        if (!person.ok() || !person.value().edit(mgtest::modeSong(), "seed").ok()) return;
        if (!song->createBranch("draft-1", BranchKind::Draft, "main", Actor::user()).ok()) return;
        sessions.emplace(store, ids, mgtest::StepClock{});
        journal.emplace(store, ids, mgtest::StepClock{});
        pause.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
        auto id = mgtest::createModeSession(*sessions, SessionMode::Collaborative, "draft-1");
        if (!id.ok()) return;
        sid = id.value();
        ready = true;
    }
    Status move(const std::string& key, TaskState to) {
        const mgtest::Mover gated = [&](const TaskId& t, TaskState from, std::uint32_t n, TaskState next, const TaskActor& a) -> Status {
            auto r = pause->transition(t, from, n, next, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        return mgtest::moveTask(*sessions, sid, key, to, TaskActor::systemActor(), gated);
    }
    std::optional<CheckpointInfo> latest() { return song->latestCheckpoint("draft-1").value(); }
};

// The ac03 assertion: the resume named a checkpoint that is the branch's latest, later than the one before, with the
// drafts carried forward.
bool resumeOk(const orch::ResumeReport& r, const std::optional<CheckpointInfo>& before, const std::optional<CheckpointInfo>& after) {
    if (!r.checkpoint || !after || !before) return false;
    return after->record.id == *r.checkpoint && before->record.createdAt.ms < after->record.createdAt.ms &&
           after->record.reason == CheckpointReason::Stage && after->draft == before->draft;
}

int ac03() {
    World w;
    CHECK(w.ready);
    // Pause settles with a stage checkpoint; the person then types (a draft bundle is checkpointed).
    CHECK(w.move("form@song", TaskState::Ready).ok() && w.move("form@song", TaskState::Running).ok());
    auto req = w.pause->requestPause(w.sid, TaskActor::user(), "break");
    CHECK(req.ok());
    CHECK(w.move("form@song", TaskState::Succeeded).ok());
    CHECK(w.pause->state(w.sid).take().phase == orch::PausePhase::Paused);
    DraftBundle bundle;
    CHECK(bundle.set("mgl.source", "MGL 1").ok());
    CHECK(w.song->checkpoint("draft-1", CheckpointReason::Timer, bundle.dump(), Actor::user()).ok());
    const auto before = w.latest();
    CHECK(before.has_value());
    // Refused resumes write nothing.
    CHECK(!w.pause->resume(w.sid, TaskActor::systemActor()).ok());
    CHECK(w.latest()->record.id == before->record.id);
    // The person's resume writes the checkpoint.
    auto rep = w.pause->resume(w.sid, TaskActor::user());
    CHECK(rep.ok());
    const auto after = w.latest();
    CHECK(resumeOk(rep.value(), before, after));
    // Running now: a second resume is refused and writes nothing.
    auto running = w.pause->resume(w.sid, TaskActor::user());
    CHECK(!running.ok() && running.error().code == "orch.pause.running");
    CHECK(w.latest()->record.id == after->record.id);
    // Resume of a pausing session (pause requested, a task still running) also writes it.
    CHECK(w.move("rhythm@s01", TaskState::Ready).ok() && w.move("rhythm@s01", TaskState::Running).ok());
    auto pausing = w.pause->requestPause(w.sid, TaskActor::user(), "again");
    CHECK(pausing.ok() && pausing->state.phase == orch::PausePhase::Pausing);
    const auto beforePausing = w.latest();
    auto rep2 = w.pause->resume(w.sid, TaskActor::user());
    CHECK(rep2.ok());
    CHECK(resumeOk(rep2.value(), beforePausing, w.latest()));
    // MG-5023: an old draft with a key isn't carried on with it; the rest of the text is.
    CHECK(w.pause->requestPause(w.sid, TaskActor::user(), "again").ok());
    CHECK(bundle.set("mgl.source", "MGL 1\n# sk-ant-fake0123456789 here").ok());
    CHECK(mgtest::storeRawDraft(*w.song, "draft-1", bundle.dump()).ok());
    CHECK(w.latest()->draft == bundle.dump());  // control: it is there
    CHECK(w.pause->resume(w.sid, TaskActor::user()).ok());
    CHECK(bundle.set("mgl.source", "MGL 1\n# [secret] here").ok());
    CHECK(w.latest()->draft == bundle.dump());
    // Read-only: refused as before, no checkpoint (a second song, paused).
    World r;
    CHECK(r.ready);
    CHECK(r.move("form@song", TaskState::Ready).ok() && r.move("form@song", TaskState::Running).ok());
    CHECK(r.pause->requestPause(r.sid, TaskActor::user(), "break").ok());
    CHECK(r.move("form@song", TaskState::Succeeded).ok());
    const auto beforeReadOnly = r.latest();
    CHECK(beforeReadOnly.has_value());
    r.store.setReadOnly(true);
    auto ro = r.pause->resume(r.sid, TaskActor::user());
    CHECK(!ro.ok() && ro.error().code == "ws.service.read_only");
    r.store.setReadOnly(false);
    CHECK(r.latest()->record.id == beforeReadOnly->record.id);

    // Planted: the MG-370 resume sequence without the post-resume checkpoint (the session resumed directly).
    World p;
    CHECK(p.ready);
    CHECK(p.move("form@song", TaskState::Ready).ok() && p.move("form@song", TaskState::Running).ok());
    CHECK(p.pause->requestPause(p.sid, TaskActor::user(), "break").ok());
    CHECK(p.move("form@song", TaskState::Succeeded).ok());
    const auto pBefore = p.latest();
    CHECK(p.sessions->resume(p.sid, TaskActor::user()).ok());
    CHECK(!resumeOk(orch::ResumeReport{}, pBefore, p.latest()));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(checkpoint_residual_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: checkpoint_residual_check ac01|ac02|ac03\n");
        return 2;
    }
    const std::string mode = argv[1];
    int rc = 2;
    if (mode == "ac01") rc = ac01();
    else if (mode == "ac02") rc = ac02();
    else if (mode == "ac03") rc = ac03();
    if (rc != 0) return rc;
    std::printf("checkpoint_residual_check: OK\n");
    return 0;
}
