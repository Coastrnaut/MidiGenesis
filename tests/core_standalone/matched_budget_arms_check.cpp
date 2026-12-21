// MG-1275 Qt-free check (core.matched_budget_arms): the matched-budget comparison plans a single-agent arm on the same partition,
// tool lists and limits as the multi-agent arm, with exactly one agent; five planted mismatches are each refused with their own
// code; bad input is refused. Synthetic role lists only: no provider exists in this check, nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/matched_budget_arms.h"
#include "midigenesis/orchestration/role_tools.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

// A copy of the plan with the single-agent arm (index 1) changed by `edit`.
template <class F>
Json planted(const Json& plan, F edit) {
    Json p = Json::object();
    for (const auto& [k, v] : plan.asObject()) p[k] = v;
    Json arms = Json::array();
    arms.push(plan["arms"].asArray()[0]);
    Json single = Json::object();
    for (const auto& [k, v] : plan["arms"].asArray()[1].asObject()) single[k] = v;
    edit(single, p);
    arms.push(single);
    p["arms"] = arms;
    return p;
}

std::string code(const Status& s) { return s.ok() ? std::string("ok") : s.error().code; }

}  // namespace

MG_TEST_MAIN(matched_budget_arms_check) {
    const std::vector<std::string> roles = {"lead_composer", "harmonic_analyst", "bass_specialist", "melody_specialist", "reviewer"};
    ArmLimits l;
    l.maxSteps = 12;
    l.providerCallsPerSession = 10;
    l.providerCallsPerRole = 2;
    l.outputTokensPerSession = 6000;
    l.toolTurnsPerRole = 3;
    const auto plan = planMatchedArms(roles, l);
    check(plan.ok(), "the arms are planned");
    if (!plan.ok()) return 1;
    const Json& p = plan.value();
    std::printf("plan: %s\n", p.dump().substr(0, 600).c_str());
    const auto& multi = p["arms"].asArray()[0];
    const auto& single = p["arms"].asArray()[1];
    check(p["offline"].asBool() && p["provider"].isNull() && p["provider_calls"].asInt() == 0, "the plan is offline");
    check(multi["id"].asString() == "multi_agent" && single["id"].asString() == "single_agent", "arm ids");
    check(multi["agents"].asInt() == 5 && single["agents"].asInt() == 1, "one agent per part; exactly one single agent");
    check(multi["parts"] == single["parts"], "same partition and tool lists");
    check(multi["limits"] == single["limits"], "same limits");
    check(single["limits"]["output_tokens_per_session"].asInt() == 6000 && single["limits"]["tool_turns_per_role"].asInt() == 3, "limits as given");
    for (std::size_t i = 0; i < roles.size(); ++i) {
        const auto& part = single["parts"].asArray()[i];
        check(part["role"].asString() == roles[i], "part order " + roles[i]);
        std::vector<std::string> tools;
        for (const auto& t : part["tools"].asArray()) tools.push_back(t.asString());
        check(tools == roleToolNames(roles[i]), "the role's own tool list: " + roles[i]);
    }
    check(code(checkMatchedArms(p)) == "ok", "the planned arms pass the check");

    // Planted mismatches.
    const auto reordered = planted(p, [](Json& s, Json&) {
        Json parts = Json::array();
        const auto& old = s["parts"].asArray();
        for (std::size_t i = old.size(); i-- > 0;) parts.push(old[i]);
        s["parts"] = parts;
    });
    check(code(checkMatchedArms(reordered)) == "orch.arms.partition_differs", "planted: reordered partition refused");
    const auto tools = planted(p, [](Json& s, Json&) {
        Json parts = Json::array();
        bool first = true;
        for (const auto& part : s["parts"].asArray()) {
            Json c = Json::object();
            c["role"] = part["role"];
            Json t = Json::array();
            for (const auto& x : part["tools"].asArray()) t.push(x);
            if (first) t.push(Json("score.extra_tool"));
            first = false;
            c["tools"] = t;
            parts.push(c);
        }
        s["parts"] = parts;
    });
    check(code(checkMatchedArms(tools)) == "orch.arms.tools_differ", "planted: another tool list refused");
    const auto budget = planted(p, [](Json& s, Json&) {
        Json lim = Json::object();
        for (const auto& [k, v] : s["limits"].asObject()) lim[k] = v;
        lim["output_tokens_per_session"] = 12000;
        s["limits"] = lim;
    });
    check(code(checkMatchedArms(budget)) == "orch.arms.budget_differs", "planted: another budget refused");
    const auto agents = planted(p, [](Json& s, Json&) { s["agents"] = 2; });
    check(code(checkMatchedArms(agents)) == "orch.arms.agents", "planted: two single agents refused");
    const auto online = planted(p, [](Json& s, Json&) { s["provider"] = "claude"; });
    check(code(checkMatchedArms(online)) == "orch.arms.not_offline", "planted: an arm naming a provider refused");
    const auto called = planted(p, [](Json&, Json& top) { top["provider_calls"] = 1; });
    check(code(checkMatchedArms(called)) == "orch.arms.not_offline", "planted: a recorded call refused");

    // Bad input.
    check(code(planMatchedArms({}, l).ok() ? okStatus() : Status::fail(planMatchedArms({}, l).error().code, "")) == "orch.arms.empty", "empty list");
    const auto unknown = planMatchedArms({"no_such_role"}, l);
    check(!unknown.ok() && unknown.error().code == "orch.arms.unknown_role", "unknown role");
    const auto twice = planMatchedArms({"reviewer", "reviewer"}, l);
    check(!twice.ok() && twice.error().code == "orch.arms.repeated_role", "repeated role");
    ArmLimits badL = l;
    badL.toolTurnsPerRole = 1;
    const auto badLimits = planMatchedArms(roles, badL);
    check(!badLimits.ok() && badLimits.error().code == "orch.arms.bad_limits", "limits outside the ranges");
    // One role: both arms have one agent and pass.
    const auto one = planMatchedArms({"bass_specialist"}, l);
    check(one.ok() && one.value()["arms"].asArray()[0]["agents"].asInt() == 1 && code(checkMatchedArms(one.value())) == "ok", "one-role partition");

    if (failures) return 1;
    std::printf("matched_budget_arms_check: OK\n");
    return 0;
}
