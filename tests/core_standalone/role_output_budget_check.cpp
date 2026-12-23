// MG-2980: each role shows planned and granted output allowance; skipped roles give a reason; no send above a grant.
// One oracle judges a plan view and a send guard: the product plan and RoleOutputBudgetProvider must match it, and three
// planted faults (a skipped role shown without its reason, a reduced role shown as granted its plan, a guard that passes
// an over-grant send on) must each fail it. Contract: specs/2980-mg-2980-cap-budget-cost-per-role-output-budget-pcps/
// contracts/role-output-budget.md. Offline: a counting mock provider only (never counted as a real model); no spend.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/role_output_budget.h"

using namespace mg;
using namespace mg::orch;

namespace {
int g_fail = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++g_fail;
}

class CountingMock final : public ai::ModelProvider {
public:
    int calls = 0;
    std::string name() const override { return "role-output-budget-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++calls;
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.providerName = name();
        r.text = "{}";
        return r;
    }
};

// ---- plan oracle ----
using PlanView = std::function<Json(std::int64_t, const std::vector<RoleOutputRequest>&)>;

struct ExpectGrant {
    const char* role;
    std::int64_t planned, granted;
    const char* status;
    const char* reason;  // "" for a full grant
};
struct PlanFixture {
    const char* name;
    std::int64_t limit;
    std::vector<RoleOutputRequest> requests;
    std::vector<ExpectGrant> expect;
    std::int64_t rest;
};

RoleOutputRequest req(const char* role, std::int64_t planned, std::optional<std::int64_t> minimum = std::nullopt, bool enabled = true) {
    return RoleOutputRequest{role, planned, minimum, enabled};
}

const std::vector<PlanFixture>& planFixtures() {
    static const std::vector<PlanFixture> f = {
        {"all fit (US1-1)", 1000, {req("lead_composer", 400), req("bass_specialist", 300), req("rhythm_specialist", 200)},
         {{"lead_composer", 400, 400, "granted", ""}, {"bass_specialist", 300, 300, "granted", ""},
          {"rhythm_specialist", 200, 200, "granted", ""}},
         100},
        {"reduced to the rest (US1-2)", 600, {req("lead_composer", 400), req("bass_specialist", 300, 150)},
         {{"lead_composer", 400, 400, "granted", ""}, {"bass_specialist", 300, 200, "reduced", "reduced_to_rest"}},
         0},
        {"disabled, exhausted, later role still granted (US2-1, US2-2)", 500,
         {req("harmony_specialist", 300, std::nullopt, false), req("lead_composer", 400), req("bass_specialist", 150, 150),
          req("rhythm_specialist", 100)},
         {{"harmony_specialist", 300, 0, "skipped", "disabled"}, {"lead_composer", 400, 400, "granted", ""},
          {"bass_specialist", 150, 0, "skipped", "budget_exhausted"}, {"rhythm_specialist", 100, 100, "granted", ""}},
         0},
        {"old route: no minimum is never reduced (FR-005)", 350, {req("lead_composer", 200), req("bass_specialist", 200)},
         {{"lead_composer", 200, 200, "granted", ""}, {"bass_specialist", 200, 0, "skipped", "budget_exhausted"}},
         150},
    };
    return f;
}

std::string judgePlan(const PlanView& view) {
    for (const auto& fx : planFixtures()) {
        const Json j = view(fx.limit, fx.requests);
        const std::string n = fx.name;
        if (j["schema"].asString() != kRoleOutputBudgetSchema) return n + ": schema";
        const auto& roles = j["roles"].asArray();
        if (roles.size() != fx.expect.size()) return n + ": role count";
        std::int64_t total = 0;
        for (std::size_t i = 0; i < roles.size(); ++i) {
            const auto& e = fx.expect[i];
            const Json& r = roles[i];
            if (r["role"].asString() != e.role) return n + ": order";
            if (!r.contains("planned") || r["planned"].asInt() != e.planned) return n + ": " + e.role + " planned not shown";
            if (!r.contains("granted") || r["granted"].asInt() != e.granted)
                return n + ": " + e.role + " granted " + std::to_string(r["granted"].asInt()) + ", expected " +
                       std::to_string(e.granted);
            if (r["status"].asString() != e.status) return n + ": " + e.role + " status";
            if (r["reason"].asString() != e.reason) return n + ": " + e.role + " reason '" + r["reason"].asString() + "'";
            total += r["granted"].asInt();
        }
        if (total > fx.limit) return n + ": granted above the limit";
        if (j["total_granted"].asInt() != total || j["rest"].asInt() != fx.rest) return n + ": total or rest";
    }
    return "";
}

