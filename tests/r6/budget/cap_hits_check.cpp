// MG-678 (R6-045): core.r6_cap_hits. Every attempt that crosses a budget cap counts one cap hit per crossed dimension
// for its call class (the request's role label; "unlabelled" when empty), refused or approved. Also the regression of the
// merged retry rule (dde52f17): only rate limits are resent automatically; 5xx, 529, 408, 504 and timeouts are sent
// once and handed back. Mock provider, fake clock, Qt-free, offline, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "budget_mock.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/workspace/retry_policy.h"

using namespace mg;
using namespace mg::r6budget;

#define CH_CHECK(x) do { if (!(x)) { std::printf("r6_cap_hits_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
ai::CapHitCount count(const ai::BudgetLedger& l, const std::string& cls, const std::string& dim) {
    auto c = l.capHits().find(cls);
    if (c == l.capHits().end()) return {};
    auto d = c->second.find(dim);
    return d == c->second.end() ? ai::CapHitCount{} : d->second;
}
}  // namespace

MG_TEST_MAIN(r6_cap_hits_check) {
    // US1.1: request limit 2, three lead_composer requests, no approver: the third is refused, 1 hit refused.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {okReply()});
        ai::BudgetLimits l;
        l.maxRequests = 2;
        FakeClock clock;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        CH_CHECK(b.send(request("lead_composer")).ok);
        CH_CHECK(b.send(request("lead_composer")).ok);
        const auto third = b.send(request("lead_composer"));
        CH_CHECK(!third.ok && third.failure.code == "budget.requests");
        CH_CHECK(mock.calls() == 2);
        const auto c = count(b.ledger(), "lead_composer", "requests");
        std::printf("lead_composer/requests: hits %d refused %d approved %d\n", c.hits, c.refused, c.approved);
        CH_CHECK(c.hits == 1 && c.refused == 1 && c.approved == 0);
        CH_CHECK(b.ledger().capHits().size() == 1);
    }
    // US1.2: output-token limit crossed by a critic request with an allowing approver: 1 hit approved.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {okReply()});
        ai::BudgetLimits l;
        l.maxOutputTokens = 100;
        FakeClock clock;
        int asked = 0;
        ai::BudgetedProvider b(mock, l, prices(), [&](const ai::OverCapRequest&) { ++asked; return true; }, &clock);
        CH_CHECK(b.send(request("critic", 500)).ok);
        const auto c = count(b.ledger(), "critic", "output_tokens");
        std::printf("critic/output_tokens: hits %d refused %d approved %d\n", c.hits, c.refused, c.approved);
        CH_CHECK(c.hits == 1 && c.refused == 0 && c.approved == 1);
        CH_CHECK(asked == 1);
    }
    // US1.3: no label -> unlabelled. Edge: two caps crossed by one attempt count one hit each.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {okReply()});
        ai::BudgetLimits l;
        l.maxOutputTokens = 10;
        l.maxTotalTokens = 20;
        FakeClock clock;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        const auto r = b.send(request("", 500));
        CH_CHECK(!r.ok);
        CH_CHECK(mock.calls() == 0);
        const auto o = count(b.ledger(), ai::kUnlabelledCallClass, "output_tokens");
        const auto t = count(b.ledger(), ai::kUnlabelledCallClass, "total_tokens");
        CH_CHECK(o.hits == 1 && o.refused == 1);
        CH_CHECK(t.hits == 1 && t.refused == 1);
        const std::string json = b.ledger().capHitsJson().dump();
        std::printf("cap hits json: %s\n", json.c_str());
        CH_CHECK(json == "{\"unlabelled\":{\"output_tokens\":{\"approved\":0,\"hits\":1,\"refused\":1},"
                         "\"total_tokens\":{\"approved\":0,\"hits\":1,\"refused\":1}}}");
    }
    // US1.4: attempts that cross no cap change no counter.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {okReply()});
        ai::BudgetLimits l;
        l.maxRequests = 10;
        l.maxOutputTokens = 100000;
        FakeClock clock;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        for (int i = 0; i < 3; ++i) CH_CHECK(b.send(request("arranger")).ok);
        CH_CHECK(b.ledger().capHits().empty());
        CH_CHECK(b.ledger().capHitsJson().dump() == "{}");
    }
    // Edge: a pace wait waits instead of refusing and is not a cap hit.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {okReply()});
        ai::BudgetLimits l;
        l.requestsPerMinute = 1;
        FakeClock clock;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        CH_CHECK(b.send(request("arranger")).ok);
        CH_CHECK(b.send(request("arranger")).ok);
        CH_CHECK(clock.slept() > 0);
        CH_CHECK(b.ledger().capHits().empty());
    }

    // US1.5 regression (dde52f17): held failures are sent once; a rate limit is resent automatically.
    struct Case { const char* name; ai::ProviderFailure failure; int calls; ws::FailureClass cls; ws::RetryAction action; };
    auto http = [](int status) { return ai::classifyHttpError(status, "", "", "mock failure", -1, std::nullopt); };
    const std::vector<Case> cases = {
        {"500", http(500), 1, ws::FailureClass::Ambiguous, ws::RetryAction::AskPerson},
        {"502", http(502), 1, ws::FailureClass::Ambiguous, ws::RetryAction::AskPerson},
        {"503", http(503), 1, ws::FailureClass::Ambiguous, ws::RetryAction::AskPerson},
        {"529", http(529), 1, ws::FailureClass::Paused, ws::RetryAction::Pause},
        {"408", http(408), 1, ws::FailureClass::Ambiguous, ws::RetryAction::AskPerson},
        {"504", http(504), 1, ws::FailureClass::Ambiguous, ws::RetryAction::AskPerson},
        {"timeout", ai::makeFailure(ai::FailureKind::Timeout, "net.timeout", "mock client timeout"), 1, ws::FailureClass::Ambiguous,
         ws::RetryAction::AskPerson},
        {"429", http(429), 2, ws::FailureClass::Paused, ws::RetryAction::Pause},
    };
    for (const auto& k : cases) {
        ai::ScriptedModelProvider mock("mock", caps(), {failReply(k.failure), okReply()});
        FakeClock clock;
        ai::BudgetedProvider b(mock, {}, prices(), {}, &clock);
        const auto r = b.send(request("lead_composer"));
        const auto cls = ws::classifyFailure(k.failure);
        const auto action = ws::decideRetryAction(cls.cls, 1, ws::RetryLimits{});
        std::printf("retry %-7s: sends %d, ok %d, class %s, action %s\n", k.name, mock.calls(), r.ok ? 1 : 0,
                    std::string(ws::failureClassName(cls.cls)).c_str(), std::string(ws::retryActionName(action)).c_str());
        CH_CHECK(mock.calls() == k.calls);
        CH_CHECK(r.ok == (k.calls == 2));
        CH_CHECK(cls.cls == k.cls);
        CH_CHECK(action == k.action);
        CH_CHECK(ai::isAutoResendable(k.failure.kind) == (k.calls == 2));
        CH_CHECK(b.ledger().capHits().empty());
    }

    std::printf("r6_cap_hits_check: OK\n");
    return 0;
}
