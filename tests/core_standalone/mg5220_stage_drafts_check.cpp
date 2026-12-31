// MG-5220: the records that an AI session and "Save and close" write keep the typed text of their branch, a start mark without
// text hides nothing, and the window can say what the text is that it restores
// (specs/5220-mg-5220-stage-save-points-keep-drafts/contracts/restored-texts.md). Links only mg_core, memory store, scripted
// fixtures, no provider.
//   stage_resume_record  ten steps of the album loop and a staged result keep the plan and the resume record of a paid run
//   newer_version        "Save and close" of a run that isn't paused, on a newer version than the text's record
//   damaged_text         all three writers name a text again that can't be read, and leave its bytes
//   applied              a text from which a version was made isn't a draft; typed anew after a later version it is one
//   start_mark           a record without typed text hides nothing; an emptied text does; names, time and the bound
// Prints "mg5220_stage_drafts_check: OK <mode>".
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "autonomous_stage_fixture.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/request_journal.h"

using namespace mg;
using namespace mg::orch;
using ws::Actor;
using ws::CheckpointReason;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

constexpr const char* kPlanKey = "mgl.source";
const char* const kSession = "draft-auto";

std::string planCalled(const std::string& title) { return mgtest::smallPlan(title); }

std::string setOf(const std::vector<std::pair<std::string, std::string>>& texts) {
    ws::DraftBundle b;
    for (const auto& [key, text] : texts)
        if (!b.set(key, text).ok()) return {};
    return b.dump();
}

bool record(ws::WorkspaceService& song, std::string_view branch, const std::string& set) {
    return song.checkpoint(branch, CheckpointReason::Timer, set, Actor::user()).ok();
}

// The text that the next opening finds, as one line.
std::string opened(ws::WorkspaceService& song, std::string_view branch) {
    const auto d = ws::latestDrafts(song, branch);
    return d.ok() ? d->dump() : "error " + d.error().code;
}

// A song with a running autonomous session on a draft branch; main has its own text.
struct AutonomousSong {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ws::RequestJournal> journal;
    std::optional<AutonomousMode> autonomy;
    ws::SessionId sid;

