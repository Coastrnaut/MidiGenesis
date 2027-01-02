// Qt-free periodic checkpoint check (MG-343): links only mg_core and runs in every preset including core-only.
// Simulated milliseconds throughout. Oracles are read back from the store independently of the scheduler: the latest
// checkpoint record (reason, draft bundle) and the version count / head sequence.
// Covers: interval bounds; a clean scheduler never writes; a dirty one writes exactly at last attempt + 10 s (not
// before) and then nothing until dirty again; unchanged text is not dirty; stage and close write at once (dirty or
// not) with their reasons; 1 minute of continuous draft typing yields 6 timer checkpoints, not one per change; failures
// are sticky in the view, keep the data dirty, mark critical persistence unavailable and are cleared by the next
// success; read-only stores refuse without pausing paid work; reserved AI-outcome keys are refused; checkpoints never
// create versions while accepted edits (MG-342 autosave) still commit on their own event-driven schedule; a new
// scheduler restores the stored bundle.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/unreadable_drafts.h"
#include "raw_checkpoint.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

static_assert(kDefaultCheckpointIntervalMs == 10000);
static_assert(kMinCheckpointIntervalMs == 2000 && kMaxCheckpointIntervalMs == 60000);

mg::Composition seed() {
    mg::Composition c;
    c.title = "Checkpoint";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    mg::Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = 60;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    SaveTracker tracker;
    bool init() {
        auto s = WorkspaceService::create(store, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        return true;
    }
    std::optional<CheckpointInfo> latest() {
        auto c = svc->latestCheckpoint("main");
        return c.ok() ? c.value() : std::nullopt;
    }
    std::size_t versions() {
        auto h = svc->history("main", kMaxHistoryLimit);
        return h.ok() ? h->size() : 0;
    }
    std::optional<std::string> storedDraft(std::string_view key) {
        auto b = latestDrafts(*svc, "main");
        return b.ok() ? b->get(key) : std::nullopt;
    }
};

int checkOptions() {
    Fixture f;
    CHECK(f.init());
    CHECK(validateCheckpointOptions({}).ok());
    for (std::int64_t bad : {0LL, 1999LL, 60001LL}) {
        auto st = validateCheckpointOptions({bad});
        CHECK(!st.ok() && st.error().code == "ws.checkpoint.options");
        CHECK(!CheckpointScheduler::create(*f.svc, "main", &f.tracker, {bad}, 0).ok());
    }
    return 0;
}

int checkTimer() {
    Fixture f;
    CHECK(f.init());
    auto s = CheckpointScheduler::create(*f.svc, "main", &f.tracker, {}, 0);
    CHECK(s.ok());
    for (std::int64_t t = 0; t <= 120000; t += 1000) {  // clean for 2 minutes: nothing written
        auto r = s->tick(t);
        CHECK(r.ok() && !r.value());
    }
    CHECK(!f.latest() && s->view().checkpoints == 0);
    CHECK(s->setDraft("mgl.source", "MGL 1").ok());
    CHECK(s->view().dirty && s->nextDue() && *s->nextDue() == 10000);
    CHECK(!s->tick(9999).value());
    auto r = s->tick(10000);
    CHECK(r.ok() && r.value() && r.value()->reason == CheckpointReason::Timer);
    auto l = f.latest();
    CHECK(l && l->record.reason == CheckpointReason::Timer && f.storedDraft("mgl.source") == std::string("MGL 1"));
    CHECK(!s->view().dirty && !s->nextDue());
    CHECK(!s->tick(30000).value());  // clean again: nothing
    CHECK(s->setDraft("mgl.source", "MGL 1").ok() && !s->view().dirty);  // same text: not dirty
    CHECK(s->setDraft("mgl.source", "MGL 1 changed").ok() && *s->nextDue() == 20000);
    CHECK(s->tick(30000).value());  // overdue: written at the next tick

    // One minute of typing (a change every 100 ms) produces one timer checkpoint per 10 s, not one per change.
    Fixture g;
    CHECK(g.init());
    auto t2 = CheckpointScheduler::create(*g.svc, "main", &g.tracker, {}, 0);
    std::size_t written = 0;
    for (std::int64_t t = 0; t < 60000; t += 100) {
        CHECK(t2->setDraft("mgl.source", "text " + std::to_string(t)).ok());
        auto w = t2->tick(t);
        CHECK(w.ok());
        if (w.value()) ++written;
    }
    CHECK(written == 5 && t2->view().checkpoints == 5);  // at 10, 20, 30, 40, 50 s
    CHECK(t2->tick(60000).value() && t2->view().checkpoints == 6);
    return 0;
}

int checkStageCloseManual() {
    Fixture f;
    CHECK(f.init());
    auto s = CheckpointScheduler::create(*f.svc, "main", &f.tracker, {}, 0);
    auto st = s->stage(500);  // clean: still recorded (the boundary)
    CHECK(st.ok() && st->reason == CheckpointReason::Stage && f.latest()->record.reason == CheckpointReason::Stage);
    CHECK(s->setDraft("session.view", "{\"track\":1}").ok());
    auto cl = s->close(600);
    CHECK(cl.ok() && f.latest()->record.reason == CheckpointReason::Close && f.storedDraft("session.view"));
    CHECK(!s->view().dirty);
    auto m = s->saveNow(700);
    CHECK(m.ok() && m->reason == CheckpointReason::Manual && s->view().checkpoints == 3);
    // The stored bundle is restored by a new scheduler; erasing a key is a change.
    auto again = CheckpointScheduler::create(*f.svc, "main", &f.tracker, {}, 1000);
    CHECK(again.ok() && again->draft("session.view") == std::string("{\"track\":1}") && !again->view().dirty);
    again->eraseDraft("session.view");
    CHECK(again->view().dirty);
    again->eraseDraft("absent");
    return 0;
}

int checkFailuresAndReadOnly() {
    Fixture f;
    CHECK(f.init());
    auto s = CheckpointScheduler::create(*f.svc, "main", &f.tracker, {}, 0);
    CHECK(s->setDraft("mgl.source", "draft").ok());
    f.store.failNextCommitForTest();
    auto r = s->tick(10000);
    CHECK(!r.ok() && s->view().error && s->view().failures == 1 && s->view().dirty);
    CHECK(!f.latest());
    CHECK(!f.tracker.criticalPersistenceAvailable());  // paid work pauses
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Failed);
    CHECK(!s->tick(15000).value());  // next attempt only one interval after the failed one
    auto ok = s->tick(20000);
    CHECK(ok.ok() && ok.value() && !s->view().error && !s->view().dirty);
    CHECK(f.tracker.criticalPersistenceAvailable());  // the scheduler's own failure is cleared by its next success
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Clean);
    CHECK(f.storedDraft("mgl.source") == std::string("draft"));

    Fixture ro;
    CHECK(ro.init());
    auto t = CheckpointScheduler::create(*ro.svc, "main", &ro.tracker, {}, 0);
    CHECK(t->setDraft("mgl.source", "x").ok());
    ro.store.setReadOnly(true);
    auto rr = t->tick(10000);
    CHECK(!rr.ok() && rr.error().code == "ws.service.read_only");
    CHECK(ro.tracker.criticalPersistenceAvailable());  // a read-only opener is not a storage failure

    // FR-009: a checkpoint success never claims a pending manual edit saved.
    Fixture pe;
    CHECK(pe.init());
    auto u = CheckpointScheduler::create(*pe.svc, "main", &pe.tracker, {}, 0);
    pe.tracker.markPending();
    CHECK(u->setDraft("mgl.source", "y").ok() && u->tick(10000).value());
    CHECK(saveBadge(pe.tracker.view()).state == BadgeState::Pending);
    return 0;
}

