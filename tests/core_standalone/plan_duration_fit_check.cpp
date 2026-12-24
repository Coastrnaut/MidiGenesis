// MG-1978: mgl.plan_duration_fit (specs/1978-mg-1978-mgl-plan-and-diagnostics-system-persist).
//   plan_duration_fit_check <tests/fixtures/mgl/mg1978>
// Cases: ai_flow_mismatch, ai_flow_fits, no_brief_length, too_long, kept_tempo, stored_read_back, repair_unchanged,
// validate, short_brief. The plan's length (at the tempo and metre the draft keeps) is compared with a length the brief
// states, within max(10% of the brief, one bar of the plan's last bar); a mismatch is announced, stored with the
// proposal and read back, and never becomes a refusal reason (so the repair prompt is unchanged). Scripted mock replies
// only; nothing is sent. Qt-free, offline.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;
using namespace mg::orch;

std::string readText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// A plan of `bars` bars of 4/4 at `bpm`.
std::string plan(int bars, int bpm) {
    return "MGL 1\nCOMPOSITION \"Length study\"\nKEY C_MAJOR\nTEMPO " + std::to_string(bpm) + "\nMETER 4/4\nSECTION A " + std::to_string(bars) +
           " BARS { TYPE VERSE }\nHARMONY main { C | F | G | C }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\n"
           "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6 }\n";
}

// The brief: 120 BPM in 4/4, both chosen by the person, and a length of `seconds` (0 = none).
PlanDraft brief(int seconds) {
    PlanDraft d = defaultPlanDraft();
    d.name = "Brief";
    d.brief.prompt = "A song for bass and lead.";
    d.brief.tempoBpm = 120;
    d.brief.meterNumerator = 4;
    d.brief.meterDenominator = 4;
    d.brief.targetSeconds = seconds;
    d.defaults.tempo = false;
    d.defaults.metre = false;
    return d;
}

ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = "```mgl\n" + std::move(text) + "```";
    r.stopReason = ai::StopReason::EndTurn;
    r.model = "scripted-model";
    return r;
}

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

mgl::Document load(const std::string& path) {
    auto p = mgl::parseAny(readText(path));
    check(p.ok(), "parses " + path);
    return p.ok() ? *p.document : mgl::Document{};
}
}  // namespace

