// MG-674 (R6-017): core.r6_plan_brief_conflict. A plan whose tempo (and metre) differs from the brief is reported as a
// conflict with both values and the Round 5 notice (c6c4fc05); with no approval every conflict keeps the brief value
// (decision brief_kept, source default); an approval name that is not a conflict field is refused
// (orch.llmplan.accept_field); duplicates count once; a malformed plan value keeps the brief (invalid_plan_value).
// Scripted mock replies only; Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>

#include "plan_brief_common.h"

using namespace mg;
using namespace mg::orch;

#define PB_CHECK(x) do { if (!(x)) { std::printf("r6_plan_brief_conflict_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(r6_plan_brief_conflict_check) {
    const PlanDraft base = r6pb::brief();
    const auto check = checkLlmPlanReply(r6pb::plan("140", "4/4"), base);
    PB_CHECK(check.ok && check.divergences.size() == 2);
    PB_CHECK((check.divergences[0] == PlanDivergence{kDivergenceTempo, "84", "140"}));
    const std::string notice = divergenceText(check.divergences[0]);
    std::printf("conflict: %s\n", notice.c_str());
    PB_CHECK(notice.find("140 BPM") != std::string::npos && notice.find("84 BPM is kept") != std::string::npos);
    PB_CHECK(check.draft.brief.tempoBpm == 84 && check.draft.brief.meterNumerator == 3);

    // No approval: the brief wins every conflict.
    auto none = planValueDecisions(check.divergences, {});
    PB_CHECK(none.ok() && none.value().size() == 2);
    std::vector<PlanValueDecision> d = none.value();
    const PlanDraft kept = applyPlanValueDecisions(check.draft, check.divergences, d);
    PB_CHECK(kept == check.draft);
    for (const auto& x : d) PB_CHECK(x.decision == kDecisionBriefKept && x.source == kDecisionSourceDefault);
    std::printf("no approval: %s\n", planValueDecisionsJson(d).dump().c_str());

    // Unknown approval name: refused, nothing adopted.
    auto bad = planValueDecisions(check.divergences, {"keys"})  /* MG-1966: key is a field */;
    PB_CHECK(!bad.ok() && bad.error().code == kAcceptPlanValueFieldCode);
    std::printf("unknown field refused: %s\n", bad.error().message.c_str());

    // Duplicates count once.
    auto dup = planValueDecisions(check.divergences, {"tempo", "tempo"});
    PB_CHECK(dup.ok() && dup.value()[0].decision == kDecisionPlanAccepted && dup.value()[1].decision == kDecisionBriefKept);

    // A malformed plan value keeps the brief.
    const std::vector<PlanDivergence> malformed{{kDivergenceTempo, "84", "fast"}};
    auto md = planValueDecisions(malformed, {"tempo"});
    PB_CHECK(md.ok());
    std::vector<PlanValueDecision> mv = md.value();
    PB_CHECK(applyPlanValueDecisions(check.draft, malformed, mv) == check.draft);
    PB_CHECK(mv[0].decision == kDecisionBriefKept && mv[0].source == kDecisionSourceInvalid);

    // Round trip of the manifest list.
    PB_CHECK(planValueDecisionsFromJson(planValueDecisionsJson(d)) == d);

    std::printf("r6_plan_brief_conflict_check: OK\n");
    return 0;
}
