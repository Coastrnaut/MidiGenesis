// MG-2788 (extends MG-370) Qt-free check, backlog.r8_515.ac01: resume never resends a single provider request (a request
// journal attempt of a session task, not a durable tool-loop turn). Three unresolved outcomes - unknown, response
// incomplete, in flight at a stop - through both person paths (PauseControl; SessionControls pause, save and close,
// reopen, resume). A counting sender stands behind the journal's only send path; sender calls, recorded requests, sent
// requests, pending decisions and the song branch head are compared before and after resume. A planted faulty resume
// that re-sends the request must be caught. Scripted fixtures, in-memory store, no provider, no key, no network: these
// fixtures are not evidence of any real run.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/pause_resume.h"
#include "midigenesis/orchestration/session_controls.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

std::string digest(int n) {
    std::string s(64, 'b');
    s[63] = static_cast<char>('0' + (n % 10));
    return s;
}

struct RunCounts {
    int senderCalls = 0;
    std::size_t attempts = 0;
    std::size_t sent = 0;  // attempts that left the intent state (a dispatch mark was written)
    std::vector<std::string> pending;  // "<attempt>:<outcome>"
    std::string head;                  // song branch head revision
    bool operator==(const RunCounts& o) const {
        return senderCalls == o.senderCalls && attempts == o.attempts && sent == o.sent && pending == o.pending && head == o.head;
    }
};

struct Rig {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ws::RequestJournal> journal;
    std::optional<PauseControl> pause;
    std::optional<SessionControls> controls;
    ws::SessionId sid;
    std::string branch;
    int senderCalls = 0;
    std::string error;

    Rig(ws::SessionMode mode, std::string br) : branch(std::move(br)) {
        song.emplace(ws::WorkspaceService::create(store, "resume", ids).take());
        auto person = ws::DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) error = "seed";
        if (branch != "main" && !song->createBranch(branch, ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) error = "branch";
        sessions.emplace(store, ids, mgtest::StepClock{});
        journal.emplace(store, ids, mgtest::StepClock{});
        pause.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
        controls.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(*sessions, mode, branch);
        if (!s.ok()) error = s.error().code;
        else sid = s.value();
    }
    Status move(const std::string& key, TaskState to) { return mgtest::moveTask(*sessions, sid, key, to, TaskActor::systemActor()); }
    Status startTask(const std::string& key) {
        if (auto s = move(key, TaskState::Ready); !s.ok()) return s;
        return move(key, TaskState::Running);
    }
    // The counting sender: the only way a request leaves (journal dispatch with its single-use permit).
    Status send(const ws::AttemptId& a) {
        return journal->dispatch(a, [this](ws::DispatchPermit p) -> Status {
            if (auto s = p.consume(); !s.ok()) return s;
            ++senderCalls;
            return okStatus();
        });
    }
    Result<ws::AttemptId> dispatchedRequest(const std::string& key, int n) {
        auto in = journal->recordIntent(ws::IntentInput{mgtest::taskId(*sessions, sid, key), 100, true, digest(n), std::nullopt, std::nullopt, std::nullopt});
        if (!in.ok()) return in.error();
        if (auto s = send(in.value().attempt); !s.ok()) return s.error();
        return in.value().attempt;
    }
    RunCounts snap() {
        RunCounts s;
        s.senderCalls = senderCalls;
        const auto atts = store.read().take()->attemptsForSession(sid).take();
        s.attempts = atts.size();
        for (const auto& a : atts)
            if (a.state != ws::DispatchState::Intent && !(a.state == ws::DispatchState::Cancelled)) ++s.sent;
        for (const auto& d : journal->pendingDecisions(1000).take())
            s.pending.push_back(d.attempt.id.str() + ":" + std::string(ws::outcomeName(d.outcome)));
        s.head = song->snapshot(branch).take().revision.id.str();
        return s;
    }
    bool pendingWith(const ws::AttemptId& a, ws::Outcome o) {
        for (const auto& d : journal->pendingDecisions(1000).take()) {
            if (d.attempt.id != a) continue;
            bool retry = false, abandon = false;
            for (auto c : d.choices) {
                retry = retry || c == ws::Resolution::Retry;
                abandon = abandon || c == ws::Resolution::Abandon;
            }
            return d.outcome == o && retry && abandon;
        }
        return false;
    }
    Status approveAndStart() {
        auto d = GuidedMode(*song, *sessions, ids, mgtest::StepClock{}).decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok");
        if (!d.ok()) return d.error();
        auto st = controls->start(sid, TaskActor::user());
        if (!st.ok()) return st.error();
        return okStatus();
    }
};

