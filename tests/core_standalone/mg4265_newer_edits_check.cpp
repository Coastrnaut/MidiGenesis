// Qt-free MG-4265 check (mg_core only): an edit made while a background save runs is never thrown away, and a save that
// arrived is never announced as not saved. The writer thread is simulated: storeEdit() runs between takeDue() and
// finishAsync() on the same service. What is stored is read back through a fresh snapshot. Every case runs and prints
// its name, so one run shows each case that fails.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

mg::Composition seed() {
    mg::Composition c;
    c.title = "Newer edits";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
mg::Composition moved(mg::Composition c, int by, std::size_t note) {
    c.tracks.front().notes[note].pitch += by;
    return c;
}
std::string canonical(const mg::Composition& c) { return mg::toJson(c).dump(); }

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    bool init(bool lockNote1 = false, bool plan = false) {
        auto s = WorkspaceService::create(store, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        bridge.emplace(std::move(b).take());
        if (!bridge->edit(seed(), "seed").ok()) return false;
        if (lockNote1) {
            mg::Composition locked = bridge->score();
            locked.tracks.front().notes[1].locked = true;
            if (!bridge->edit(locked, "lock").ok()) return false;
        }
        if (plan) {
            mg::mgl::Project project;
            project.score = bridge->score();
            auto attached = attachPlan(bridge->head().envelope, project);
            if (!attached.ok()) return false;
            if (!bridge->commitEnvelope(attached.value(), ChangeKind::MglCompile, bridge->token(), "compile").ok()) return false;
        }
        auto a = EditAutosave::create(*bridge, tracker);
        if (!a.ok()) return false;
        autosave.emplace(std::move(a).take());
        autosave->setAsyncStore(true);
        return true;
    }
    std::string headScore() { return canonical(svc->snapshot("main").value().envelope.score); }
    std::uint64_t headSequence() { return svc->snapshot("main").value().token.sequence; }
    std::size_t versions() { return svc->history("main", kMaxHistoryLimit).value().size(); }
    BadgeState badge() { return saveBadge(tracker.view()).state; }
    // "Saved" is only ever said of the stored current version, and never while an edit is unsaved.
    bool badgeHonest() {
        const SaveBadge b = saveBadge(tracker.view());
        return b.state != BadgeState::Saved || (!autosave->hasPending() && b.version && *b.version == headSequence());
    }
    // The store of `job` on the writer thread, and its answer.
    FlushResult answer(const AsyncStoreJob& job) { return autosave->finishAsync(job.ticket, storeEdit(*svc, job)); }
    // The same, but the save arrives and is reported as failed.
    FlushResult answerLost(const AsyncStoreJob& job) {
        store.reportNextCommitFailedForTest();
        return answer(job);
    }
    // Everything unsaved is tried again: in the background, or on this thread.
    FlushResult again(bool here) {
        if (here) return autosave->retry();
        auto job = autosave->takeDue(0, true);
        return job ? answer(*job) : FlushResult{};
    }
    bool otherWriter() {
        auto other = DocumentBridge::attach(*svc);
        return other.ok() && other->edit(moved(other->score(), 9, 3), "other writer").ok();
    }
};

int refusedByLock() {
    Fixture f;
    CHECK(f.init(true));
    auto& a = *f.autosave;
    a.completed(moved(a.working(), 1, 1), "first", 0);  // changes the locked note
    auto job = a.takeDue(0, true);
    CHECK(job);
    const mg::Composition newer = moved(moved(a.working(), -1, 1), 2, 2);  // puts it back and moves another note
    a.completed(newer, "second", 100);
    const std::size_t before = f.versions();
    const auto r = f.answer(*job);
    CHECK(r.outcome == FlushOutcome::Refused && r.error && r.error->code == "ws.service.locked");
    CHECK(a.pendingSteps() == 1 && a.pendingLabel() == "first; second" && canonical(a.shown()) == canonical(newer) && !r.shownReplaced);
    CHECK(a.deadline() && *a.deadline() == 600 && f.badge() == BadgeState::Pending);
    auto next = a.takeDue(600);  // saved by the timer
    CHECK(next && f.answer(*next).outcome == FlushOutcome::Committed);
    CHECK(f.versions() == before + 1 && f.headScore() == canonical(newer) && !a.hasPending() && f.badgeHonest());
    // T023: the history entry of that version names both edits, the refused one and the one made after it.
    const auto entry = f.svc->history("main", 1).value();
    CHECK(entry.size() == 1 && entry.front().record.reason == "first; second");
    return 0;
}

int refusedAgain() {
    Fixture f;
    CHECK(f.init(true));
    auto& a = *f.autosave;
    const std::string stored = f.headScore();
    const std::size_t before = f.versions();
    a.completed(moved(a.working(), 1, 1), "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job);
    a.completed(moved(a.working(), 2, 2), "second", 100);  // the locked note is still changed
    CHECK(f.answer(*job).outcome == FlushOutcome::Refused && a.pendingSteps() == 1 && a.deadline());
    auto next = a.takeDue(600);
    CHECK(next);
    const auto r = f.answer(*next);  // now it's the refused edit itself
    CHECK(r.outcome == FlushOutcome::Refused && r.error && r.error->code == "ws.service.locked" && r.shownReplaced);
    CHECK(!a.hasPending() && canonical(a.shown()) == stored && f.headScore() == stored && f.versions() == before);
    return 0;
}

int changedElsewhere() {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    const std::string ownBase = f.bridge->token();
    a.completed(moved(a.working(), 1, 0), "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job);
    a.completed(moved(a.working(), 1, 1), "second", 100);
    const mg::Composition newest = moved(a.working(), 1, 2);
    a.completed(newest, "third", 200);
    CHECK(f.otherWriter());
    const std::string theirs = f.headScore();
    const std::size_t before = f.versions();
    const auto r = f.answer(*job);
    CHECK(r.outcome == FlushOutcome::Refused && r.error && r.error->code == "ws.service.stale" && !r.shownReplaced);
    CHECK(a.pendingSteps() == 2 && a.pendingLabel() == "first; second; third" && canonical(a.shown()) == canonical(newest));
    CHECK(!a.deadline() && !a.takeDue(999999));  // held: the timer doesn't try them
    CHECK(f.badge() == BadgeState::Failed && f.bridge->token() == ownBase);
    CHECK(f.again(false).outcome == FlushOutcome::Refused);  // whoever tries: never over the other version
    CHECK(f.headScore() == theirs && f.versions() == before && f.badgeHonest());
    return 0;
}

int nothingToSave() {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    a.completed(a.working(), "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job);
    const mg::Composition newer = moved(a.working(), 1, 2);
    a.completed(newer, "second", 100);
    const std::size_t before = f.versions();
    const auto r = f.answer(*job);
    CHECK(r.outcome == FlushOutcome::NoChange && !r.shownReplaced);
    CHECK(a.pendingSteps() == 1 && canonical(a.shown()) == canonical(newer) && a.deadline() && f.badge() == BadgeState::Pending);
    auto next = a.takeDue(600);
    CHECK(next && f.answer(*next).outcome == FlushOutcome::Committed);
    CHECK(f.versions() == before + 1 && f.headScore() == canonical(newer) && f.badgeHonest());
    return 0;
}

int arrived() {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    const std::size_t before = f.versions();
    const mg::Composition mine = moved(a.working(), 1, 0);
    a.completed(mine, "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job && f.answerLost(*job).outcome == FlushOutcome::Failed && f.versions() == before + 1);
    const auto r = f.again(false);
    CHECK(r.outcome == FlushOutcome::Committed && r.confirmed && !r.commit && !r.error);
    CHECK(f.versions() == before + 1 && !a.hasPending() && canonical(a.shown()) == canonical(mine));
    CHECK(f.badge() == BadgeState::Saved && f.badgeHonest());
    return 0;
}

int arrivedPlanDetached() {
    Fixture f;
    CHECK(f.init(false, true));
    CHECK(f.bridge->head().envelope.planState == PlanState::Attached);
    auto& a = *f.autosave;
    const std::size_t before = f.versions();
    a.completed(moved(a.working(), 1, 0), "first", 0);  // the store detaches the plan
    auto job = a.takeDue(0, true);
    CHECK(job && f.answerLost(*job).outcome == FlushOutcome::Failed && f.versions() == before + 1);
    CHECK(f.svc->snapshot("main")->envelope.planState == PlanState::Detached);
    const auto r = f.again(false);
    CHECK(r.outcome == FlushOutcome::Committed && r.confirmed && f.versions() == before + 1);
    CHECK(!a.hasPending() && canonical(a.shown()) == f.headScore() && f.badgeHonest());
    return 0;
}

int arrivedWithNewer(bool here) {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    const std::size_t before = f.versions();
    a.completed(moved(a.working(), 1, 0), "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job);
    const mg::Composition newer = moved(a.working(), 1, 2);
    a.completed(newer, "second", 100);
    CHECK(f.answerLost(*job).outcome == FlushOutcome::Failed && a.pendingSteps() == 2 && f.versions() == before + 1);
    const auto r = f.again(here);
    CHECK(r.outcome == FlushOutcome::Committed && !r.error);
    if (!here) {  // the first edit counts as saved, the newer one waits for the timer
        CHECK(r.confirmed && a.pendingLabel() == "second" && a.deadline() && f.badge() == BadgeState::Pending);
        CHECK(canonical(a.shown()) == canonical(newer) && f.versions() == before + 1);
        CHECK(f.again(false).outcome == FlushOutcome::Committed);
    }
    CHECK(f.versions() == before + 2 && f.headScore() == canonical(newer) && !a.hasPending() && f.badgeHonest());
    return 0;
}

// The newer edit was kept after the save that seemed to fail. It stays kept when that save turns out to have arrived, so a
// version that someone stores before its own save doesn't cost it.
int arrivedRestStaysKept() {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    a.completed(moved(a.working(), 1, 0), "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job);
    const mg::Composition newer = moved(a.working(), 1, 2);
    a.completed(newer, "second", 100);
    CHECK(f.answerLost(*job).outcome == FlushOutcome::Failed && a.kept() && a.pendingSteps() == 2);
    CHECK(f.again(false).confirmed && a.pendingLabel() == "second" && a.kept() && !a.keptAfterRefusal());
    CHECK(f.badge() == BadgeState::Pending && f.badgeHonest());
    CHECK(f.otherWriter());
    const std::string theirs = f.headScore();
    const std::size_t before = f.versions();
    CHECK(a.deadline());
    auto next = a.takeDue(*a.deadline());  // the timer
    CHECK(next);
    const auto r = f.answer(*next);
    CHECK(r.outcome == FlushOutcome::Refused && r.error && r.error->code == "ws.service.stale" && r.takenBack.empty());
    CHECK(a.pendingLabel() == "second" && canonical(a.shown()) == canonical(newer) && a.keptAfterRefusal());
    CHECK(f.headScore() == theirs && f.versions() == before && f.badge() == BadgeState::Failed);
    return 0;
}

int arrivedThenOther(bool here) {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    a.completed(moved(a.working(), 1, 0), "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job && f.answerLost(*job).outcome == FlushOutcome::Failed);
    CHECK(f.otherWriter());  // on top of the save that arrived
    const std::string theirs = f.headScore();
    const std::size_t before = f.versions();
    const auto r = f.again(here);
    CHECK(r.outcome == FlushOutcome::Committed && r.confirmed && !r.error);
    CHECK(f.versions() == before && f.headScore() == theirs && canonical(a.shown()) == theirs);
    CHECK(!a.hasPending() && f.badge() == BadgeState::Saved && f.badgeHonest());
    return 0;
}

int arrivedThenOtherWithNewer() {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    a.completed(moved(a.working(), 1, 0), "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job && f.answerLost(*job).outcome == FlushOutcome::Failed);
    CHECK(f.otherWriter());
    const std::string theirs = f.headScore();
    const std::size_t before = f.versions();
    auto second = a.takeDue(0, true);
    CHECK(second);
    const mg::Composition newer = moved(a.working(), 1, 2);
    a.completed(newer, "second", 100);
    const auto r = f.answer(*second);
    CHECK(r.outcome == FlushOutcome::Refused && r.error && r.error->code == "ws.service.stale");
    CHECK(a.pendingLabel() == "second" && canonical(a.shown()) == canonical(newer) && !a.deadline());
    CHECK(f.badge() == BadgeState::Failed && f.headScore() == theirs && f.versions() == before);
    // Before an action (MG-4132) only the edit that is really unsaved is kept and named.
    a.setKeepOnRefusal(true);
    CHECK(a.flush().outcome == FlushOutcome::Refused && a.pendingLabel() == "second" && f.headScore() == theirs);
    return 0;
}

int arrivedNamesOnlyUnsaved() {
    Fixture f;  // before an action: the arrived edit is no longer among the unsaved ones
    CHECK(f.init());
    auto& a = *f.autosave;
    a.completed(moved(a.working(), 1, 0), "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job && f.answerLost(*job).outcome == FlushOutcome::Failed);
    CHECK(f.otherWriter());
    a.completed(moved(a.working(), 1, 2), "second", 100);
    const std::string theirs = f.headScore();
    a.setKeepOnRefusal(true);
    CHECK(a.flush().outcome == FlushOutcome::Refused && a.pendingLabel() == "second" && f.headScore() == theirs);
    return 0;
}

int arrivedTwoSteps() {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    const std::size_t before = f.versions();
    a.completed(moved(a.working(), 1, 0), "first", 0);
    a.completed(a.working(), "same again", 50);  // no version of its own
    a.completed(moved(a.working(), 1, 1), "second", 100);
    auto job = a.takeDue(0, true);
    CHECK(job && job->steps.size() == 3 && f.answerLost(*job).outcome == FlushOutcome::Failed && f.versions() == before + 2);
    CHECK(f.otherWriter());
    const auto r = f.again(false);
    CHECK(r.outcome == FlushOutcome::Committed && r.confirmed && f.versions() == before + 3 && !a.hasPending() && f.badgeHonest());
    return 0;
}

int arrivedTwice() {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    const std::size_t before = f.versions();
    a.completed(moved(a.working(), 1, 0), "first", 0);
    auto job = a.takeDue(0, true);
    CHECK(job);
    const mg::Composition newer = moved(a.working(), 1, 2);
    a.completed(newer, "second", 100);
    CHECK(f.answerLost(*job).outcome == FlushOutcome::Failed);
    f.store.reportNextCommitFailedForTest();
    CHECK(a.retry().outcome == FlushOutcome::Failed && a.pendingLabel() == "second" && f.versions() == before + 2);
    const auto r = a.retry();
    CHECK(r.outcome == FlushOutcome::Committed && r.confirmed && f.versions() == before + 2);
    CHECK(f.headScore() == canonical(newer) && !a.hasPending() && f.badgeHonest());
    return 0;
}

// Guard: a version of someone else directly after the base is never taken for the own save, also not when the first
// unsaved edit changed nothing.
int notArrived() {
    Fixture f;
    CHECK(f.init());
    auto& a = *f.autosave;
    a.completed(a.working(), "nothing", 0);
    a.completed(moved(a.working(), 1, 0), "first", 50);
    auto job = a.takeDue(0, true);
    CHECK(job);
    CHECK(f.otherWriter());
    const std::string theirs = f.headScore();
    const std::size_t before = f.versions();
    const auto r = f.answer(*job);
    CHECK(r.outcome == FlushOutcome::Refused && !r.confirmed && r.error && r.error->code == "ws.service.stale");
    CHECK(f.headScore() == theirs && f.versions() == before && canonical(a.shown()) == theirs);
    return 0;
}

int failures = 0;
void run(const char* name, int result) {
    std::printf("%s: %s\n", name, result == 0 ? "ok" : "FAILED");
    if (result != 0) ++failures;
}
}  // namespace

MG_TEST_MAIN(mg4265_newer_edits_core_check) {
    failures = 0;
    run("refusedByLock", refusedByLock());
    run("refusedAgain", refusedAgain());
    run("changedElsewhere", changedElsewhere());
    run("nothingToSave", nothingToSave());
    run("arrived", arrived());
    run("arrivedPlanDetached", arrivedPlanDetached());
    run("arrivedWithNewer (background)", arrivedWithNewer(false));
    run("arrivedWithNewer (this thread)", arrivedWithNewer(true));
    run("arrivedRestStaysKept", arrivedRestStaysKept());
    run("arrivedThenOther (background)", arrivedThenOther(false));
    run("arrivedThenOther (this thread)", arrivedThenOther(true));
    run("arrivedThenOtherWithNewer", arrivedThenOtherWithNewer());
    run("arrivedNamesOnlyUnsaved", arrivedNamesOnlyUnsaved());
    run("arrivedTwoSteps", arrivedTwoSteps());
    run("arrivedTwice", arrivedTwice());
    run("notArrived", notArrived());
    if (failures) return 1;
    std::puts("mg4265_newer_edits_check: OK");
    return 0;
}
