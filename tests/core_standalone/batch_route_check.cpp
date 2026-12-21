// MG-1330 (CAP-0044) Qt-free check backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout: the batch route is taken
// only with the person's opt-in, recorded consent and a passed cap check (spent totals plus the preflight estimate
// against every non-zero limit); each missing condition refuses with its own code, a cost cap without a known cost
// refuses instead of being skipped, and the cache-prefix option is recorded in the request hash only when set. Planted
// inputs only: nothing is sent.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/batch_route.h"

namespace {
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

BatchRouteInput ready() {
    BatchRouteInput in;
    in.optedIn = true;
    in.consentRecorded = true;
    in.limits.maxRequests = 10;
    in.limits.maxInputTokens = 10000;
    in.limits.maxOutputTokens = 4000;
    in.limits.maxTotalTokens = 12000;
    in.limits.maxCost = 1.0;
    in.spent.requestsSent = 3;
    in.spent.inputTokens = 3000;
    in.spent.outputTokens = 900;
    in.spent.knownCost = 0.40;
    in.estimate.inputTokens = 1200;
    in.estimate.outputTokens = 1024;
    in.estimate.cost.known = true;
    in.estimate.cost.amount = 0.05;
    in.estimate.cost.currency = "USD";
    return in;
}

void expectRefused(const BatchRouteInput& in, const char* code, const std::string& what, const std::string& dim = {}) {
    const auto d = decideBatchRoute(in);
    check(!d.allowed, what + ": refused");
    check(d.code == code, what + ": code " + d.code);
    check(d.message.find("nothing was sent") != std::string::npos, what + ": says nothing was sent");
    if (!dim.empty()) check(d.message.find(dim) != std::string::npos, what + ": names " + dim);
}
}  // namespace

MG_TEST_MAIN(batch_route_check) {
    // 1-2: no opt-in, then no consent.
    auto in = ready();
    in.optedIn = false;
    expectRefused(in, kBatchNotOptedInCode, "no opt-in");
    in = ready();
    in.consentRecorded = false;
    expectRefused(in, kBatchConsentMissingCode, "no consent");
    // 3: each cap dimension.
    in = ready();
    in.spent.requestsSent = 10;
    expectRefused(in, kBatchOverCapCode, "requests", "requests");
    in = ready();
    in.estimate.inputTokens = 7001;
    expectRefused(in, kBatchOverCapCode, "input", "input_tokens");
    in = ready();
    in.estimate.outputTokens = 3101;
    expectRefused(in, kBatchOverCapCode, "output", "output_tokens");
    in = ready();
    in.limits.maxTotalTokens = 6000;
    expectRefused(in, kBatchOverCapCode, "total", "total_tokens");
    in = ready();
    in.estimate.cost.amount = 0.61;
    expectRefused(in, kBatchOverCapCode, "cost", "cost");
    // 4: a cost cap without a known cost is not skipped.
    in = ready();
    in.estimate.cost.known = false;
    expectRefused(in, kBatchCapUncheckedCode, "unknown cost");
    in = ready();
    in.spent.unknownCostAttempts = 1;
    expectRefused(in, kBatchCapUncheckedCode, "unknown spent cost");
    // 5: all present and within every cap.
    auto d = decideBatchRoute(ready());
    check(d.allowed && d.code.empty() && d.capChecked, "allowed with the cap check run");
    // Unlimited limits pass with the check recorded as run; an unknown cost does not matter without a cost cap.
    in = ready();
    in.limits = BudgetLimits{};
    in.estimate.cost.known = false;
    d = decideBatchRoute(in);
    check(d.allowed && d.capChecked, "unlimited limits");
    // The cache-prefix option is hashed only when set.
    StructuredRequest r;
    r.model = "m";
    r.system = "stable";
    r.turns = {{"user", "hi", {}, {}}};
    const std::string off = requestHash(r);
    r.cachePrefix = true;
    const std::string on = requestHash(r);
    check(off != on, "cache prefix recorded in the request hash");
    r.cachePrefix = false;
    check(requestHash(r) == off, "option-off hash unchanged");
    if (failures != 0) return 1;
    std::printf("batch_route_check: OK\n");
    return 0;
}
