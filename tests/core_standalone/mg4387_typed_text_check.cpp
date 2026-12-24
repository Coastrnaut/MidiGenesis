// MG-4387: typed text (brief, provider, plan text) stays in the newest checkpoint of its branch when a run writes a record of
// its own (specs/4387-mg-4387-drafts-survive-a-stop-after-pause/contracts/record-of-the-run.md). Links only mg_core, memory
// store, scripted fixtures, no provider.
//   one_step           the record takes the text over inside its write: a record of the window that comes between wins
//   damaged_text       text that can't be read stops neither Pause nor "Save and close"
//   autonomous_result  both ways to store a result of an autonomous session keep the text of the draft branch
//   page <guide>       the guide says that Pause keeps what was typed
// Prints "mg4387_typed_text_check: OK <mode>".
#include "mg_test_main.h"
#include <cstdio>
#include <fstream>
#include <functional>
#include <iterator>
#include <optional>
#include <string>
#include <utility>

#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/workspace/request_journal.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

// A store in which another writer comes just before the next write begins.
class BusyStore final : public ws::WorkspaceStore {
public:
    Result<std::unique_ptr<ws::StoreReader>> read() override { return inner.read(); }
    Result<std::unique_ptr<ws::StoreTransaction>> write() override {
        if (before) {
            const auto b = std::exchange(before, {});
            b();
        }
        return inner.write();
    }
    bool readOnly() const override { return inner.readOnly(); }

    ws::MemoryWorkspaceStore inner;
    std::function<void()> before;
};

std::string textOf(ws::WorkspaceService& song, std::string_view branch) {
    const auto last = song.latestCheckpoint(branch);
    if (!last.ok()) return "error " + last.error().code;
    if (!last.value()) return "no record";
    return last.value()->draft.value_or("no text");
}

bool type(ws::WorkspaceService& song, std::string_view branch, const std::string& text) {
    return song.checkpoint(branch, ws::CheckpointReason::Timer, text, ws::Actor::user()).ok();
}

int oneStep() {
    using ws::Actor;
    using ws::CheckpointReason;
    BusyStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "typed", ids).take();
    CHECK(ws::DocumentBridge::attach(song).take().edit(mgtest::modeSong(), "seed").ok());

    // no record yet, then a record without text
    auto none = song.checkpointKeepingDraft("main", CheckpointReason::Stage, Actor::user());
    CHECK(none.ok() && !none.value().draftHash);
    CHECK(song.checkpointKeepingDraft("main", CheckpointReason::Stage, Actor::user()).ok() && textOf(song, "main") == "no text");

    CHECK(type(song, "main", "older"));
    auto kept = song.checkpointKeepingDraft("main", CheckpointReason::Stage, Actor::user());
    CHECK(kept.ok() && kept.value().draftHash && kept.value().reason == CheckpointReason::Stage);
    CHECK(textOf(song, "main") == "older");

    // the window stores newer text right before the record of the run is written
    store.before = [&] { (void)type(song, "main", "newer"); };
    CHECK(song.checkpointKeepingDraft("main", CheckpointReason::Stage, Actor::user()).ok());
    CHECK(!store.before && textOf(song, "main") == "newer");

    // `checkpoint` stays as it is: a caller that gives no text gets a record without one (MG-4350 tells them apart)
    CHECK(song.checkpoint("main", CheckpointReason::Close, std::nullopt, Actor::user()).ok() && textOf(song, "main") == "no text");
    CHECK(type(song, "main", "newer"));

    // refusals as those of `checkpoint`; nothing is written
    const auto refused = [&](Result<ws::CheckpointRecord> r, const std::string& code) {
        return !r.ok() && r.error().code == code && textOf(song, "main") == "newer";
    };
    CHECK(refused(song.checkpointKeepingDraft("main", CheckpointReason::Stage, Actor::agent("lead_composer")), "ws.service.not_permitted"));
    const auto unknown = song.checkpoint("no such branch", CheckpointReason::Stage, std::nullopt, Actor::user());
    CHECK(!unknown.ok() && refused(song.checkpointKeepingDraft("no such branch", CheckpointReason::Stage, Actor::user()), unknown.error().code));
    store.inner.setReadOnly(true);
    CHECK(refused(song.checkpointKeepingDraft("main", CheckpointReason::Stage, Actor::user()), "ws.service.read_only"));
    return 0;
}

