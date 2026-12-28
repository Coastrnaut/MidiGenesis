// MG-4688 Qt-free check core.workspace_lock_going_back: going back (restore, undo, redo) by the person never changes
// material locked at the head; it may still change lock marks and unlocked material. The command line with
// --allow-lock-override keeps MG-1226 (checked in core.workspace_lock_override_actor). Nothing is stored on a refusal.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "expected %s, stored\n", c); else if (res_.error().code != (c)) std::fprintf(stderr, "got %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

// Three notes on Lead; note 2 (N) has pitch 61 + offset; `lockN` locks it; `firstOffset` moves note 1 (unlocked).
mg::Composition scoreWith(int offset, bool lockN = false, int firstOffset = 0) {
    mg::Composition c;
    c.title = "Going back";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + (i == 1 ? offset : 0) + (i == 0 ? firstOffset : 0);
        n.locked = lockN && i == 1;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Song {
    MemoryWorkspaceStore store;
    WorkspaceService svc = WorkspaceService::create(store, "going-back").take();
    // Commits `score` on main as the person; returns the new version id ("" on failure).
    std::string put(mg::Composition score, ChangeKind kind) {
        auto head = svc.snapshot("main").value();
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head.token.str();
        r.proposed = envelopeFromScore(std::move(score)).value();
        r.kind = kind;
        r.reason = "step";
        auto c = svc.commit(r, Actor::user());
        if (!c.ok()) {
            std::fprintf(stderr, "commit refused: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
            return {};
        }
        return svc.snapshot("main").value().revision.id.str();
    }
    mg::Result<CommitResult> back(const std::string& target, ChangeKind kind, const Actor& who = Actor::user()) {
        return svc.restore("main", svc.snapshot("main").value().token.str(), target, kind, "back", who);
    }
    int pitchN() { return svc.snapshot("main").value().envelope.score.tracks[0].notes[1].pitch; }
    bool lockedN() { return svc.snapshot("main").value().envelope.score.tracks[0].notes[1].locked; }
    std::size_t versions() { return svc.history("main", 1000).value().size(); }
    std::string head() { return svc.snapshot("main").value().revision.id.str(); }
};

// FR-001, FR-006, US1.2: restoring a version where N differs is refused while N is locked; after an unlock it is stored.
int checkRestore() {
    Song s;
    const std::string r1 = s.put(scoreWith(5), ChangeKind::ManualEdit);  // N = A
    CHECK(!r1.empty() && !s.put(scoreWith(0), ChangeKind::ManualEdit).empty());  // N = B
    CHECK(!s.put(scoreWith(0, true), ChangeKind::LockChange).empty());  // N locked
    const std::string head = s.head();
    const std::size_t versions = s.versions();
    auto refused = s.back(r1, ChangeKind::Restore);
    CHECK(CODE(refused, "ws.service.locked"));
    const std::string& msg = refused.error().message;
    CHECK(msg.find("going back would change locked material: ") == 0);
    CHECK(msg.find("note") != std::string::npos);  // names the locked material
    CHECK(msg.find("unlock it first, then restore again; nothing was stored") != std::string::npos);  // research recheck: per kind
    CHECK(s.head() == head && s.versions() == versions && s.pitchN() == 61 && s.lockedN());
    // Unlock, then going back is stored.
    CHECK(!s.put(scoreWith(0), ChangeKind::LockChange).empty());
    CHECK(s.back(r1, ChangeKind::Restore).ok());
    CHECK(s.pitchN() == 66 && !s.lockedN());
    return 0;
}

// US1.3: a restore that changes only unlocked material (and the lock marks) is stored.
int checkRestoreUnlockedOnly() {
    Song s;
    const std::string r1 = s.put(scoreWith(0, false, 3), ChangeKind::ManualEdit);  // note 1 moved, N = B
    CHECK(!r1.empty() && !s.put(scoreWith(0), ChangeKind::ManualEdit).empty());
    CHECK(!s.put(scoreWith(0, true), ChangeKind::LockChange).empty());  // N locked
    CHECK(s.back(r1, ChangeKind::Restore).ok());  // N's content is the same; its lock mark goes back with the version
    CHECK(s.pitchN() == 61);
    return 0;
}

// FR-002: a stale undo target (N unlocked and different) is refused; the undo and redo stacks stay as they are.
int checkStaleUndo() {
    Song s;
    CHECK(!s.put(scoreWith(5), ChangeKind::ManualEdit).empty());              // N = A
    const std::string lockedA = s.put(scoreWith(5, true), ChangeKind::LockChange);  // N = A, locked
    CHECK(!lockedA.empty());
    CHECK(!s.put(scoreWith(5), ChangeKind::LockChange).empty());   // unlock
    CHECK(!s.put(scoreWith(0), ChangeKind::ManualEdit).empty());   // N = B, unlocked
    CHECK(s.back(lockedA, ChangeKind::Restore).ok());              // N = A, locked again
    CHECK(s.lockedN() && s.pitchN() == 66);
    auto before = s.svc.undoState("main");
    CHECK(before.ok() && before->undoTarget);
    const std::string head = s.head();
    for (int i = 0; i < 2; ++i) {  // the same answer every time
        auto refusedUndo = s.back(before->undoTarget->str(), ChangeKind::Undo);
        CHECK(CODE(refusedUndo, "ws.service.locked"));
        // research recheck: an unlock would be a new step, so Undo names Edit > Restore version, not "unlock it first"
        CHECK(refusedUndo.error().message.find("this step cannot be undone while it is locked") != std::string::npos);
        CHECK(refusedUndo.error().message.find("restore the version you want (Edit > Restore version...)") != std::string::npos);
        auto after = s.svc.undoState("main");
        CHECK(after.ok() && after->undoTarget == before->undoTarget && after->redoTarget == before->redoTarget);
        CHECK(after->undoDepth == before->undoDepth && after->redoDepth == before->redoDepth);
        CHECK(s.head() == head && s.lockedN() && s.pitchN() == 66);
    }
    return 0;
}

// FR-003: a stale redo target (made by a command line with the override, N unlocked and different) is refused.
int checkStaleRedo() {
    Song s;
    const std::string b = s.put(scoreWith(0), ChangeKind::ManualEdit);  // N = B
    CHECK(!b.empty() && !s.put(scoreWith(5), ChangeKind::ManualEdit).empty());  // N = A
    CHECK(!s.put(scoreWith(5, true), ChangeKind::LockChange).empty());  // N = A locked
    CHECK(s.back(b, ChangeKind::Restore, Actor::cli(true, CliDriver::Script)).ok());  // MG-1226: override clears and changes
    CHECK(!s.lockedN() && s.pitchN() == 61);
    auto u = s.svc.undoState("main");
    CHECK(u.ok() && u->undoTarget);
    CHECK(s.back(u->undoTarget->str(), ChangeKind::Undo).ok());  // back to N = A locked
    CHECK(s.lockedN() && s.pitchN() == 66);
    auto r = s.svc.undoState("main");
    CHECK(r.ok() && r->redoTarget);
    const std::string head = s.head();
    const auto refusedRedo = s.back(r->redoTarget->str(), ChangeKind::Redo);
    CHECK(CODE(refusedRedo, "ws.service.locked"));
    CHECK(refusedRedo.error().message.find("this step cannot be redone while it is locked; unlock it and restore the version you want (Edit > Restore "
                                           "version...)") != std::string::npos);
    auto after = s.svc.undoState("main");
    CHECK(after.ok() && after->redoTarget == r->redoTarget && after->undoTarget == r->undoTarget && s.head() == head);
    return 0;
}

// FR-004: undo and redo of a lock-only step are stored.
int checkLockOnly() {
    Song s;
    CHECK(!s.put(scoreWith(0), ChangeKind::ManualEdit).empty());
    CHECK(!s.put(scoreWith(3), ChangeKind::ManualEdit).empty());
    CHECK(!s.put(scoreWith(3, true), ChangeKind::LockChange).empty());
    auto u = s.svc.undoState("main");
    CHECK(u.ok() && u->undoTarget);
    CHECK(s.back(u->undoTarget->str(), ChangeKind::Undo).ok() && !s.lockedN());
    auto r = s.svc.undoState("main");
    CHECK(r.ok() && r->redoTarget);
    CHECK(s.back(r->redoTarget->str(), ChangeKind::Redo).ok() && s.lockedN());
    return 0;
}

}  // namespace

// Research recheck (MG-4688): locked chords are matched by place and content, not by their number in the list.
mg::ChordEvent chord(const char* symbol, int bar, bool locked = false) {
    mg::ChordEvent c;
    c.start = bar * 1920;
    c.duration = 1920;
    c.symbol = symbol;
    c.root = symbol[0] == 'C' ? 0 : symbol[0] == 'F' ? 5 : symbol[0] == 'G' ? 7 : 9;
    c.pitchClasses = {c.root, (c.root + 4) % 12, (c.root + 7) % 12};
    c.locked = locked;
    return c;
}
mg::Composition withChords(std::vector<mg::ChordEvent> chords) {
    mg::Composition c = scoreWith(0);
    c.chords = std::move(chords);
    return c;
}
std::size_t lockedG(Song& s) {
    std::size_t n = 0;
    for (const auto& c : s.svc.snapshot("main").value().envelope.score.chords) n += c.symbol == "G" && c.locked && c.start == 2 * 1920 ? 1 : 0;
    return n;
}
int checkChords() {
    {  // [C, G locked, A]: add F in front of G (an edit), then undo and redo it; G never changes and stays locked
        Song s;
        CHECK(!s.put(withChords({chord("C", 0), chord("G", 2), chord("A", 3)}), ChangeKind::ManualEdit).empty());
        CHECK(!s.put(withChords({chord("C", 0), chord("G", 2, true), chord("A", 3)}), ChangeKind::LockChange).empty());
        CHECK(!s.put(withChords({chord("C", 0), chord("F", 1), chord("G", 2, true), chord("A", 3)}), ChangeKind::ManualEdit).empty());
        CHECK(lockedG(s) == 1);
        auto u = s.svc.undoState("main");
        CHECK(u.ok() && u->undoTarget);
        auto undone = s.back(u->undoTarget->str(), ChangeKind::Undo);
        if (!undone.ok()) std::fprintf(stderr, "undo: %s\n", undone.error().message.c_str());
        CHECK(undone.ok() && lockedG(s) == 1 && s.svc.snapshot("main").value().envelope.score.chords.size() == 3);
        auto r = s.svc.undoState("main");
        CHECK(r.ok() && r->redoTarget);
        CHECK(s.back(r->redoTarget->str(), ChangeKind::Redo).ok() && lockedG(s) == 1);
        // delete the unlocked chord in front of G (C), with A behind it: an edit, stored; its undo too
        CHECK(!s.put(withChords({chord("F", 1), chord("G", 2, true), chord("A", 3)}), ChangeKind::ManualEdit).empty());
        auto u2 = s.svc.undoState("main");
        CHECK(u2.ok() && u2->undoTarget && s.back(u2->undoTarget->str(), ChangeKind::Undo).ok() && lockedG(s) == 1);
    }
    {  // a moved locked chord is still refused, for an edit and for going back
        Song s;
        CHECK(!s.put(withChords({chord("C", 0), chord("G", 3)}), ChangeKind::ManualEdit).empty());
        const std::string moved = s.head();
        CHECK(!s.put(withChords({chord("C", 0), chord("G", 2)}), ChangeKind::ManualEdit).empty());
        CHECK(!s.put(withChords({chord("C", 0), chord("G", 2, true)}), ChangeKind::LockChange).empty());
        CHECK(s.put(withChords({chord("C", 0), chord("G", 3, true)}), ChangeKind::ManualEdit).empty());  // refused
        auto refused = s.back(moved, ChangeKind::Restore);
        CHECK(CODE(refused, "ws.service.locked") && refused.error().message.find("chord G") != std::string::npos);
        CHECK(lockedG(s) == 1);
    }
    {  // research second read: a locked chord changed in place while it stays locked is an edit of locked material (refused
       // as locked content, not read as a lock change), with a chord added in front of it too
        Song s;
        CHECK(!s.put(withChords({chord("C", 0), chord("G", 2)}), ChangeKind::ManualEdit).empty());
        CHECK(!s.put(withChords({chord("C", 0), chord("G", 2, true)}), ChangeKind::LockChange).empty());
        CHECK(s.put(withChords({chord("C", 0), chord("Gm", 2, true)}), ChangeKind::ManualEdit).empty());  // refused
        CHECK(s.put(withChords({chord("C", 0), chord("F", 1), chord("Gm", 2, true)}), ChangeKind::ManualEdit).empty());  // refused
        CHECK(lockedG(s) == 1);
    }
    return 0;
}

MG_TEST_MAIN(workspace_lock_going_back_check) {
    if (checkRestore() || checkRestoreUnlockedOnly() || checkStaleUndo() || checkStaleRedo() || checkLockOnly() || checkChords()) return 1;
    std::puts("workspace_lock_going_back_check: OK");
    return 0;
}
