// MG-1275: plan and check the matched-budget single-agent arm (see matched_budget_arms.h).
#include "midigenesis/orchestration/matched_budget_arms.h"

#include <set>

#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role_tools.h"

namespace mg::orch {

namespace {

Json limitsJson(const ArmLimits& l) {
    Json j = Json::object();
    j["max_steps"] = l.maxSteps;
    j["provider_calls_per_session"] = l.providerCallsPerSession;
    j["provider_calls_per_role"] = l.providerCallsPerRole;
    j["output_tokens_per_session"] = l.outputTokensPerSession;
    j["tool_turns_per_role"] = l.toolTurnsPerRole;
    return j;
}

Json arm(const char* id, int agents, const Json& parts, const Json& limits) {
    Json a = Json::object();
    a["id"] = id;
    a["agents"] = agents;
    a["parts"] = parts;
    a["limits"] = limits;
    return a;
}

}  // namespace

Result<Json> planMatchedArms(const std::vector<std::string>& roles, const ArmLimits& l) {
    using R = Result<Json>;
    if (roles.empty()) return R::fail("orch.arms.empty", "list at least one role");
    std::set<std::string> seen;
    Json parts = Json::array();
    for (const auto& r : roles) {
        if (!coordinatorStage(r)) return R::fail("orch.arms.unknown_role", "'" + r.substr(0, 64) + "' is not a role the session can run");
        if (!seen.insert(r).second) return R::fail("orch.arms.repeated_role", "'" + r + "' is listed twice; a partition lists each role once");
        Json tools = Json::array();
        for (const auto& t : roleToolNames(r)) tools.push(Json(t));
        Json p = Json::object();
        p["role"] = r;
        p["tools"] = tools;
        parts.push(p);
    }
    if (l.maxSteps < 1 || l.maxSteps > 32 || l.providerCallsPerSession < 0 || l.providerCallsPerSession > 32 || l.providerCallsPerRole < 0 ||
        l.providerCallsPerRole > 4 || l.outputTokensPerSession < 0 || l.outputTokensPerSession > 65536 || l.toolTurnsPerRole < 2 ||
        l.toolTurnsPerRole > 8)
        return R::fail("orch.arms.bad_limits", "limits outside the session ranges (steps 1-32, calls 0-32, calls per role 0-4, output tokens 0-65536, tool turns 2-8)");
    const Json limits = limitsJson(l);
    Json arms = Json::array();
    arms.push(arm("multi_agent", static_cast<int>(roles.size()), parts, limits));
    arms.push(arm("single_agent", 1, parts, limits));
    Json j = Json::object();
    j["offline"] = true;
    j["provider"] = Json();
    j["provider_calls"] = 0;
    j["arms"] = arms;
    return j;
}

Status checkMatchedArms(const Json& plan) {
    const auto bad = [](const char* code, const std::string& m) { return Status::fail(code, m); };
    if (!plan.isObject() || !plan["arms"].isArray() || plan["arms"].asArray().size() != 2) return bad("orch.arms.bad_plan", "a plan has two arms");
    if (!plan["offline"].isBool() || !plan["offline"].asBool() || !plan["provider"].isNull() || !plan["provider_calls"].isInt() ||
        plan["provider_calls"].asInt() != 0)
        return bad("orch.arms.not_offline", "the plan must be offline: no provider and 0 provider calls");
    const Json* multi = nullptr;
    const Json* single = nullptr;
    for (const auto& a : plan["arms"].asArray()) {
        if (!a.isObject() || !a["parts"].isArray() || !a["limits"].isObject() || !a["agents"].isInt()) return bad("orch.arms.bad_plan", "an arm lacks parts, limits or agents");
        if (a.contains("provider") || a.contains("provider_calls")) return bad("orch.arms.not_offline", "an arm names a provider or a call");
        if (a["id"].isString() && a["id"].asString() == "multi_agent") multi = &a;
        if (a["id"].isString() && a["id"].asString() == "single_agent") single = &a;
    }
    if (!multi || !single) return bad("orch.arms.bad_plan", "a plan has one multi_agent and one single_agent arm");
    const auto& mp = (*multi)["parts"].asArray();
    const auto& sp = (*single)["parts"].asArray();
    if (mp.empty()) return bad("orch.arms.bad_plan", "the partition is empty");
    bool sameRoles = mp.size() == sp.size();
    for (std::size_t i = 0; sameRoles && i < mp.size(); ++i) sameRoles = mp[i]["role"] == sp[i]["role"];
    if (!sameRoles) return bad("orch.arms.partition_differs", "the single-agent arm must work the same roles in the same order");
    for (std::size_t i = 0; i < mp.size(); ++i)
        if (!(mp[i]["tools"] == sp[i]["tools"]))
            return bad("orch.arms.tools_differ", "part " + mp[i]["role"].asString() + " has another tool list in the single-agent arm");
    if (!((*multi)["limits"] == (*single)["limits"])) return bad("orch.arms.budget_differs", "the two arms must use the same limits");
    if ((*single)["agents"].asInt() != 1) return bad("orch.arms.agents", "the single-agent arm has exactly one agent");
    if ((*multi)["agents"].asInt() != static_cast<std::int64_t>(mp.size())) return bad("orch.arms.agents", "the multi-agent arm has one agent per part");
    return okStatus();
}

}  // namespace mg::orch
