// MG-1369 (CAP-0083 AC-1): backlog.cap_0083.ac01_pace_provider_call_rate_limit_header. With header pacing on, the budget
// layer waits exactly as long as the provider's last rate-limit reading says (requests or tokens), logs every wait with its
// source, refuses a wait longer than the session allows, and stops at a 429 after one send (no resend). Connections for the same
// address, key and model follow the same readings; when nothing can be followed the log says why.
// Scripted provider, fake clock (no real waits), Qt-free, offline, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <string>

#include "budget_mock.h"
#include "midigenesis/ai/rate_limit.h"
#include "midigenesis/ai/resilience.h"

using namespace mg;
using namespace mg::r6budget;

#define HP_CHECK(x) do { if (!(x)) { std::printf("mg1369_header_pace_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
ai::StructuredResponse withReading(ai::StructuredResponse r, std::optional<std::int64_t> reqLeft, std::optional<std::int64_t> reqReset,
                                   std::optional<std::int64_t> tokLeft = std::nullopt, std::optional<std::int64_t> tokReset = std::nullopt) {
    ai::RateLimitReading x;
    x.requestsRemaining = reqLeft;
    x.requestsResetInMs = reqReset;
    x.tokensRemaining = tokLeft;
    x.tokensResetInMs = tokReset;
    r.rateLimit = x;
    return r;
}
// A clock that cancels the call the moment it is asked to wait (the person presses Cancel during the pace wait).
class CancellingClock : public ai::BudgetClock {
public:
    std::int64_t nowMs() override { return now_; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        if (target) {
            target->cancel();
            ++cancels;
        }
        if (cancel) return false;
        now_ += ms;
        return true;
    }
    ai::BudgetedProvider* target = nullptr;
    int cancels = 0;

private:
    std::int64_t now_ = 1000;
};
ai::BudgetLimits paced() {
    ai::BudgetLimits l;
    l.paceFromHeaders = true;
    return l;
}
}  // namespace

