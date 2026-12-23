// MG-1974: a long brief yields a complete plan by writing an outline first and the detail per section
// (specs/1974-mg-1974-mgl-plan-and-diagnostics-system-interact-part-2). Planted provider only (a mock never counts as a
// real model): it stops a reply at its token allowance (4 characters per token), as a real model stops at max_tokens.
// Fails when the long brief yields a truncated plan.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/long_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"

using namespace mg;
using namespace mg::orch;

#define LP_CHECK(x) do { if (!(x)) { std::printf("long_plan_outline_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr int kSections = 12;
const char* kChords[] = {"I | vi | IV | V", "ii | V | I | I", "vi | IV | I | V", "IV | V | iii | vi"};

std::string harmonyLine(int i) {
    return "HARMONY h" + std::to_string(i) + " { " + kChords[i % 4] + " | " + kChords[(i + 1) % 4] + " }";
}

std::string header() { return "MGL 1\nCOMPOSITION \"Long\"\nKEY C_MAJOR\nTEMPO 100\n"; }
std::string sectionsAndTracks() {
    std::string s;
    for (int i = 0; i < kSections; ++i) s += "SECTION S" + std::to_string(i) + " 8 BARS { HARMONY h" + std::to_string(i) + " }\n";
    s += "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS }\nTRACK LEAD { ENGINE contour_arch; ROLE LEAD }\n";
    return s;
}
std::string fullPlan() {
    std::string s = header();
    for (int i = 0; i < kSections; ++i) s += harmonyLine(i) + "\n";
    return s + sectionsAndTracks();
}
std::string outlinePlan() { return header() + sectionsAndTracks(); }

// Answers like a model with a reply allowance: the whole plan, the outline or one harmony, cut at maxTokens * 4.
class PlantedPlanner : public ai::ModelProvider {
public:
    std::string name() const override { return "planted-planner"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++calls;
        const std::string& turn = req.turns.back().text;
        std::string text;
        if (turn.find("Write only the statement HARMONY ") != std::string::npos) {
            const std::size_t at = turn.find("Write only the statement HARMONY h") + 34;
            const int i = std::stoi(turn.substr(at));
            text = missingDetail ? std::string("I cannot.") : "```mgl\n" + harmonyLine(i) + "\n```";
        } else if (turn.find("Now write only the outline") != std::string::npos) {
            text = "```mgl\n" + outlinePlan() + "```";
            if (variation) text.replace(text.find("ROLE BASS }"), 11, "ROLE BASS; VARIATION 0.3 }");
        } else {
            text = "```mgl\n" + fullPlan() + "```";
        }
        ai::StructuredResponse r;
        r.ok = true;
        r.model = "planted";
        r.isMock = true;
        r.stopReason = ai::StopReason::EndTurn;
        const std::size_t room = static_cast<std::size_t>(req.maxTokens) * 4;
        if (text.size() > room) {
            text.resize(room);
            r.stopReason = ai::StopReason::MaxTokens;
        }
        r.text = text;
        return r;
    }
    int calls = 0;
    bool missingDetail = false;
    bool variation = false;
};

}  // namespace

