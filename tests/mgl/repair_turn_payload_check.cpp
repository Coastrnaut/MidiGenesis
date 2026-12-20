// MG-1964: the plan repair turn carries the full diagnostic message, the hint, the rejected plan as the model wrote it and
// the minimal conflict set labelled hard or soft (specs/1964-mg-1964-mgl-plan-and-diagnostics-system-create-part-2-of-part-3).
// Scripted mock provider only (isMock true): nothing is sent over any network and nothing here describes a real model.
// Fails when the repair turn sends only the codes.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"

using namespace mg;
using namespace mg::orch;

#define RT_CHECK(x) do { if (!(x)) { std::printf("repair_turn_payload_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    r.model = "scripted-model";
    return r;
}

bool contains(const std::string& s, const std::string& t) { return s.find(t) != std::string::npos; }

std::size_t count(const std::string& s, const std::string& t) {
    std::size_t n = 0;
    for (std::size_t p = s.find(t); p != std::string::npos; p = s.find(t, p + t.size())) ++n;
    return n;
}

// A plan that loads but refers to a harmony it never declares (a hard error with a hint) and has no bass part (a kit
// advisory that is not enforced, so soft).
const char* kRejected =
    "MGL 1\n"
    "COMPOSITION \"Rejected\"\n"
    "TEMPO 100\n"
    "SECTION A 4 BARS { HARMONY missing_one }\n"
    "TRACK LINE { ENGINE contour_arch; ROLE LEAD }\n";

}  // namespace

MG_TEST_MAIN(repair_turn_payload_check) {
    PlanDraft base = defaultPlanDraft();
    base.name = "Repair payload";
    base.brief.prompt = "A short calm song.";

    // The product's own check of the rejected reply: what the repair turn must carry.
    const LlmPlanCheck check = checkLlmPlanReply(std::string("```mgl\n") + kRejected + "```", base, PlanCheckOptions{true, false});
    RT_CHECK(!check.ok && !check.reasons.empty() && !check.advisories.empty());
    RT_CHECK(check.sentMgl == kRejected);

    // ---- the planner's repair turn (default prompt version 2) ----
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "repair-payload", ids).take();
    SongSessionPlanner planner(song, ids, StepClock{});
    auto provider = std::make_shared<ai::ScriptedModelProvider>(
        "scripted-planner", ai::claudeCapabilities(),
        std::vector<ai::StructuredResponse>{reply(std::string("```mgl\n") + kRejected + "```"), reply(std::string("```mgl\n") + kRejected + "```")});
    auto out = planner.run(*provider, base, "brief-hash");
    RT_CHECK(out.ok() && out.value().status == LlmPlanStatus::Refused && provider->calls() == 2);
    const std::string turn = provider->lastRequest().turns.back().text;
    for (const auto& r : check.reasons) {
        RT_CHECK(contains(turn, r.code));
        RT_CHECK(contains(turn, r.message));  // the full message, not only the code
        if (!r.hint.empty()) RT_CHECK(contains(turn, "required: " + r.hint));
        RT_CHECK(contains(turn, "- hard: " + r.code + (r.where.empty() ? std::string() : " at " + r.where)));
    }
    bool soft = false;
    for (const auto& a : check.advisories)
        if (contains(turn, "- soft: " + a.code)) soft = true;
    RT_CHECK(soft);
    RT_CHECK(contains(turn, "```\n" + std::string(kRejected) + "```"));  // the rejected plan as the model wrote it
    RT_CHECK(contains(turn, "Conflict set") && contains(turn, check.lintText));
    RT_CHECK(contains(turn, "Fix every hard problem"));
    // The recorded request is the one that was sent (write-ahead, digest of the sent request).
    RT_CHECK(out.value().provenance.requestDigests.size() == 2 &&
             out.value().provenance.requestDigests[1] == llmPlanRequestDigest(provider->lastRequest()));

    // ---- the conflict set: each (code, location) once; a soft pair equal to a hard pair is listed as hard ----
    {
        const PlanReason h{"mgl.sem.unknown_reference", "4:30", "unknown harmony missing_one", "declare it"};
        const PlanReason s{"plan.kit.no_bass", "", "no BASS track", "add a BASS track"};
        const std::string set = planConflictSetText({h, h}, {h, s, s});
        RT_CHECK(set == "- hard: mgl.sem.unknown_reference at 4:30\n- soft: plan.kit.no_bass");
        RT_CHECK(planConflictSetText({h}, {}) == "- hard: mgl.sem.unknown_reference at 4:30\n- soft: none");
        std::vector<PlanReason> many;
        for (int i = 0; i < 25; ++i) many.push_back(PlanReason{"c" + std::to_string(i), "", "m", ""});
        const std::string capped = planConflictSetText(many, {});
        RT_CHECK(count(capped, "- hard: ") == kMaxPlanConflictLines && contains(capped, "... 5 more hard left out"));
    }

    // ---- bounds and the empty case ----
    {
        PlanRepairPayload p;
        p.reasons = {PlanReason{"plan.llm.no_mgl", "", "The reply holds no MGL plan.", ""}};
        const std::string none = llmPlanRepairRequest(base, "m", 4096, p, PlanPromptOptions{}).turns[0].text;
        RT_CHECK(contains(none, "The reply held no MGL plan.") && contains(none, "required: a plan that passes this check"));
        p.rejectedMgl = std::string(kMaxPlanRejectedQuoteBytes + 100, 'x');
        const std::string big = llmPlanRepairRequest(base, "m", 4096, p, PlanPromptOptions{}).turns[0].text;
        RT_CHECK(contains(big, "(100 bytes left out)") && !contains(big, std::string(kMaxPlanRejectedQuoteBytes + 1, 'x')));
    }

    // ---- v1 (MG-593) repair turns are unchanged: codes only, no new parts ----
    {
        PlanPromptOptions v1;
        v1.version = kPlanPromptVersionMg593;
        v1.reasoning.clear();
        PlanRepairPayload p{check.reasons, check.advisories, check.sentMgl, check.lintText};
        const auto a = llmPlanRepairRequest(base, {}, kDefaultLlmPlanMaxTokens, p, v1);
        const auto b = llmPlanRequest(base, {}, kDefaultLlmPlanMaxTokens, check.reasons);
        RT_CHECK(llmPlanRequestDigest(a) == llmPlanRequestDigest(b));
        RT_CHECK(!contains(a.turns[0].text, "Conflict set") && !contains(a.turns[0].text, "TRACK LINE"));
    }

    // ---- the catalogue keeps v1 and v2; v3 is the new entry ----
    RT_CHECK(findPrompt("plan.repair", 1) && findPrompt("plan.repair", 2) && findPrompt("plan.repair", 3));
    RT_CHECK(findPrompt("plan.repair", 3)->labSource == "MG-1964");

    std::printf("repair_turn_payload_check: OK\n");
    return 0;
}
