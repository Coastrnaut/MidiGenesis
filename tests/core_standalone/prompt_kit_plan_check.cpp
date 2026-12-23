// MG-625 prompt kit in the MG-593 planner (Qt-free, memory store). Every provider is an ai::ScriptedModelProvider
// (isMock true): nothing is sent over any network and no result describes a real model.
// Covers: the default request is the kit plan prompt (v2) plus the MGL model reference with local reasoning "low"; the
// v1 option and the old signature reproduce the MG-593 request and digest; a mocked reply whose MGL loads but has an
// MG-619 lint error is sent back once, and the repair turn carries every reason as "code | where | message | required:
// hint" plus the lint report; a reply without MGL gets the full message and "no lint report"; kit advisories are
// reported (enforcement off) or sent back (enforcement on); the reasoning setting enters the digest only when set;
// hints survive the durable history; the stand-alone checker (person repair, offline planner) keeps MG-593 checks.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"

using namespace mg;
using namespace mg::orch;

#define PP_CHECK(x) do { if (!(x)) { std::printf("prompt_kit_plan_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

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
    r.usage.inputTokens = 900;
    r.usage.outputTokens = 120;
    r.usage.reported = true;
    r.model = "scripted-model";
    return r;
}

std::shared_ptr<ai::ScriptedModelProvider> mock(std::vector<ai::StructuredResponse> script) {
    return std::make_shared<ai::ScriptedModelProvider>("scripted-planner", ai::claudeCapabilities(), std::move(script));
}

PlanDraft baseDraft() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Evening song";
    d.brief.prompt = "A calm evening song with a warm bass line and soft keys.";
    return d;
}

bool contains(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }

// A kit-conformant plan (harmony per section type, bass, pad, lead, REGISTERs, 4/8-bar sections): validates and lints clean.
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

std::string lowBass() {  // validates, but MG-619 lint.range.role_gate: bass below E1
    std::string s = kGood;
    s.replace(s.find("REGISTER E1..G2"), 15, "REGISTER D1..G2");
    return s;
}

std::string withHarmony(const std::string& used) {  // the chorus uses this name; verse and chorus are declared
    std::string s = kGood;
    const std::string before = "ENERGY 0.7; HARMONY chorus";
    s.replace(s.find(before), before.size(), "ENERGY 0.7; HARMONY " + used);
    return s;
}

std::string withoutHarmonies() {  // every section still names one
    std::string s = kGood;
    for (const char* line : {"HARMONY verse { Dm | Bb | F | C }\n", "HARMONY chorus { Bb | C | Dm | A7 }\n"}) s.erase(s.find(line), std::string(line).size());
    return s;
}

// The kit plan with a theme lead that has `follow`, VARIATION on the bass and an ENERGY that rises (MG-3950). The plan has no
// harmony `main`, so FOLLOW HARMONY names one of its own (without a name it means `main`).
std::string withDirections(const std::string& follow) {
    std::string s = kGood;
    const auto put = [&s](const std::string& from, const std::string& to) { s.replace(s.find(from), from.size(), to); };
    put("ENERGY 0.7;", "ENERGY 0.7 TO 0.9;");
    put("REGISTER E1..G2;", "REGISTER E1..G2; VARIATION 0.3;");
    put("TRACK LEAD { ENGINE contour_flat;", "THEME TUNE { MOTIF D5 F5 A5 G5 F5 E5 F5 C6; RHYTHM 1/2 1/2 1/2 1/2 1/2 1/2 1/2 1/2; DEVELOPMENT INVERSION }\n"
        "TRACK LEAD { THEME TUNE; " + follow + ";");
    return s;
}

std::string minimalForm() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

}  // namespace

