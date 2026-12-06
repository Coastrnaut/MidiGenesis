// MG-678 (R6-045): core.r6_plan_budget_precheck. A multi-call plan is checked against the role's share of what remains
// of the session budget before anything is sent: share = ceil((limit - used) / roles) per limited count dimension,
// (limit - used) / roles for cost. An over-share plan is refused (budget.plan_over_share) naming every dimension over;
// the mock provider receives nothing. Qt-free, offline, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "budget_mock.h"

using namespace mg;
using namespace mg::r6budget;

#define PP_CHECK(x) do { if (!(x)) { std::printf("r6_plan_budget_precheck_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
std::vector<ai::StructuredRequest> plan(int calls, int maxTokens = 64) {
    std::vector<ai::StructuredRequest> p;
    for (int i = 0; i < calls; ++i) p.push_back(request("lead_composer", maxTokens));
    return p;
}
const ai::PlanShareLine* line(const ai::PlanPrecheck& p, ai::BudgetDimension d) {
    for (const auto& l : p.lines)
        if (l.dimension == d) return &l;
    return nullptr;
}
}  // namespace

MG_TEST_MAIN(r6_plan_budget_precheck_check) {
    ai::BudgetLimits limits;
    limits.maxRequests = 10;
    const ai::BudgetTotals none;

    // US2.1: 10 requests left, 2 roles (share 5), plan of 6: refused naming requests; nothing sent.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {okReply()});
        FakeClock clock;
        ai::BudgetedProvider b(mock, limits, prices(), {}, &clock);
        auto r = b.precheckPlan(plan(6), 2);
        PP_CHECK(r.ok());
        const auto& p = r.value();
        std::printf("plan 6 of share 5: %s\n", p.toJson().dump().c_str());
        PP_CHECK(!p.admitted());
        const auto* l = line(p, ai::BudgetDimension::Requests);
        PP_CHECK(l && l->share == 5 && l->plan == 6 && l->over);
        const Status g = ai::planPrecheckGate(p);
        PP_CHECK(!g.ok() && g.error().code == ai::kPlanOverShareCode);
        std::printf("refusal: %s\n", g.error().message.c_str());
        PP_CHECK(g.error().message == "plan over the role's share: requests (share 5, plan 6); nothing was sent");
        PP_CHECK(mock.calls() == 0);
        PP_CHECK(b.ledger().attempts().empty());
    }
    // US2.2: a plan of 5 within every limit is admitted and lists the share and worst case per dimension.
    {
        ai::BudgetLimits l2 = limits;
        l2.maxOutputTokens = 100000;
        l2.maxCost = 10.0;
        auto r = ai::precheckPlanBudget(plan(5), 2, l2, none, prices(), "mock-model");
        PP_CHECK(r.ok());
        std::printf("plan 5 of share 5: %s\n", r.value().toJson().dump().c_str());
        PP_CHECK(r.value().admitted());
        PP_CHECK(r.value().lines.size() == 3);
        PP_CHECK(ai::planPrecheckGate(r.value()).ok());
        const auto* out = line(r.value(), ai::BudgetDimension::OutputTokens);
        PP_CHECK(out && out->share == 50000 && out->plan == 5 * 64);
        const auto* cost = line(r.value(), ai::BudgetDimension::Cost);
        PP_CHECK(cost && cost->share == 5.0 && cost->plan > 0 && !cost->over);
    }
    // US2.3: output-token share smaller than the plan's maximum outputs: refused naming output_tokens.
    {
        ai::BudgetLimits l3;
        l3.maxOutputTokens = 1000;  // share 500 for 2 roles
        auto r = ai::precheckPlanBudget(plan(3, 200), 2, l3, none, prices(), "mock-model");
        PP_CHECK(r.ok());
        const Status g = ai::planPrecheckGate(r.value());
        PP_CHECK(!g.ok());
        std::printf("output refusal: %s\n", g.error().message.c_str());
        PP_CHECK(g.error().message.find("output_tokens (share 500, plan 600)") != std::string::npos);
        PP_CHECK(g.error().message.find("requests") == std::string::npos);
    }
    // US2.4: unlimited dimensions never refuse.
    {
        auto r = ai::precheckPlanBudget(plan(1000, 4000), 1, ai::BudgetLimits{}, none, prices(), "mock-model");
        PP_CHECK(r.ok() && r.value().admitted() && r.value().lines.empty());
    }
    // US2.5: earlier usage shrinks the share: 4 of 10 requests used -> 6 left, 2 roles -> share 3; 3 admitted, 4 not.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {okReply()});
        FakeClock clock;
        ai::BudgetedProvider b(mock, limits, prices(), {}, &clock);
        for (int i = 0; i < 4; ++i) PP_CHECK(b.send(request("lead_composer")).ok);
        auto ok3 = b.precheckPlan(plan(3), 2);
        auto over4 = b.precheckPlan(plan(4), 2);
        PP_CHECK(ok3.ok() && over4.ok());
        PP_CHECK(ok3.value().admitted());
        PP_CHECK(!over4.value().admitted());
        const auto* l = line(over4.value(), ai::BudgetDimension::Requests);
        PP_CHECK(l && l->used == 4 && l->remaining == 6 && l->share == 3);
        // rounded up: 7 left over 2 roles -> share 4
        ai::BudgetTotals used;
        used.requestsSent = 3;
        auto r = ai::precheckPlanBudget(plan(4), 2, limits, used, prices(), "mock-model");
        PP_CHECK(r.ok() && r.value().admitted() && line(r.value(), ai::BudgetDimension::Requests)->share == 4);
        PP_CHECK(mock.calls() == 4);  // the prechecks sent nothing
    }
    // Edge: a zero-call plan is admitted; roles < 1 is invalid; an unknown price under a cost limit is over.
    {
        auto zero = ai::precheckPlanBudget({}, 2, limits, none, prices(), "mock-model");
        PP_CHECK(zero.ok() && zero.value().admitted());
        auto bad = ai::precheckPlanBudget(plan(1), 0, limits, none, prices(), "mock-model");
        PP_CHECK(!bad.ok() && bad.error().code == ai::kPlanInvalidCode);
        ai::BudgetLimits lc;
        lc.maxCost = 5.0;
        auto unknown = ai::precheckPlanBudget(plan(1), 1, lc, none, ai::PriceTable{}, "mock-model");
        PP_CHECK(unknown.ok() && !unknown.value().admitted());
    }

    std::printf("r6_plan_budget_precheck_check: OK\n");
    return 0;
}
