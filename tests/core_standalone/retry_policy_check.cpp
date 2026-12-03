// Qt-free retry policy check (MG-372): links only mg_core, runs in every preset including core-only.
// The failure classification matrix (specs/372-mg-372-retry-policy/data-model.md), the limits rule and the decision
// table, then the shared mock-provider scenario (tests/core_standalone/retry_policy_scenario.h) on the memory store,
// with a read-only store refusal. Mock providers only; nothing is sent anywhere.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>

#include "retry_policy_scenario.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace ai = mg::ai;
using retry_scenario::http;
using retry_scenario::kind;

static_assert(kDefaultAutomaticAttempts == 3, "one try plus two automatic retries (MG-177 / official SDK default)");
static_assert(kDefaultMaxAttempts == 6 && kMaxAttemptsLimit == 10, "hard maximum default and limit");
static_assert(kDefaultAutomaticAttempts <= kDefaultMaxAttempts, "automatic maximum within the hard maximum");

FailureClass cls(const ai::ProviderFailure& f) { return classifyFailure(f).cls; }

int checkClassification() {
    // Transient: only an unresolvable host name before sending (proven unsent, nothing is resent).
    auto dns = classifyFailure(kind(ai::FailureKind::PolicyRefused, "net.dns_failed"));
    CHECK(dns.cls == FailureClass::Transient && dns.provenUnsent);
    // Owner rule (fix 2026-12-03, paper item 2): a server error or a timeout after sending may have been processed, so
    // its outcome is uncertain and it is held for the person (MG-341), never resent automatically.
    for (int s : {500, 502, 503, 408}) {
        const auto c = classifyFailure(http(s));
        CHECK(c.cls == FailureClass::Ambiguous && !c.provenUnsent && !c.incomplete);
        CHECK(decideRetryAction(c.cls, 1, RetryLimits{}) == RetryAction::AskPerson);
    }
    CHECK(cls(kind(ai::FailureKind::ServerError, "http.500")) == FailureClass::Ambiguous);  // status unknown
    // A provider "do not retry" hint makes a server error permanent.
    auto noRetry = http(500);
    noRetry.retryable = false;
    CHECK(cls(noRetry) == FailureClass::Permanent);
    // Ambiguous: 504, client timeout, network error after sending, early-ended stream.
    CHECK(cls(http(504)) == FailureClass::Ambiguous);
    CHECK(cls(kind(ai::FailureKind::Timeout, "provider.timeout")) == FailureClass::Ambiguous);
    CHECK(cls(kind(ai::FailureKind::Network, "net.unreachable")) == FailureClass::Ambiguous);
    auto cut = classifyFailure(kind(ai::FailureKind::Timeout, "provider.stream_idle"));
    CHECK(cut.cls == FailureClass::Ambiguous && cut.incomplete);
    CHECK(classifyFailure(kind(ai::FailureKind::Network, "stream.no_message_stop")).incomplete);
    // Paused: 429 (even with retry-after), 402, spend limit, 529 - the MG-493 rule.
    auto rl = classifyFailure(http(429, 500));
    CHECK(rl.cls == FailureClass::Paused && rl.pauseReason == ai::PauseReason::RateLimited);
    CHECK(classifyFailure(http(402)).pauseReason == ai::PauseReason::SpendLimit);
    CHECK(classifyFailure(kind(ai::FailureKind::SpendLimit, "http.400")).pauseReason == ai::PauseReason::SpendLimit);
    CHECK(classifyFailure(http(529)).pauseReason == ai::PauseReason::Overloaded);
    // Permanent: everything else, unknown statuses included.
    for (int s : {400, 401, 403, 404, 409, 413, 418, 499, 299}) CHECK(cls(http(s)) == FailureClass::Permanent);
    for (auto k : {ai::FailureKind::Authentication, ai::FailureKind::Permission, ai::FailureKind::InvalidRequest, ai::FailureKind::NotFound,
                   ai::FailureKind::Refusal, ai::FailureKind::MalformedResponse, ai::FailureKind::ContextExhausted, ai::FailureKind::Unsupported,
                   ai::FailureKind::PolicyRefused, ai::FailureKind::ConsentRequired, ai::FailureKind::CredentialMissing, ai::FailureKind::Offline,
                   ai::FailureKind::LimitExceeded, ai::FailureKind::RemoteFallbackRefused, ai::FailureKind::None})
        CHECK(cls(kind(k, "x.code")) == FailureClass::Permanent);
    CHECK(classifyFailure(kind(ai::FailureKind::ConsentRequired, "consent.required")).provenUnsent);
    // Cancelled.
    CHECK(cls(kind(ai::FailureKind::Cancelled, "provider.cancelled")) == FailureClass::Cancelled);
    CHECK(failureClassName(FailureClass::Transient) == "transient" && failureClassName(FailureClass::Ambiguous) == "ambiguous" &&
          failureClassName(FailureClass::Paused) == "paused" && failureClassName(FailureClass::Permanent) == "permanent" &&
          failureClassName(FailureClass::Cancelled) == "cancelled");
    return 0;
}