Json productView(std::int64_t limit, const std::vector<RoleOutputRequest>& reqs) {
    auto p = planRoleOutputBudget(limit, reqs);
    return p.ok() ? roleOutputPlanJson(p.value()) : Json();
}

Json plantedReasonDropped(std::int64_t limit, const std::vector<RoleOutputRequest>& reqs) {
    Json j = productView(limit, reqs);
    for (Json& r : j["roles"].mutArray())
        if (r["status"].asString() == "skipped") r.mutObject().erase("reason");
    return j;
}

Json plantedReducedAsPlanned(std::int64_t limit, const std::vector<RoleOutputRequest>& reqs) {
    Json j = productView(limit, reqs);
    for (Json& r : j["roles"].mutArray())
        if (r["status"].asString() == "reduced") r["granted"] = r["planned"];
    return j;
}

// ---- guard oracle ----
using GuardFactory = std::function<std::unique_ptr<ai::ModelProvider>(ai::ModelProvider& inner, const RoleOutputPlan& plan)>;

class ForwardingGuard final : public ai::ModelProvider {  // planted: forwards every request
public:
    explicit ForwardingGuard(ai::ModelProvider& inner) : inner_(inner) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return inner_.send(r); }

private:
    ai::ModelProvider& inner_;
};

std::string judgeGuard(const GuardFactory& make) {
    auto plan = planRoleOutputBudget(500, {req("lead_composer", 300), req("bass_specialist", 300, 200),
                                           req("harmony_specialist", 100, std::nullopt, false)});
    if (!plan) return "plan refused";
    CountingMock mock;
    auto guard = make(mock, plan.value());
    struct Step {
        const char* name;
        const char* role;
        int maxTokens;
        const char* code;  // "" = sent
    } steps[] = {
        {"within grant (US3-1)", "bass_specialist", 150, ""},
        {"over what remains (US3-2)", "bass_specialist", 100, kRoleOutputExhausted},
        {"over the grant (US3-3)", "lead_composer", 301, kRoleOutputOverGrant},
        {"skipped role (US3-3)", "harmony_specialist", 10, kRoleOutputSkipped},
        {"unknown role (US3-3)", "melody_specialist", 10, kRoleOutputUnknownRole},
        {"empty role (US3-3)", "", 10, kRoleOutputUnknownRole},
        {"zero request (US3-4)", "lead_composer", 0, kRoleOutputBadRequest},
        {"whole grant", "lead_composer", 300, ""},
        {"after the whole grant", "lead_composer", 1, kRoleOutputExhausted},
        {"the rest of a reduced grant", "bass_specialist", 50, ""},
    };
    int expectedCalls = 0;
    for (const auto& s : steps) {
        ai::StructuredRequest r;
        r.role = s.role;
        r.maxTokens = s.maxTokens;
        const int before = mock.calls;
        const auto resp = guard->send(r);
        const bool sent = mock.calls > before;
        if (*s.code == 0) {
            ++expectedCalls;
            if (!sent || !resp.ok) return std::string(s.name) + ": not sent";
        } else {
            if (sent) return std::string(s.name) + ": passed to the provider";
            if (resp.ok || resp.failure.code != s.code || resp.failure.kind != ai::FailureKind::LimitExceeded)
                return std::string(s.name) + ": refusal code '" + resp.failure.code + "'";
        }
    }
    if (mock.calls != expectedCalls) return "mock call count";
    return "";
}
}  // namespace

