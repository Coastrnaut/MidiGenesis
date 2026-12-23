// Qt-free MG-2498 change walk check (extends MG-427; contract
// specs/2498-mg-2498-extends-mg-427-proposal-overlay/contracts/change-walk.md). A stored bass@s01 proposal with 5 note
// operations in bars 1-4 (2 adds, 1 removal, 2 changes) is walked in musical order with cues; the person accepts steps
// 1, 3 and 5 and rejects 2 and 4. Applying commits one version equal to the base plus exactly those operations (an
// independent oracle builds it from the chosen operations), labelled with the accepted steps; the candidate is
// unchanged. Refusals (agent, undecided, nothing accepted, a part that fails the checks, a moved branch) write nothing.
// Accepting every step equals the MG-329 approval of the candidate. A planted walk that applies a rejected step is caught.
// MG-4203 (specs/4203-mg-4203-refusals-and-tables-without-a-test/contracts/refusals.md): a locked part and a song open for
// reading only refuse the walk and stay as they are.
#include "mg_test_main.h"
#include <exception>
#include <algorithm>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/orchestration/change_walk.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

using Row = std::tuple<std::string, Tick, int, Tick, int, StableId>;
std::vector<Row> notes(const Composition& c) {
    std::vector<Row> r;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) r.emplace_back(t.name, n.start, n.pitch, n.duration, n.velocity, n.id);
    std::sort(r.begin(), r.end());
    return r;
}

StableId noteAtBar(const Composition& c, int bar) {
    for (const auto& n : c.tracks[0].notes)
        if (n.start == (bar - 1) * mgtest::kModeBar) return n.id;
    return 0;
}

NotePatch fivePatch(const Composition& base) {
    NotePatch p;
    p.add = {NoteAdd{"Bass", 47, mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90},           // bar 2 beat 3
             NoteAdd{"Bass", 45, 3 * mgtest::kModeBar + mgtest::kModeBar / 4, mgtest::kModeBar / 4, 80}};      // bar 4 beat 2
    p.remove = {noteAtBar(base, 3)};
    NoteModify m1;
    m1.id = noteAtBar(base, 1);
    m1.pitch = 52;
    NoteModify m4;
    m4.id = noteAtBar(base, 4);
    m4.velocity = 70;
    p.modify = {m1, m4};
    if (p.modify[0].id > p.modify[1].id) std::swap(p.modify[0], p.modify[1]);
    return p;
}

Result<StoredCandidate> store(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& sid, const NotePatch& p) {
    const auto session = sessions.load(sid).take();
    const auto* t = session.task("bass@s01");
    if (!t) return Error{"test.missing", "bass@s01"};
    auto base = song.snapshot("main").take();
    auto r = checkNotePatch(base.envelope.score, IngestScope::bars(t->record.role, t->region.fromBar, t->region.toBar, {"Bass"}), p);
    if (r.outcome != IngestOutcome::Accepted) return Error{"test.ingest", r.issues.empty() ? "refused" : r.issues.front().code};
    return storeIngestedCandidate(song, ws::processIdGenerator(), t->record.id, CandidateProvenance{t->record.role, "offline", "scripted-fixture", true},
                                  base, r, ws::UtcTime{1700000000000});
}

// The oracle: the base with exactly the chosen operations, through the proposal checks.
Composition oracle(const Composition& base, const NotePatch& whole, std::vector<int> addIdx, std::vector<int> remIdx, std::vector<int> modIdx) {
    NotePatch p;
    for (int i : addIdx) p.add.push_back(whole.add[i]);
    for (int i : remIdx) p.remove.push_back(whole.remove[i]);
    for (int i : modIdx) p.modify.push_back(whole.modify[i]);
    return *checkNotePatch(base, IngestScope::song("bass_specialist"), p).candidate;
}

// MG-4203: a walk with every step accepted, or with 1, 3 and 5 accepted and the others rejected.
ChangeWalk choose(ChangeWalk w, bool all) {
    for (std::size_t i = 0; i < w.steps.size(); ++i)
        w.steps[i].decision = all || i % 2 == 0 ? WalkDecision::Accepted : WalkDecision::Rejected;
    return w;
}

