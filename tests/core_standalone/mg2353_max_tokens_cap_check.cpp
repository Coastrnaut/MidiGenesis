// MG-2353 (R8-080, extends MG-176): under a cost, output-token or total-token cap a request without a positive
// max_tokens is refused before sending with budget.max_tokens_missing (0 sends, the over-cap approver not asked, no cap
// hit, one not-sent attempt). A positive limit under a cost cap, and no output limit under no cap or an input-token cap
// alone, are admitted as before. Planted fault: the MG-176 admission (1 send) is refused by the same assertions.
// Registered as backlog.r8_080.ac01 (tests/privacy_provider.cmake). Scripted provider only: no network, no spend. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::ai;

namespace {
class Counting : public ModelProvider {
public:
    std::string name() const override { return "counting"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return offlineCapabilities(); }
    StructuredResponse send(const StructuredRequest&) override {
        ++sends;
        StructuredResponse r;
        r.ok = true;
        r.text = "ok";
        r.model = "test-model";
        r.providerName = name();
        r.usage.inputTokens = 10;
        r.usage.outputTokens = 5;
        r.usage.reported = true;
        return r;
    }
    int sends = 0;
};

PriceTable prices() {
    PriceTable t;
    ModelPrice p;
    p.model = "test-model";
    p.inputPerMTok = 3.0;  // arbitrary test numbers, not provider prices
    p.outputPerMTok = 15.0;
    p.currency = "USD";
    t.set(p);
    return t;
}

struct Outcome {
    int sends = 0;
    bool ok = false;
    std::string code;
    std::string message;
    int approverCalls = 0;
    std::size_t attempts = 0;
    bool lastSent = true;
    std::size_t capHitClasses = 0;
};

Outcome run(const BudgetLimits& limits, int maxTokens) {
    Counting inner;
    Outcome o;
    BudgetedProvider b(inner, limits, prices(), [&o](const OverCapRequest&) { ++o.approverCalls; return true; });
    StructuredRequest r;
    r.model = "test-model";
    r.turns = {{"user", "short prompt"}};
    r.maxTokens = maxTokens;
    const auto resp = b.send(r);
    o.sends = inner.sends;
    o.ok = resp.ok;
    o.code = resp.failure.code;
    o.message = resp.failure.message;
    o.attempts = b.ledger().attempts().size();
    if (o.attempts) o.lastSent = b.ledger().attempts().back().sent;
    o.capHitClasses = b.ledger().capHits().size();
    return o;
}

// The refusal the feature requires; returns false (with a reason) when the outcome does not meet it.
bool refused(const Outcome& o, const char** why) {
    if (o.sends != 0) { *why = "a request was sent"; return false; }
    if (o.ok) { *why = "the call succeeded"; return false; }
    if (o.code != kMaxTokensMissingCode) { *why = "wrong refusal code"; return false; }
    if (o.message.find("cannot be bounded") == std::string::npos || o.message.find("nothing was sent") == std::string::npos) {
        *why = "message does not name the unbounded worst case and that nothing was sent";
        return false;
    }
    if (o.approverCalls != 0) { *why = "the over-cap approver was asked"; return false; }
    if (o.capHitClasses != 0) { *why = "a cap hit was counted"; return false; }
    if (o.attempts != 1 || o.lastSent) { *why = "no single not-sent attempt recorded"; return false; }
    return true;
}
}  // namespace

MG_TEST_MAIN(mg2353_max_tokens_cap_check) {
    CHECK(std::string(kMaxTokensMissingCode) == "budget.max_tokens_missing");
    BudgetLimits cost;
    cost.maxCost = 1.0;
    BudgetLimits output;
    output.maxOutputTokens = 100000;
    BudgetLimits total;
    total.maxTotalTokens = 100000;
    const BudgetLimits* caps[] = {&cost, &output, &total};
    int refusals = 0;
    for (const BudgetLimits* l : caps) {
        for (int mt : {0, -1}) {
            const char* why = "";
            const Outcome o = run(*l, mt);
            if (!refused(o, &why)) { std::fprintf(stderr, "cap case max_tokens=%d: %s\n", mt, why); return 1; }
            ++refusals;
        }
    }
    CHECK(refusals == 6);
    // Unchanged paths: a positive limit under a cost cap; no limit under no cap or an input-token cap alone.
    const Outcome pos = run(cost, 256);
    CHECK(pos.ok && pos.sends == 1 && pos.code.empty());
    const Outcome none = run(BudgetLimits{}, 0);
    CHECK(none.ok && none.sends == 1);
    BudgetLimits inputOnly;
    inputOnly.maxInputTokens = 100000;
    const Outcome in = run(inputOnly, 0);
    CHECK(in.ok && in.sends == 1);
    // Planted fault: the MG-176 behaviour admitted the request (1 send, approver not needed). The same checks refuse it.
    Outcome planted;
    planted.sends = 1;
    planted.ok = true;
    planted.attempts = 1;
    planted.lastSent = true;
    const char* why = "";
    CHECK(!refused(planted, &why));
    std::printf("mg2353_max_tokens_cap_check: OK (6 refusals, 3 unchanged paths, planted MG-176 admission caught: %s)\n", why);
    return 0;
}
