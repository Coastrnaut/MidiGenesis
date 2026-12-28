// Qt-free provider failover policy check (MG-493): links only mg_core, runs in every preset including core-only.
// Decision table for every failure kind (key failover only for 401/403 with key-file accounts; rate/spend/overload
// pause; everything else fails; never automatic, never another account outside key failover, never a remote
// fallback); the decorator (one inner call, not retryable, pause recorded with the MG-485 attempt); the pause log
// (pending, user-only, single resolution, choice/profile/consent rules, wait-and-retry reserves a new attempt and is
// refused when the budget is exhausted while the pause stays pending).
#include "mg_test_main.h"
#include <cstdio>
#include <exception>

#include "midigenesis/ai/failover_policy.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace ai = mg::ai;

ai::ProviderFailure failure(ai::FailureKind k, int status, std::string code = "") {
    return ai::makeFailure(k, code.empty() ? "http." + std::to_string(status) : code, "scripted", status, k == ai::FailureKind::RateLimited ? 2000 : -1);
}

int checkDecisions() {
    using K = ai::FailureKind;
    for (K k : {K::None, K::Offline, K::PolicyRefused, K::ConsentRequired, K::CredentialMissing, K::InvalidRequest, K::Authentication,
                K::Permission, K::NotFound, K::RateLimited, K::SpendLimit, K::Overloaded, K::ServerError, K::Timeout, K::Cancelled,
                K::Network, K::MalformedResponse, K::Refusal, K::Unsupported, K::RemoteFallbackRefused, K::LimitExceeded,
                K::ContextExhausted}) {
        for (bool keyFile : {false, true}) {
            const auto d = ai::decideFailover(ai::makeFailure(k, "x", "y", 0), keyFile);
            CHECK(!d.automaticRetry && !d.remoteFallbackAllowed);
            CHECK(d.accountSwitchAllowed == (d.action == ai::FailoverAction::KeyFailover));
            const bool auth = k == K::Authentication || k == K::Permission;
            const bool pause = k == K::RateLimited || k == K::SpendLimit || k == K::Overloaded;
            if (k == K::None) CHECK(d.action == ai::FailoverAction::None);
            else if (auth) CHECK(d.action == (keyFile ? ai::FailoverAction::KeyFailover : ai::FailoverAction::Fail));
            else if (pause) CHECK(d.action == ai::FailoverAction::Pause && d.choices.size() == 4 && d.reason);
            else CHECK(d.action == ai::FailoverAction::Fail);
        }
    }
    const auto rl = ai::decideFailover(failure(K::RateLimited, 429), true);
    CHECK(rl.reason == ai::PauseReason::RateLimited && rl.retryAfterMs == 2000 && !rl.accountSwitchAllowed);
    CHECK(ai::decideFailover(failure(K::Overloaded, 529), false).reason == ai::PauseReason::Overloaded);
    const auto sp = ai::decideFailover(failure(K::SpendLimit, 429, "enforced_spend_limit_reached"), true);
    CHECK(sp.reason == ai::PauseReason::SpendLimit && sp.explanation.find("raised") != std::string::npos);
    CHECK(ai::pauseChoiceFromName("switch_provider") == ai::PauseChoice::SwitchProvider);
    CHECK(!ai::pauseChoiceFromName("switch_account"));  // no such choice exists
    return 0;
}

class ScriptedProvider : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:failover"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++calls;
        auto r = ai::failedResponse(*this, next);
        r.failure.retryable = true;  // as an adapter would mark a 429
        return r;
    }
    int calls = 0;
    ai::ProviderFailure next = failure(ai::FailureKind::RateLimited, 429);
};

ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = "m";
    r.system = "s";
    r.turns.push_back(ai::ChatTurn{"user", "eight bars", {}, {}});
    r.maxTokens = 32;
    return r;
}

