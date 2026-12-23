// MG-2980: per-role output budget plan and send guard. See role_output_budget.h.
#include "midigenesis/orchestration/role_output_budget.h"

#include <set>
#include <utility>

namespace mg::orch {

const char* grantStatusName(GrantStatus s) {
    switch (s) {
        case GrantStatus::Granted: return "granted";
        case GrantStatus::Reduced: return "reduced";
        case GrantStatus::Skipped: return "skipped";
    }
    return "granted";
}

Result<RoleOutputPlan> planRoleOutputBudget(std::int64_t limit, const std::vector<RoleOutputRequest>& requests) {
    using R = Result<RoleOutputPlan>;
    if (limit < 1) return R::fail("orch.output_budget.limit", "the session output limit must be at least 1");
    std::set<std::string> seen;
    for (const auto& q : requests) {
        if (q.role.empty()) return R::fail("orch.output_budget.role", "a role entry has no role name");
        if (!seen.insert(q.role).second) return R::fail("orch.output_budget.role", "role " + q.role + " is listed twice");
        if (q.planned < 1) return R::fail("orch.output_budget.planned", "role " + q.role + " plans less than 1 output token");
        if (q.minimum && (*q.minimum < 1 || *q.minimum > q.planned))
            return R::fail("orch.output_budget.minimum", "role " + q.role + " has a minimum outside 1..planned");
    }
    RoleOutputPlan plan;
    plan.limit = limit;
    std::int64_t rest = limit;
    for (const auto& q : requests) {
        RoleGrant g;
        g.role = q.role;
        g.planned = q.planned;
        g.minimum = q.minimum.value_or(q.planned);
        if (!q.enabled) {
            g.status = GrantStatus::Skipped;
            g.reason = "disabled";
        } else if (rest >= g.planned) {
            g.granted = g.planned;
            g.status = GrantStatus::Granted;
        } else if (rest >= g.minimum) {
            g.granted = rest;
            g.status = GrantStatus::Reduced;
            g.reason = "reduced_to_rest";
        } else {
            g.status = GrantStatus::Skipped;
            g.reason = "budget_exhausted";
        }
        rest -= g.granted;
        plan.totalGranted += g.granted;
        plan.roles.push_back(std::move(g));
    }
    plan.rest = rest;
    return plan;
}

Result<std::vector<RoleOutputRequest>> roleOutputRequestsFromJson(const Json& roles) {
    using R = Result<std::vector<RoleOutputRequest>>;
    if (!roles.isArray()) return R::fail("orch.output_budget.malformed", "roles is not a list");
    std::vector<RoleOutputRequest> out;
    for (const Json& r : roles.asArray()) {
        if (!r.isObject() || !r["role"].isString() || !r["planned"].isInt())
            return R::fail("orch.output_budget.malformed", "a role entry needs a text role and an integer planned");
        RoleOutputRequest q;
        q.role = r["role"].asString();
        q.planned = r["planned"].asInt();
        if (r.contains("minimum")) {
            if (!r["minimum"].isInt()) return R::fail("orch.output_budget.malformed", "minimum of " + q.role + " is not an integer");
            q.minimum = r["minimum"].asInt();
        }
        if (r.contains("enabled")) {
            if (!r["enabled"].isBool()) return R::fail("orch.output_budget.malformed", "enabled of " + q.role + " is not true or false");
            q.enabled = r["enabled"].asBool();
        }
        out.push_back(std::move(q));
    }
    return out;
}

Json roleOutputPlanJson(const RoleOutputPlan& plan) {
    Json j = Json::object();
    j["schema"] = Json(kRoleOutputBudgetSchema);
    j["limit"] = Json(plan.limit);
    j["total_granted"] = Json(plan.totalGranted);
    j["rest"] = Json(plan.rest);
    Json roles = Json::array();
    for (const auto& g : plan.roles) {
        Json r = Json::object();
        r["role"] = Json(g.role);
        r["planned"] = Json(g.planned);
        r["minimum"] = Json(g.minimum);
        r["granted"] = Json(g.granted);
        r["status"] = Json(grantStatusName(g.status));
        if (!g.reason.empty()) r["reason"] = Json(g.reason);
        roles.push(std::move(r));
    }
    j["roles"] = std::move(roles);
    return j;
}

std::vector<std::string> roleOutputCard(const RoleOutputPlan& plan) {
    std::vector<std::string> out;
    for (const auto& g : plan.roles) {
        std::string line = g.role + ": planned " + std::to_string(g.planned) + ", granted " + std::to_string(g.granted) + " (" +
                           grantStatusName(g.status);
        if (!g.reason.empty()) line += ": " + g.reason;
        out.push_back(line + ")");
    }
    return out;
}

RoleOutputBudgetProvider::RoleOutputBudgetProvider(mg::ai::ModelProvider& inner, const RoleOutputPlan& plan) : inner_(inner) {
    for (const auto& g : plan.roles) slots_[g.role] = Slot{g.granted, 0, g.status == GrantStatus::Skipped};
}

std::int64_t RoleOutputBudgetProvider::remaining(const std::string& role) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = slots_.find(role);
    if (it == slots_.end() || it->second.skipped) return 0;
    return it->second.granted - it->second.reserved;
}

int RoleOutputBudgetProvider::sent() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return sent_;
}

ai::StructuredResponse RoleOutputBudgetProvider::send(const ai::StructuredRequest& req) {
    if (auto refusal = inner_.refusalBeforeSend(req)) return ai::failedResponse(*this, std::move(*refusal));  // MG-4314: nothing reserved
    std::string code, message;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = slots_.find(req.role);
        if (req.maxTokens < 1) {
            code = kRoleOutputBadRequest;
            message = "the request asks for less than 1 output token";
        } else if (req.role.empty() || it == slots_.end()) {
            code = kRoleOutputUnknownRole;
            message = "the request names no planned role";
        } else if (it->second.skipped) {
            code = kRoleOutputSkipped;
            message = "role " + req.role + " was skipped by the output budget plan";
        } else if (req.maxTokens > it->second.granted) {
            code = kRoleOutputOverGrant;
            message = "role " + req.role + " asks " + std::to_string(req.maxTokens) + " output tokens, granted " +
                      std::to_string(it->second.granted);
        } else if (req.maxTokens > it->second.granted - it->second.reserved) {
            code = kRoleOutputExhausted;
            message = "role " + req.role + " asks " + std::to_string(req.maxTokens) + " output tokens, " +
                      std::to_string(it->second.granted - it->second.reserved) + " remain";
        } else {
            it->second.reserved += req.maxTokens;  // reserved before the send; never given back
            ++sent_;
        }
    }
    if (!code.empty())
        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, code, message + "; nothing was sent"));
    return inner_.send(req);
}

}  // namespace mg::orch
