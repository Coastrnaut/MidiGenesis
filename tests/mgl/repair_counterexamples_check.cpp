// MG-2708: the typed counterexamples and the keep list of a repair turn, and the planner's repair turn that carries them.
// Offline: the planner request is built, never sent.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/counterexamples.h"
#include "midigenesis/orchestration/llm_song_plan.h"

using namespace mg;
using namespace mg::mgl;

namespace {
int failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("  FAIL %s\n", what.c_str());
    ++failures;
}
bool has(const std::vector<std::string>& list, const std::string& name) { return std::find(list.begin(), list.end(), name) != list.end(); }
bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

const std::string kPlan =
    "MGL 1\n"
    "// TRACK GHOST { in a comment }\n"
    "COMPOSITION \"SECTION in a name\"\n"
    "TEMPO 120\n"
    "SECTION A 4 BARS {\n"
    "  TYPE VERSE\n"
    "}\n"
    "HARMONY main { C | F | G | C }\n"
    "TRACK BASS {\n"
    "  ENGINE bass_octav\n"
    "  ROLE BASS\n"
    "}\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n";

void statements() {
    const auto found = planStatements(kPlan);
    std::vector<std::string> names;
    for (const auto& s : found) names.push_back(s.name);
    expect(names == std::vector<std::string>{"MGL", "COMPOSITION", "TEMPO", "SECTION A", "HARMONY main", "TRACK BASS", "TRACK PAD"},
           "statements outside blocks, not those in comments or names");
    if (found.size() == 7) {
        expect(found[5].firstLine == 9 && found[5].lastLine == 12, "the lines of a block");
        expect(found[2].text == "TEMPO 120" && found[6].text.back() == '}', "the text of a statement without the space around it");
    }
    expect(planStatements("  {\"mgl_version\": 1}").empty(), "none for a plan in JSON form");
}

void typedAndLocated() {
    const auto set = planCounterexamples(kPlan);
    const auto hard = std::find_if(set.list.begin(), set.list.end(), [](const auto& c) { return c.hard; });
    expect(hard == set.list.begin() && hard != set.list.end(), "the hard one is first");
    if (hard != set.list.end()) {
        expect(hard->code == "mgl.sem.unknown_engine" && hard->type == "semantic", "typed by the stage of its check");
        expect(hard->line == 10 && hard->column > 0 && hard->statement == "TRACK BASS", "placed in its statement");
        expect(contains(hard->found, "bass_octav") && contains(hard->required, "bass_octave"), "what was found and what is required");
    }
    expect(!has(set.keep, "TRACK BASS") && has(set.keep, "TRACK PAD") && has(set.keep, "SECTION A") && has(set.keep, "HARMONY main"),
           "everything but the statement with the hard one is kept");
    expect(set.keepChecked, "a plan that loads was checked");
    expect(std::any_of(set.list.begin(), set.list.end(), [](const auto& c) { return !c.hard && c.type == "lint" && !c.required.empty(); }),
           "a lint finding is soft");
    Diagnostic warning;
    warning.severity = Severity::Warning;
    warning.code = "mgl.compile.no_effect";
    Diagnostic problem = warning;
    problem.severity = Severity::Error;
    expect(!counterexampleOf(warning).hard && counterexampleOf(problem).hard, "a warning is soft, an error is hard");
    expect(counterexampleType("plan.kit.no_bass") == "rule" && counterexampleType("mgl.parse.unclosed_block") == "parse", "a planner rule and a parse problem");

    const auto open = planCounterexamples("MGL 1\nTEMPO 120\nSECTION A 4 BARS\nTRACK BASS { ENGINE bass_octave\n");
    expect(!open.keepChecked && has(open.keep, "TEMPO") && has(open.keep, "SECTION A") && contains(counterexamplesText(open), "not checked"),
           "a plan that does not load has a keep list that says it was not checked");
    const Json j = counterexamplesJson(set);
    expect(j["schema"].asString() == "mg.mgl.counterexamples/1" && j["counterexamples"].asArray().at(0)["constraint"].asString() == "hard", "the record");
}

void limits() {
    std::vector<PlanCounterexample> many;
    for (int i = 0; i < 25; ++i)
        for (const bool hard : {false, true}) many.push_back({"rule", hard, "c" + std::to_string(i), 0, 0, "", "x", ""});
    const auto set = counterexampleSet(kPlan, many);
    expect(set.list.size() == 40 && set.hardLeftOut == 5 && set.softLeftOut == 5 && set.list[19].hard && !set.list[20].hard, "20 of each kind, hard first");
    expect(contains(counterexamplesText(set), "... 5 more hard ones left out") && set.list[0].required == "a plan that passes this check", "the rest is counted");
}

void changedStatements() {
    const auto set = planCounterexamples(kPlan);
    std::string repaired = kPlan;
    repaired.replace(repaired.find("bass_octav\n"), 10, "bass_octave");
    expect(changedKeptStatements(set, kPlan, repaired).empty(), "a repair of the wrong statement alone keeps the rest");
    std::string more = repaired;
    more.replace(more.find("C | F | G | C"), 13, "C | G | G | C");
    expect(changedKeptStatements(set, kPlan, more) == std::vector<std::string>{"HARMONY main"}, "a changed kept statement is named");
    more = repaired.substr(0, repaired.find("TRACK PAD"));
    expect(changedKeptStatements(set, kPlan, more) == std::vector<std::string>{"TRACK PAD"}, "a removed kept statement is named");
}

void plannerTurn() {
    using namespace mg::orch;
    PlanDraft base = defaultPlanDraft();
    base.brief.prompt = "A short calm song.";
    const LlmPlanCheck check = checkLlmPlanReply("```mgl\n" + kPlan + "```", base, PlanCheckOptions{true, false});
    expect(!check.ok && !check.reasons.empty(), "the planner refuses the plan");
    const PlanRepairPayload payload{check.reasons, check.advisories, check.sentMgl, check.lintText};
    for (int version = kPlanPromptVersionMg593; version <= kPlanPromptVersionLast; ++version) {
        PlanPromptOptions off;
        off.version = version;
        PlanPromptOptions on = off;
        on.counterexamples = true;
        const std::string without = llmPlanRepairRequest(base, "m", 4096, payload, off).turns[0].text;
        const std::string with = llmPlanRepairRequest(base, "m", 4096, payload, on).turns[0].text;
        const std::string name = "prompt version " + std::to_string(version) + ": ";
        expect(!contains(without, "Counterexamples ("), name + "nothing is added when the option is off");
        if (version == kPlanPromptVersionMg593) {
            expect(with == without, name + "the option is ignored");
            continue;
        }
        expect(with.rfind(without + "\n\nCounterexamples (", 0) == 0, name + "the block comes after the text without it");
        expect(contains(with, "| hard | semantic | mgl.sem.unknown_engine | line 10") || contains(with, "hard | semantic | mgl.sem.unknown_engine | line 10"),
               name + "type and place");
        expect(contains(with, " in TRACK BASS | found: "), name + "the statement");
        expect(contains(with, "Keep these statements exactly as they are: ") && contains(with, "HARMONY main") && !contains(with.substr(with.rfind("Keep these")), "TRACK BASS"),
               name + "the keep list");
    }
    expect(!PlanPromptOptions{}.counterexamples, "the option is off by default");
}
}  // namespace

MG_TEST_MAIN(repair_counterexamples_check) {
    statements();
    typedAndLocated();
    limits();
    changedStatements();
    plannerTurn();
    std::printf("repair_counterexamples_check: %s (%d failure(s))\n", failures ? "FAILED" : "OK", failures);
    return failures ? 1 : 0;
}