MG_TEST_MAIN(role_output_budget_check) {
    const PlanView product = productView;
    const GuardFactory productGuard = [](ai::ModelProvider& inner, const RoleOutputPlan& plan) {
        return std::unique_ptr<ai::ModelProvider>(new RoleOutputBudgetProvider(inner, plan));
    };

    // US1, US2, FR-005, SC-004.
    const std::string p = judgePlan(product);
    check(p.empty(), "product plan matches the oracle: " + p);
    // US3, SC-002.
    const std::string g = judgeGuard(productGuard);
    check(g.empty(), "product guard matches the oracle: " + g);

    // US1-3: card lines.
    {
        auto plan = planRoleOutputBudget(600, {req("lead_composer", 400), req("bass_specialist", 300, 150),
                                               req("rhythm_specialist", 100, std::nullopt, false)});
        check(plan.ok(), "card plan");
        if (plan.ok()) {
            const auto card = roleOutputCard(plan.value());
            const std::vector<std::string> want = {"lead_composer: planned 400, granted 400 (granted)",
                                                   "bass_specialist: planned 300, granted 200 (reduced: reduced_to_rest)",
                                                   "rhythm_specialist: planned 100, granted 0 (skipped: disabled)"};
            check(card == want, "card lines");
        }
    }

    // US2-3, FR-004: refused inputs.
    const struct {
        std::int64_t limit;
        std::vector<RoleOutputRequest> reqs;
        const char* code;
    } refused[] = {
        {0, {req("a", 10)}, "orch.output_budget.limit"},
        {100, {req("a", 0)}, "orch.output_budget.planned"},
        {100, {req("a", 10, 11)}, "orch.output_budget.minimum"},
        {100, {req("a", 10, 0)}, "orch.output_budget.minimum"},
        {100, {req("a", 10), req("a", 20)}, "orch.output_budget.role"},
        {100, {req("", 10)}, "orch.output_budget.role"},
    };
    for (const auto& r : refused) {
        auto plan = planRoleOutputBudget(r.limit, r.reqs);
        check(!plan.ok() && plan.error().code == r.code, std::string("refused with ") + r.code);
    }

    // FR-005: a stored entry without a minimum reads minimum = planned.
    {
        auto reqs = roleOutputRequestsFromJson(Json::parse(R"([{"role":"lead_composer","planned":200},
            {"role":"bass_specialist","planned":300,"minimum":100,"enabled":false}])").value());
        check(reqs.ok() && reqs.value().size() == 2 && !reqs.value()[0].minimum && reqs.value()[1].minimum == 100 &&
                  !reqs.value()[1].enabled,
              "stored entries read (old route keeps the minimum absent)");
        if (reqs.ok()) {
            auto plan = planRoleOutputBudget(100, reqs.value());
            check(plan.ok() && plan.value().roles[0].minimum == 200 && plan.value().roles[0].reason == "budget_exhausted",
                  "an absent minimum equals the planned allowance");
        }
        check(!roleOutputRequestsFromJson(Json::parse(R"([{"role":"a"}])").value()).ok(), "malformed entry refused");
    }

    // US4: every planted fault fails the same oracle.
    const struct {
        const char* name;
        std::string why;
    } planted[] = {
        {"reason_dropped", judgePlan(plantedReasonDropped)},
        {"reduced_as_planned", judgePlan(plantedReducedAsPlanned)},
        {"guard_forwards", judgeGuard([](ai::ModelProvider& inner, const RoleOutputPlan&) {
             return std::unique_ptr<ai::ModelProvider>(new ForwardingGuard(inner));
         })},
    };
    for (const auto& pl : planted) {
        check(!pl.why.empty(), std::string("planted ") + pl.name + " is rejected");
        if (!pl.why.empty()) std::printf("caught planted: %s (%s)\n", pl.name, pl.why.c_str());
    }

    if (g_fail) return 1;
    std::printf("role_output_budget_check: OK\n");
    return 0;
}