int checkReservedAndEventDriven() {
    Fixture f;
    CHECK(f.init());
    auto s = CheckpointScheduler::create(*f.svc, "main", &f.tracker, {}, 0);
    for (const char* k : {"candidate.lead", "proposal.p1", "result.x"}) {
        auto st = s->setDraft(k, "{}");
        CHECK(!st.ok() && st.error().code == "ws.checkpoint.kind");
        CHECK(isReservedOutcomeKey(k));
    }
    CHECK(!s->view().dirty && !isReservedOutcomeKey("mgl.source"));
    CHECK(!s->setDraft("Bad Key", "x").ok());

    // Accepted edits stay event-driven: the autosave stores at 500 ms; checkpoints never add versions.
    auto bridge = DocumentBridge::attach(*f.svc);
    CHECK(bridge.ok());
    auto a = EditAutosave::create(bridge.value(), f.tracker);
    const std::size_t v0 = f.versions();
    a->completed(seed(), "seed", 0);
    CHECK(s->setDraft("mgl.source", "y").ok());
    CHECK(a->tick(500).outcome == FlushOutcome::Committed && f.versions() == v0 + 1);  // long before the 10 s checkpoint
    CHECK(!s->tick(500).value());
    for (std::int64_t t = 1000; t <= 60000; t += 1000) CHECK(s->tick(t).ok());
    CHECK(f.versions() == v0 + 1 && s->view().checkpoints == 1);
    CHECK(f.latest()->record.revision == bridge->head().revision.id);  // the checkpoint names the stored head
    return 0;
}