int checkDecisions() {
    CHECK(validateRetryLimits({}).ok());
    CHECK(validateRetryLimits({1, 1}).ok() && validateRetryLimits({10, 10}).ok());
    CHECK(!validateRetryLimits({0, 6}).ok() && validateRetryLimits({0, 6}).error().code == "ws.retry.limits");
    CHECK(!validateRetryLimits({4, 3}).ok() && !validateRetryLimits({3, 11}).ok());
    const RetryLimits d;
    CHECK(decideRetryAction(FailureClass::Transient, 1, d) == RetryAction::RetryNow);
    CHECK(decideRetryAction(FailureClass::Transient, 2, d) == RetryAction::RetryNow);
    CHECK(decideRetryAction(FailureClass::Transient, 3, d) == RetryAction::Exhausted);
    CHECK(decideRetryAction(FailureClass::Transient, 1, {1, 1}) == RetryAction::Exhausted);
    for (int n = 1; n <= 10; ++n) {
        CHECK(decideRetryAction(FailureClass::Ambiguous, n, d) == RetryAction::AskPerson);
        CHECK(decideRetryAction(FailureClass::Paused, n, d) == RetryAction::Pause);
        CHECK(decideRetryAction(FailureClass::Permanent, n, d) == RetryAction::Fail);
        CHECK(decideRetryAction(FailureClass::Cancelled, n, d) == RetryAction::Stop);
    }
    CHECK(retryActionName(RetryAction::RetryNow) == "retry_now" && retryActionName(RetryAction::AskPerson) == "ask_person" &&
          retryActionName(RetryAction::Pause) == "pause" && retryActionName(RetryAction::Fail) == "fail" &&
          retryActionName(RetryAction::Stop) == "stop" && retryActionName(RetryAction::Exhausted) == "exhausted" &&
          retryActionName(RetryAction::BudgetRefused) == "budget_refused");
    return 0;
}

int checkReadOnly() {
    MemoryWorkspaceStore ro(true);
    RequestJournal journal(ro);
    RetryPolicy policy(journal);
    AttemptId a = processIdGenerator().next<IdKind::Attempt>().value();
    auto r = policy.onFailure(a, http(503), {}, retry_scenario::nextOf());
    CHECK(!r.ok() && r.error().code == "ws.service.read_only");
    return 0;
}

// MG-359/370/371 integration: session-owned task status is left alone; pause admission and cancellation stop retries.
int checkSessionIntegration() {
    MemoryWorkspaceStore store;
    CHECK(WorkspaceService::create(store, "retry session").ok());
    RequestJournal journal(store);
    RetryPolicy policy(journal);
    policy.setKeepTaskStatus(true);
    {
        auto t = retry_scenario::newTask(store, "melody");
        retry_scenario::ScriptedProvider p({retry_scenario::dns()});
        auto run = runWithRetryPolicy(policy, p, retry_scenario::request(), retry_scenario::intentFor(t));
        CHECK(run.ok() && p.sends == 3 && run->steps.back().action == RetryAction::Exhausted);
        CHECK(retry_scenario::taskStatus(store, t.task) == TaskStatus::Running);  // left as the journal dispatch set it: the session owns tasks.status
        auto timeout = retry_scenario::newTask(store, "bass");
        retry_scenario::ScriptedProvider q({kind(ai::FailureKind::Timeout, "provider.timeout")});
        auto amb = runWithRetryPolicy(policy, q, retry_scenario::request(), retry_scenario::intentFor(timeout));
        CHECK(amb.ok() && retry_scenario::taskStatus(store, timeout.task) == TaskStatus::Running);
        auto r = policy.explicitRetry(amb->attempts[0], Actor::user(), retry_scenario::nextOf(), true);
        CHECK(r.ok() && retry_scenario::taskStatus(store, timeout.task) == TaskStatus::Running);
    }
    policy.setKeepTaskStatus(false);
    {
        // A pause after the first send: the granted retry is recorded but not dispatched.
        auto t = retry_scenario::newTask(store, "drums");
        retry_scenario::ScriptedProvider p({retry_scenario::dns()});
        int admitted = 0;
        RetryRunOptions o;
        o.admit = [&admitted]() -> mg::Status {
            if (admitted++ == 0) return mg::okStatus();
            return mg::Status::fail("orch.pause.paused", "the session is paused");
        };
        auto run = runWithRetryPolicy(policy, p, retry_scenario::request(), retry_scenario::intentFor(t), o);
        CHECK(run.ok() && p.sends == 1 && run->attempts.size() == 2 && run->stoppedBy && run->stoppedBy->code == "orch.pause.paused");
        CHECK(retry_scenario::attemptState(store, run->attempts[1]) == DispatchState::Intent);
    }
    {
        // Cancellation: no further request after the stop.
        auto t = retry_scenario::newTask(store, "pads");
        retry_scenario::ScriptedProvider p({retry_scenario::dns()});
        std::stop_source source;
        struct StopAfterSend final : ai::ModelProvider {
            ai::ModelProvider* inner = nullptr;
            std::stop_source* src = nullptr;
            std::string name() const override { return "stop-after-send"; }
            bool isMock() const override { return true; }
            ai::ProviderCapabilities capabilities() const override { return {}; }
            ai::StructuredResponse send(const ai::StructuredRequest& r) override {
                src->request_stop();
                return inner->send(r);
            }
        } wrapper;
        wrapper.inner = &p;
        wrapper.src = &source;
        RetryRunOptions o;
        o.stop = source.get_token();
        auto run = runWithRetryPolicy(policy, wrapper, retry_scenario::request(), retry_scenario::intentFor(t), o);
        CHECK(run.ok() && p.sends == 1 && run->stoppedBy && run->stoppedBy->code == "orch.retry.cancelled");
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(retry_policy_core_check) {
    try {
        if (checkClassification() || checkDecisions() || checkReadOnly() || checkSessionIntegration()) return 1;
        MemoryWorkspaceStore store;
        const std::string failure = retry_scenario::run([&]() -> WorkspaceStore& { return store; }, [] {});
        if (!failure.empty()) {
            std::fprintf(stderr, "%s\n", failure.c_str());
            return 1;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("retry_policy_check: OK\n");
    return 0;
}