MG_TEST_MAIN_ARGS(plan_duration_fit_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: plan_duration_fit_check <tests/fixtures/mgl/mg1978>\n");
        return 2;
    }
    const std::string fx = argv[1];

    // ai_flow_mismatch: 30 bars at 120 = 1:00 against 3:00.
    const auto mis = checkLlmPlanReply(reply(plan(30, 120)).text, brief(180));
    check(mis.ok && mis.lengthFit.has_value(), "ai_flow_mismatch: accepted with a length fit");
    if (mis.lengthFit) {
        check(std::abs(mis.lengthFit->planSeconds - 60.0) < 1e-9 && mis.lengthFit->briefSeconds == 180.0 && std::abs(mis.lengthFit->toleranceSeconds - 18.0) < 1e-9,
              "ai_flow_mismatch: 60 s against 180 s, tolerance 18 s");
        const std::string text = mgl::lengthFitText(*mis.lengthFit);
        std::printf("ai_flow_mismatch: %s\n", text.c_str());
        check(text == "The plan lasts 1:00; your brief asked for 3:00 (allowed 2:42 to 3:18).", "ai_flow_mismatch: the contract text");
    }
    // ai_flow_fits: 90 bars at 120 = 3:00.
    const auto fits = checkLlmPlanReply(reply(plan(90, 120)).text, brief(180));
    check(fits.ok && !fits.lengthFit, "ai_flow_fits: no length fit when the plan fits");
    // no_brief_length: a brief without a length is not compared.
    const auto none = checkLlmPlanReply(reply(plan(30, 120)).text, brief(0));
    check(none.ok && !none.lengthFit, "no_brief_length: nothing without a brief length");
    // too_long: 150 bars at 120 = 5:00.
    const auto longer = checkLlmPlanReply(reply(plan(150, 120)).text, brief(180));
    check(longer.ok && longer.lengthFit && std::abs(longer.lengthFit->planSeconds - 300.0) < 1e-9, "too_long: 5:00 is outside");
    // kept_tempo: the plan's TEMPO 60 would last 3:00, but the brief's 120 is kept, so the song lasts 1:30.
    const auto kept = checkLlmPlanReply(reply(plan(45, 60)).text, brief(180));
    check(kept.ok && kept.draft.brief.tempoBpm == 120 && !kept.divergences.empty(), "kept_tempo: the brief's tempo is kept");
    check(kept.lengthFit && std::abs(kept.lengthFit->planSeconds - 90.0) < 1e-9, "kept_tempo: the length uses the kept 120 BPM (1:30)");

    // repair_unchanged: a length mismatch is never a refusal reason or an advisory, so no repair turn names it.
    for (const auto& r : mis.reasons) check(r.code.find("length") == std::string::npos && r.code.find("duration") == std::string::npos, "repair: no length reason");
    // The kit rules (MG-625) may name a section's or a loop's length in bars; the brief's length stands in none.
    for (const auto& r : mis.advisories) check(r.code != mgl::kBriefDurationMismatchCode && r.message.find("brief asks for") == std::string::npos, "repair: no length advisory (" + r.code + ")");
    {
        PlanRepairPayload payload;
        payload.reasons = {PlanReason{"plan.llm.no_sections", "", "The plan has no SECTION statement."}};
        const auto a = llmPlanRepairRequest(brief(180), "scripted-model", 0, payload, PlanPromptOptions{});
        const auto b = llmPlanRepairRequest(brief(180), "scripted-model", 0, payload, PlanPromptOptions{});
        check(llmPlanRequestDigest(a) == llmPlanRequestDigest(b), "repair: the repair request bytes do not depend on the reply's length");
    }

    // stored_read_back: the proposal stores length_fit and the attempt view reads it back.
    {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "length-fit", ids).take();
        SongSessionPlanner planner(song, ids, StepClock{});
        ai::ScriptedModelProvider p("scripted-planner", ai::claudeCapabilities(), {reply(plan(30, 120))});
        auto out = planner.run(p, brief(180), "brief-hash");
        check(out.ok() && out.value().status == LlmPlanStatus::Proposed && out.value().lengthFit.has_value(), "stored_read_back: proposed with a length fit");
        if (out.ok()) {
            auto view = planner.attempt(out.value().attempt).take();
            check(view && view->lengthFit && std::abs(view->lengthFit->planSeconds - 60.0) < 1e-9 && view->lengthFit->briefSeconds == 180.0 &&
                      std::abs(view->lengthFit->toleranceSeconds - 18.0) < 1e-9,
                  "stored_read_back: the attempt view reads the stored length fit");
        }
        ai::ScriptedModelProvider q("scripted-planner", ai::claudeCapabilities(), {reply(plan(90, 120))});
        auto ok = planner.run(q, brief(180), "brief-hash-2");
        if (ok.ok()) {
            auto view = planner.attempt(ok.value().attempt).take();
            check(view && !view->lengthFit, "stored_read_back: a fitting plan stores none");
        }
    }

    // validate: the warning of `mgl validate --brief`.
    {
        const auto d = mgl::checkPlanDurationAgainstBrief(load(fx + "/one_minute.mgl"), 180.0);
        check(d.size() == 1 && d[0].code == mgl::kBriefDurationMismatchCode && d[0].severity == mgl::Severity::Warning &&
                  d[0].message == "plan lasts 1:00; the brief asks for 3:00 (allowed 2:42 to 3:18)",
              "validate: one warning with the contract message");
        const auto three = load(fx + "/three_minutes.mgl");
        const auto secs = mgl::planLengthSeconds(three);
        std::printf("three_minutes: %.3f s\n", secs.value_or(-1));
        check(secs && std::abs(*secs - 174.1) < 1e-6, "validate: pickup 0.5 s + 40 bars at 120 + 39 bars at 100 = 174.1 s");
        check(mgl::checkPlanDurationAgainstBrief(three, 180.0).empty(), "validate: three_minutes fits");
        check(mgl::checkPlanDurationAgainstBrief(load(fx + "/one_minute.mgl"), std::nullopt).empty(), "validate: no brief length, no warning");
    }

    // short_brief: 4 bars of 7/4 at 60 = 28 s; against 22 s the one-bar floor (7 s) is the tolerance, not 10% (2.2 s).
    {
        const auto f = mgl::planLengthFit(load(fx + "/long_bars.mgl"), 22.0);
        check(f && std::abs(f->planSeconds - 28.0) < 1e-9 && std::abs(f->toleranceSeconds - 7.0) < 1e-9 && f->fits, "short_brief: fits through the one-bar floor");
        check(!mgl::planLengthFit(load(fx + "/long_bars.mgl"), 0.0), "short_brief: no fit without a brief length");
    }

    if (failures) return 1;
    std::printf("plan_duration_fit_check: OK\n");
    return 0;
}
