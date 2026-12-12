// core.plan_rule_arms (MG-1273): the repair and upfront rule arms of an E29-style planner comparison. Every provider is
// an in-process ai::ScriptedModelProvider (isMock true) or a planted non-mock stub that must be refused before any
// send; nothing is contacted. Covers: the run plan names both arms with their repair limits and rule placement and
// provider_calls 0; the rule text read back from the upfront first request equals the one in the repair arm's repair
// request (and a planted one-line change is caught); the repair arm's first request is today's planner request byte for
// byte; on a failing first reply the repair arm sends 2 requests and the upfront arm 1; a non-mock is refused, 0 sends.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/plan_rule_arms.h"

using namespace mg;
using namespace mg::orch;

#define RA_CHECK(x) do { if (!(x)) { std::printf("plan_rule_arms_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}

// The kit-conformant plan of tests/core_standalone/prompt_kit_plan_check.cpp: validates and lints clean.
const std::string kGood =
    "MGL 1\nCOMPOSITION \"Evening Lantern\"\nKEY D_MINOR\nTEMPO 92\nMETER 4/4\n"
    "SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.3; HARMONY verse }\n"
    "SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.5; HARMONY verse }\n"
    "SECTION CHORUS 8 BARS { TYPE CHORUS; ENERGY 0.7; HARMONY chorus }\n"
    "SECTION OUTRO 4 BARS { TYPE OUTRO; ENERGY 0.3; HARMONY verse }\n"
    "HARMONY verse { Dm | Bb | F | C }\n"
    "HARMONY chorus { Bb | C | Dm | A7 }\n"
    "TRACK BASS { ENGINE tresillo_bass; ROLE BASS; REGISTER E1..G2; PROGRAM 33 }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..C5; PROGRAM 89 }\n"
    "TRACK LEAD { ENGINE contour_flat; ROLE LEAD; REGISTER D5..D6; PROGRAM 73 }\n";

// A planted provider that is not a mock: counts sends, never answers.
class NotMock final : public ai::ModelProvider {
public:
    std::string name() const override { return "planted-not-mock"; }
    bool isMock() const override { return false; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        return {};
    }
    int sends = 0;
};

std::string lastUser(const ai::StructuredRequest& r) {
    for (auto it = r.turns.rbegin(); it != r.turns.rend(); ++it)
        if (it->role == "user") return it->text;
    return {};
}

}  // namespace

MG_TEST_MAIN(plan_rule_arms_check) {
    PlanDraft base = defaultPlanDraft();
    base.name = "Evening song";
    base.brief.prompt = "A calm evening song with a warm bass line and soft keys.";
    const std::string rules = planRuleText();
    RA_CHECK(rules.rfind(kRuleArmsMarker, 0) == 0);
    RA_CHECK(rules.find("- lint.") != std::string::npos);

    // AC-1: the plan.
    const Json plan = planRuleArms(base);
    RA_CHECK(plan["schema"].asString() == kRuleArmsSchema && plan["provider_calls"].asInt() == 0);
    RA_CHECK(plan["rule_text_identical"].asBool());
    RA_CHECK(plan["rule_text_sha256"].asString() == sha256Hex(rules));
    const auto& arms = plan["arms"].asArray();
    RA_CHECK(arms.size() == 2);
    RA_CHECK(arms[0]["arm"].asString() == "repair" && arms[0]["max_repair_turns"].asInt() == 1 &&
             arms[0]["rules_in"].asString() == "repair_turn");
    RA_CHECK(arms[1]["arm"].asString() == "upfront" && arms[1]["max_repair_turns"].asInt() == 0 &&
             arms[1]["rules_in"].asString() == "first_request");
    // The baseline arm is today's planner request; the upfront arm differs only by the rule block.
    const auto baseline = llmPlanRequest(base);
    RA_CHECK(arms[0]["first_request_sha256"].asString() == llmPlanRequestDigest(baseline));
    RA_CHECK(arms[0]["baseline_first_request_sha256"].asString() == llmPlanRequestDigest(baseline));
    const auto upfront = ruleArmFirstRequest(base, kRuleArmUpfront);
    RA_CHECK(lastUser(upfront) == lastUser(baseline) + "\n\n" + rules);
    RA_CHECK(upfront.system == baseline.system && upfront.turns.size() == baseline.turns.size());
    RA_CHECK(arms[1]["first_request_sha256"].asString() != arms[0]["first_request_sha256"].asString());
    // Read back from the actual requests.
    const auto repairTurn = ruleArmRepairRequest(base, {PlanReason{"plan.llm.empty", "", "no plan"}}, "");
    RA_CHECK(extractRuleText(upfront) == rules && extractRuleText(repairTurn) == rules);
    RA_CHECK(extractRuleText(baseline).empty());
    // Planted: one rule line changed in a copy of the upfront request -> the identity check fails.
    ai::StructuredRequest planted = upfront;
    for (auto it = planted.turns.rbegin(); it != planted.turns.rend(); ++it)
        if (it->role == "user") {
            const auto at = it->text.find("\n- ", it->text.rfind(kRuleArmsMarker));
            it->text.insert(at + 3, "x");
            break;
        }
    RA_CHECK(extractRuleText(planted) != extractRuleText(repairTurn));

    // AC-2: offline exercise on scripted mocks.
    {
        ai::ScriptedModelProvider m("scripted", ai::claudeCapabilities(), {reply("no plan here"), reply(kGood)});
        const auto o = runRuleArmOffline(base, kRuleArmRepair, m);
        RA_CHECK(o.sends == 2 && o.repairTurns == 1 && o.accepted && o.refusedCode.empty());
    }
    {
        ai::ScriptedModelProvider m("scripted", ai::claudeCapabilities(), {reply("no plan here"), reply(kGood)});
        const auto o = runRuleArmOffline(base, kRuleArmUpfront, m);
        RA_CHECK(o.sends == 1 && o.repairTurns == 0 && !o.accepted);
    }
    for (const char* arm : {kRuleArmRepair, kRuleArmUpfront}) {
        ai::ScriptedModelProvider m("scripted", ai::claudeCapabilities(), {reply(kGood)});
        const auto o = runRuleArmOffline(base, arm, m);
        RA_CHECK(o.sends == 1 && o.accepted);
    }
    // Planted non-mock: refused before any send.
    for (const char* arm : {kRuleArmRepair, kRuleArmUpfront}) {
        NotMock nm;
        const auto o = runRuleArmOffline(base, arm, nm);
        RA_CHECK(o.refusedCode == kRuleArmNotMock && o.sends == 0 && nm.sends == 0);
    }
    std::printf("plan_rule_arms_check: OK\n");
    return 0;
}