MG_TEST_MAIN(long_plan_outline_check) {
    PlanDraft base = defaultPlanDraft();
    base.name = "Long";
    base.brief.prompt = "A long song in twelve sections, each with its own chords.";
    constexpr int kAllowance = 200;  // tokens per reply: 800 characters
    std::printf("long_plan_outline_check: full plan %zu chars, outline %zu chars, allowance %d chars\n", fullPlan().size(),
                outlinePlan().size(), kAllowance * 4);
    LP_CHECK(fullPlan().size() + 10 > kAllowance * 4 && outlinePlan().size() + 10 < kAllowance * 4);

    // The planted full plan is itself valid, so the one-shot failure is truncation only.
    LP_CHECK(checkLlmPlanReply("```mgl\n" + fullPlan() + "```", base, PlanCheckOptions{true, false}).ok);

    // One shot: the reply stops at the allowance and the plan is incomplete (the fail case this test guards).
    {
        PlantedPlanner model;
        const auto r = model.send(llmPlanRequest(base, "m", kAllowance, {}, PlanPromptOptions{}));
        LP_CHECK(r.stopReason == ai::StopReason::MaxTokens);
        // Incomplete: either it does not load, or it holds fewer sections than the brief asked for.
        const auto cut = checkLlmPlanReply(r.text, base, PlanCheckOptions{true, false});
        LP_CHECK(!cut.ok || cut.draft.sections.size() < static_cast<std::size_t>(kSections));
    }

    OutlinePlanOptions options;
    options.outlineMaxTokens = kAllowance;
    options.detailMaxTokens = 50;

    // Outline mode: one outline plus one request per harmony, each recorded before it is sent; the plan is complete.
    {
        PlantedPlanner model;
        std::vector<std::string> recorded;
        const auto out = planByOutline(base, model, "m", options, [&](const ai::StructuredRequest& req) {
            recorded.push_back(llmPlanRequestDigest(req));
            return true;
        });
        if (!out.ok) std::printf("long_plan_outline_check: reason %s\n", out.reason.c_str());
        LP_CHECK(out.ok && out.reason.empty() && out.check.ok);
        LP_CHECK(model.calls == 1 + kSections && recorded.size() == static_cast<std::size_t>(model.calls));
        LP_CHECK(out.steps.size() == recorded.size() && out.steps[0].kind == "outline");
        for (std::size_t i = 0; i < out.steps.size(); ++i) {
            LP_CHECK(out.steps[i].requestDigest == recorded[i] && out.steps[i].stopReason == ai::stopReasonName(ai::StopReason::EndTurn));
            if (i > 0) LP_CHECK(out.steps[i].kind == "detail" && out.steps[i].harmony == "h" + std::to_string(i - 1) &&
                                out.steps[i].sections == std::vector<std::string>{"S" + std::to_string(i - 1)});
        }
        for (int i = 0; i < kSections; ++i) {
            LP_CHECK(out.mgl.find(harmonyLine(i)) != std::string::npos);
            LP_CHECK(out.mgl.find("SECTION S" + std::to_string(i) + " ") != std::string::npos);
        }
        LP_CHECK(out.mgl.find("HARMONY h0") < out.mgl.find("SECTION S0"));
        // Same plan the brief asked for: twelve sections in the checked draft.
        LP_CHECK(out.check.draft.sections.size() == static_cast<std::size_t>(kSections));
    }

    // Write-ahead: a refused record stops before the send.
    {
        PlantedPlanner model;
        int n = 0;
        const auto out = planByOutline(base, model, "m", options, [&](const ai::StructuredRequest&) { return ++n < 3; });
        LP_CHECK(!out.ok && out.reason == kOutlineStopRecordRefused && model.calls == 2);
    }
    // A truncated outline stops; nothing is re-sent.
    {
        PlantedPlanner model;
        OutlinePlanOptions tight = options;
        tight.outlineMaxTokens = 50;
        const auto out = planByOutline(base, model, "m", tight);
        LP_CHECK(!out.ok && out.reason == kOutlineStopOutlineTruncated && model.calls == 1);
    }
    // A detail reply without the asked statement stops; a too-small detail allowance stops as truncated.
    {
        PlantedPlanner model;
        model.missingDetail = true;
        const auto out = planByOutline(base, model, "m", options);
        LP_CHECK(!out.ok && out.reason == kOutlineStopDetailMissing && model.calls == 2);
        PlantedPlanner model2;
        OutlinePlanOptions small = options;
        small.detailMaxTokens = 5;
        LP_CHECK(planByOutline(base, model2, "m", small).reason == kOutlineStopDetailTruncated && model2.calls == 2);
    }
    // More harmonies than the bound stops before any detail request.
    {
        PlantedPlanner model;
        OutlinePlanOptions few = options;
        few.maxHarmonies = 4;
        const auto out = planByOutline(base, model, "m", few);
        LP_CHECK(!out.ok && out.reason == kOutlineStopTooManyHarmonies && model.calls == 1);
    }
    // MG-4149: the finished plan is checked for the person's name list; without the list the same plan passes (above).
    {
        PlantedPlanner model;
        OutlinePlanOptions listed = options;
        listed.artistDenyList = {"Long"};  // the title of the planted plan stands in for a listed name
        const auto out = planByOutline(base, model, "m", listed);
        LP_CHECK(!out.ok && out.reason == kOutlineStopPlanRefused);
        bool named = false;
        for (const auto& r : out.check.reasons) named = named || r.code == "plan.artist_reference";
        LP_CHECK(named);
    }
    // MG-3950: the assembled plan is checked as an answer to the prompt version that was sent: VARIATION is a finding for version 2 only.
    for (const int version : {kPlanPromptVersionKit, kPlanPromptVersionKitDirections}) {
        PlantedPlanner model;
        model.variation = true;
        OutlinePlanOptions o = options;
        o.prompt.version = version;
        const auto out = planByOutline(base, model, "m", o);
        const auto named = std::count_if(out.check.advisories.begin(), out.check.advisories.end(), [](const PlanReason& r) { return r.code == "plan.kit.unrealised"; });
        LP_CHECK(out.ok && named == (version == kPlanPromptVersionKit ? 1 : 0));
    }
    // The catalogue holds both prompt texts.
    LP_CHECK(renderPromptById("plan.outline", 1, {}).ok());
    LP_CHECK(renderPromptById("plan.detail", 1, {{"OUTLINE", "x"}, {"HARMONY_NAME", "h"}, {"SECTIONS", "A"}}).ok());

    std::printf("long_plan_outline_check: OK\n");
    return 0;
}
