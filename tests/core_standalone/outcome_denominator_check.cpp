// MG-2354 (R8-081, extends MG-177): every planned musical unit is counted once, and a request that may already have
// been processed is held for the person. Qt-free (links mg_core only); scripted and fault-injection mocks with a fake
// clock; nothing is sent anywhere.
//   tally  (backlog.r8_081.ac01): the outcome tally of planned units, its bounds and refusals, the batch tally, and the
//          planted MG-177 summary that counted successful answers only.
//   resend (backlog.r8_081.ac02): only rate limits repeat; a sent, possibly processed failure is held with the hold
//          text; refusals before sending, spend limits and an exhausted rate limit are not held; the fallback keeps the
//          held primary; containment with the durable MG-372 classification; the planted cleared mark.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/ai/batch_send.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/fault_injection_provider.h"
#include "midigenesis/ai/outcome_tally.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/workspace/retry_policy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::ai;

namespace {

const char* kPlantedPrompt = "PLANTED-PROMPT-TEXT-7731";
const char* kPlantedAnswer = "PLANTED-ANSWER-TEXT-4410";

const std::vector<FailureKind>& allKinds() {
    static const std::vector<FailureKind> k = {
        FailureKind::None, FailureKind::Offline, FailureKind::PolicyRefused, FailureKind::ConsentRequired, FailureKind::CredentialMissing,
        FailureKind::InvalidRequest, FailureKind::Authentication, FailureKind::Permission, FailureKind::NotFound, FailureKind::RateLimited,
        FailureKind::SpendLimit, FailureKind::Overloaded, FailureKind::ServerError, FailureKind::Timeout, FailureKind::Cancelled,
        FailureKind::Network, FailureKind::MalformedResponse, FailureKind::Refusal, FailureKind::Unsupported,
        FailureKind::RemoteFallbackRefused, FailureKind::LimitExceeded, FailureKind::ContextExhausted};
    return k;
}

StructuredResponse okReply(bool mock = false) {
    StructuredResponse r;
    r.ok = true;
    r.text = kPlantedAnswer;
    r.isMock = mock;
    r.stopReason = StopReason::EndTurn;
    return r;
}
StructuredResponse failed(FailureKind k, std::string code, int status = 0) {
    StructuredResponse r;
    r.failure = makeFailure(k, std::move(code), std::string("failure for ") + kPlantedPrompt, status);
    return r;
}
UnitOutcome unit(std::string name, StructuredResponse r, bool sent, bool music, bool mock = false) {
    return UnitOutcome{std::move(name), std::move(r), sent, music, mock};
}

std::vector<std::string> names(int n, const char* prefix = "unit") {
    std::vector<std::string> v;
    for (int i = 1; i <= n; ++i) v.push_back(std::string(prefix) + "-" + std::to_string(i));
    return v;
}

// The 12-unit planted run: 8 kept, 1 answered without music, 1 held (server error after sending), 1 refused before
// sending (offline), 0 cancelled, 1 not attempted.
std::vector<UnitOutcome> twelveUnitRun(const std::vector<std::string>& plan) {
    std::vector<UnitOutcome> o;
    for (int i = 0; i < 8; ++i) o.push_back(unit(plan[static_cast<std::size_t>(i)], okReply(i % 2 == 0), true, true, i % 2 == 0));
    o.push_back(unit(plan[8], okReply(), true, false));
    o.push_back(unit(plan[9], failed(FailureKind::ServerError, "http.500", 500), true, false));
    o.push_back(unit(plan[10], failed(FailureKind::Offline, "net.offline"), false, false));
    return o;  // plan[11] has no outcome
}

// The AC-1 check: the denominator is the plan and every group is counted.
bool tallyMeetsPlan(const OutcomeTally& t, int planned, int kept) {
    int sum = 0;
    for (const auto& [g, n] : t.counts) sum += n;
    return t.denominator == planned && sum == planned && t.counts.at(OutcomeGroup::MusicKept) == kept;
}

int partTally() {
    CHECK(outcomeGroupName(OutcomeGroup::MusicKept) == "music_kept");
    CHECK(outcomeGroupName(OutcomeGroup::AnsweredNoMusic) == "answered_no_music");
    CHECK(outcomeGroupName(OutcomeGroup::UncertainHeld) == "uncertain_held");
    CHECK(outcomeGroupName(OutcomeGroup::RefusedBeforeSend) == "refused_before_send");
    CHECK(outcomeGroupName(OutcomeGroup::Cancelled) == "cancelled");
    CHECK(outcomeGroupName(OutcomeGroup::NotAttempted) == "not_attempted");

    const auto plan = names(12);
    auto t = tallyOutcomes(plan, twelveUnitRun(plan));
    CHECK(t.ok());
    CHECK(tallyMeetsPlan(t.value(), 12, 8));
    CHECK(t->counts.at(OutcomeGroup::AnsweredNoMusic) == 1 && t->counts.at(OutcomeGroup::UncertainHeld) == 1 &&
          t->counts.at(OutcomeGroup::RefusedBeforeSend) == 1 && t->counts.at(OutcomeGroup::Cancelled) == 0 &&
          t->counts.at(OutcomeGroup::NotAttempted) == 1);
    CHECK(t->keptShare == 8.0 / 12.0);
    CHECK(t->units.at(OutcomeGroup::NotAttempted) == std::vector<std::string>{"unit-12"});
    CHECK(t->mockUnits.size() == 4);
    CHECK(t->heldFailures.size() == 1 && t->heldFailures[0].name == "unit-10" && t->heldFailures[0].kind == FailureKind::ServerError &&
          t->heldFailures[0].code == "http.500");
    std::set<std::string> seen;
    for (const auto& [g, list] : t->units)
        for (const auto& n : list) CHECK(seen.insert(n).second);
    CHECK(seen.size() == 12);
    // FR-009: no prompt or answer text in any kept list.
    for (const auto& [g, list] : t->units)
        for (const auto& n : list) CHECK(n.find("PLANTED") == std::string::npos);
    for (const auto& h : t->heldFailures) CHECK(h.code.find("PLANTED") == std::string::npos && h.name.find("PLANTED") == std::string::npos);

    // Cancelled before sending, cancelled after sending (held), a sent failure that was not processed (answered).
    CHECK(classifyUnitOutcome(unit("a", failed(FailureKind::Cancelled, "provider.cancelled"), false, false)) == OutcomeGroup::Cancelled);
    CHECK(classifyUnitOutcome(unit("a", failed(FailureKind::Cancelled, "provider.cancelled"), true, false)) == OutcomeGroup::UncertainHeld);
    CHECK(classifyUnitOutcome(unit("a", failed(FailureKind::Refusal, "provider.refusal"), true, false)) == OutcomeGroup::AnsweredNoMusic);
    CHECK(classifyUnitOutcome(unit("a", failed(FailureKind::RateLimited, "http.429", 429), true, false)) == OutcomeGroup::AnsweredNoMusic);
    CHECK(classifyUnitOutcome(unit("a", failed(FailureKind::ConsentRequired, "consent.required"), true, false)) == OutcomeGroup::RefusedBeforeSend);
    CHECK(classifyUnitOutcome(unit("a", failed(FailureKind::MalformedResponse, "stream.incomplete"), true, false)) == OutcomeGroup::UncertainHeld);
    CHECK(classifyUnitOutcome(unit("a", okReply(), true, false)) == OutcomeGroup::AnsweredNoMusic);

    // FR-003 (2026-12-31): a timeout after sending, then an offline retry. The song is in one group, and the first request stays listed.
    {
        UnitOutcome again = unit("a", failed(FailureKind::Offline, "net.offline"), false, false);
        again.earlier = {unit("", failed(FailureKind::Timeout, "api.timeout"), true, false), unit("", failed(FailureKind::RateLimited, "http.429", 429), true, false)};
        const auto held = tallyOutcomes({"a", "b"}, {again, unit("b", failed(FailureKind::ServerError, "http.500", 500), true, false)});
        CHECK(held.ok() && held->units.at(OutcomeGroup::RefusedBeforeSend) == std::vector<std::string>{"a"} && held->counts.at(OutcomeGroup::UncertainHeld) == 1);
        CHECK(held->heldFailures.size() == 2 && held->heldFailures[0].name == "a" && held->heldFailures[0].kind == FailureKind::Timeout &&
              held->heldFailures[0].code == "api.timeout" && held->heldFailures[1].name == "b");
        again.earlier.clear();  // the planted old rule: only the last attempt is looked at
        const auto lastOnly = tallyOutcomes({"a"}, {again});
        CHECK(lastOnly.ok() && lastOnly->heldFailures.empty());
    }
    // The caller knows that the request may have been processed, whatever the kind says (stopped by Offline while it ran).
    {
        UnitOutcome stopped = unit("a", failed(FailureKind::Offline, "net.offline"), false, false);
        CHECK(classifyUnitOutcome(stopped) == OutcomeGroup::RefusedBeforeSend);
        stopped.uncertain = true;
        CHECK(classifyUnitOutcome(stopped) == OutcomeGroup::UncertainHeld);
        const auto held = tallyOutcomes({"a"}, {stopped});
        CHECK(held.ok() && held->heldFailures.size() == 1 && held->heldFailures[0].kind == FailureKind::Offline);
    }
    // FR-004: the words, always over the plan.
    CHECK(outcomeSummary(t.value(), "song", "songs") == "12 songs planned, 8 kept, 1 earlier or last request may have been charged.");
    CHECK(keptShareText(t.value()) == "8 of 12 kept, 4 of them mock");
    {
        const auto one = tallyOutcomes({"a"}, {unit("a", okReply(), true, true)});
        CHECK(one.ok() && outcomeSummary(one.value(), "song", "songs") == "1 song planned, 1 kept, 0 earlier or last requests may have been charged.");
        CHECK(keptShareText(one.value()) == "1 of 1 kept");
    }
    CHECK(std::string(kAnsweredNoMusicWords) == "No usable music: the provider refused, or its answer had none.");

    // Bounds: 1 and 10,000 units add up; 0 and 10,001 are refused.
    for (int n : {1, 10000}) {
        const auto p = names(n);
        std::vector<UnitOutcome> o;
        for (int i = 0; i < n; i += 2) o.push_back(unit(p[static_cast<std::size_t>(i)], okReply(), true, true));
        auto big = tallyOutcomes(p, o);
        CHECK(big.ok() && tallyMeetsPlan(big.value(), n, (n + 1) / 2));
    }
    CHECK(tallyOutcomes({}, {}).error().code == "outcome.tally_invalid");
    CHECK(tallyOutcomes(names(10001), {}).error().code == "outcome.tally_invalid");
    CHECK(tallyOutcomes({"a", "a"}, {}).error().code == "outcome.tally_invalid");
    CHECK(tallyOutcomes({""}, {}).error().code == "outcome.tally_invalid");
    CHECK(tallyOutcomes({std::string(201, 'x')}, {}).error().code == "outcome.tally_invalid");
    auto unplanned = tallyOutcomes({"a"}, {unit("b", okReply(), true, true)});
    CHECK(!unplanned.ok() && unplanned.error().code == "outcome.tally_invalid" && unplanned.error().message.find("'b'") != std::string::npos);
    auto twice = tallyOutcomes({"a"}, {unit("a", okReply(), true, true), unit("a", okReply(), true, true)});
    CHECK(!twice.ok() && twice.error().code == "outcome.tally_invalid");

    // Batch: one missing item of a submitted batch is held; a pending batch is refused.
    BatchCollected c;
    c.ok = true;
    for (int i = 1; i <= 3; ++i) {
        BatchItemOutcome item;
        item.name = "b-" + std::to_string(i);
        item.response = okReply(true);
        c.items.push_back(item);
    }
    c.items[2].missing = true;
    c.items[2].response = StructuredResponse{};
    auto bt = tallyBatch(c, names(4, "b"), [](const BatchItemOutcome& i) { return i.name != "b-2"; });
    CHECK(bt.ok() && tallyMeetsPlan(bt.value(), 4, 1));
    CHECK(bt->counts.at(OutcomeGroup::UncertainHeld) == 1 && bt->units.at(OutcomeGroup::UncertainHeld)[0] == "b-3");
    CHECK(bt->counts.at(OutcomeGroup::AnsweredNoMusic) == 1 && bt->counts.at(OutcomeGroup::NotAttempted) == 1);
    // FR-006 (2026-12-31): the provider says that these two were not processed, so neither is held. Without a result it is.
    BatchCollected ended;
    ended.ok = true;
    for (const auto& [name, kind, code] : {std::tuple("b-1", FailureKind::Cancelled, "batch.canceled"), std::tuple("b-2", FailureKind::Timeout, "batch.expired")}) {
        BatchItemOutcome item;
        item.name = name;
        item.response = failed(kind, code);
        ended.items.push_back(item);
    }
    BatchItemOutcome gone;
    gone.name = "b-3";
    gone.missing = true;
    ended.items.push_back(gone);
    const auto et = tallyBatch(ended, names(3, "b"), {});
    CHECK(et.ok() && et->units.at(OutcomeGroup::Cancelled) == std::vector<std::string>{"b-1"} && et->units.at(OutcomeGroup::RefusedBeforeSend) == std::vector<std::string>{"b-2"});
    CHECK(et->units.at(OutcomeGroup::UncertainHeld) == std::vector<std::string>{"b-3"} && et->heldFailures.size() == 1 && et->heldFailures[0].code == "batch.missing");
    // FR-008: both were sent, and the tally says so beside the group.
    CHECK(et->notProcessed.size() == 2 && et->notProcessed[0].name == "b-1" && et->notProcessed[0].code == "batch.canceled" && et->notProcessed[0].last);
    CHECK(et->notProcessed[1].name == "b-2" && et->notProcessed[1].code == "batch.expired");
    BatchCollected pending;
    pending.pending = true;
    CHECK(tallyBatch(pending, names(4, "b"), {}).error().code == "outcome.tally_invalid");

    // Planted revert (SC-005): the MG-177 summary counted successful answers only, so its denominator is 8, not 12.
    OutcomeTally old;
    for (const auto& o : twelveUnitRun(plan))
        if (o.response.ok && o.musicStored) {
            ++old.denominator;
            ++old.counts[OutcomeGroup::MusicKept];
        }
    CHECK(old.denominator == 8);
    CHECK(!tallyMeetsPlan(old, 12, 8));
    return 0;
}

// ---------------- resend ----------------
class FakeClock : public BudgetClock {
public:
    std::int64_t nowMs() override { return now; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        if (cancel) return false;
        now += ms;
        return true;
    }
    std::int64_t now = 1'000'000;
};

std::unique_ptr<ScriptedModelProvider> scripted(int replies) {
    std::vector<StructuredResponse> s;
    for (int i = 0; i < replies; ++i) s.push_back(okReply(true));
    return std::make_unique<ScriptedModelProvider>("scripted", offlineCapabilities(), s);
}

struct Run {
    StructuredResponse r;
    int innerCalls = 0;
};

Run throughBudget(FaultClass fault, int status = 0) {
    FaultSchedule sch;
    sch.id = "mg2354";
    FaultEntry e;
    e.call = 1;
    e.fault = fault;
    e.httpStatus = status;
    sch.entries.push_back(e);
    FaultInjectionProvider inner(scripted(3), sch);
    FakeClock clock;
    BudgetedProvider b(inner, BudgetLimits{}, PriceTable{}, {}, &clock);
    b.setRetryPolicy(resilientRetryPolicy());
    StructuredRequest req;
    req.turns = {{"user", kPlantedPrompt}};
    req.maxTokens = 64;
    Run out;
    out.r = b.send(req);
    out.innerCalls = inner.counted();
    return out;
}

bool heldOk(const StructuredResponse& r) {
    return !r.ok && r.failure.held && r.failure.message.find(kHeldSuffix) != std::string::npos;
}

int partResend() {
    // The rule pinned for every kind under every policy.
    for (FailureKind k : allKinds()) {
        if (k == FailureKind::None) continue;
        ProviderFailure f = makeFailure(k, "x.code", "m", k == FailureKind::RateLimited ? 429 : 0);
        f.retryable = true;
        for (const RetryPolicy& p : {resilientRetryPolicy(), rateLimitOnlyPolicy(2, 60000)}) {
            const auto d = decideRetry(p, f, 0, 0);
            CHECK(d.retry == (k == FailureKind::RateLimited));
        }
        if (k == FailureKind::RateLimited) continue;
        RetryPolicy hand;
        hand.retryOn = {FailureKind::RateLimited, k};
        auto v = validateRetryPolicy(hand);
        CHECK(!v.ok() && v.error().code == "retry.invalid_policy" && v.error().message.find("held") != std::string::npos);
        CHECK(!decideRetry(hand, f, 0, 0).retry);
    }

    // Through the budget loop: one inner call for every possibly processed failure, two for a rate limit then success.
    for (FaultClass fc : {FaultClass::ServerError, FaultClass::Timeout, FaultClass::UncertainDelivery, FaultClass::TruncatedStream}) {
        const Run run = throughBudget(fc);
        CHECK(run.innerCalls == 1);
        CHECK(heldOk(run.r));
    }
    const Run overload = throughBudget(FaultClass::ServerError, 529);
    CHECK(overload.innerCalls == 1 && heldOk(overload.r) && overload.r.failure.kind == FailureKind::Overloaded);
    const Run rate = throughBudget(FaultClass::RateLimited);
    CHECK(rate.innerCalls == 2 && rate.r.ok && !rate.r.failure.held);
    // Not held: a refusal and a malformed answer (sent, not possibly processed).
    const Run refusal = throughBudget(FaultClass::Refusal);
    CHECK(refusal.innerCalls == 1 && !refusal.r.ok && !refusal.r.failure.held);

    // Not held: refusals before sending, a spend limit, and a rate limit still refused after the last retry.
    for (FailureKind k : {FailureKind::Offline, FailureKind::ConsentRequired, FailureKind::CredentialMissing, FailureKind::SpendLimit}) {
        std::vector<StructuredResponse> script{failed(k, k == FailureKind::SpendLimit ? "http.402" : "x.refused", k == FailureKind::SpendLimit ? 402 : 0)};
        ScriptedModelProvider inner("scripted", offlineCapabilities(), script);
        FakeClock clock;
        BudgetedProvider b(inner, BudgetLimits{}, PriceTable{}, {}, &clock);
        StructuredRequest req;
        req.turns = {{"user", "hello"}};
        req.maxTokens = 64;
        const auto r = b.send(req);
        CHECK(!r.ok && !r.failure.held && r.failure.message.find(kHeldSuffix) == std::string::npos);
        CHECK(inner.calls() == 1);
    }
    {
        BudgetLimits one;
        one.maxRequests = 1;  // the budget refuses the second request before sending
        ScriptedModelProvider inner("scripted", offlineCapabilities(), {okReply(true)});
        FakeClock clock;
        BudgetedProvider b(inner, one, PriceTable{}, {}, &clock);
        StructuredRequest req;
        req.turns = {{"user", "hello"}};
        req.maxTokens = 64;
        CHECK(b.send(req).ok);
        const auto r = b.send(req);
        CHECK(!r.ok && !r.failure.held && inner.calls() == 1);
    }
    {
        FaultSchedule sch;
        sch.id = "rate-exhausted";
        for (int c = 1; c <= 4; ++c) {
            FaultEntry e;
            e.call = c;
            e.fault = FaultClass::RateLimited;
            sch.entries.push_back(e);
        }
        FaultInjectionProvider inner(scripted(4), sch);
        FakeClock clock;
        BudgetedProvider b(inner, BudgetLimits{}, PriceTable{}, {}, &clock);
        b.setRetryPolicy(resilientRetryPolicy());
        StructuredRequest req;
        req.turns = {{"user", "hello"}};
        req.maxTokens = 64;
        const auto r = b.send(req);
        CHECK(!r.ok && r.failure.kind == FailureKind::RateLimited && !r.failure.held && inner.counted() == 3);
    }

    // The fallback after a held primary answers, and the notice keeps the held primary failure.
    {
        FaultSchedule sch;
        sch.id = "fallback";
        FaultEntry e;
        e.call = 1;
        e.fault = FaultClass::ServerError;
        sch.entries.push_back(e);
        FaultInjectionProvider primaryInner(scripted(1), sch);
        FakeClock clock;
        BudgetedProvider primary(primaryInner, BudgetLimits{}, PriceTable{}, {}, &clock);
        ScriptedModelProvider local("local-fallback", offlineCapabilities(), {okReply(true)});
        StructuredRequest req;
        req.turns = {{"user", "hello"}};
        req.maxTokens = 64;
        FallbackNotice notice;
        const auto r = sendWithVisibleFallback(primary, &local, req, &notice);
        CHECK(r.ok && notice.usedFallback && notice.primaryFailure.held);
        CHECK(notice.primaryFailure.message.find(kHeldSuffix) != std::string::npos);
        CHECK(primaryInner.counted() == 1 && local.calls() == 1);
    }

    // Containment with the durable MG-372 classification (every kind, sent; the ServerError variants).
    std::vector<ProviderFailure> table;
    for (FailureKind k : allKinds()) {
        if (k == FailureKind::None) continue;
        table.push_back(makeFailure(k, "x.code", "m"));
    }
    for (int st : {500, 502, 503, 501, 507, 599}) {
        for (bool retryable : {true, false}) {
            auto f = makeFailure(FailureKind::ServerError, "http." + std::to_string(st), "m", st);
            f.retryable = retryable;
            table.push_back(f);
        }
    }
    table.push_back(makeFailure(FailureKind::MalformedResponse, "stream.incomplete", "m"));
    table.push_back(makeFailure(FailureKind::MalformedResponse, "provider.stream_idle", "m"));
    table.push_back(makeFailure(FailureKind::Overloaded, "http.529", "m", 529));
    table.push_back(makeFailure(FailureKind::PolicyRefused, "net.dns_failed", "m"));
    for (const auto& f : table) {
        const auto c = mg::ws::classifyFailure(f);
        const bool asks = c.cls == mg::ws::FailureClass::Ambiguous || (c.cls == mg::ws::FailureClass::Paused && f.kind == FailureKind::Overloaded);
        if (asks) CHECK(possiblyProcessed(f));
        if (possiblyProcessed(f)) CHECK(c.cls != mg::ws::FailureClass::Transient);
    }
    CHECK(!possiblyProcessed(makeFailure(FailureKind::RateLimited, "http.429", "m", 429)));
    CHECK(!possiblyProcessed(makeFailure(FailureKind::SpendLimit, "http.402", "m", 402)));

    // Planted revert (SC-005): the same result with the mark cleared fails the held check.
    StructuredResponse cleared = throughBudget(FaultClass::ServerError).r;
    CHECK(heldOk(cleared));
    cleared.failure.held = false;
    CHECK(!heldOk(cleared));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(outcome_denominator_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    int rc = 1;
    if (part == "tally") rc = partTally();
    else if (part == "resend") rc = partResend();
    else std::fprintf(stderr, "usage: outcome_denominator_check tally|resend\n");
    if (rc) return rc;
    std::printf("outcome_denominator_check: OK %s\n", part.c_str());
    return 0;
}