MG_TEST_MAIN(mg1369_header_pace_check) {
    // The parser: both header families, durations, absolute times counted from now, a past time reads as 0, bad values listed.
    {
        const std::int64_t now = 1767225600000;  // 2026-01-01T00:00:00Z
        auto c = ai::parseRateLimitHeaders({{"anthropic-ratelimit-requests-remaining", "0"},
                                            {"anthropic-ratelimit-requests-reset", "2026-01-01T00:00:01.5Z"},
                                            {"anthropic-ratelimit-tokens-remaining", "abc"},
                                            {"anthropic-ratelimit-tokens-reset", "2025-12-31T23:59:00Z"}},
                                           now);
        HP_CHECK(c.has_value());
        HP_CHECK(c->requestsRemaining == 0);
        HP_CHECK(c->requestsResetInMs == 1500);  // never earlier than given
        const auto odd = ai::parseRateLimitHeaders({{"anthropic-ratelimit-requests-reset", "2026-01-01T00:00:01.0004+00:00"}}, now);
        HP_CHECK(odd && odd->requestsResetInMs == 1001);  // rounded up
        const auto input = ai::parseRateLimitHeaders({{"anthropic-ratelimit-input-tokens-remaining", "7"}, {"anthropic-ratelimit-input-tokens-reset", "2026-01-01T00:00:02Z"}}, now);
        HP_CHECK(input && input->tokensRemaining == 7 && input->tokensResetInMs == 2000);
        HP_CHECK(!c->tokensRemaining && c->tokensResetInMs == 0);
        HP_CHECK(c->unreadable.size() == 1 && c->unreadable[0] == "anthropic-ratelimit-tokens-remaining");
        auto o = ai::parseRateLimitHeaders({{"x-ratelimit-remaining-requests", "3"}, {"x-ratelimit-reset-requests", "6m0s"},
                                            {"x-ratelimit-remaining-tokens", "900"}, {"x-ratelimit-reset-tokens", "250ms"}},
                                           now);
        HP_CHECK(o.has_value());
        HP_CHECK(o->requestsRemaining == 3 && o->requestsResetInMs == 360000 && o->tokensRemaining == 900 && o->tokensResetInMs == 250);
        HP_CHECK(ai::parseRateLimitDuration("1.5") == 1500 && ai::parseRateLimitDuration("1h2m3s") == 3723000);
        HP_CHECK(!ai::parseRateLimitDuration("soon") && !ai::parseRateLimitDuration("-1") && ai::parseRateLimitDuration("5") == 5000);
        HP_CHECK(!ai::parseRateLimitDuration("1.2.3s") && !ai::parseRateLimitDuration("") && !ai::parseRateLimitDuration("1s2"));
        HP_CHECK(!ai::parseRateLimitHeaders({{"content-type", "application/json"}}, now));
        std::printf("parser: Claude and compatible headers read, past reset 0, unreadable value listed\n");
    }
    // Requests: 0 left, reset in 1500 ms -> the next send waits exactly 1500 ms on the fake clock and logs "requests".
    {
        ai::ScriptedModelProvider mock("mock", caps(), {withReading(okReply(), 0, 1500), okReply()});
        FakeClock clock;
        ai::BudgetedProvider b(mock, paced(), prices(), {}, &clock);
        HP_CHECK(b.send(request("lead")).ok);
        HP_CHECK(b.send(request("lead")).ok);
        const auto& a = b.ledger().attempts();
        HP_CHECK(a.size() == 2);
        std::printf("requests case: waited %lld ms (%s)\n", static_cast<long long>(a[1].waitBeforeMs), a[1].paceSource.c_str());
        HP_CHECK(a[1].waitBeforeMs == 1500 && clock.slept() == 1500);
        HP_CHECK(a[1].paceSource == "requests");
        HP_CHECK(a[0].paceSource.empty() && a[0].waitBeforeMs == 0);
        HP_CHECK(b.ledger().summary().find(" pace=1500(requests)") != std::string::npos);
    }
    // Tokens: 10 000 left, the next call's worst case is at least 12 000 -> waits for the token reset (2000 ms).
    {
        ai::ScriptedModelProvider mock("mock", caps(), {withReading(okReply(), 50, 60000, 10000, 2000), okReply()});
        FakeClock clock;
        ai::BudgetedProvider b(mock, paced(), prices(), {}, &clock);
        HP_CHECK(b.send(request("lead", 64)).ok);
        HP_CHECK(b.send(request("lead", 12000)).ok);
        const auto& a = b.ledger().attempts();
        std::printf("tokens case: waited %lld ms (%s)\n", static_cast<long long>(a[1].waitBeforeMs), a[1].paceSource.c_str());
        HP_CHECK(a[1].waitBeforeMs == 2000 && a[1].paceSource == "tokens");
    }
    // No wait: requests left and enough tokens -> no wait, nothing logged; pacing off reads no header at all.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {withReading(okReply(), 5, 1500, 100000, 2000), withReading(okReply(), 0, 1500)});
        FakeClock clock;
        ai::BudgetedProvider b(mock, paced(), prices(), {}, &clock);
        HP_CHECK(b.send(request("lead")).ok && b.send(request("lead")).ok);
        HP_CHECK(b.ledger().attempts()[1].waitBeforeMs == 0 && b.ledger().attempts()[1].paceSource.empty());
        ai::ScriptedModelProvider off("mock", caps(), {withReading(okReply(), 0, 1500), okReply()});
        FakeClock clock2;
        ai::BudgetedProvider b2(off, ai::BudgetLimits{}, prices(), {}, &clock2);
        HP_CHECK(b2.send(request("lead")).ok && b2.send(request("lead")).ok);
        HP_CHECK(clock2.slept() == 0 && b2.ledger().summary().find("pace=") == std::string::npos);
        std::printf("no-wait case and pacing off: 0 ms, nothing logged\n");
    }
    // A past reset: the time has already passed when the next request goes -> no wait.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {withReading(okReply(), 0, 0), okReply()});
        FakeClock clock;
        ai::BudgetedProvider b(mock, paced(), prices(), {}, &clock);
        HP_CHECK(b.send(request("lead")).ok && b.send(request("lead")).ok);
        HP_CHECK(clock.slept() == 0);
    }
    // Too long: a wait above maxRetryWaitMs is refused with budget.pace_header and nothing is sent.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {withReading(okReply(), 0, 120000), okReply()});
        FakeClock clock;
        ai::BudgetLimits l = paced();
        l.maxRetryWaitMs = 60000;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        HP_CHECK(b.send(request("lead")).ok);
        const auto r = b.send(request("lead"));
        std::printf("too long: %s\n", ai::describeFailure(r.failure).c_str());
        HP_CHECK(!r.ok && r.failure.code == "budget.pace_header" && mock.calls() == 1 && clock.slept() == 0);
        HP_CHECK(r.failure.message == "the provider takes no further request for 120 s, longer than the longest wait for a request (60 s); nothing was sent");
        HP_CHECK(r.failure.retryAfterMs == 120000);
    }
    // Run time: a wait within the longest retry wait but past the session's remaining time is refused the same way.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {withReading(okReply(), 0, 30000), okReply()});
        FakeClock clock;
        ai::BudgetLimits l = paced();
        l.maxRetryWaitMs = 60000;
        l.maxDurationMs = 10000;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        HP_CHECK(b.send(request("lead")).ok);
        const auto r = b.send(request("lead"));
        std::printf("past the run time: %s\n", ai::describeFailure(r.failure).c_str());
        HP_CHECK(!r.ok && r.failure.code == "budget.pace_header" && mock.calls() == 1 && clock.slept() == 0);
        HP_CHECK(r.failure.message.find("for 30 s, longer than the remaining session time; nothing was sent") != std::string::npos);
    }
    // Cancel during the wait: the call ends as cancelled, nothing is sent, and the cancel is not slept through.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {withReading(okReply(), 0, 5000), okReply()});
        CancellingClock clock;
        ai::BudgetedProvider b(mock, paced(), prices(), {}, &clock);
        clock.target = &b;
        HP_CHECK(b.send(request("lead")).ok);
        const auto r = b.send(request("lead"));
        std::printf("cancel while waiting: %s\n", ai::describeFailure(r.failure).c_str());
        HP_CHECK(!r.ok && r.failure.kind == ai::FailureKind::Cancelled && r.failure.code == "budget.cancelled");
        HP_CHECK(r.failure.message.find("nothing was sent") != std::string::npos && mock.calls() == 1 && clock.cancels == 1);
    }
    // Both: the local requests-per-minute pace and the header wait apply to one send; the log names both and the total.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {withReading(okReply(), 0, 90000), okReply()});
        FakeClock clock;
        ai::BudgetLimits l = paced();
        l.requestsPerMinute = 1;
        l.maxRetryWaitMs = 120000;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        HP_CHECK(b.send(request("lead")).ok);
        HP_CHECK(b.send(request("lead")).ok);
        const auto& a = b.ledger().attempts();
        std::printf("local and header: waited %lld ms (%s)\n", static_cast<long long>(a[1].waitBeforeMs), a[1].paceSource.c_str());
        HP_CHECK(a[1].paceSource == "local+requests" && a[1].waitBeforeMs == 90000 && clock.slept() == 90000);
        HP_CHECK(b.ledger().summary().find(" pace=90000(local+requests)") != std::string::npos);
    }
    // The local pace is the longer one: only it is named, and the headers' wait is over by then.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {withReading(okReply(), 0, 30000), okReply()});
        FakeClock clock;
        ai::BudgetLimits l = paced();
        l.requestsPerMinute = 1;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        HP_CHECK(b.send(request("lead")).ok && b.send(request("lead")).ok);
        HP_CHECK(clock.slept() == 60000 && b.ledger().summary().find(" pace=60000(local)") != std::string::npos);
    }
    // Nothing can be followed: the request goes out, and the log says why. The first request knows nothing and says nothing.
    {
        auto odd = withReading(okReply(), 0, std::nullopt);
        auto damaged = odd;
        damaged.rateLimit->unreadable = {"x-ratelimit-reset-requests"};
        ai::ScriptedModelProvider mock("mock", caps(), {okReply(), odd, damaged, okReply()});
        FakeClock clock;
        ai::BudgetedProvider b(mock, paced(), prices(), {}, &clock);
        for (int i = 0; i < 4; ++i) HP_CHECK(b.send(request("lead")).ok);
        const auto& a = b.ledger().attempts();
        HP_CHECK(clock.slept() == 0 && a.size() == 4 && a[0].paceSource.empty());
        HP_CHECK(a[1].paceSource == "none(no headers)" && a[2].paceSource == "none(no reset time)");
        HP_CHECK(a[3].paceSource == "none(unreadable: x-ratelimit-reset-requests)");
        HP_CHECK(b.ledger().summary().find(" pace=none(no reset time)") != std::string::npos);
    }
    // The readings are kept by address, key and model: a new connection for the same place waits, another place never does. A place
    // that isn't known paces nothing.
    {
        auto book = std::make_shared<ai::RateLimitBook>();
        FakeClock clock;
        const auto sendAt = [&](const std::string& place, ai::StructuredResponse answer) {
            ai::ScriptedModelProvider mock("mock", caps(), {std::move(answer)});
            ai::BudgetedProvider b(mock, paced(), prices(), {}, &clock);
            b.shareRateLimits(book, [place](const std::string&) { return place; });
            const auto before = clock.slept();
            return b.send(request("lead")).ok ? clock.slept() - before : -1;
        };
        auto first = withReading(okReply(), 0, 5000);
        first.rateLimit->place = "address key-a model";
        HP_CHECK(sendAt("address key-a model", first) == 0);
        HP_CHECK(sendAt("address key-b model", okReply()) == 0);
        HP_CHECK(sendAt("", okReply()) == 0);
        HP_CHECK(sendAt("address key-a model", okReply()) == 5000);
        HP_CHECK(sendAt("address key-a model", okReply()) == 0);  // the time has passed; an answer without headers changes nothing
    }
    // Both the headers and the hold of MG-1363: the 429 sets the hold before the call returns, and the next call waits 20 000 ms.
    {
        auto limited = failReply(ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "rate limited", 429, 20000));
        ai::ScriptedModelProvider mock("mock", caps(), {limited, okReply()});
        FakeClock clock;
        ai::BudgetedProvider b(mock, paced(), prices(), {}, &clock);
        auto policy = ai::rateLimitOnlyPolicy(2, 60000);
        policy.holdNextAfterRateLimit = true;
        b.setRetryPolicy(policy);
        HP_CHECK(!b.send(request("lead")).ok && mock.calls() == 1 && clock.slept() == 0);
        HP_CHECK(b.pauseBeforeNextMs() == 20000);
        HP_CHECK(b.send(request("lead")).ok && mock.calls() == 2 && clock.slept() == 20000);
    }
    // A 429 with retry-after 20 s and two rate-limit retries allowed: 1 send, 0 resends, the adapter's code kept.
    {
        auto limited = failReply(ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "rate limited", 429, 20000));
        ai::ScriptedModelProvider mock("mock", caps(), {limited, okReply()});
        FakeClock clock;
        ai::BudgetLimits l = paced();
        l.maxRateLimitRetries = 2;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        const auto r = b.send(request("lead"));
        std::printf("429: %d send(s); %s\n", mock.calls(), ai::describeFailure(r.failure).c_str());
        HP_CHECK(!r.ok && mock.calls() == 1 && clock.slept() == 0);
        HP_CHECK(r.failure.kind == ai::FailureKind::RateLimited && r.failure.httpStatus == 429 && r.failure.code == "http.429");
        HP_CHECK(r.failure.message.find("; the provider asks to wait 20 s, try again after that; not sent again") != std::string::npos);
        // pacing off keeps the MG-176/177 behaviour: the rate limit is retried
        ai::ScriptedModelProvider mock2("mock", caps(), {limited, okReply()});
        FakeClock clock2;
        ai::BudgetLimits l2;
        l2.maxRateLimitRetries = 2;
        ai::BudgetedProvider b2(mock2, l2, prices(), {}, &clock2);
        HP_CHECK(b2.send(request("lead")).ok && mock2.calls() == 2);
    }
    // stricterLimits keeps pacing on when either set has it.
    {
        ai::BudgetLimits a, c = paced();
        HP_CHECK(ai::stricterLimits(a, c).paceFromHeaders && ai::stricterLimits(c, a).paceFromHeaders && !ai::stricterLimits(a, a).paceFromHeaders);
    }
    std::printf("mg1369_header_pace_check: OK\n");
    return 0;
}