// MG-4743 (FR-012): the window's records never build on an older text while a newer one is damaged or could not be checked. The older
// one is shown; a record without newly typed text holds no text, so it hides nothing; what is typed is stored on its own.
// [planted: `create` starts from latestDrafts -> the start mark names the older text as the newest one]
int checkDamagedText() {
    Fixture f;
    CHECK(f.init());
    CHECK(saveDraft(*f.svc, "main", "mgl.source", "older").ok() && saveDraft(*f.svc, "main", "composer.brief", "a waltz").ok());
    const auto bad = saveDraft(*f.svc, "main", "mgl.source", "newer");
    CHECK(bad.ok() && f.store.corruptBlobForTest(*bad.value().draftHash, "damaged bytes"));
    const auto stillNamed = [&] {
        const auto d = storedDrafts(*f.svc, "main");
        return d.ok() && d->unreadable.size() == 1 && d->unreadable.front().record.id == bad.value().id &&
               f.store.storedBlobBytesForTest(*bad.value().draftHash) == "damaged bytes";
    };
    auto s = CheckpointScheduler::create(*f.svc, "main", &f.tracker, {}, 0);
    CHECK(s.ok() && s->heldBack() && s->heldBack()->code.rfind("ws.blob.", 0) == 0);
    CHECK(s->draft("mgl.source") == std::string("older") && s->draft("composer.brief") == std::string("a waltz") && s->bundle().all().empty());
    auto mark = s->stage(1);
    CHECK(mark.ok() && !mark->draftHash && stillNamed());
    CHECK(s->setDraft("mgl.source", "older").ok() && !s->view().dirty);  // the text that is shown is no new text
    CHECK(s->setDraft("session.view", "{\"track\":1}").ok() && s->saveNow(2).ok() && stillNamed());
    CHECK(s->close(3).ok() && stillNamed());
    CHECK(s->setDraft("composer.brief", "typed now").ok() && s->saveNow(4).ok());
    CHECK(f.storedDraft("composer.brief") == std::string("typed now") && !f.storedDraft("mgl.source"));
    CHECK(f.store.storedBlobBytesForTest(*bad.value().draftHash) == "damaged bytes");
    CHECK(f.tracker.criticalPersistenceAvailable());

    // The caller could not check the text: nothing of it is shown, and nothing of it is lost by the next records.
    Fixture g;
    CHECK(g.init());
    CHECK(saveDraft(*g.svc, "main", "mgl.source", "whole").ok());
    auto h = CheckpointScheduler::create(*g.svc, "main", &g.tracker, {}, 0);
    CHECK(h.ok() && !h->heldBack());
    h->holdBack(mg::Error{"ws.store.io", "not now"});
    CHECK(h->heldBack() && !h->draft("mgl.source"));
    CHECK(h->stage(1).ok() && g.storedDraft("mgl.source") == std::string("whole") && !h->draft("mgl.source"));
    CHECK(h->setDraft("composer.brief", "new").ok() && h->saveNow(2).ok());
    CHECK(g.storedDraft("mgl.source") == std::string("whole") && g.storedDraft("composer.brief") == std::string("new"));

    // What another program wrote as no draft at all isn't damage: it is named by the window, and the older text goes on.
    CHECK(g.svc->checkpoint("main", CheckpointReason::Manual, std::string("plain text"), Actor::user()).ok());
    auto n = CheckpointScheduler::create(*g.svc, "main", &g.tracker, {}, 0);
    CHECK(n.ok() && !n->heldBack() && n->draft("mgl.source") == std::string("whole"));
    const auto told = restoredTexts(*g.svc, "main");
    CHECK(told.ok() && told->unreadable.size() == 1 && told->unreadable.front().why.code == "ws.draft.schema");

    // A draft that the second look at the branch doesn't find any more is named by the record that is known.
    RestoredTexts gone = told.value();
    gone.unreadable.front().record.draftHash = contentHash(BlobKind::Draft, "no longer there");
    const auto notes = unreadableDrafts(*g.svc, "main", gone);
    CHECK(notes.ok() && notes->size() == 1 && notes->front().record.id == gone.unreadable.front().record.id && !notes->front().damaged);
    // Nobody can switch to an archived branch, so nothing is promised there.
    UnreadableDraftNote archived = notes->front();
    archived.branch = "old take";
    archived.archived = true;
    archived.older = UtcTime{0};
    CHECK(unreadableDraftsText({archived}, "main", 3).find(" UTC, can be read. The song you hear is version #3 of branch 'main'.") != std::string::npos);
    return 0;
}

