// MG-3836, core.plan_prompt_version_pinned: another shared default of the plan prompt changes no request of the plan-rule
// arms and of a factory batch. Nothing is sent. The hashes are from the build before the change; the MGL reference and the
// rule list inside a request are living texts, so they are replaced by their names before hashing.
// Planted failure: one arm takes the shared default again; the test names that arm.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/plan_rule_arms.h"

using namespace mg;
using namespace mg::orch;
namespace factory = mg::ai::factory;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

std::string named(std::string text, const std::string& living, const std::string& name) {
    if (const auto at = text.find(living); at != std::string::npos) text.replace(at, living.size(), name);
    return text;
}
std::string stableDigest(ai::StructuredRequest r) {
    r.system = named(r.system, mgl::modelReference(), "MGL REFERENCE");
    for (auto& t : r.turns) t.text = named(t.text, planRuleText(), "RULE LIST");
    return llmPlanRequestDigest(r);
}

PlanDraft draft() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Evening song";
    d.brief.prompt = "A calm evening song with a warm bass line and soft keys.";
    return d;
}

std::map<std::string, ai::StructuredRequest> armRequests() {
    const std::vector<PlanReason> reasons{PlanReason{"plan.llm.empty", "", "no plan"}};
    return {{"repair arm, first request", ruleArmFirstRequest(draft(), kRuleArmRepair)},
            {"upfront arm, first request", ruleArmFirstRequest(draft(), kRuleArmUpfront)},
            {"repair arm, repair turn", ruleArmRepairRequest(draft(), reasons, "lint report")}};
}

// A batch of two cells: one from the built-in create sheet, one whose request a pinned sheet gave.
std::map<std::string, std::string> batch(const std::filesystem::path& root) {
    std::vector<factory::Cell> cells(2);
    cells[0].number = 1;
    cells[0].title = "One";
    cells[0].brief = "a funk song with a warm bass line";
    cells[1].number = 2;
    cells[1].title = "Two";
    cells[1].brief = "a slow song";
    cells[1].request = "The request of a pinned sheet.";
    std::map<std::string, std::string> out;
    for (const factory::Cell& c : cells) {
        const auto text = factory::cellRequestText(c);
        out["factory cell " + std::to_string(c.number)] = text.ok() ? sha256Hex(text.value()) : text.error().code;
    }
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root);
    std::ofstream(root / "script.json") << R"({"schema":"mg.factory.mock/1","default":{"text":"a song"}})";
    const auto arm = factory::parseArm(Json(JsonObject{{"schema", Json(factory::kArmSchema)}, {"route", Json("mock")}, {"mock", Json("script.json")},
                                                       {"model", Json("mock")}}), root);
    check(arm.ok(), "the factory arm: " + (arm.ok() ? std::string() : arm.error().message));
    if (!arm.ok()) return out;
    const auto pin = factory::planRun(arm.value(), {cells[0]}, sha256Hex("pool"), root / "run");
    check(pin.ok(), "the factory plan: " + (pin.ok() ? std::string() : pin.error().message));
    if (pin.ok()) out["factory plan"] = factory::planSha256(pin.value());
    std::filesystem::remove_all(root, ec);
    return out;
}
}  // namespace

MG_TEST_MAIN(plan_prompt_version_check) {
    const auto root = std::filesystem::temp_directory_path() / "mg_plan_prompt_version_check";
    check(defaultPlanPromptVersion() == 2 && PlanPromptOptions{}.version == 2, "the shared default is version 2");
    const auto arms = armRequests();
    const std::string runPlan = planRuleArms(draft()).dump();
    const auto factoryBefore = batch(root);
    const std::map<std::string, std::string> recorded = {
        {"repair arm, first request", "bd94c456b4e7f2c3127dd40d6b7183023a5eaac897fb5f900d7b9d2590ac2aa4"},
        {"upfront arm, first request", "d77f82b75971ff588ce9baf0ffca2b0f4df50fce7f68d9a43dfb0f026db88489"},
        {"repair arm, repair turn", "8e078297478c54e4c68b013bd13d285aa440ab11b2a1a4a38dd58fd4bbd7229f"},
        {"factory cell 1", "56d0cce6d0264b6098254e094bed725373607f99f8b58895e0ccb8ee0d56bde2"},
        {"factory cell 2", sha256Hex("The request of a pinned sheet.")},
    };
    for (const auto& [name, request] : arms) {
        const std::string now = stableDigest(request);
        check(now == recorded.at(name), name + ": hash " + now + " is not the recorded one");
    }
    for (const auto& [name, hash] : factoryBefore)
        if (recorded.count(name)) check(hash == recorded.at(name), name + ": hash " + hash + " is not the recorded one");

    const std::string follows = llmPlanRequestDigest(llmPlanRequest(draft(), "m", 4096, {}, PlanPromptOptions{}));
    for (int version = kPlanPromptVersionMg593; version <= kPlanPromptVersionLast; ++version) {
        if (version == kPlanPromptVersionKit) continue;
        const ScopedPlanPromptDefaultForTests moved(version);
        const std::string with = " with version " + std::to_string(version) + " as the shared default";
        check(PlanPromptOptions{}.version == version &&
                  llmPlanRequestDigest(llmPlanRequest(draft(), "m", 4096, {}, PlanPromptOptions{})) != follows,
              "options without a version do not follow the default" + with);
        const auto now = armRequests();
        for (const auto& [name, request] : arms)
            check(llmPlanRequestDigest(now.at(name)) == llmPlanRequestDigest(request), name + " changed" + with);
        check(planRuleArms(draft()).dump() == runPlan, "the run plan of the arms changed" + with);
        check(batch(root) == factoryBefore, "the factory batch changed" + with);
    }
    check(defaultPlanPromptVersion() == 2, "the switch puts the default back");
    if (failures > 0) return 1;
    std::printf("plan_prompt_version_check: OK\n");
    return 0;
}
