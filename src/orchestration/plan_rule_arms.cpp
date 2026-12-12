// MG-1273: rule arms of an E29-style planner comparison. See include/midigenesis/orchestration/plan_rule_arms.h.
#include "midigenesis/orchestration/plan_rule_arms.h"

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/lint.h"

namespace mg::orch {

namespace {

void appendRules(ai::StructuredRequest& req) {
    for (auto it = req.turns.rbegin(); it != req.turns.rend(); ++it)
        if (it->role == "user") {
            it->text += "\n\n" + planRuleText();
            return;
        }
}

}  // namespace

std::string planRuleText() {
    std::string s = kRuleArmsMarker;
    for (const auto& r : mgl::lintRules()) s += "\n- " + r;
    for (const auto& r : planKitRules()) s += "\n- " + r;
    return s;
}

ai::StructuredRequest ruleArmFirstRequest(const PlanDraft& base, const std::string& arm) {
    ai::StructuredRequest req = llmPlanRequest(base);
    if (arm == kRuleArmUpfront) appendRules(req);
    return req;
}

ai::StructuredRequest ruleArmRepairRequest(const PlanDraft& base, const std::vector<PlanReason>& reasons, const std::string& lintText) {
    ai::StructuredRequest req = llmPlanRequest(base, {}, kDefaultLlmPlanMaxTokens, reasons, PlanPromptOptions{}, lintText);
    appendRules(req);
    return req;
}

std::string extractRuleText(const ai::StructuredRequest& req) {
    for (auto it = req.turns.rbegin(); it != req.turns.rend(); ++it)
        if (it->role == "user") {
            const auto at = it->text.rfind(kRuleArmsMarker);
            return at == std::string::npos ? std::string() : it->text.substr(at);
        }
    return {};
}

Json planRuleArms(const PlanDraft& base) {
    const std::string rules = planRuleText();
    const auto baseline = llmPlanRequest(base);
    const auto repairFirst = ruleArmFirstRequest(base, kRuleArmRepair);
    const auto upfrontFirst = ruleArmFirstRequest(base, kRuleArmUpfront);
    const auto repairTurn = ruleArmRepairRequest(base, {PlanReason{"plan.llm.empty", "", "placeholder reason for the plan"}}, "");
    Json repair = Json::object();
    repair["arm"] = kRuleArmRepair;
    repair["max_repair_turns"] = kMaxLlmPlanRepairTurns;
    repair["rules_in"] = "repair_turn";
    repair["first_request_sha256"] = llmPlanRequestDigest(repairFirst);
    repair["baseline_first_request_sha256"] = llmPlanRequestDigest(baseline);
    Json upfront = Json::object();
    upfront["arm"] = kRuleArmUpfront;
    upfront["max_repair_turns"] = 0;
    upfront["rules_in"] = "first_request";
    upfront["first_request_sha256"] = llmPlanRequestDigest(upfrontFirst);
    Json plan = Json::object();
    plan["schema"] = kRuleArmsSchema;
    plan["provider_calls"] = 0;
    plan["rule_text_sha256"] = sha256Hex(rules);
    plan["rule_lines"] = static_cast<std::int64_t>(mgl::lintRules().size() + planKitRules().size());
    plan["rule_text_identical"] = extractRuleText(upfrontFirst) == rules && extractRuleText(repairTurn) == rules;
    plan["arms"] = Json(JsonArray{repair, upfront});
    return plan;
}

RuleArmOutcome runRuleArmOffline(const PlanDraft& base, const std::string& arm, ai::ModelProvider& provider) {
    RuleArmOutcome o;
    o.arm = arm;
    if (!provider.isMock()) {
        o.refusedCode = kRuleArmNotMock;
        return o;
    }
    const ai::StructuredResponse first = provider.send(ruleArmFirstRequest(base, arm));
    ++o.sends;
    LlmPlanCheck check = checkLlmPlanReply(first.ok ? first.text : std::string(), base);
    o.accepted = first.ok && check.ok;
    if (o.accepted || arm != kRuleArmRepair) return o;
    const ai::StructuredResponse second = provider.send(ruleArmRepairRequest(base, check.reasons, check.lintText));
    ++o.sends;
    ++o.repairTurns;
    o.accepted = second.ok && checkLlmPlanReply(second.text, base).ok;
    return o;
}

}  // namespace mg::orch