// MG-5023: the plan text, the song brief and the plan of an interrupted run never keep an access key. All keys are made up.
int checkKeysStayOut() {
    const std::string key = "sk-ant-fake0123456789";
    const std::string texts[] = {"mgl.source", "composer.brief", "composer.resume"};
    Fixture f;
    CHECK(f.init());
    auto s = CheckpointScheduler::create(*f.svc, "main", &f.tracker, {}, 0);
    for (const std::string& name : texts) {
        CHECK(s->setDraft(name, "before").ok() && s->saveNow(0).ok());
        const auto refused = s->setDraft(name, "a slow song" + key);  // directly behind a word
        CHECK(!refused.ok() && refused.error().code == "ws.draft.key_text" && refused.error().message.find(key) == std::string::npos);
        CHECK(!s->view().dirty && s->draft(name) == std::string("before"));
        CHECK(!saveDraft(*f.svc, "main", name, key).ok() && f.storedDraft(name) == std::string("before"));
        CHECK(s->setDraft(name, "a ballad for SK-Bratislava").ok());
    }
    CHECK(!s->setDraft("composer.brief", "{\"prompt\":\"one\\nsk-0123456789abcdef\"}").ok());  // an escape stands before it
    CHECK(!s->setDraft("mgl.source", "COMPOSITION \"one\\nsk-0123456789abcdef\"").ok());
    CHECK(s->setDraft("session.view", key).ok());  // not a text of the person: no rule here

    // What an earlier version stored: only the key goes, at the next checkpoint, also when another draft is what changed.
    Fixture g;
    CHECK(g.init());
    DraftBundle old;
    CHECK(old.set("mgl.source", "MGL 1\n# use " + key + " later\nCOMPOSITION \"Kept\"\n").ok());
    CHECK(old.set("composer.brief", "{\"prompt\":\"slow\\n" + key + "\",\"mood\":\"calm\"}").ok());
    CHECK(old.set("session.view", "left as it is").ok());
    CHECK(mgtest::storeRawDraft(*g.svc, "main", old.dump()).ok());
    CHECK(g.svc->latestCheckpoint("main").value()->draft->find(key) != std::string::npos);  // control: it is there
    auto t = CheckpointScheduler::create(*g.svc, "main", &g.tracker, {}, 0);
    CHECK(t.ok() && t->view().dirty);
    CHECK(t->draft("mgl.source") == std::string("MGL 1\n# use [secret] later\nCOMPOSITION \"Kept\"\n"));
    CHECK(t->draft("composer.brief") == std::string("{\"prompt\":\"slow\\n[secret]\",\"mood\":\"calm\"}"));
    CHECK(t->tick(10000).value());
    const std::string stored = *g.svc->latestCheckpoint("main").value()->draft;
    CHECK(stored.find("sk-ant") == std::string::npos && stored.find("COMPOSITION") != std::string::npos && stored.find("calm") != std::string::npos &&
          stored.find("left as it is") != std::string::npos);
    CHECK(!CheckpointScheduler::create(*g.svc, "main", &g.tracker, {}, 0)->view().dirty);  // once is enough

    // Whoever writes a checkpoint: a key goes, every other byte stays, also in a text that isn't a bundle.
    CHECK(g.svc->checkpoint("main", CheckpointReason::Manual, old.dump(), Actor::user()).ok());
    CHECK(*g.svc->latestCheckpoint("main").value()->draft == stored);
    CHECK(g.svc->checkpoint("main", CheckpointReason::Manual, "typed " + key + " text", Actor::user()).ok());
    CHECK(*g.svc->latestCheckpoint("main").value()->draft == "typed [secret] text");

    // MG-4387, MG-2454, MG-5220 with MG-5023: every way to read an old draft gives it without its key, also under the start mark of a later
    // opening and behind a newer record that holds the same text without the key.
    Fixture h;
    CHECK(h.init());
    CHECK(mgtest::storeRawDraft(*h.svc, "main", old.dump()).ok());
    const auto oldRecord = storedDrafts(*h.svc, "main");
    CHECK(oldRecord.ok() && oldRecord->record && oldRecord->keysRemoved && oldRecord->bundle.dump().find("sk-ant") == std::string::npos);
    bool removed = false;
    const auto extend = draftsToExtend(*h.svc, "main", &removed);
    CHECK(extend.ok() && removed && extend->dump() == oldRecord->bundle.dump() && latestDrafts(*h.svc, "main")->dump() == extend->dump());
    CHECK(h.svc->checkpoint("main", CheckpointReason::Stage, DraftBundle{}.dump(), Actor::user()).ok());  // a start mark
    const auto under = storedDrafts(*h.svc, "main");
    CHECK(under.ok() && under->underStartMark && under->keysRemoved && under->bundle.dump() == extend->dump());
    CHECK(CheckpointScheduler::create(*h.svc, "main", &h.tracker, {}, 0)->view().dirty);
    CHECK(saveDraft(*h.svc, "main", "session.view", "another key changes").ok());  // stores the old texts once more
    CHECK(h.svc->latestCheckpoint("main").value()->draft->find("sk-ant") == std::string::npos);
    CHECK(h.storedDraft("mgl.source") == std::string("MGL 1\n# use [secret] later\nCOMPOSITION \"Kept\"\n"));
    const auto now = storedDrafts(*h.svc, "main");
    CHECK(now.ok() && !now->keysRemoved);
    const auto first = firstRecords(*h.svc, "main", now.value());
    CHECK(first.ok() && first->at("mgl.source").id == oldRecord->record->id && first->at("composer.brief").id == oldRecord->record->id);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_checkpoint_core_check) {
    if (checkOptions()) return 1;
    if (checkTimer()) return 1;
    if (checkStageCloseManual()) return 1;
    if (checkFailuresAndReadOnly()) return 1;
    if (checkReservedAndEventDriven()) return 1;
    if (checkDamagedText()) return 1;
    if (checkKeysStayOut()) return 1;
    std::puts("workspace_checkpoint_check: OK");
    return 0;
}
