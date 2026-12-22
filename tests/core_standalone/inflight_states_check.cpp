// MG-2451 (extends MG-341), Qt-free: one mode per acceptance. never_sent, unknown and incomplete: the state is made,
// the workspace is reopened on the same memory store (a new service and journal, as after a restart), recovery and the
// pending list run twice, and the request keeps its own state, choices and explanation with 0 sends; a planted
// "recover and resend" stand-in (the journal has no resend switch to plant) must be caught by the same zero-send oracle.
// ac03: the connection status of a restored service says connected with the uncertain note and never "connecting"; the
// stale path (Retry pressed, check not back) says connecting with the same note; no transition resends or switches; the
// text with 0 uncertain requests is the old text byte for byte; a planted note without its count is caught; the journal
// request stays unknown. ac01: a second retry of a retried request is refused naming its retry child. No provider, no
// network.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/connection_status.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

struct World {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    TaskId task;
};

void setup(World& w) {
    w.svc.emplace(WorkspaceService::create(w.store, "inflight states").value());
    auto head = w.svc->snapshot("main").value();
    IdGenerator& ids = processIdGenerator();
    auto tx = std::move(w.store.write()).take();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{ids.next<IdKind::Task>().value(), s.id, "melody", "", head.revision.id, "[]", "[]", "claude-default", 1, 3,
                    TaskStatus::Queued, "", t, t};
    (void)tx->insertSession(s);
    (void)tx->insertTask(task);
    (void)tx->commit();
    w.task = task.id;
}

AttemptId intent(RequestJournal& j, const World& w) {
    IntentInput in;
    in.task = w.task;
    in.reserveMicros = 1000;
    in.billable = true;
    in.requestDigest = std::string(64, 'd');
    return j.recordIntent(in).value().attempt;
}

int sends = 0;  // every call of the counting sender
void countSend() { ++sends; }
mg::Status counting(const DispatchPermit&) {
    countSend();
    return mg::okStatus();
}

// The reopen: the first service is dropped and a new one opened on the same store; recovery and listing run twice.
// `plantResend`: the stand-in of a recovery that resends (must be caught by the zero-send oracle).
std::optional<PendingDecision> reopenAndList(World& w, const AttemptId& a, bool plantResend) {
    w.svc.reset();
    auto reopened = WorkspaceService::open(w.store);
    if (!reopened.ok()) return std::nullopt;
    w.svc.emplace(std::move(reopened).take());
    RequestJournal j(w.store);
    std::optional<PendingDecision> found;
    for (int round = 0; round < 2; ++round) {
        if (!j.recover().ok()) return std::nullopt;
        auto pend = j.pendingDecisions(100);
        if (!pend.ok()) return std::nullopt;
        found.reset();
        for (const auto& p : pend.value())
            if (p.attempt.id == a) found = p;
        if (plantResend && found && round == 0) countSend();
    }
    return found;
}

bool has(const std::vector<Resolution>& v, Resolution r) { return std::find(v.begin(), v.end(), r) != v.end(); }

// One state, made by `make`, then reopened; checks state, choices, explanation and zero sends.
int checkState(Outcome expected, const std::function<AttemptId(RequestJournal&, World&)>& make, const std::string& explanationPart) {
    for (bool plant : {false, true}) {
        World w;
        setup(w);
        AttemptId a;
        {
            RequestJournal j(w.store);
            a = make(j, w);
        }
        sends = 0;
        auto p = reopenAndList(w, a, plant);
        CHECK(p.has_value());
        const bool zeroSends = sends == 0;
        if (plant) {
            CHECK(!zeroSends);  // the planted resend is caught
            continue;
        }
        CHECK(zeroSends);
        CHECK(p->outcome == expected);
        CHECK(p->explanation.find(explanationPart) != std::string::npos);
        if (expected == Outcome::NeverSent) {
            CHECK(has(p->choices, Resolution::Send) && has(p->choices, Resolution::Abandon) && p->choices.size() == 2);
            auto rd = std::move(w.store.read()).take();
            CHECK(rd->attempt(a).value()->state == DispatchState::Intent);  // never promoted to unknown
        } else {
            CHECK(has(p->choices, Resolution::Retry) && has(p->choices, Resolution::Abandon) && p->choices.size() == 2);
        }
    }
    return 0;
}

int modeNeverSent() {
    return checkState(Outcome::NeverSent, [](RequestJournal& j, World& w) { return intent(j, w); }, "Nothing was charged");
}

int modeUnknown() {
    return checkState(Outcome::Unknown, [](RequestJournal& j, World& w) {
        const AttemptId a = intent(j, w);
        (void)j.beginDispatch(a);  // marked sent; the process "dies" before any outcome
        return a;
    }, "may already have been charged");
}