int damagedText() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "damaged", ids).take();
    CHECK(ws::DocumentBridge::attach(song).take().edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    ws::RequestJournal journal(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    CHECK(GuidedMode(song, sessions, ids, mgtest::StepClock{}).decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
    SessionControls controls(song, sessions, journal, ids, mgtest::StepClock{});
    CHECK(controls.start(sid, TaskActor::user()).ok());

    const auto typed = song.checkpoint("main", ws::CheckpointReason::Timer, std::string("typed text"), ws::Actor::user());
    CHECK(typed.ok() && store.corruptBlobForTest(*typed.value().draftHash, "something else"));
    CHECK(!song.latestCheckpoint("main").ok());  // the text can't be read
    const auto newest = [&] { return store.read().take()->latestCheckpoint(song.snapshot("main").value().branch.id).value(); };

    const auto paused = controls.pause(sid, TaskActor::user());
    CHECK(paused.ok() && paused.value().phase == PausePhase::Paused);
    CHECK(newest()->id != typed.value().id && newest()->draftHash == typed.value().draftHash);
    CHECK(controls.resume(sid, TaskActor::user()).ok());
    const auto closed = controls.saveAndClose(sid, TaskActor::user());
    CHECK(closed.ok() && closed.value().checkpoint == newest()->id && newest()->draftHash == typed.value().draftHash);
    return 0;
}

int autonomousResult() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "auto", ids).take();
    CHECK(ws::DocumentBridge::attach(song).take().edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    ws::RequestJournal journal(store, ids, mgtest::StepClock{});
    AutonomousMode autonomy(song, sessions, journal, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").take();
    CHECK(autonomy.start(sid, {50, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "go").ok());
    CHECK(type(song, "main", "typed on main") && type(song, "draft-auto", "typed on the draft"));
    const auto records = [&] {
        std::size_t n = 0;
        const auto all = store.read().take()->events(100000).take();
        for (const auto& e : all)
            if (e.kind == "checkpoint.created") ++n;
        return n;
    };

    // a role's result
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = autonomy.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    const auto move = [&](const char* k, TaskState to) { return mgtest::moveTask(sessions, sid, k, to, TaskActor::systemActor(), gated).ok(); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        CHECK(move(k, TaskState::Ready) && move(k, TaskState::Running) && move(k, TaskState::Succeeded));
    CHECK(move("bass@s01", TaskState::Ready) && move("bass@s01", TaskState::Running));
    const auto candidate = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "draft-auto");
    CHECK(candidate.ok());
    std::size_t before = records();
    const auto staged = autonomy.stage(sid, candidate.value().recordHash);
    CHECK(staged.ok() && staged.value().outcome == StagingOutcome::Staged && records() == before + 1);
    CHECK(textOf(song, "draft-auto") == "typed on the draft");

    // the loop's own result
    LoopOptions o;
    o.planText = "MGL 1\nCOMPOSITION \"Typed\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS { TYPE VERSE; ENERGY 0.5 }\n"
                 "HARMONY main { C | G | Am | F }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\n";
    o.maxIterations = 1;
    before = records();
    const auto run = AutonomyLoop(song, sessions, autonomy).run(sid, o);
    CHECK(run.ok() && records() > before);
    CHECK(textOf(song, "draft-auto") == "typed on the draft" && textOf(song, "main") == "typed on main");
    return 0;
}

int page(const std::string& guide) {
    std::ifstream in(guide, std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    for (char& c : text)
        if (c == '\n' || c == '\r') c = ' ';
    const std::string sentence = "keep what you typed (the brief, the provider and the plan text)";
    const auto first = text.find(sentence);
    CHECK(first != std::string::npos && text.find(sentence, first + 1) != std::string::npos);  // at both descriptions of the session controls
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4387_typed_text_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "one_step") rc = oneStep();
    else if (mode == "damaged_text") rc = damagedText();
    else if (mode == "autonomous_result") rc = autonomousResult();
    else if (mode == "page" && argc > 2) rc = page(argv[2]);
    if (rc == 0) std::printf("mg4387_typed_text_check: OK %s\n", mode.c_str());
    return rc;
}