MG_TEST_MAIN(prompt_kit_plan_check) {
    const PlanDraft base = baseDraft();
    int scenarios = 0;

    // ---- default request: kit v2 + model reference, reasoning low ----
    {
        const auto v2 = llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, PlanPromptOptions{});
        PP_CHECK(v2.system.rfind(findPrompt("plan.system", 2)->text, 0) == 0);
        PP_CHECK(contains(v2.system, mgl::modelReference()));
        PP_CHECK(v2.reasoning == "low" && std::string(kDefaultPlanReasoning) == "low");
        PP_CHECK(contains(v2.turns.at(0).text, base.brief.prompt));
        // v1 option == the old signature == MG-593 (digest unchanged for the historical request)
        PlanPromptOptions v1o;
        v1o.version = kPlanPromptVersionMg593;
        v1o.reasoning = "";
        const auto v1 = llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, v1o);
        const auto old = llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {});
        PP_CHECK(v1.system == old.system && v1.turns.at(0).text == old.turns.at(0).text && v1.reasoning.empty() && old.reasoning.empty());
        PP_CHECK(llmPlanRequestDigest(v1) == llmPlanRequestDigest(old));
        PP_CHECK(old.system.rfind(findPrompt("plan.system", 1)->text, 0) == 0);
        // The MG-593 request exactly as the MG-593 source built it (literal copied from git 8a9ba0a9, before MG-625).
        const std::string mg593System =
            std::string("You are the lead composer planning a song session in MidiGenesis. Reply with exactly one plan in MGL (the text "
                        "form that starts with the line 'MGL 1') and nothing else. Give the song a COMPOSITION title, a KEY, one TEMPO, "
                        "one METER and between 1 and 64 SECTION statements (name and length in bars) that fit the brief; HARMONY and "
                        "TRACK statements are optional. Use only the constructs of the reference below. Write original music: never "
                        "imitate an artist or an existing song.\n\n") +
            mgl::modelReference();
        PP_CHECK(old.system == mg593System);
        const std::string mg593User = "Brief for the song session:\n" + planBriefText(base) + "\n\nReply with the MGL plan for this song only.";
        PP_CHECK(old.turns.at(0).text == mg593User);
        const auto oldRepair = llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {PlanReason{"mgl.parse.expected", "3:1", "x"}, PlanReason{"plan.llm.empty", "", "y"}});
        PP_CHECK(oldRepair.turns.at(0).text == mg593User + "\n\nYour previous reply was rejected:\n- mgl.parse.expected at 3:1\n- plan.llm.empty\n"
                                                           "Reply with a corrected, complete MGL plan only.");
        PP_CHECK(llmPlanRequestDigest(v2) != llmPlanRequestDigest(old));
        // reasoning is hashed only when set
        auto noReason = v2;
        noReason.reasoning.clear();
        auto off = v2;
        off.reasoning = "off";
        PP_CHECK(llmPlanRequestDigest(noReason) != llmPlanRequestDigest(v2) && llmPlanRequestDigest(off) != llmPlanRequestDigest(v2));
        PP_CHECK(ai::requestHash(noReason) != ai::requestHash(v2));
        auto oldCopy = old;
        PP_CHECK(ai::requestHash(oldCopy) == ai::requestHash(old));
        PP_CHECK(ai::validReasoningSetting("") && ai::validReasoningSetting("off") && ai::validReasoningSetting("low") &&
                 ai::validReasoningSetting("medium") && ai::validReasoningSetting("high") && !ai::validReasoningSetting("xhigh") &&
                 !ai::validReasoningSetting("LOW"));
        ++scenarios;
    }

    // ---- the checker: lint attached, kit advisories, options ----
    {
        auto good = checkLlmPlanReply(kGood, base, PlanCheckOptions{true, true});
        PP_CHECK(good.ok && good.linted && good.lintErrors == 0 && good.advisories.empty());
        auto low = checkLlmPlanReply(lowBass(), base, PlanCheckOptions{true, false});
        PP_CHECK(!low.ok && low.linted && low.lintErrors == 1 && contains(low.lintText, "lint.range.role_gate"));
        PP_CHECK(low.reasons.at(0).code == "lint.range.role_gate" && !low.reasons.at(0).hint.empty() && contains(low.reasons.at(0).hint, "E1"));
        // MG-593 checks stay as they were for the stand-alone checker (person repair, offline planner)
        auto lowPlain = checkLlmPlanReply(lowBass(), base);
        PP_CHECK(lowPlain.ok && lowPlain.linted && lowPlain.lintErrors == 1);
        const std::string mini = minimalForm();
        PP_CHECK(!mini.empty());
        auto miniPlain = checkLlmPlanReply(mini, base, PlanCheckOptions{true, false});
        PP_CHECK(miniPlain.ok);
        // minimal_form has a bass and a harmony but no LEAD and no REGISTER on KEYS
        bool noLead = false, noRegister = false;
        for (const auto& a : miniPlain.advisories) {
            noLead = noLead || a.code == "plan.kit.no_lead";
            noRegister = noRegister || a.code == "plan.kit.no_register";
            PP_CHECK(!a.hint.empty() && !a.message.empty());
        }
        PP_CHECK(noLead && noRegister);
        auto miniKit = checkLlmPlanReply(mini, base, PlanCheckOptions{true, true});
        PP_CHECK(!miniKit.ok && miniKit.reasons.at(0).code.rfind("plan.kit.", 0) == 0);
        auto noMgl = checkLlmPlanReply("A verse and a chorus.", base, PlanCheckOptions{true, false});
        PP_CHECK(!noMgl.ok && !noMgl.linted && noMgl.lintText.empty());
        // avoid list, section length, loop length, unrealised constructs
        std::string bad = kGood;
        bad.replace(bad.find("SECTION VERSE 8 BARS"), 20, "SECTION VERSE 30 BARS");
        bad.replace(bad.find("ENGINE contour_flat"), 19, "ENGINE expect_phrase_arch");
        auto badKit = checkLlmPlanReply(bad, base, PlanCheckOptions{true, false});
        bool len = false, loop = false, avoid = false;
        for (const auto& a : badKit.advisories) {
            len = len || a.code == "plan.kit.section_length";
            loop = loop || a.code == "plan.kit.loop_length";
            avoid = avoid || a.code == "plan.kit.avoid_engine";
        }
        PP_CHECK(len && loop && avoid);
        PP_CHECK(planKitRules().size() == 9);
        ++scenarios;
    }

    // ---- MG-3950: the finding "recorded but not realised" agrees with the prompt version that the reply answers ----
    {
        const std::vector<std::string> today = {
            "track 'BASS' uses FOLLOW or VARIATION, which are recorded but not realised | create contrast with IN <SECTION> { ENGINE ...; DENSITY ...; MUTE } instead",
            "track 'LEAD' uses FOLLOW or VARIATION, which are recorded but not realised | create contrast with IN <SECTION> { ENGINE ...; DENSITY ...; MUTE } instead",
            "section CHORUS uses ENERGY ... TO, which is recorded but not realised | set one ENERGY per section"};
        const auto unrealised = [](const LlmPlanCheck& c) {
            std::vector<std::string> out;
            for (const auto& a : c.advisories)
                if (a.code == "plan.kit.unrealised") out.push_back(a.message + " | " + a.hint);
            return out;
        };
        const auto others = [](const LlmPlanCheck& c) {
            std::string out;
            for (const auto& a : c.advisories)
                if (a.code != "plan.kit.unrealised") out += a.code + " | " + a.where + " | " + a.message + "\n";
            return out;
        };
        const auto checked = [&](const std::string& plan, int version) {
            PlanCheckOptions o{true, false};
            o.promptVersion = version;
            return checkLlmPlanReply(plan, base, o);
        };
        const auto agrees = [&](const LlmPlanCheck& c, int version) { return unrealised(c) == (version >= kPlanPromptVersionKitDirections ? std::vector<std::string>{} : today); };
        const std::string plan = withDirections("FOLLOW HARMONY verse"), follow = withDirections("FOLLOW TRACK BASS");
        PP_CHECK(checked(plan, kPlanPromptVersionKit).ok);
        for (int v = kPlanPromptVersionMg593; v <= kPlanPromptVersionLast; ++v) {
            const auto c = checked(plan, v);
            if (!agrees(c, v))
                for (const auto& line : unrealised(c)) std::printf("prompt_kit_plan_check: version %d: %s\n", v, line.c_str());
            PP_CHECK(agrees(c, v));
            PP_CHECK(others(c) == others(checked(plan, kPlanPromptVersionKit)));
            // a use without effect keeps its name in the lint report, with every version
            const auto f = checked(follow, v);
            PP_CHECK(contains(others(f), "lint.directive.no_effect") && contains(others(f), "track LEAD: FOLLOW TRACK BASS has no effect"));
            PP_CHECK(agrees(f, v));
        }
        // Planted: the finding left on for a version that allows the directions is seen.
        PP_CHECK(!agrees(checked(plan, kPlanPromptVersionKit), kPlanPromptVersionKitDirections));
        ++scenarios;
    }

    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "prompt-kit", ids).take();
    SongSessionPlanner planner(song, ids, StepClock{});
    PP_CHECK(planner.promptOptions().version == kPlanPromptVersionKit && !planner.promptOptions().enforceKit);

    // ---- MG-3950: the planner hands the version of its request to the check (kit rules enforced, so the finding refuses) ----
    for (const int version : {kPlanPromptVersionKit, kPlanPromptVersionKitDirections}) {
        PlanPromptOptions o;
        o.version = version;
        o.enforceKit = true;
        planner.setPromptOptions(o);
        const std::string plan = withDirections("FOLLOW HARMONY verse");
        auto p = mock({reply(plan), reply(plan)});
        const auto out = planner.run(*p, base, "brief-hash");
        PP_CHECK(out.ok());
        const bool allowed = version == kPlanPromptVersionKitDirections;
        for (const auto& r : out.value().reasons) std::printf("prompt_kit_plan_check: version %d: %s %s\n", version, r.code.c_str(), r.message.c_str());
        PP_CHECK(out.value().status == (allowed ? LlmPlanStatus::Proposed : LlmPlanStatus::Refused) && p->calls() == (allowed ? 1 : 2));
        if (!allowed) PP_CHECK(out.value().reasons.at(0).code == "plan.kit.unrealised");
        planner.setPromptOptions(PlanPromptOptions{});
        ++scenarios;
    }

    // ---- mocked run: lint report in the repair turn, then the corrected plan is proposed ----
    {
        auto p = mock({reply("```mgl\n" + lowBass() + "```"), reply(kGood)});
        auto out = planner.run(*p, base, "brief-hash");
        PP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Proposed);
        PP_CHECK(p->calls() == 2 && out.value().provenance.repairTurns == 1);
        const ai::StructuredRequest& rep = p->lastRequest();
        const std::string t = rep.turns.at(0).text;
        std::printf("prompt_kit_plan_check: repair turn\n%s\n", t.c_str());
        PP_CHECK(contains(t, "Your plan was rejected"));
        PP_CHECK(contains(t, "lint.range.role_gate | 12:1 | track 'BASS' REGISTER D1..G2"));
        PP_CHECK(contains(t, "| required: use REGISTER E1..G2"));
        PP_CHECK(contains(t, "Lint report (MG-619): 1 error, 0 warnings"));
        PP_CHECK(contains(t, "12:1: error lint.range.role_gate"));
        PP_CHECK(contains(t, base.brief.prompt));
        PP_CHECK(rep.reasoning == "low" && rep.system.rfind(findPrompt("plan.system", 2)->text, 0) == 0);
        ++scenarios;
    }

    // ---- MG-3553: the first turn states the rule; the repair lists the declared names; nothing is put in for a wrong name ----
    {
        const std::string rule = findPrompt("plan.names.user", 1)->text;
        auto p = mock({reply(withHarmony("main")), reply(kGood)});
        auto out = planner.run(*p, base, "brief-hash");
        PP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Proposed);
        PP_CHECK(p->calls() == 2 && out.value().provenance.repairTurns == 1);
        const std::string t = p->lastRequest().turns.at(0).text;
        PP_CHECK(contains(t, "unknown harmony 'main' | required: a name is declared before it is used; harmonies declared in this plan: verse, chorus; "));
        PP_CHECK(contains(t, rule));

        // Still refused when the second answer uses a name that does not exist: no name is guessed.
        auto again = mock({reply(withHarmony("main")), reply(withHarmony("CHORUS_2"))});
        auto refused = planner.run(*again, base, "brief-hash");
        PP_CHECK(refused.ok() && refused.value().status == LlmPlanStatus::Refused && again->calls() == 2);
        PP_CHECK(contains(refused.value().reasons.at(0).message, "unknown harmony 'CHORUS_2'"));

        const auto none = checkLlmPlanReply(withoutHarmonies(), base);
        PP_CHECK(!none.ok && !none.reasons.empty() && contains(none.reasons.at(0).hint, "harmonies declared in this plan: none declared"));
        std::string many = withHarmony("main");
        for (int i = 0; i < 40; ++i) many += "HARMONY extra_loop_" + std::to_string(i) + " { Dm | Bb | F | C }\n";
        const auto longList = checkLlmPlanReply(many, base);
        PP_CHECK(!longList.ok && contains(longList.reasons.at(0).hint, " more; ") && longList.reasons.at(0).hint.size() <= kMaxLlmPlanReasonBytes);
        const std::string& hint = longList.reasons.at(0).hint;
        const std::size_t first = hint.find("verse, chorus"), end = hint.find(" and ", first);
        PP_CHECK(first != std::string::npos && end != std::string::npos && end - first <= 150);

        // The registered client and prompt version 1 keep their requests and findings.
        PlanDraft registered = base;
        registered.defaults.planDecides = false;
        const auto oldFirst = llmPlanRequest(registered, "m", kDefaultLlmPlanMaxTokens, {}, PlanPromptOptions{});
        PP_CHECK(oldFirst.turns.at(0).text == "Brief for the song session:\n" + planBriefText(registered) + "\n\nReply with the MGL plan for this song only.");
        PP_CHECK(!contains(llmPlanRequest(base, "m").turns.at(0).text, rule));
        PP_CHECK(!contains(checkLlmPlanReply(withHarmony("main"), registered).reasons.at(0).hint, "declared in this plan"));
        ++scenarios;
    }

    // ---- no MGL: full message, no lint report; refused after the one repair; hints read back ----
    {
        auto p = mock({reply("I would write a verse and a chorus."), reply("```mgl\n" + lowBass() + "```")});
        auto out = planner.run(*p, base, "brief-hash");
        PP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Refused && p->calls() == 2);
        const std::string t = p->lastRequest().turns.at(0).text;
        PP_CHECK(contains(t, "plan.llm.no_mgl |  | The reply contains no MGL plan"));
        PP_CHECK(contains(t, "No lint report: the reply held no plan that loaded."));
        PP_CHECK(out.value().reasons.at(0).code == "lint.range.role_gate" && !out.value().reasons.at(0).hint.empty());
        auto h = planner.attempt(out.value().attempt).take();
        PP_CHECK(h && h->reasons == out.value().reasons);  // the hint survives the durable record
        ++scenarios;
    }

    // ---- kit enforcement: off proposes a valid plan without a lead; on sends it back with the kit findings ----
    {
        const std::string mini = minimalForm();
        auto p = mock({reply(mini)});
        auto out = planner.run(*p, base, "brief-hash");
        PP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Proposed && p->calls() == 1);
        PlanPromptOptions o;
        o.enforceKit = true;
        planner.setPromptOptions(o);
        auto p2 = mock({reply(mini), reply(kGood)});
        auto out2 = planner.run(*p2, base, "brief-hash");
        PP_CHECK(out2.ok() && out2.value().status == LlmPlanStatus::Proposed && p2->calls() == 2);
        PP_CHECK(contains(p2->lastRequest().turns.at(0).text, "plan.kit.no_lead"));
        // version 1: the MG-593 request and repair wording
        PlanPromptOptions v1;
        v1.version = kPlanPromptVersionMg593;
        v1.reasoning = "";
        planner.setPromptOptions(v1);
        auto p3 = mock({reply("no plan"), reply(kGood)});
        auto out3 = planner.run(*p3, base, "brief-hash");
        PP_CHECK(out3.ok() && out3.value().status == LlmPlanStatus::Proposed);
        PP_CHECK(contains(p3->lastRequest().turns.at(0).text, "Your previous reply was rejected:\n- plan.llm.no_mgl"));
        PP_CHECK(p3->lastRequest().reasoning.empty());
        ++scenarios;
    }

    std::printf("prompt_kit_plan_check: %d scenarios\n", scenarios);
    std::printf("prompt_kit_plan_check: OK\n");
    return 0;
}