    bool make() {
        auto s = ws::WorkspaceService::create(store, "stages", ids);
        if (!s.ok()) return false;
        song.emplace(std::move(s).take());
        if (!ws::DocumentBridge::attach(*song).take().edit(mgtest::modeSong(), "seed").ok()) return false;
        if (!song->createBranch(kSession, ws::BranchKind::Draft, "main", Actor::user()).ok()) return false;
        sessions.emplace(store, ids, mgtest::StepClock{});
        journal.emplace(store, ids, mgtest::StepClock{});
        autonomy.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
        auto id = mgtest::createModeSession(*sessions, ws::SessionMode::Autonomous, kSession);
        if (!id.ok()) return false;
        sid = id.value();
        return autonomy->start(sid, {50, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "go").ok();
    }
    bool stage() { return mgtest::stageOneResult(*song, *sessions, *autonomy, sid, kSession); }
    bool albumLoop(int steps) { return mgtest::runAlbumLoop(*song, *sessions, *autonomy, sid, steps); }
    std::size_t records() {
        std::size_t n = 0;
        const auto all = store.read().take()->events(100000).take();
        for (const auto& e : all)
            if (e.kind == "checkpoint.created") ++n;
        return n;
    }
};

int stageResumeRecord() {
    AutonomousSong s;
    CHECK(s.make());
    const std::string session = setOf({{kPlanKey, planCalled("Typed")}, {composer::kRunRecordDraftKey, "resume record"}});
    const std::string mine = setOf({{kPlanKey, planCalled("Main")}});
    CHECK(record(*s.song, kSession, session) && record(*s.song, "main", mine));
    std::size_t before = s.records();
    CHECK(s.stage() && s.records() > before);
    CHECK(opened(*s.song, kSession) == session);
    before = s.records();
    CHECK(s.albumLoop(10) && s.records() > before);
    CHECK(opened(*s.song, kSession) == session && opened(*s.song, "main") == mine);
    // The newest record itself names the text; it isn't only found by looking back.
    const auto newest = s.song->latestCheckpoint(kSession);
    CHECK(newest.ok() && newest.value() && newest.value()->draft == session);
    return 0;
}

// A guided session that runs on main.
struct GuidedSong {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ws::RequestJournal> journal;
    std::optional<SessionControls> controls;
    ws::SessionId sid;
    bool make() {
        auto s = ws::WorkspaceService::create(store, "guided", ids);
        if (!s.ok()) return false;
        song.emplace(std::move(s).take());
        if (!ws::DocumentBridge::attach(*song).take().edit(mgtest::modeSong(), "seed").ok()) return false;
        sessions.emplace(store, ids, mgtest::StepClock{});
        journal.emplace(store, ids, mgtest::StepClock{});
        auto id = mgtest::createModeSession(*sessions, ws::SessionMode::Guided, "main");
        if (!id.ok()) return false;
        sid = id.value();
        if (!GuidedMode(*song, *sessions, ids, mgtest::StepClock{}).decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok()) return false;
        controls.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
        return controls->start(sid, TaskActor::user()).ok();
    }
};

int newerVersion() {
    GuidedSong s;
    CHECK(s.make());
    const std::string typed = setOf({{kPlanKey, planCalled("Typed")}, {composer::kRunRecordDraftKey, "resume record"}});
    CHECK(record(*s.song, "main", typed));
    auto person = ws::DocumentBridge::attach(*s.song).take();
    Composition changed = person.score();
    changed.title = "Changed after the text was recorded";
    CHECK(person.edit(std::move(changed), "edit").ok());
    const auto closed = s.controls->saveAndClose(s.sid, TaskActor::user());  // no pause before it
    CHECK(closed.ok());
    const auto newest = s.song->latestCheckpoint("main");
    CHECK(newest.ok() && newest.value() && newest.value()->record.id == closed.value().checkpoint);
    CHECK(newest.value()->draft == typed && opened(*s.song, "main") == typed);
    return 0;
}

int damagedText() {
    const auto damage = [](ws::WorkspaceService& song, ws::MemoryWorkspaceStore& store, std::string_view branch) -> std::string {
        auto r = song.checkpoint(branch, CheckpointReason::Timer, setOf({{kPlanKey, "typed"}}), Actor::user());
        if (!r.ok() || !store.corruptBlobForTest(*r.value().draftHash, "damaged bytes")) return {};
        return *r.value().draftHash;
    };
    const auto namesIt = [](ws::WorkspaceService& song, ws::MemoryWorkspaceStore& store, std::string_view branch, const std::string& hash) {
        const auto all = song.draftCheckpoints(branch, 100);
        return all.ok() && !all.value().empty() && all.value().front().draftHash == hash && store.storedBlobBytesForTest(hash) == "damaged bytes";
    };
    {
        AutonomousSong s;
        CHECK(s.make());
        const std::string hash = damage(*s.song, s.store, kSession);
        CHECK(!hash.empty());
        std::size_t before = s.records();
        CHECK(s.stage() && s.records() > before && namesIt(*s.song, s.store, kSession, hash));
        before = s.records();
        CHECK(s.albumLoop(2) && s.records() > before && namesIt(*s.song, s.store, kSession, hash));
        CHECK(!ws::draftsToExtend(*s.song, kSession).ok());  // nobody writes a new text from an older one
    }
    GuidedSong s;
    CHECK(s.make());
    const std::string hash = damage(*s.song, s.store, "main");
    CHECK(!hash.empty() && s.controls->saveAndClose(s.sid, TaskActor::user()).ok() && namesIt(*s.song, s.store, "main", hash));
    return 0;
}

bool compile(ws::WorkspaceService& song, const std::string& plan) {
    auto bridge = ws::DocumentBridge::attach(song);
    if (!bridge.ok()) return false;
    ws::CompileRequest req{plan, 7, bridge->token(), "compile"};
    return ws::compilePlan(bridge.value(), req).ok();
}
bool edit(ws::WorkspaceService& song, const std::string& title) {
    auto bridge = ws::DocumentBridge::attach(song);
    if (!bridge.ok()) return false;
    Composition c = bridge->score();
    c.title = title;
    return bridge->edit(std::move(c), "edit").ok();
}
int applied(ws::WorkspaceService& song, std::size_t versions = ws::kVersionRowLimit) {  // 1 applied, 0 a draft, -1 an error
    const auto r = ws::restoredTexts(song, "main", versions);
    return r.ok() ? int(r->planApplied) : -1;
}

int appliedText() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "applied", ids).take();
    const std::string a = planCalled("A"), b = planCalled("B");
    CHECK(applied(song) == 0);  // no text at all
    CHECK(record(song, "main", setOf({{kPlanKey, "not a plan"}})) && applied(song) == 0);
    CHECK(record(song, "main", setOf({{kPlanKey, a}})) && applied(song) == 0);  // typed, never applied
    CHECK(compile(song, a) && applied(song) == 1);
    // The same plan in other words, and records that name the text again.
    CHECK(record(song, "main", setOf({{kPlanKey, a + "\n\n"}})) && applied(song) == 1);
    CHECK(record(song, "main", setOf({{kPlanKey, a}})) && applied(song) == 1);
    // Later versions, by hand and from another plan, change nothing about it.
    CHECK(edit(song, "By hand") && applied(song) == 1);
    CHECK(compile(song, b) && song.checkpointKeepingDraft("main", CheckpointReason::Stage, Actor::user()).ok());
    CHECK(applied(song) == 1);
    CHECK(applied(song, 1) == 0);  // more versions than may be looked at: a draft
    // The other plan is typed, then the first one anew: the person wants to go back to it.
    CHECK(record(song, "main", setOf({{kPlanKey, b}})) && applied(song) == 1);
    CHECK(record(song, "main", setOf({{kPlanKey, a}})) && applied(song) == 0);
    // An added mark that makes the song private isn't in any version.
    CHECK(record(song, "main", setOf({{kPlanKey, b}})) && applied(song) == 1);
    CHECK(record(song, "main", setOf({{kPlanKey, withPrivateLine(b)}})) && applied(song) == 0);
    // A start mark in between doesn't make the text a new one.
    CHECK(record(song, "main", setOf({{kPlanKey, b}})) && record(song, "main", setOf({{"session.view", "{\"track\":1}"}})) && compile(song, a));
    CHECK(record(song, "main", setOf({{kPlanKey, b}})) && applied(song) == 1);
    return 0;
}

