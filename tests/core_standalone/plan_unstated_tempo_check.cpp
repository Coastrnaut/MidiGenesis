// MG-1288 backlog.cap_0002.ac01_leave_tempo_metre_unset_unless_state (mg_core only; every preset). The plan request
// (specs/1288-mg-1288-privacy-provider-mgl-plan-and-diagnostics-musician-interact) carries a tempo or metre only when
// the musician stated it: a brief with neither sends no "Tempo:" and no "Metre:" line (no 120 BPM, no 4/4); a stated
// value is sent as before; one stated and one not sends only the stated one; the registered-run client (the plan does
// not decide unchosen values) keeps both lines; the stored brief text equals the sent text; and the planted old
// behaviour (always tempo 120 and 4/4) fails the acceptance predicate.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/plan_report.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::composer;

namespace {

std::string requestText(const orch::PlanDraft& d) {
    const auto req = orch::llmPlanRequest(d);
    std::string all;
    for (const auto& t : req.turns) all += t.text + "\n";
    return all;
}
bool has(const std::string& text, const char* what) { return text.find(what) != std::string::npos; }
// The acceptance for a brief that states neither value: nothing about tempo or metre reaches the planner.
bool noUnstatedValues(const std::string& text) {
    return !has(text, "Tempo:") && !has(text, "Metre:") && !has(text, "120 BPM") && !has(text, "4/4");
}

}  // namespace

MG_TEST_MAIN(plan_unstated_tempo_check) {
    SongBrief none;
    none.prompt = "A bright pop song with a warm piano.";
    const orch::PlanDraft unstated = planDraftFromBrief(none);
    CHECK(unstated.defaults.tempo && unstated.defaults.metre && unstated.defaults.planDecides);
    const std::string text = requestText(unstated);
    CHECK(has(text, "A bright pop song"));
    CHECK(noUnstatedValues(text));
    // The stored session brief is the same text that is sent.
    CHECK(has(text, orch::planBriefText(unstated).c_str()));
    CHECK(!has(orch::planBriefText(unstated), "Tempo"));

    // Stated in the prose: both sent.
    SongBrief prose;
    prose.prompt = "A slow soul ballad at 84 BPM in 6/8.";
    const std::string stated = requestText(planDraftFromBrief(prose));
    CHECK(has(stated, "Tempo: 84 BPM") && has(stated, "Metre: 6/8"));

    // A structured tempo only: the tempo is sent, the metre is not. The musician choosing 120 explicitly is stated.
    SongBrief tempoOnly;
    tempoOnly.prompt = "A pop song.";
    tempoOnly.tempo = 120.0;
    const std::string t1 = requestText(planDraftFromBrief(tempoOnly));
    CHECK(has(t1, "Tempo: 120 BPM") && !has(t1, "Metre:"));
    SongBrief metreOnly;
    metreOnly.prompt = "A pop song.";
    metreOnly.meter = Meter{4, 4};
    const std::string m1 = requestText(planDraftFromBrief(metreOnly));
    CHECK(has(m1, "Metre: 4/4") && !has(m1, "Tempo:"));

    // The registered-run client keeps its bytes: both lines, as before.
    orch::PlanDraft registered = unstated;
    registered.defaults.planDecides = false;
    const std::string reg = requestText(registered);
    CHECK(has(reg, "Tempo: 120 BPM") && has(reg, "Metre: 4/4"));
    // SC-003: its request is the same, byte for byte, as when the musician had stated both values, and the brief lines are these.
    orch::PlanDraft asStated = registered;
    asStated.defaults.tempo = asStated.defaults.metre = false;
    CHECK(orch::llmPlanRequestDigest(orch::llmPlanRequest(registered)) == orch::llmPlanRequestDigest(orch::llmPlanRequest(asStated)));
    orch::PlanDraft plain;
    plain.brief.prompt = "A quiet piece.";
    plain.defaults.tempo = plain.defaults.metre = true;
    plain.defaults.planDecides = false;
    CHECK(orch::llmPlanRequest(plain).turns.size() == 1);
    CHECK(orch::llmPlanRequest(plain).turns.front().text ==
          "Brief for the song session:\nA quiet piece.\nTempo: 120 BPM\nMetre: 4/4\n\nReply with the MGL plan for this song only.");
    // FR-005: against a plan with other values, a value nobody chose is marked as the default, never as the musician's wish.
    mgl::Document plan;
    plan.tempos.emplace_back();
    plan.tempos.back().bpm = 96;
    plan.meters.emplace_back();
    plan.meters.back().numerator = 3;
    const auto resultOf = [&](const orch::PlanDraft& d, const char* part) {
        for (const auto& row : orch::planTranslation(d, plan))
            if (row.part == part) return row.result;
        return std::string("no row");
    };
    CHECK(resultOf(unstated, "tempo") == orch::kPartDefault && resultOf(unstated, "metre") == orch::kPartDefault);
    const orch::PlanDraft both = planDraftFromBrief(prose);
    CHECK(resultOf(both, "tempo") == orch::kPartChanged && resultOf(both, "metre") == orch::kPartChanged);
    // A draft not made from a brief (the plan card's own draft): its shown values are sent.
    const std::string card = requestText(orch::defaultPlanDraft());
    CHECK(has(card, "Tempo: 120 BPM") && has(card, "Metre: 4/4"));

    // Planted: the old behaviour (every request carries tempo 120 and 4/4) fails the acceptance.
    const std::string planted = "Brief for the song session:\nA bright pop song with a warm piano.\nTempo: 120 BPM\nMetre: 4/4\n";
    CHECK(!noUnstatedValues(planted));

    std::printf("plan_unstated_tempo_check: OK\n");
    return 0;
}
