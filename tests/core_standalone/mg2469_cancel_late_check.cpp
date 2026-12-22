// MG-2469 (backlog.r8_196.ac01..ac03, extends MG-371): a palette list built before the song changed is refused
// (palette.stale_revision) and nothing runs; after a session cancel a late result changes no branch head and keeps the
// material committed before the cancel note for note; the late result is kept as a candidate and listed as late, an
// earlier one is not. In-memory store, scripted results only, no provider (mg_core only).
// Prints "mg2469_cancel_late_check <mode>: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "session_mode_fixture.h"
#include "midigenesis/orchestration/cancellation.h"
#include "midigenesis/shell/palette.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

struct Rig {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ws::RequestJournal> journal;
    std::optional<SessionCanceller> canceller;
    ws::SessionId sid;
    bool ok = false;
    Rig() {
        auto created = ws::WorkspaceService::create(store, "late", ids);
        if (!created.ok()) return;
        song.emplace(std::move(created).take());
        auto person = ws::DocumentBridge::attach(*song);
        if (!person.ok() || !person.value().edit(mgtest::modeSong(), "seed").ok()) return;
        if (!song->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) return;
        sessions.emplace(store, ids, mgtest::StepClock{});
        journal.emplace(store, ids, mgtest::StepClock{});
        canceller.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(*sessions, ws::SessionMode::Collaborative, "draft-1");
        if (!s.ok()) return;
        sid = s.value();
        ok = true;
    }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return mgtest::moveTask(*sessions, sid, key, to, a);
    }
    void run(const std::string& key) {
        (void)move(key, TaskState::Ready);
        (void)move(key, TaskState::Running);
    }
    std::size_t attempts() { return store.read().take()->attemptsForSession(sid).take().size(); }
    std::map<std::string, std::string> heads() {
        std::map<std::string, std::string> out;
        for (const auto& b : song->branches().take()) out[b.name] = b.head ? b.head->str() : std::string();
        return out;
    }
};

// A scripted result for task `key` against the head of `branch`, stored as an MG-363 candidate at time `at`.
Result<StoredCandidate> storeResult(Rig& r, const std::string& key, const std::string& branch, std::int64_t at, int pitch) {
    auto v = r.sessions->load(r.sid);
    if (!v.ok()) return v.error();
    const auto* t = v.value().task(key);
    if (!t) return Error{"test.missing", key};
    auto base = r.song->snapshot(branch);
    if (!base.ok()) return base.error();
    const int from = t->region.song ? 1 : t->region.fromBar;
    const int to = t->region.song ? 20 : t->region.toBar;
    NotePatch p;
    p.add = {NoteAdd{"Bass", pitch, (from - 1) * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 96}};
    auto checked = checkNotePatch(base.value().envelope.score, IngestScope::bars(t->record.role, from, to, {"Bass"}), p);
    if (checked.outcome != IngestOutcome::Accepted) return Error{"test.ingest", key};
    return storeIngestedCandidate(*r.song, r.ids, t->record.id, CandidateProvenance{t->record.role, "offline", "scripted-fixture", true},
                                  base.value(), checked, ws::UtcTime{at});
}

std::vector<Note> notesOf(const Composition& c) {
    std::vector<Note> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out.push_back(n);
    return out;
}

constexpr std::int64_t kLate = 1800000000000;  // after every StepClock reading of the rig

// AC-1: the palette's list is stale once the song moved on.
int staleList() {
    Rig r;
    CHECK(r.ok);
    const std::string a = r.song->snapshot("main").take().token.str();
    CHECK(!shell::paletteRunCheck(a, a));                 // unchanged: allowed
    CHECK(!shell::paletteRunCheck("", a));                // built with no song: never stale
    // Another actor commits; the list built at A is refused.
    auto other = ws::DocumentBridge::attach(*r.song).take();
    Composition edited = mgtest::modeSong();
    edited.tracks.front().notes.front().pitch = 47;
    CHECK(other.edit(edited, "concurrent edit").ok());
    const std::string b = r.song->snapshot("main").take().token.str();
    CHECK(a != b);
    auto refused = shell::paletteRunCheck(a, b);
    CHECK(refused.has_value());
    CHECK(refused->code == "palette.stale_revision");
    CHECK(refused->reason == "the song changed since this list was built (built at " + a + ", now " + b +
                                 "); the list was refreshed, choose again");
    auto none = shell::paletteRunCheck(a, "");
    CHECK(none && none->reason.find("now none)") != std::string::npos);
    // The check itself writes nothing; the rebuilt list (built at B) runs.
    CHECK(r.song->snapshot("main").take().token.str() == b);
    CHECK(!shell::paletteRunCheck(b, b));
    return 0;
}