int startMark() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::int64_t now = 1'000'000;
    auto song = ws::WorkspaceService::create(store, "mark", ids, [&] { return ws::UtcTime{now}; }).take();
    CHECK(song.createBranch("other", ws::BranchKind::Draft, "main", Actor::user()).ok());
    const auto blank = [&](std::string_view branch) { return song.checkpoint(branch, CheckpointReason::Stage, std::nullopt, Actor::user()).ok(); };
    const std::string nothing = ws::DraftBundle{}.dump(), view = setOf({{"session.view", "{\"track\":1}"}}), view2 = setOf({{"session.view", "{\"track\":2}"}});
    const auto told = [&](std::string_view branch) -> std::string {
        const auto r = ws::restoredTexts(song, branch);
        if (!r.ok()) return "error " + r.error().code;
        std::string out;
        for (const auto& key : r->broughtBack) out += key + " ";
        return out.empty() ? "nothing" : out + "of " + std::to_string(r->savedAt.ms);
    };
    // A song in which nobody ever typed.
    CHECK(record(song, "main", nothing) && opened(song, "main") == nothing && told("main") == "nothing");
    CHECK(record(song, "main", view) && opened(song, "main") == view && told("main") == "nothing");

    // Text, the record of an older program's run, its start mark, and the view.
    const std::string a = planCalled("A");
    const std::string typed = setOf({{kPlanKey, a}, {composer::kBriefDraftKey, "a slow waltz"}});
    now = 2'000'000;
    CHECK(record(song, "main", setOf({{kPlanKey, a}})));
    now = 3'000'000;
    CHECK(record(song, "main", typed) && told("main") == "nothing");  // not hidden: nothing to say
    now = 4'000'000;
    CHECK(record(song, "main", typed));  // stored again, not typed again
    now = 5'000'000;
    CHECK(blank("main") && opened(song, "main") == typed && told("main") == "nothing");
    CHECK(record(song, "main", nothing) && record(song, "main", view) && record(song, "main", view2));
    CHECK(opened(song, "main") == typed);
    CHECK(told("main") == std::string(composer::kBriefDraftKey) + " " + kPlanKey + " of 3000000");
    CHECK(ws::storedDrafts(song, "main")->underStartMark && opened(song, "other") == ws::DraftBundle{}.dump());
    // The plan was applied: only the brief is worth a word.
    CHECK(compile(song, a) && told("main") == std::string(composer::kBriefDraftKey) + " of 3000000");
    // What the window records next is on top, and nothing is said again.
    CHECK(record(song, "main", typed) && !ws::storedDrafts(song, "main")->underStartMark && told("main") == "nothing");

    // An emptied text hides the older one, and there is nothing to say about it.
    CHECK(record(song, "main", setOf({{kPlanKey, ""}})) && opened(song, "main") == setOf({{kPlanKey, ""}}) && told("main") == "nothing");
    CHECK(record(song, "main", view) && opened(song, "main") == setOf({{kPlanKey, ""}}) && told("main") == "nothing");
    // A brief on top hides the older plan (the known limit).
    CHECK(record(song, "other", setOf({{kPlanKey, a}})) && record(song, "other", view));
    CHECK(record(song, "other", setOf({{composer::kBriefDraftKey, "new"}})) && opened(song, "other") == setOf({{composer::kBriefDraftKey, "new"}}));

    // A text that can't be read under the start mark is named, and an older one is found.
    CHECK(song.createBranch("damaged", ws::BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(record(song, "damaged", typed));
    const auto bad = song.checkpoint("damaged", CheckpointReason::Timer, setOf({{kPlanKey, "newer"}}), Actor::user());
    CHECK(bad.ok() && store.corruptBlobForTest(*bad.value().draftHash, "damaged bytes") && record(song, "damaged", view));
    const auto found = ws::storedDrafts(song, "damaged");
    CHECK(found.ok() && found->bundle.dump() == typed && found->unreadable.size() == 1 && !ws::draftsToExtend(song, "damaged").ok());

    // MG-4743: also when there is no older one: the start mark is the answer, and the damaged text is not forgotten.
    CHECK(song.createBranch("lost", ws::BranchKind::Draft, "main", Actor::user()).ok());
    const auto lost = song.checkpoint("lost", CheckpointReason::Timer, setOf({{kPlanKey, "the only one"}}), Actor::user());
    CHECK(lost.ok() && store.corruptBlobForTest(*lost.value().draftHash, "damaged bytes") && record(song, "lost", view));
    const auto left = ws::storedDrafts(song, "lost");
    CHECK(left.ok() && left->bundle.dump() == view && left->unreadable.size() == 1 && left->unreadable.front().record.id == lost.value().id);
    CHECK(!ws::draftsToExtend(song, "lost").ok() && !ws::saveDraft(song, "lost", kPlanKey, "over it").ok());

    // The bound: records with the same content are read once; more different ones than the limit end the search.
    CHECK(song.createBranch("many", ws::BranchKind::Draft, "main", Actor::user()).ok() && record(song, "many", typed));
    for (std::size_t i = 0; i < ws::kTextRowLimit + 10; ++i) CHECK(record(song, "many", view));
    CHECK(opened(song, "many") == typed);
    std::string last;
    for (std::size_t i = 0; i < ws::kTextRowLimit + 1; ++i) CHECK(record(song, "many", last = setOf({{"session.view", std::to_string(i)}})));
    CHECK(opened(song, "many") == last && told("many") == "nothing");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg5220_stage_drafts_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "stage_resume_record") rc = stageResumeRecord();
    else if (mode == "newer_version") rc = newerVersion();
    else if (mode == "damaged_text") rc = damagedText();
    else if (mode == "applied") rc = appliedText();
    else if (mode == "start_mark") rc = startMark();
    if (rc == 0) std::printf("mg5220_stage_drafts_check: OK %s\n", mode.c_str());
    return rc;
}