int checkDecoratorAndLog() {
    MemoryWorkspaceStore store;
    CHECK(WorkspaceService::create(store, "pause").ok());
    BudgetLimitValues lim;
    lim.maxRequests = 2;
    CHECK(ProviderBudgetLedger(store).openSession("song", lim).ok());
    DirectBudgetPort budgetPort(store);
    DirectPausePort pausePort(store);
    ScriptedProvider inner;
    PersistentBudgetProvider budget(inner, budgetPort, BudgetBinding{"song", "melody", "prof_claude", ""});
    FailoverPolicyProvider policy(budget, &pausePort, [&] { return budget.lastAttempt(); }, [] { return true; });
    auto r = policy.send(request());
    CHECK(!r.ok && inner.calls == 1 && !r.failure.retryable && r.failure.code == "http.429");
    CHECK(r.failure.message.find("wait and retry") != std::string::npos);
    CHECK(policy.lastDecision() && policy.lastDecision()->action == ai::FailoverAction::Pause && !policy.lastRecordError());
    ProviderPauseLog log(store);
    auto pending = log.pending();
    CHECK(pending.ok() && pending->size() == 1 && pending->front().reason == ai::PauseReason::RateLimited &&
          pending->front().retryAfterMs == 2000 && pending->front().attempt == *budget.lastAttempt());
    const ProviderAttemptId paused = pending->front().attempt;
    // Non-pause failures pass through unchanged and record nothing.
    inner.next = failure(ai::FailureKind::ServerError, 500);
    auto r2 = policy.send(request());
    CHECK(!r2.ok && r2.failure.retryable && inner.calls == 2 && log.pending()->size() == 1);
    // Authorization and rules.
    CHECK(log.resolve(paused, PauseResolution{ai::PauseChoice::Cancel, "", false}, Actor::agent("arranger")).error().code ==
          "ws.pause.not_authorized");
    CHECK(log.resolve(paused, PauseResolution{ai::PauseChoice::Cancel, "", false}, Actor::system()).error().code == "ws.pause.not_authorized");
    CHECK(log.resolve(paused, PauseResolution{ai::PauseChoice::SwitchProvider, "prof_claude", true}, Actor::user()).error().code ==
          "ws.pause.profile");
    CHECK(log.resolve(paused, PauseResolution{ai::PauseChoice::SwitchProvider, "prof_local", false}, Actor::user()).error().code ==
          "ws.pause.consent");
    // Wait and retry: the session limit (2 requests) is already used by the two attempts above -> refused, still pending.
    auto refused = log.resolve(paused, PauseResolution{ai::PauseChoice::WaitAndRetry, "", false}, Actor::user());
    CHECK(!refused.ok() && refused.error().code == "ws.budget.exceeded" && log.pending()->size() == 1);
    // A second session with room: the retry is a new, reserved attempt.
    MemoryWorkspaceStore store2;
    CHECK(WorkspaceService::create(store2, "pause2").ok());
    CHECK(ProviderBudgetLedger(store2).openSession("song", lim).ok());
    DirectBudgetPort bp2(store2);
    DirectPausePort pp2(store2);
    ScriptedProvider inner2;
    inner2.next = failure(ai::FailureKind::Overloaded, 529);
    PersistentBudgetProvider budget2(inner2, bp2, BudgetBinding{"song", "melody", "prof_claude", ""});
    FailoverPolicyProvider policy2(budget2, &pp2, [&] { return budget2.lastAttempt(); });
    CHECK(!policy2.send(request()).ok && inner2.calls == 1);
    ProviderPauseLog log2(store2);
    const ProviderAttemptId p2 = log2.pending()->front().attempt;
    auto retry = log2.resolve(p2, PauseResolution{ai::PauseChoice::WaitAndRetry, "", false}, Actor::user());
    CHECK(retry.ok() && retry->newAttempt && !(retry->newAttempt->id == p2) && retry->newAttempt->state == AttemptState::Reserved);
    CHECK(retry->newAttempt->providerProfile == "prof_claude" && retry->newAttempt->role == "melody");
    CHECK(inner2.calls == 1);  // resolving sends nothing
    auto usage = ProviderBudgetLedger(store2).usage("song");
    CHECK(usage.ok() && usage->requests == 2 && usage->attempts == 2);  // the original (failed_sent) + the new reservation
    CHECK(log2.pending()->empty());
    CHECK(log2.resolve(p2, PauseResolution{ai::PauseChoice::Cancel, "", false}, Actor::user()).error().code == "ws.pause.resolved");
    // Switch provider with consent confirmed, and offline/cancel resolutions record no attempt.
    CHECK(log.resolve(paused, PauseResolution{ai::PauseChoice::SwitchProvider, "prof_local", true}, Actor::user()).ok());
    CHECK(log.pending()->empty());
    auto unknown = log.resolve(processIdGenerator().next<IdKind::ProviderAttempt>().value(),
                               PauseResolution{ai::PauseChoice::Cancel, "", false}, Actor::user());
    CHECK(!unknown.ok() && unknown.error().code == "ws.pause.missing");
    // Without a port or an attempt id the result is still not retryable.
    ScriptedProvider bare;
    FailoverPolicyProvider noStore(bare, nullptr);
    auto r3 = noStore.send(request());
    CHECK(!r3.ok && !r3.failure.retryable && bare.calls == 1);
    // Key failover decisions pass the failure through (the account layer below already acted).
    ScriptedProvider authFail;
    authFail.next = failure(ai::FailureKind::Authentication, 401);
    FailoverPolicyProvider authPolicy(authFail, &pausePort, {}, [] { return true; });
    CHECK(!authPolicy.send(request()).ok && authPolicy.lastDecision()->action == ai::FailoverAction::KeyFailover);
    return 0;
}