// AC-2: no late mutation; material committed before the cancel is still present note for note.
int noLateMutation() {
    Rig r;
    CHECK(r.ok);
    auto person = ws::DocumentBridge::attach(*r.song, "draft-1").take();
    Composition mine = r.song->snapshot("draft-1").take().envelope.score;
    mine.tracks.front().notes[3].pitch = 50;  // the person's committed edit
    CHECK(person.edit(mine, "my edit").ok());
    const auto committed = notesOf(r.song->snapshot("draft-1").take().envelope.score);
    const auto heads = r.heads();
    r.run("bass@s01");
    CancellationSignal signal;
    CHECK(r.canceller->cancel(r.sid, signal, TaskActor::user(), "stop").ok());
    const auto attemptsAfterCancel = r.attempts();
    // A worker already past the provider stores its validated result afterwards.
    CHECK(storeResult(r, "bass@s01", "draft-1", kLate, 45).ok());
    const auto after = r.heads();
    for (const auto& [name, head] : heads) CHECK(after.count(name) && after.at(name) == head);
    const auto now = notesOf(r.song->snapshot("draft-1").take().envelope.score);
    CHECK(now == committed);
    CHECK(now.size() == 20 && now[3].pitch == 50);
    CHECK(r.canceller->admit(r.sid).error().code == "orch.cancel.cancelled");
    CHECK(r.attempts() == attemptsAfterCancel);
    return 0;
}

// AC-3: the late result is kept as a stored candidate and listed as late; earlier work is not.
int lateKeptAndListed() {
    Rig r;
    CHECK(r.ok);
    CHECK(r.canceller->lateCandidates(r.sid).take().empty());  // never cancelled
    // form succeeds with a candidate before the cancel.
    r.run("form@song");
    auto early = storeResult(r, "form@song", "draft-1", 1700000000500, 43);
    CHECK(early.ok());
    CHECK(r.move("form@song", TaskState::WaitingApproval).ok());
    CHECK(r.move("form@song", TaskState::Succeeded, TaskActor::user()).ok());
    r.run("bass@s01");
    CancellationSignal signal;
    CHECK(r.canceller->cancel(r.sid, signal, TaskActor::user(), "stop").ok());
    CHECK(r.canceller->lateCandidates(r.sid).take().empty());
    auto late1 = storeResult(r, "bass@s01", "draft-1", kLate, 45);
    auto late2 = storeResult(r, "bass@s01", "draft-1", kLate + 1000, 46);
    CHECK(late1.ok() && late2.ok());
    auto again = storeResult(r, "bass@s01", "draft-1", kLate, 45);  // identical: stored once
    CHECK(again.ok());
    const auto heads = r.heads();
    const auto attempts = r.attempts();
    auto listed = r.canceller->lateCandidates(r.sid);
    CHECK(listed.ok());
    const auto& l = listed.value();
    CHECK(l.size() == 2);
    CHECK(l[0].task == late1.value().record.task && l[1].task == late1.value().record.task);
    std::vector<std::string> got{l[0].candidateRevision.str(), l[1].candidateRevision.str()};
    std::vector<std::string> want{late1.value().record.candidateRevision.str(), late2.value().record.candidateRevision.str()};
    std::sort(got.begin(), got.end());
    std::sort(want.begin(), want.end());
    CHECK(got == want);
    for (const auto& c : l) CHECK(c.candidateRevision.str() != early.value().record.candidateRevision.str());
    for (const auto& c : l) CHECK(c.createdAt.ms >= kLate);
    // Kept as candidates of the task, not applied; reading the list writes nothing.
    CHECK(listCandidates(*r.song, late1.value().record.task).take().size() == 2);
    CHECK(r.heads() == heads);
    CHECK(r.attempts() == attempts);
    CHECK(r.canceller->admit(r.sid).error().code == "orch.cancel.cancelled");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2469_cancel_late_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "ac01") rc = staleList();
    else if (mode == "ac02") rc = noLateMutation();
    else if (mode == "ac03") rc = lateKeptAndListed();
    if (rc == 0) std::printf("mg2469_cancel_late_check %s: OK\n", mode.c_str());
    else if (rc == 2) std::fprintf(stderr, "usage: mg2469_cancel_late_check ac01|ac02|ac03\n");
    return rc;
}
