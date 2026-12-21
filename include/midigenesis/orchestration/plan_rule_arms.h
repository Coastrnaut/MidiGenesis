#pragma once
// MG-1273: the two rule arms of an E29-style planner comparison (Qt-free, offline). `repair` is today's planner: the
// first request unchanged and at most one repair turn, which carries the full rule block after the repair content.
// `upfront` carries the same rule block at the end of its first request and never repairs. The rule block lists every
// MGL lint rule and every plan-kit rule under one marker line, so the two arms differ only in where the rules go.
// Nothing here contacts a provider: planRuleArms is pure, and runRuleArmOffline refuses any provider that is not a mock
// before its first request. Contract: specs/1273-mg-1273-up-front-rules-arm-without-the-repair-turn/contracts/rule-arms.md.
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/llm_song_plan.h"

namespace mg::orch {

inline constexpr const char* kRuleArmRepair = "repair";
inline constexpr const char* kRuleArmUpfront = "upfront";
inline constexpr const char* kRuleArmsSchema = "mg.plan.rule_arms/1";
inline constexpr const char* kRuleArmsMarker = "Rules for this plan (MG-1273 rule arms):";
inline constexpr const char* kRuleArmNotMock = "orch.rule_arms.not_mock";

std::string planRuleText();  // the marker line, then "- <rule>" per lint rule (catalogue order), then per kit rule
// MG-3836: the arms name their prompt versions (first requests 1, repair turn 2) and never take the shared default.
// The arm's first request: repair -> llmPlanRequest(base) unchanged; upfront -> the same with "\n\n" + planRuleText()
// appended to the last user turn. An unknown arm name gives the repair request.
ai::StructuredRequest ruleArmFirstRequest(const PlanDraft& base, const std::string& arm);
// The repair arm's repair request: today's repair request for `reasons` / `lintText` plus "\n\n" + planRuleText().
ai::StructuredRequest ruleArmRepairRequest(const PlanDraft& base, const std::vector<PlanReason>& reasons, const std::string& lintText);
std::string extractRuleText(const ai::StructuredRequest& req);  // from the marker to the end of the last user turn; ""
Json planRuleArms(const PlanDraft& base);  // the mg.plan.rule_arms/1 run plan (provider_calls 0)

struct RuleArmOutcome {
    std::string arm;
    int sends = 0;
    int repairTurns = 0;
    bool accepted = false;
    std::string refusedCode;  // kRuleArmNotMock when the provider is not a mock (0 sends)
};
RuleArmOutcome runRuleArmOffline(const PlanDraft& base, const std::string& arm, ai::ModelProvider& provider);

}  // namespace mg::orch
