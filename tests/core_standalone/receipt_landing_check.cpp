// Qt-free MG-2448 check (specs/2448-mg-2448-extends-mg-339-durable-proposal-receipt): whether a timed-out edit landed,
// and the one-candidate restore with its true Original. On the memory reference store, one session, one task and
// request per case, all based on the same version.
// Modes:
//   landing          AC-1: uncertain request (song unchanged, then changed), intent-only request, received request
//                    waiting, received request whose notes were committed (landed, still landed after an undo), forged
//                    candidate base refused, unknown request refused; nothing stored.
//   landing-planted  the same oracle against MG-339's view (state from the request alone) must fail.
//   restore          AC-2: interrupted write (injected commit failure) restores 0 and recovery marks the request
//                    uncertain; a committed receipt restores exactly 1 after reopen, hashes verified, Original = the
//                    base version (hash checked) after two later edits; read-only works; nothing stored.
//   restore-planted  the same oracle with the Original taken from the latest head must fail.
// Scripted fixtures only; no provider, nothing dispatched.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <functional>
#include <optional>
#include <string>

#include "midigenesis/workspace/receipt_landing.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Result;

mg::Composition score(int top) {
    mg::Composition c;
    c.title = "Landing";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = i == 2 ? top : 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> svc;
    RevisionId base;
    SessionId session;
};

int init(World& w) {
    w.svc.emplace(WorkspaceService::create(w.store, "landing", w.ids).take());
    auto head = w.svc->snapshot("main").take();
    ChangeRequest r{"main", head.token.str(), envelopeFromScore(score(62)).take(), ChangeKind::ManualEdit, "base"};
    auto c = w.svc->commit(r, Actor::user());
    CHECK(c.ok());
    w.base = c.value().revision;
    auto tx = w.store.write().take();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{w.ids.next<IdKind::Session>().take(), head.branch.id, SessionMode::Guided, std::nullopt, "{}", SessionStatus::Active, t, t};
    CHECK(tx->insertSession(s).ok());
    CHECK(tx->commit().ok());
    w.session = s.id;
    return 0;
}

// One task on the base version and one request in `state`.
std::optional<AttemptId> request(World& w, DispatchState state) {
    auto tx = w.store.write().take();
    const UtcTime t = utcNow();
    TaskRecord task{w.ids.next<IdKind::Task>().take(), w.session, "harmony", "bar 1", w.base, "[]", "[]", "claude-default", 4, 2, TaskStatus::Running, "", t, t};
    AttemptRecord a{w.ids.next<IdKind::Attempt>().take(), task.id, state, 5000, {}, std::nullopt, t, t};
    if (!tx->insertTask(task).ok() || !tx->insertAttempt(a).ok() || !tx->commit().ok()) return std::nullopt;
    return a.id;
}

ReceiptInput receipt(const AttemptId& a, int top) {
    ReceiptInput in;
    in.attempt = a;
    in.proposed = envelopeFromScore(score(top)).take();
    in.provenance = "{\"role\":\"harmony\"}";
    return in;
}

Result<CommitResult> edit(World& w, int top, const char* why) {
    auto head = w.svc->snapshot("main").take();
    return w.svc->commit(ChangeRequest{"main", head.token.str(), envelopeFromScore(score(top)).take(), ChangeKind::ManualEdit, why}, Actor::user());
}