// The planted fault: a "resume" that, after the real one, retries the unresolved request by itself and sends it again.
void faultyResumeResend(Rig& r, const ws::AttemptId& a, const std::string& key) {
    ws::ResolveOptions o;
    o.acknowledgePossibleDuplicateCharge = true;
    auto res = r.journal->resolve(a, ws::Resolution::Retry, ws::Actor::user(), o);
    if (!res.ok() || !res.value().retryAttempt) return;
    (void)r.move(key, TaskState::Ready);
    (void)r.move(key, TaskState::Running);
    (void)r.send(*res.value().retryAttempt);
}

}  // namespace

MG_TEST_MAIN(mg2788_resume_no_resend_check) {
    // Scenario A (US1/AC1): unknown outcome, PauseControl pause -> settle -> resume.
    {
        Rig r(ws::SessionMode::Collaborative, "draft-1");
        check(r.error.empty(), "A rig");
        check(r.startTask("form@song").ok(), "A start task");
        auto a = r.dispatchedRequest("form@song", 1);
        check(a.ok(), "A dispatched request");
        check(r.journal->recover().ok(), "A recover (stop between send and answer)");
        check(r.pendingWith(a.value(), ws::Outcome::Unknown), "A unknown before resume");
        const RunCounts before = r.snap();
        auto p = r.pause->requestPause(r.sid, TaskActor::user(), "break");
        check(p.ok(), "A pause");
        check(r.pause->settle(r.sid).ok(), "A settle");
        auto rep = r.pause->resume(r.sid, TaskActor::user());
        check(rep.ok(), "A resume");
        const RunCounts after = r.snap();
        check(before == after, "A snapshot unchanged by pause and resume");
        check(r.pendingWith(a.value(), ws::Outcome::Unknown), "A still a pending decision (unknown, retry/abandon)");
        auto d = r.journal->beginDispatch(a.value());
        check(!d.ok(), "A dispatch refused after resume");
        check(r.senderCalls == 1, "A sender called once in total (the original send only)");
        std::printf("scenario unknown via pause control: sends on resume %d, new requests %d\n", after.senderCalls - before.senderCalls,
                    static_cast<int>(after.attempts - before.attempts));

        // Planted fault on the same session: the comparison must flag a resume that re-sends.
        faultyResumeResend(r, a.value(), "form@song");
        const RunCounts faulty = r.snap();
        const bool caught = !(faulty == after) && faulty.senderCalls > after.senderCalls;
        check(caught, "planted re-send flagged");
        std::printf("planted fault (resume re-sends the single request): %s\n", caught ? "caught" : "MISSED");
    }
    // Scenario B (US1/AC2): response incomplete, SessionControls pause -> resume.
    {
        Rig r(ws::SessionMode::Guided, "main");
        check(r.error.empty(), "B rig");
        check(r.approveAndStart().ok(), "B approve and start");
        check(r.startTask("form@song").ok(), "B start task");
        auto a = r.dispatchedRequest("form@song", 2);
        check(a.ok(), "B dispatched request");
        check(r.journal->recordIncomplete(a.value(), "stream.incomplete", ws::Usage{}).ok(), "B incomplete answer");
        const RunCounts before = r.snap();
        check(r.controls->pause(r.sid, TaskActor::user()).ok(), "B pause");
        auto res = r.controls->resume(r.sid, TaskActor::user(), true);
        check(res.ok(), "B resume");
        const RunCounts after = r.snap();
        check(before == after, "B snapshot unchanged");
        check(r.pendingWith(a.value(), ws::Outcome::ResponseIncomplete), "B still a pending decision (response incomplete)");
        check(!r.journal->beginDispatch(a.value()).ok(), "B dispatch refused after resume");
        std::printf("scenario response incomplete via session controls: sends on resume %d, new requests %d\n",
                    after.senderCalls - before.senderCalls, static_cast<int>(after.attempts - before.attempts));
        // Agent resume refused (sends nothing either).
        check(!r.controls->resume(r.sid, TaskActor::systemActor(), true).ok(), "B agent resume refused");
        check(r.snap() == after, "B refused resume changed nothing");
    }
    // Scenario C (US2): in flight at a stop, SessionControls save and close -> reopen -> resume; then the person's retry.
    {
        Rig r(ws::SessionMode::Guided, "main");
        check(r.error.empty(), "C rig");
        check(r.approveAndStart().ok(), "C approve and start");
        check(r.startTask("form@song").ok(), "C start task");
        auto a = r.dispatchedRequest("form@song", 3);
        check(a.ok(), "C dispatched request (in flight)");
        auto closed = r.controls->saveAndClose(r.sid, TaskActor::user());
        check(closed.ok(), "C save and close");
        const RunCounts before = r.snap();
        // Opening the project again: the session restart rule and the journal recovery (no dispatch either way).
        check(r.controls->reopen(r.sid).ok(), "C reopen");
        check(r.journal->recover().ok(), "C journal recovery on open");
        check(r.pendingWith(a.value(), ws::Outcome::Unknown), "C in-flight request reads unknown after reopen");
        auto res = r.controls->resume(r.sid, TaskActor::user(), true);
        check(res.ok(), std::string("C resume") + (res.ok() ? "" : ": " + res.error().code));
        const RunCounts after = r.snap();
        check(after.senderCalls == before.senderCalls && after.attempts == before.attempts && after.sent == before.sent &&
                  after.head == before.head,
              "C no send, no new request, no new dispatch mark, song unchanged");
        check(r.pendingWith(a.value(), ws::Outcome::Unknown), "C still a pending decision");
        check(!r.journal->beginDispatch(a.value()).ok(), "C dispatch refused after resume");
        std::printf("scenario in flight at a stop via save, reopen and resume: sends on resume %d, new requests %d\n",
                    after.senderCalls - before.senderCalls, static_cast<int>(after.attempts - before.attempts));
        // A second resume is refused and sends nothing.
        check(!r.controls->resume(r.sid, TaskActor::user(), true).ok(), "C second resume refused (nothing to resume)");
        check(r.snap() == after, "C second resume changed nothing");
        // US2/AC2: the person's explicit retry records exactly one new request (the person's decision, not resume's).
        ws::ResolveOptions o;
        o.acknowledgePossibleDuplicateCharge = true;
        auto retry = r.journal->resolve(a.value(), ws::Resolution::Retry, ws::Actor::user(), o);
        check(retry.ok() && retry.value().retryAttempt.has_value(), "C person's retry accepted");
        check(r.snap().attempts == after.attempts + 1 && r.senderCalls == after.senderCalls, "C retry records 1 new request, sends nothing yet");
    }
    // Scenario D (edge case): two unresolved single requests in one session, one unknown and one response incomplete.
    {
        Rig r(ws::SessionMode::Guided, "main");
        check(r.error.empty(), "D rig");
        check(r.approveAndStart().ok(), "D approve and start");
        check(r.startTask("form@song").ok() && r.startTask("rhythm@s01").ok(), "D start two tasks");
        auto u = r.dispatchedRequest("form@song", 4);
        auto i = r.dispatchedRequest("rhythm@s01", 5);
        check(u.ok() && i.ok(), "D two dispatched requests");
        check(r.journal->recordIncomplete(i.value(), "stream.incomplete", ws::Usage{}).ok(), "D incomplete answer");
        check(r.journal->recover().ok(), "D recover (the other one becomes unknown)");
        const RunCounts before = r.snap();
        check(r.controls->pause(r.sid, TaskActor::user()).ok(), "D pause");
        auto res = r.controls->resume(r.sid, TaskActor::user(), true);
        check(res.ok(), std::string("D resume") + (res.ok() ? "" : ": " + res.error().code));
        const RunCounts after = r.snap();
        check(before == after, "D snapshot unchanged");
        check(r.pendingWith(u.value(), ws::Outcome::Unknown) && r.pendingWith(i.value(), ws::Outcome::ResponseIncomplete),
              "D both still pending decisions");
        std::printf("scenario two unresolved requests in one session: sends on resume %d, pending %d of 2\n",
                    after.senderCalls - before.senderCalls, static_cast<int>(after.pending.size()));
    }
    if (failures) return 1;
    std::printf("mg2788_resume_no_resend_check: OK\n");
    return 0;
}