int modeIncomplete() {
    return checkState(Outcome::ResponseIncomplete, [](RequestJournal& j, World& w) {
        const AttemptId a = intent(j, w);
        (void)j.dispatch(a, counting);
        (void)j.recordIncomplete(a, "stream.no_message_stop", {});
        sends = 0;  // the first send was the original one; only later sends count
        return a;
    }, "Only part of the answer arrived");
}

int modeAc01() {
    World w;
    setup(w);
    RequestJournal j(w.store);
    const AttemptId a = intent(j, w);
    CHECK(j.dispatch(a, counting).ok());
    CHECK(j.recover().ok());  // dispatched -> uncertain
    ResolveOptions o;
    o.acknowledgePossibleDuplicateCharge = true;
    auto first = j.resolve(a, Resolution::Retry, Actor::user(), o);
    CHECK(first.ok() && first->retryAttempt);
    auto second = j.resolve(a, Resolution::Retry, Actor::user(), o);
    CHECK(!second.ok() && second.error().code == "ws.journal.state");
    CHECK(second.error().message.find("a retry already exists: " + first->retryAttempt->str()) != std::string::npos);
    // Exactly one child.
    auto rd = std::move(w.store.read()).take();
    int children = 0;
    for (const auto& other : rd->attempts(std::nullopt, 1000).value()) {
        auto e = rd->journalEntry(other.id).value();
        if (e && e->retryOf && *e->retryOf == a) ++children;
    }
    CHECK(children == 1);
    return 0;
}

int modeAc03() {
    using namespace mg::ai;
    // Note text.
    CHECK(uncertainRequestsNote(0).empty());
    CHECK(uncertainRequestsNote(1) == "; 1 request with no known outcome, not resent");
    CHECK(uncertainRequestsNote(2) == "; 2 requests with no known outcome, not resent");
    // A planted note without its count is caught by the same oracle.
    const auto noteNamesCount = [](const std::string& note, std::size_t n) { return note.find("; " + std::to_string(n) + " request") == 0; };
    CHECK(noteNamesCount(uncertainRequestsNote(3), 3));
    CHECK(!noteNamesCount("; requests with no known outcome, not resent", 3));

    // The journal: one unknown request.
    World w;
    setup(w);
    RequestJournal j(w.store);
    const AttemptId a = intent(j, w);
    CHECK(j.dispatch(a, counting).ok());
    CHECK(j.recover().ok());
    std::size_t uncertain = 0;
    for (const auto& p : j.pendingDecisions(100).value())
        if (p.outcome == Outcome::Unknown || p.outcome == Outcome::ResponseIncomplete) ++uncertain;
    CHECK(uncertain == 1);

    ConnectionStatusMachine m;
    std::vector<ConnectionTransition> ts;
    ts.push_back(m.connectRequested(ProviderKind::Claude, "Claude", "claude-model"));
    ts.push_back(m.connected("claude-model"));
    ProviderFailure outage = makeFailure(FailureKind::ServerError, "http.503", "unavailable", 503);
    ts.push_back(m.failed(outage));
    ts.push_back(m.retryRequested());
    // Stale path: the check is not back.
    const std::string stale = connectionStatusText(m.status(), uncertain);
    CHECK(stale.find("connecting") != std::string::npos && stale.find("; 1 request with no known outcome, not resent") != std::string::npos);
    ts.push_back(m.connected("claude-model"));
    // Restored service.
    const std::string restored = connectionStatusText(m.status(), uncertain);
    CHECK(m.status().state == ConnectionState::Connected);
    CHECK(restored.find("connected") != std::string::npos && restored.find("connecting") == std::string::npos);
    CHECK(restored == connectionStatusText(m.status()) + "; 1 request with no known outcome, not resent");
    CHECK(connectionStatusText(m.status(), 0) == connectionStatusText(m.status()));  // 0: unchanged byte for byte
    for (const auto& t : ts) CHECK(!t.resendsRequest && !t.switchesProvider);
    // The request is still unknown after the connection came back; nothing was sent.
    for (const auto& p : j.pendingDecisions(100).value())
        if (p.attempt.id == a) CHECK(p.outcome == Outcome::Unknown);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(inflight_states_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "never_sent") rc = modeNeverSent();
    else if (mode == "unknown") rc = modeUnknown();
    else if (mode == "incomplete") rc = modeIncomplete();
    else if (mode == "ac01") rc = modeAc01();
    else if (mode == "ac03") rc = modeAc03();
    else std::fprintf(stderr, "usage: inflight_states_check never_sent|unknown|incomplete|ac01|ac03\n");
    if (rc == 0) std::printf("inflight_states_check: OK (%s)\n", mode.c_str());
    return rc;
}