std::size_t events(WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

using LandingFn = std::function<Result<LandingState>(World&, const AttemptId&)>;
Result<LandingState> realLanding(World& w, const AttemptId& a) {
    auto r = editLanding(*w.svc, a, "main");
    if (!r.ok()) return r.error();
    return r.value().state;
}
// Planted fault: MG-339's view - a completed request counts as landed, anything else as not landed.
Result<LandingState> stateOnly(World& w, const AttemptId& a) {
    auto rec = w.store.read().value()->attempt(a).value();
    if (!rec) return Result<LandingState>::fail("ws.landing.not_found", "no request");
    return rec->state == DispatchState::Completed ? LandingState::Landed : LandingState::NotLandedUnchanged;
}

int checkLanding(const LandingFn& landing) {
    World w;
    if (init(w) != 0) return 1;
    RequestJournal j(w.store, w.ids);
    auto timedOut = request(w, DispatchState::Dispatched);
    auto neverSent = request(w, DispatchState::Intent);
    auto waiting = request(w, DispatchState::Dispatched);
    auto applied = request(w, DispatchState::Dispatched);
    CHECK(timedOut && neverSent && waiting && applied);
    CHECK(j.recordReceipt(receipt(*waiting, 72)).ok());
    auto appliedReceipt = j.recordReceipt(receipt(*applied, 74));
    CHECK(appliedReceipt.ok());
    auto rep = j.recover();
    CHECK(rep.ok() && rep.value().markedUncertain.size() == 1);
    const std::size_t e0 = events(w.store);

    CHECK(landing(w, *timedOut).value() == LandingState::NotLandedUnchanged);
    CHECK(landing(w, *neverSent).value() == LandingState::NotLandedUnchanged);
    CHECK(landing(w, *waiting).value() == LandingState::ReceivedNotLanded);
    CHECK(landing(w, *applied).value() == LandingState::ReceivedNotLanded);
    {
        auto full = editLanding(*w.svc, *timedOut, "main").take();
        CHECK(full.scoreUnchanged && full.baseRevision == w.base && full.headRevision == w.base && full.baseIsAncestor && !full.candidate);
        CHECK(full.requestOutcome == "unknown" && full.text().find("did not land") != std::string::npos);
    }
    // The applied request's notes reach the song (as an approval would), then the person edits another note.
    auto landedAs = edit(w, 74, "apply the received notes");
    CHECK(landedAs.ok());
    CHECK(landing(w, *applied).value() == LandingState::Landed);
    CHECK(landing(w, *waiting).value() == LandingState::ReceivedNotLanded);
    CHECK(landing(w, *timedOut).value() == LandingState::NotLandedChanged);
    {
        auto full = editLanding(*w.svc, *applied, "main").take();
        CHECK(full.landedRevision == landedAs.value().revision && !full.scoreUnchanged && full.candidate == appliedReceipt.value().candidate);
        CHECK(full.text().find("landed as version " + landedAs.value().revision.str()) != std::string::npos);
    }
    // Undo back to the base: still landed (its version is in the branch's history); the timed-out edit unchanged again.
    {
        auto head = w.svc->snapshot("main").take();
        CHECK(w.svc->restore("main", head.token.str(), w.base.str(), ChangeKind::Undo, "undo", Actor::user()).ok());
    }
    CHECK(landing(w, *applied).value() == LandingState::Landed);
    CHECK(landing(w, *timedOut).value() == LandingState::NotLandedUnchanged);
    // Candidate base assertion: a candidate stored against another version than its task's base is refused.
    {
        auto forged = request(w, DispatchState::Completed);
        CHECK(forged);
        auto rd = w.store.read().take();
        auto good = rd->candidateForAttempt(*waiting).value();
        CHECK(good);
        CandidateRecord bad = *good;
        bad.id = w.ids.next<IdKind::Candidate>().take();
        bad.attempt = *forged;
        bad.task = rd->attempt(*forged).value()->task;
        bad.baseRevision = landedAs.value().revision;
        rd.reset();
        auto tx = w.store.write().take();
        CHECK(tx->insertCandidate(bad).ok());
        CHECK(tx->commit().ok());
        CHECK(CODE(editLanding(*w.svc, *forged, "main"), "ws.landing.base_mismatch"));
        CHECK(CODE(restoreReceipt(*w.svc, *forged), "ws.landing.base_mismatch"));
    }
    CHECK(CODE(editLanding(*w.svc, w.ids.next<IdKind::Attempt>().take(), "main"), "ws.landing.not_found"));
    // FR-003a: only the base version's branch is reported on.
    CHECK(w.svc->createBranch("Other", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(CODE(editLanding(*w.svc, *applied, "Other"), "ws.landing.branch"));
    // Nothing is stored by the reports (the edits, undo and forged candidate above added their own events only).
    const std::size_t e1 = events(w.store);
    (void)editLanding(*w.svc, *applied, "main");
    (void)restoreReceipt(*w.svc, *applied);
    CHECK(events(w.store) == e1 && e1 >= e0);
    return 0;
}

using OriginalFn = std::function<Result<RevisionId>(World&, const AttemptId&)>;
Result<RevisionId> realOriginal(World& w, const AttemptId& a) {
    auto r = restoreReceipt(*w.svc, a);
    if (!r.ok()) return r.error();
    if (!r.value().original) return Result<RevisionId>::fail("ws.landing.not_found", "no candidate");
    return *r.value().original;
}
// Planted fault: generic latest-head recovery.
Result<RevisionId> headOriginal(World& w, const AttemptId&) { return w.svc->snapshot("main").take().revision.id; }

int checkRestore(const OriginalFn& original) {
    World w;
    if (init(w) != 0) return 1;
    auto interrupted = request(w, DispatchState::Dispatched);
    auto committed = request(w, DispatchState::Dispatched);
    CHECK(interrupted && committed);
    RequestJournal j(w.store, w.ids);
    w.store.failNextCommitForTest();
    CHECK(CODE(j.recordReceipt(receipt(*interrupted, 70)), "ws.store.io"));
    auto rc = j.recordReceipt(receipt(*committed, 71));
    CHECK(rc.ok());
    CHECK(restoreReceipt(*w.svc, *interrupted).value().count == 0);
    auto rep = j.recover();
    CHECK(rep.ok() && rep.value().markedUncertain.size() == 1 && rep.value().markedUncertain[0] == *interrupted);
    CHECK(restoreReceipt(*w.svc, *interrupted).value().count == 0);
    CHECK(edit(w, 80, "later edit 1").ok());
    CHECK(edit(w, 81, "later edit 2").ok());
    // Reopen (as after a crash) and restore.
    w.svc.emplace(WorkspaceService::open(w.store, w.ids).take());
    const std::size_t e0 = events(w.store);
    auto r = restoreReceipt(*w.svc, *committed);
    CHECK(r.ok() && r.value().count == 1 && r.value().candidate && r.value().candidate->id == rc.value().candidate);
    CHECK(r.value().proposedHash == rc.value().envelopeHash && envelopeHash(*r.value().proposed) == rc.value().envelopeHash);
    auto o = original(w, *committed);
    CHECK(o.ok() && o.value() == w.base);
    auto baseRec = w.store.read().value()->revision(w.base).value();
    CHECK(baseRec && r.value().originalHash == baseRec->envelopeHash);
    CHECK(w.svc->snapshot("main").take().revision.id != w.base);
    w.store.setReadOnly(true);
    CHECK(restoreReceipt(*w.svc, *committed).value().count == 1);
    w.store.setReadOnly(false);
    CHECK(events(w.store) == e0);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(receipt_landing_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "landing") {
            if (checkLanding(&realLanding) != 0) return 1;
            std::printf("receipt_landing_check: OK landing (4 states, landed after undo, base mismatch refused)\n");
            return 0;
        }
        if (mode == "restore") {
            if (checkRestore(&realOriginal) != 0) return 1;
            std::printf("receipt_landing_check: OK restore (0 after an interrupted write, 1 after reopen, Original is the base)\n");
            return 0;
        }
        if (mode == "landing-planted" || mode == "restore-planted") {
            std::fprintf(stderr, "planted run: the CHECK failure below is expected\n");
            const int rc = mode == "landing-planted" ? checkLanding(&stateOnly) : checkRestore(&headOriginal);
            CHECK(rc != 0);
            std::printf("receipt_landing_check: OK planted (%s caught)\n", mode.c_str());
            return 0;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "usage: receipt_landing_check landing|landing-planted|restore|restore-planted\n");
    return 2;
}