// MG-5239 (FR-012, FR-013): "wait and try again" reserves the higher of the old amount and the old token estimate at today's
// price. The paused request held 1,000 input tokens (and 200 the conversation already held), 500 output tokens and 2,000
// millionths of a dollar: 1 dollar per million in, 2 out.
int checkRetryPrice() {
    struct Row {
        const char* what;
        std::optional<ai::ModelPrice> today;
        std::optional<std::int64_t> before, expected;  // expected without a value: refused with ws.pause.price
        std::int64_t limit = 0;                        // of the session, 0 = none
        const char* error = "ws.pause.price";
    };
    const auto price = [](double in, double out, std::optional<double> store = {}) {
        ai::ModelPrice p;
        p.model = "m";
        p.inputPerMTok = in;
        p.outputPerMTok = out;
        p.cacheWritePerMTok = store;
        return p;
    };
    ai::ModelPrice other = price(1, 2), half = price(1, 2);
    other.model = "another";
    half.outputPerMTok.reset();
    const std::vector<Row> rows = {
        {"the price went up", price(2, 4), 2000, 4000},
        {"the price went down", price(0.5, 1), 2000, 2000},
        {"stored input is dearer", price(1, 2, 1.25), 2000, 2250},
        {"stored input is cheaper", price(1, 2, 0.5), 2000, 2000},
        {"a part of a millionth is rounded up", price(1.0005, 2), 2000, 2001},
        {"a model that costs nothing", price(0, 0), 0, 0},
        {"no prices", {}, 2000, {}},
        {"only another model's price", other, 2000, {}},
        {"half a price", half, 2000, {}},
        {"the new amount is over the limit", price(2, 4), 2000, {}, 5000, "ws.budget.exceeded"},
    };
    for (const Row& row : rows) {
        MemoryWorkspaceStore store;
        CHECK(WorkspaceService::create(store, "price").ok());
        ProviderBudgetLedger ledger(store);
        BudgetLimitValues lim;
        lim.maxRequests = 5;
        lim.maxCostMicros = row.limit;
        CHECK(ledger.openSession("song", lim).ok());
        ReservationRequest rq;
        rq.sessionLabel = "song";
        rq.role = "melody";
        rq.providerProfile = "prof_claude";
        rq.model = "m";
        rq.inputTokens = 1000;
        rq.outputTokens = 500;
        rq.retainedContextTokens = 200;
        rq.costMicros = row.before;
        const auto first = ledger.reserve(rq);
        CHECK(first.ok() && ledger.markDispatched(first->id).ok());
        CHECK(ledger.settle(first->id, Settlement{SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "http.429"}).ok());
        const auto f = failure(ai::FailureKind::RateLimited, 429);
        ProviderPauseLog log(store);
        CHECK(log.record(first->id, ai::decideFailover(f, false), f).ok());
        PauseResolution res;
        res.choice = ai::PauseChoice::WaitAndRetry;
        if (row.today) CHECK(res.prices.set(*row.today).ok());
        const auto retry = log.resolve(first->id, res, Actor::user());
        if (!row.expected) {
            if (retry.ok() || retry.error().code != row.error || log.pending()->size() != 1 || ledger.usage("song")->requests != 1) {
                std::fprintf(stderr, "%s: not refused with %s, or something was reserved\n", row.what, row.error);
                return 1;
            }
            continue;
        }
        if (!retry.ok() || !retry->newAttempt || retry->newAttempt->reservedCostMicros != row.expected ||
            retry->newAttempt->retainedContextTokens != 200 || retry->newAttempt->reservedInputTokens != 1000 ||
            retry->newAttempt->reservedOutputTokens != 500 || !log.pending()->empty()) {
            std::fprintf(stderr, "%s: reserved %lld, expected %lld\n", row.what,
                         retry.ok() && retry->newAttempt ? static_cast<long long>(retry->newAttempt->reservedCostMicros.value_or(-1)) : -2LL,
                         static_cast<long long>(*row.expected));
            return 1;
        }
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(failover_policy_core_check) {
    try {
        if (checkDecisions()) return 1;
        if (checkDecoratorAndLog()) return 1;
        if (checkRetryPrice()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("failover_policy_check: OK\n");
    return 0;
}
