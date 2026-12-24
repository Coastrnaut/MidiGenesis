// RP-179 C12-R1: core.budget_price_missing_admission. A billable request (a real, non-mock provider at a destination
// other than this machine) whose model has no complete price is refused before anything is sent with the named
// diagnostic budget.price_missing; it is admitted only with the person's recorded approval (UnpricedAdmission::
// approvedByPerson), which is marked on the ledger attempt ("approved-unpriced", cost unknown, never zero). An over-cap
// approver that says yes does not admit it, a refusal is never retried (no resend) and no other provider is tried.
// Non-billable chains and priced models behave as before. Scripted providers only: Qt-free, no network, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"

using namespace mg;

#define PM_CHECK(x) do { if (!(x)) { std::printf("price_missing_admission_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
constexpr const char* kModel = "billable-model";

class CountingProvider final : public ai::ModelProvider {
public:
    int sends = 0;
    std::string name() const override { return "counting"; }
    bool isMock() const override { return false; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "OK";
        r.model = kModel;
        r.usage.reported = true;
        r.usage.inputTokens = 40;
        r.usage.outputTokens = 2;
        return r;
    }
};

ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = kModel;
    r.system = "You are a connectivity check.";
    r.turns = {{"user", "Reply with OK.", {}, {}}};
    r.maxTokens = 8;
    return r;
}

ai::PriceTable priced(bool complete) {
    ai::PriceTable t;
    ai::ModelPrice p;
    p.model = kModel;
    p.inputPerMTok = 3.0;
    if (complete) p.outputPerMTok = 15.0;
    (void)t.set(p);
    return t;
}

ai::BudgetLimits retrying() {
    ai::BudgetLimits l;
    l.maxRateLimitRetries = 2;  // a refusal must still not be retried
    return l;
}
}  // namespace

MG_TEST_MAIN(price_missing_admission_check) {
    PM_CHECK(std::string(ai::kPriceMissingCode) == "budget.price_missing");

    // Billable, no price, no approval: refused before sending with the named diagnostic, nothing sent, no retry.
    {
        CountingProvider inner;
        int asked = 0;
        ai::BudgetedProvider b(inner, retrying(), {}, [&](const ai::OverCapRequest&) { ++asked; return true; });
        b.setUnpricedAdmission({true, false});
        const auto r = b.send(request());
        PM_CHECK(!r.ok);
        PM_CHECK(r.failure.code == "budget.price_missing");
        PM_CHECK(r.failure.kind == ai::FailureKind::LimitExceeded);
        PM_CHECK(!r.failure.retryable);
        PM_CHECK(r.failure.message.find("nothing was sent") != std::string::npos);
        PM_CHECK(r.failure.message.find(kModel) != std::string::npos);
        PM_CHECK(ai::failedBeforeSending(r.failure));
        PM_CHECK(inner.sends == 0);
        PM_CHECK(asked == 0);  // the over-cap approver is not an approval to send without a price
        PM_CHECK(b.ledger().attempts().size() == 1);
        PM_CHECK(!b.ledger().attempts().front().sent);
        PM_CHECK(!b.ledger().attempts().front().approvedUnpriced);
        PM_CHECK(b.ledger().attempts().front().failureCode == "budget.price_missing");
        PM_CHECK(b.ledger().totals().requestsSent == 0);
        // A second send is refused the same way; nothing is resent on its own.
        PM_CHECK(b.send(request()).failure.code == "budget.price_missing");
        PM_CHECK(inner.sends == 0);
    }
    // An incomplete price (no output price) is no price for admission.
    {
        CountingProvider inner;
        ai::BudgetedProvider b(inner, retrying(), priced(false));
        b.setUnpricedAdmission({true, false});
        PM_CHECK(b.send(request()).failure.code == "budget.price_missing");
        PM_CHECK(inner.sends == 0);
    }
    // The model the request names decides; a price for another model does not count.
    {
        CountingProvider inner;
        ai::BudgetedProvider b(inner, retrying(), priced(true));
        b.setUnpricedAdmission({true, false});
        auto req = request();
        req.model = "other-model";
        PM_CHECK(b.send(req).failure.code == "budget.price_missing");
        PM_CHECK(inner.sends == 0);
    }
    // Billable, no price, with the person's recorded approval: sent once, marked, cost unknown (never zero).
    {
        CountingProvider inner;
        ai::BudgetedProvider b(inner, retrying(), {});
        b.setUnpricedAdmission({true, true});
        PM_CHECK(b.unpricedAdmission().approvedByPerson);
        const auto r = b.send(request());
        PM_CHECK(r.ok);
        PM_CHECK(inner.sends == 1);
        const auto& a = b.ledger().attempts().back();
        PM_CHECK(a.sent);
        PM_CHECK(a.approvedUnpriced);
        PM_CHECK(!a.approvedOverCap);
        PM_CHECK(!a.cost.known);
        PM_CHECK(b.ledger().totals().unknownCostAttempts == 1);
        PM_CHECK(b.ledger().summary().find("approved-unpriced") != std::string::npos);
    }
    // The approval does not lift a cost limit: an unknown cost under a cost limit still needs the over-cap approval.
    {
        CountingProvider inner;
        ai::BudgetLimits l = retrying();
        l.maxCost = 1.0;
        ai::BudgetedProvider b(inner, l, {});
        b.setUnpricedAdmission({true, true});
        PM_CHECK(b.send(request()).failure.code == "budget.cost_unknown");  // MG-4316
        PM_CHECK(inner.sends == 0);
    }
    // Billable with a complete price: admitted, cost estimated from the prices, no approval mark.
    {
        CountingProvider inner;
        ai::BudgetedProvider b(inner, retrying(), priced(true));
        b.setUnpricedAdmission({true, false});
        PM_CHECK(b.send(request()).ok);
        PM_CHECK(inner.sends == 1);
        PM_CHECK(b.ledger().attempts().back().cost.known);
        PM_CHECK(!b.ledger().attempts().back().approvedUnpriced);
    }
    // Not billable (default: mock, loopback or a core caller that did not opt in): unchanged behaviour.
    {
        CountingProvider inner;
        ai::BudgetedProvider b(inner, retrying(), {});
        PM_CHECK(!b.unpricedAdmission().billable);
        PM_CHECK(b.send(request()).ok);
        PM_CHECK(inner.sends == 1);
        PM_CHECK(!b.ledger().attempts().back().approvedUnpriced);
    }
    std::printf("price_missing_admission_check: OK\n");
    return 0;
}