// MG-4203: the walk is refused with `code`, its message has `text`, and the song and what is stored are as before.
int refused(ws::WorkspaceStore& store, ws::WorkspaceService& song, ws::DocumentBridge& person, const ChangeWalk& w, const char* code,
            const char* text) {
    const std::size_t before = events(store);
    const std::string head = song.snapshot("main").take().token.str();
    auto r = applyChangeWalk(person, w, TaskActor::user());
    CHECK(!r.ok());
    if (r.error().code != code || r.error().message.find(text) == std::string::npos)
        std::fprintf(stderr, "expected %s (%s), got %s: %s\n", code, text, r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.error().code == code);
    CHECK(r.error().message.find(text) != std::string::npos);
    CHECK(events(store) == before && song.snapshot("main").take().token.str() == head);
    return 0;
}
#define REFUSED(...) do { if (refused(__VA_ARGS__)) { std::fprintf(stderr, "in the case at line %d\n", __LINE__); return 1; } } while (0)

// MG-4203, scenarios 1 to 3: the track that the proposal changes is locked.
int lockedPart() {
    ws::MemoryWorkspaceStore store4;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store4, "locked", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store4, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const Composition base = song.snapshot("main").take().envelope.score;
    const auto cand = store(song, sessions, sid, fivePatch(base)).take();
    ChangeWalk w = startChangeWalk(song, cand.recordHash).take();
    CHECK(w.steps.size() == 5);

    // A stored version with the same changes that also has the lock: a person's draft that changes the notes, then locks.
    CHECK(song.createBranch("own", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    auto draft = ws::DocumentBridge::attach(song, "own").take();
    Composition changed = loadCandidate(song, cand.recordHash).take().envelope.score;
    CHECK(draft.edit(changed, "the changes").ok());
    changed.tracks[0].locked = true;
    CHECK(draft.edit(changed, "lock the bass").ok());
    const auto knowsTheLock = song.snapshot("own").take();

    Composition locked = base;
    locked.tracks[0].locked = true;
    CHECK(person.edit(locked, "lock the bass").ok());
    const auto lockedHead = song.snapshot("main").take();

    // Scenario 3: the walk is older than the lock.
    REFUSED(store4, song, person, choose(w, true), "ws.service.stale", "prepare it again");
    REFUSED(store4, song, person, choose(w, false), "ws.service.stale", "prepare it again");

    // From here on the walk is up to date with the locked song, so only the locks are in its way.
    w.record.baseToken = lockedHead.token.str();
    w.record.baseRevision = lockedHead.revision.id;
    // Scenario 1: the proposal was made without the lock and would take it away.
    REFUSED(store4, song, person, choose(w, true), "ws.service.locked", "lock_change");
    // Scenario 2: the accepted part is checked on the locked song.
    REFUSED(store4, song, person, choose(w, false), "review.walk.revalidate", "ingest.lock");
    // Scenario 1: the proposal has the lock and changes the locked notes.
    w.record.candidateRevision = knowsTheLock.revision.id;
    w.record.candidateHash = knowsTheLock.token.contentHash;
    REFUSED(store4, song, person, choose(w, true), "ws.service.locked", "alters locked material");
    return 0;
}

// MG-4203, scenarios 4 and 5, and a lock that is not in the way (the track Arp is locked, the proposal changes Bass).
int readOnlySong(bool all) {
    ws::MemoryWorkspaceStore store5;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store5, "read-only", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    Composition seed = mgtest::modeSong();
    Track arp;
    arp.id = seed.allocateId();
    arp.name = "Arp";
    arp.role = TrackRole::Lead;
    arp.locked = true;
    Note n;
    n.id = seed.allocateId();
    n.start = mgtest::kModeBar;
    n.duration = mgtest::kModeBar / 2;
    n.pitch = 72;
    arp.notes.push_back(n);
    seed.tracks.push_back(arp);
    CHECK(person.edit(seed, "seed").ok());
    SessionService sessions(store5, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const Composition base = song.snapshot("main").take().envelope.score;
    CHECK(base.tracks[1].locked);
    const auto cand = store(song, sessions, sid, fivePatch(base)).take();

    store5.setReadOnly(true);
    const ChangeWalk w = choose(startChangeWalk(song, cand.recordHash).take(), all);
    REFUSED(store5, song, person, w, "ws.service.read_only", "read-only");
    CHECK(notes(song.snapshot("main").take().envelope.score) == notes(base));
    store5.setReadOnly(false);
    CHECK(applyChangeWalk(person, w, TaskActor::user()).ok());
    const Composition after = song.snapshot("main").take().envelope.score;
    CHECK(notes(after) != notes(base) && after.tracks[1].locked);
    return 0;
}
}  // namespace

static int run() {
    ws::MemoryWorkspaceStore store1;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store1, "walk", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store1, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const Composition base = song.snapshot("main").take().envelope.score;
    const NotePatch patch = fivePatch(base);
    auto cand = store(song, sessions, sid, patch).take();
    const auto candBefore = loadCandidate(song, cand.recordHash).take();

    auto w = startChangeWalk(song, cand.recordHash).take();
    CHECK(w.steps.size() == 5 && w.current == 0 && w.undecided() == 5);
    // Musical order: bar 1 change, bar 2 add, bar 3 remove, bar 4 change (beat 1), bar 4 add (beat 2).
    const std::vector<std::string> cues = {"~", "+", "x", "~", "+"};
    const std::vector<int> bars = {1, 2, 3, 4, 4};
    for (std::size_t i = 0; i < 5; ++i) {
        CHECK(w.steps[i].number == i + 1 && w.steps[i].cue == cues[i] && w.steps[i].bar == bars[i] && w.steps[i].track == "Bass");
        CHECK(!w.steps[i].label.empty());
    }
    CHECK(w.steps[0].label.find("pitch") != std::string::npos && w.steps[3].label.find("-> 70") != std::string::npos);
    CHECK(w.steps[3].beat == 1 && w.steps[4].beat == 2);
    std::printf("walk: %s\n", w.summary().c_str());

    // Decisions and the cursor.
    CHECK(decide(w, 0, WalkDecision::Accepted).error().code == "review.walk.step");
    CHECK(decide(w, 6, WalkDecision::Accepted).error().code == "review.walk.step");
    CHECK(decide(w, 1, WalkDecision::Accepted).ok() && w.current == 1);
    CHECK(decide(w, 2, WalkDecision::Rejected).ok() && w.current == 2);
    previous(w);
    CHECK(w.current == 1);
    nextUndecided(w);
    CHECK(w.current == 2);
    CHECK(decide(w, 3, WalkDecision::Accepted).ok() && decide(w, 4, WalkDecision::Rejected).ok() && w.current == 4);

    // Refusals before deciding the last step, and others, write nothing.
    const std::size_t e0 = events(store1);
    const auto head0 = song.snapshot("main").take().token.str();
    CHECK(applyChangeWalk(person, w, TaskActor::user()).error().code == "review.walk.undecided");
    CHECK(decide(w, 5, WalkDecision::Accepted).ok() && w.undecided() == 0 && w.accepted() == 3);
    CHECK(applyChangeWalk(person, w, TaskActor::agent("bass_specialist")).error().code == "review.walk.not_permitted");
    {
        ChangeWalk none = w;
        for (auto& s : none.steps) s.decision = WalkDecision::Rejected;
        CHECK(applyChangeWalk(person, none, TaskActor::user()).error().code == "review.walk.empty");
        ChangeWalk bad = w;  // a part that fails the checks (unknown note)
        bad.patch.modify[0].id = 999999;
        CHECK(applyChangeWalk(person, bad, TaskActor::user()).error().code == "review.walk.revalidate");
    }
    CHECK(events(store1) == e0 && song.snapshot("main").take().token.str() == head0);

    // The accepted steps: 1 (bar-1 change), 3 (bar-3 removal), 5 (bar-4 add).
    const NotePatch part = walkPatch(w);
    CHECK(part.add.size() == 1 && part.remove.size() == 1 && part.modify.size() == 1);
    const int m1 = patch.modify[0].pitch ? 0 : 1;
    const Composition expect = oracle(base, patch, {1}, {0}, {m1});
    auto applied = applyChangeWalk(person, w, TaskActor::user(), "keep three");
    CHECK(applied.ok());
    const auto head = song.snapshot("main").take();
    CHECK(notes(head.envelope.score) == notes(expect));
    const std::string want = "keep three - Walk of proposal " + cand.recordHash.substr(0, 12) + ": accepted steps 1, 3, 5 of 5";
    CHECK(walkLabel(w, "keep three") == want);
    CHECK(head.revision.reason.find(want) != std::string::npos);
    {
        const auto after = loadCandidate(song, cand.recordHash).take();  // candidate unchanged
        CHECK(after.recordHash == candBefore.recordHash && after.envelope.score.tracks[0].notes.size() == candBefore.envelope.score.tracks[0].notes.size());
    }
    // The branch moved: applying again is stale and writes nothing.
    const std::size_t e1 = events(store1);
    CHECK(applyChangeWalk(person, w, TaskActor::user()).error().code == "ws.service.stale");
    CHECK(events(store1) == e1);

    // Another branch (T010, T011): a record naming another branch, and a record naming none applied on a draft branch,
    // are refused with ws.bridge.branch before anything is written, with some and with every step accepted.
    {
        auto other = song.createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).take();
        auto onOther = ws::DocumentBridge::attach(song, "other").take();
        const std::size_t e2 = events(store1);
        ChangeWalk elsewhere = w;
        elsewhere.record.branch = other.id;
        CHECK(applyChangeWalk(person, elsewhere, TaskActor::user()).error().code == "ws.bridge.branch");
        ChangeWalk elsewhereAll = elsewhere;
        for (auto& s : elsewhereAll.steps) s.decision = WalkDecision::Accepted;
        CHECK(applyChangeWalk(person, elsewhereAll, TaskActor::user()).error().code == "ws.bridge.branch");
        ChangeWalk unnamed = w;
        unnamed.record.branch.reset();
        CHECK(applyChangeWalk(onOther, unnamed, TaskActor::user()).error().code == "ws.bridge.branch");
        ChangeWalk unnamedAll = elsewhereAll;
        unnamedAll.record.branch.reset();
        CHECK(applyChangeWalk(onOther, unnamedAll, TaskActor::user()).error().code == "ws.bridge.branch");
        CHECK(applyChangeWalk(person, unnamed, TaskActor::user()).error().code == "ws.service.stale");  // on main: the stale rule
        CHECK(events(store1) == e2);
    }

    // Planted: a walk that applies a rejected step (step 2) gives a different version than the oracle.
    {
        ChangeWalk planted = w;
        planted.steps[1].decision = WalkDecision::Accepted;
        const Composition got = *checkNotePatch(base, IngestScope::song("bass_specialist"), walkPatch(planted)).candidate;
        const bool caught = notes(got) != notes(expect);
        std::printf("planted walk applying rejected step 2 -> %s\n", caught ? "differs from the chosen steps" : "NOT caught");
        CHECK(caught);
    }

    // Accepting every step equals the MG-329 approval of the candidate (fresh song, same base and patch).
    {
        ws::MemoryWorkspaceStore store2;
        ws::IdGenerator ids2;
        auto song2 = ws::WorkspaceService::create(store2, "walk2", ids2).take();
        auto person2 = ws::DocumentBridge::attach(song2).take();
        CHECK(person2.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions2(store2, ids2, mgtest::StepClock{});
        const auto sid2 = mgtest::createModeSession(sessions2, ws::SessionMode::Guided, "main").take();
        auto cand2 = store(song2, sessions2, sid2, fivePatch(song2.snapshot("main").take().envelope.score)).take();
        auto all = startChangeWalk(song2, cand2.recordHash).take();
        for (std::size_t i = 1; i <= all.steps.size(); ++i) CHECK(decide(all, i, WalkDecision::Accepted).ok());
        CHECK(applyChangeWalk(person2, all, TaskActor::user()).ok());
        CHECK(notes(song2.snapshot("main").take().envelope.score) == notes(loadCandidate(song2, cand2.recordHash).take().envelope.score));
    }

    // Same bar and beat (T012): ordered by track name, then remove, change, add.
    {
        ws::MemoryWorkspaceStore store3;
        ws::IdGenerator ids3;
        auto song3 = ws::WorkspaceService::create(store3, "walk3", ids3).take();
        auto person3 = ws::DocumentBridge::attach(song3).take();
        Composition seed = mgtest::modeSong();
        Note extra;  // a second Bass note on bar 2 beat 1
        extra.id = seed.allocateId();
        extra.start = mgtest::kModeBar;
        extra.duration = mgtest::kModeBar / 2;
        extra.pitch = 60;
        seed.tracks[0].notes.push_back(extra);
        Track arp;
        arp.id = seed.allocateId();
        arp.name = "Arp";
        arp.role = TrackRole::Lead;
        Note a;
        a.id = seed.allocateId();
        a.start = mgtest::kModeBar;
        a.duration = mgtest::kModeBar / 2;
        a.pitch = 72;
        arp.notes.push_back(a);
        seed.tracks.push_back(arp);
        CHECK(person3.edit(seed, "seed").ok());
        SessionService sessions3(store3, ids3, mgtest::StepClock{});
        const auto sid3 = mgtest::createModeSession(sessions3, ws::SessionMode::Guided, "main").take();
        const auto session3 = sessions3.load(sid3).take();
        const auto* t3 = session3.task("bass@s01");
        CHECK(t3 != nullptr);
        auto base3 = song3.snapshot("main").take();
        NotePatch tie;
        tie.add = {NoteAdd{"Bass", 50, mgtest::kModeBar, mgtest::kModeBar / 4, 90}};
        StableId bar2 = 0;  // the fixture's own bar-2 note, not the extra one
        for (const auto& n : base3.envelope.score.tracks[0].notes)
            if (n.start == mgtest::kModeBar && n.id != extra.id) bar2 = n.id;
        CHECK(bar2 != 0);
        tie.remove = {bar2};
        NoteModify mb;
        mb.id = extra.id;
        mb.velocity = 70;
        NoteModify ma;
        ma.id = a.id;
        ma.velocity = 60;
        tie.modify = {mb, ma};
        auto r3 = checkNotePatch(base3.envelope.score, IngestScope::song(t3->record.role), tie);
        if (r3.outcome != IngestOutcome::Accepted) std::fprintf(stderr, "tie patch refused: %s\n", r3.issues.empty() ? "?" : r3.issues.front().code.c_str());
        CHECK(r3.outcome == IngestOutcome::Accepted);
        auto cand3 = storeIngestedCandidate(song3, ws::processIdGenerator(), t3->record.id,
                                            CandidateProvenance{t3->record.role, "offline", "scripted-fixture", true}, base3, r3,
                                            ws::UtcTime{1700000000000}).take();
        auto tw = startChangeWalk(song3, cand3.recordHash).take();
        CHECK(tw.steps.size() == 4);
        const std::vector<std::string> tieCues = {"~", "x", "~", "+"};
        const std::vector<std::string> tieTracks = {"Arp", "Bass", "Bass", "Bass"};
        for (std::size_t i = 0; i < 4; ++i)
            CHECK(tw.steps[i].bar == 2 && tw.steps[i].beat == 1 && tw.steps[i].cue == tieCues[i] && tw.steps[i].track == tieTracks[i]);
    }

    if (lockedPart()) return 1;
    if (readOnlySong(true) || readOnlySong(false)) return 1;
    std::printf("change walk: a locked part and a read-only song refused every walk and stayed as they were\n");

    std::printf("change walk: 5 steps in order, 3 accepted applied as one version, 5 refusals wrote nothing, full walk = approval\n");
    std::printf("change_walk_check: OK\n");
    return 0;
}

MG_TEST_MAIN(change_walk_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
