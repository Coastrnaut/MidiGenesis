// MG-1610 backlog.cap_0223.ac03_lock_clear_then_edit_two_commits: clear a lock, then edit, in two versions. On one in-memory
// song with a locked note: one lock change that also edits the note is refused (commit and stage,
// ws.service.lock_change_content), an agent's lock change is refused (ws.service.not_permitted), an ordinary edit that
// clears the lock is refused (ws.service.locked), and none of them stores anything (head and history unchanged). The
// person's lock change that only clears the lock is stored as one version recorded as theirs (author "user", author type
// the person, operation lock_change) with the note unchanged; the edit of the now unlocked note is a second version.
// Qt-free; no provider, no spend.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>

#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::printf("lock_clear_edit_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)
#define CODE(r, c) do { if ((r).ok() || (r).error().code != (c)) { std::printf("lock_clear_edit_check: FAIL expected %s, got %s (line %d)\n", c, (r).ok() ? "ok" : (r).error().code.c_str(), __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

ws::ChangeRequest request(ws::WorkspaceService& s, ws::ChangeKind kind, const std::function<void(Composition&)>& change) {
    auto snap = s.snapshot("main").take();
    Composition score = snap.envelope.score;
    change(score);
    ws::ChangeRequest r;
    r.branch = "main";
    r.baseToken = snap.token.str();
    r.proposed = ws::envelopeFromScore(score, snap.envelope.constraints).take();
    r.kind = kind;
    r.reason = "lock clear then edit";
    return r;
}

struct State {
    std::string head;
    std::size_t history = 0;
};
State state(ws::WorkspaceService& s) {
    State st;
    auto snap = s.snapshot("main").take();
    st.head = snap.token.str();
    st.history = s.history("main", 100).take().size();
    return st;
}
bool same(const State& a, const State& b) { return a.head == b.head && a.history == b.history; }

const Note* note2(const Composition& c) { return c.tracks.empty() || c.tracks[0].notes.size() < 2 ? nullptr : &c.tracks[0].notes[1]; }

}  // namespace

MG_TEST_MAIN(lock_clear_edit_check) {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "lock-clear");
    CHECK(created.ok());
    auto& s = created.value();
    // One track with two notes, then the person locks note 2 (a lock change).
    CHECK(s.commit(request(s, ws::ChangeKind::ManualEdit, [](Composition& c) {
                       Track t;
                       t.id = c.allocateId();
                       t.name = "Lead";
                       t.notes.push_back({c.allocateId(), 0, 480, 60, 90});
                       t.notes.push_back({c.allocateId(), 480, 480, 62, 90});
                       c.tracks.push_back(t);
                   }),
                   ws::Actor::user())
              .ok());
    CHECK(s.commit(request(s, ws::ChangeKind::LockChange, [](Composition& c) { c.tracks[0].notes[1].locked = true; }), ws::Actor::user()).ok());
    const Composition locked = s.snapshot("main").take().envelope.score;
    CHECK(note2(locked) && note2(locked)->locked && note2(locked)->pitch == 62);
    const State start = state(s);

    // (a) The person's lock change that also raises the note: refused, as a commit and as a staged change.
    const auto clearAndEdit = [](Composition& c) {
        c.tracks[0].notes[1].locked = false;
        c.tracks[0].notes[1].pitch += 5;
    };
    auto a = s.commit(request(s, ws::ChangeKind::LockChange, clearAndEdit), ws::Actor::user());
    CODE(a, "ws.service.lock_change_content");
    auto aStaged = s.stage(request(s, ws::ChangeKind::LockChange, clearAndEdit), ws::Actor::user());
    CODE(aStaged, "ws.service.lock_change_content");
    CHECK(same(state(s), start));
    // (b) An agent's lock change that only clears the lock: refused.
    const auto clearOnly = [](Composition& c) { c.tracks[0].notes[1].locked = false; };
    auto b = s.commit(request(s, ws::ChangeKind::LockChange, clearOnly), ws::Actor::agent("arranger"));
    CODE(b, "ws.service.not_permitted");
    CHECK(same(state(s), start));
    // ... and an agent's combined clear-and-edit is refused as not permitted first.
    auto b2 = s.commit(request(s, ws::ChangeKind::LockChange, clearAndEdit), ws::Actor::agent("arranger"));
    CODE(b2, "ws.service.not_permitted");
    CHECK(same(state(s), start));
    // ... and an agent's own kind of change (an agent patch) that clears the lock: refused as not the person's (FR-001).
    // On its own draft branch (an agent never writes main), so only the lock rule can refuse it.
    CHECK(s.createBranch("agent-draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    auto b3req = request(s, ws::ChangeKind::AgentPatch, clearOnly);
    b3req.branch = "agent-draft";
    b3req.baseToken = s.snapshot("agent-draft").take().token.str();
    auto b3 = s.commit(b3req, ws::Actor::agent("arranger"));
    CODE(b3, "ws.service.not_permitted");
    CHECK(s.history("agent-draft", 100).take().size() == s.history("main", 100).take().size());
    CHECK(same(state(s), start));
    // (c) The person's ordinary edit that clears the lock: refused.
    auto c = s.commit(request(s, ws::ChangeKind::ManualEdit, clearOnly), ws::Actor::user());
    CODE(c, "ws.service.locked");
    CHECK(same(state(s), start));

    // (d) The person's lock change that only clears the lock: one version, recorded as theirs, note unchanged.
    auto d = s.commit(request(s, ws::ChangeKind::LockChange, clearOnly), ws::Actor::user());
    CHECK(d.ok());
    auto meta = s.revisionMetadata(d.value().revision.str());
    CHECK(meta.ok());
    std::printf("lock change: author %s, operation %s\n", meta.value().author.c_str(), meta.value().operation.c_str());
    CHECK(meta.value().authorType == ws::ActorKind::User && meta.value().author == "user" && meta.value().operation == "lock_change");
    const Composition unlocked = s.snapshot("main").take().envelope.score;
    CHECK(note2(unlocked) && !note2(unlocked)->locked && note2(unlocked)->pitch == 62);
    // (e) The edit of the unlocked note: a second version with the new pitch.
    auto e = s.commit(request(s, ws::ChangeKind::ManualEdit, [](Composition& c) { c.tracks[0].notes[1].pitch += 5; }), ws::Actor::user());
    CHECK(e.ok());
    const Composition edited = s.snapshot("main").take().envelope.score;
    CHECK(note2(edited) && note2(edited)->pitch == 67);
    CHECK(state(s).history == start.history + 2);
    std::printf("lock_clear_edit_check: OK (3 refusals stored nothing; unlock and edit stored 2 versions)\n");
    return 0;
}
