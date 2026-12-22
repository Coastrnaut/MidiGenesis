// MG-2222 backlog.cap_0581.ac01 (mg_core only; mock reply, nothing is sent). The planner request carries tempo, key and
// metre only as the person set them (specs/2222-mg-2222-cc-007-planner-prompt-tempo-key-and-metre-only-as-the-person):
// a stated value (structured or prose, also the program's usual 120 BPM and 4/4) is sent exactly and marked stated
// (orch::planStatedValues); an unstated one is neither sent nor marked; a prose key reaches the planner only in the
// unchanged prose; a plan reply's different tempo or metre never replaces a stated one; and a planted omission rule that
// drops a stated 120 BPM fails the acceptance predicate.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>

#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"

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
bool has(const std::string& text, const std::string& what) { return text.find(what) != std::string::npos; }

using BriefText = std::function<std::string(const orch::PlanDraft&)>;

// The acceptance: every stated value is sent exactly once in its line and marked; nothing unstated is sent.
bool asStated(const orch::PlanDraft& d, const BriefText& text, int bpm, const std::string& metre, bool tempoStated, bool metreStated) {
    const std::string t = text(d);
    const orch::PlanStatedValues marks = orch::planStatedValues(d);
    if (marks.tempo != tempoStated || marks.metre != metreStated) return false;
    const std::string tempoLine = "Tempo: " + std::to_string(bpm) + " BPM";
    const std::string metreLine = "Metre: " + metre;
    if (tempoStated != has(t, tempoLine) || has(t, "Tempo:") != tempoStated) return false;
    if (metreStated != has(t, metreLine) || has(t, "Metre:") != metreStated) return false;
    return true;
}

}  // namespace

MG_TEST_MAIN(plan_stated_values_check) {
    const BriefText real = [](const orch::PlanDraft& d) { return orch::planBriefText(d); };

    // AC-1 example: 96 BPM in 7/8 (structured fields) is sent exactly and marked stated.
    SongBrief odd;
    odd.prompt = "A restless groove.";
    odd.tempo = 96.0;
    odd.meter = Meter{7, 8};
    const orch::PlanDraft oddDraft = planDraftFromBrief(odd);
    CHECK(asStated(oddDraft, real, 96, "7/8", true, true));
    const std::string oddReq = requestText(oddDraft);
    CHECK(has(oddReq, "Tempo: 96 BPM") && has(oddReq, "Metre: 7/8"));
    CHECK(orch::planStatedValues(oddDraft) == (orch::PlanStatedValues{true, true, false}));

    // The same in the prose only.
    SongBrief oddProse;
    oddProse.prompt = "A restless groove at 96 BPM in 7/8.";
    CHECK(asStated(planDraftFromBrief(oddProse), real, 96, "7/8", true, true));

    // The program's usual values, stated by the person: sent and marked (structured and prose).
    SongBrief usual;
    usual.prompt = "A pop song.";
    usual.tempo = 120.0;
    usual.meter = Meter{4, 4};
    const orch::PlanDraft usualDraft = planDraftFromBrief(usual);
    CHECK(asStated(usualDraft, real, 120, "4/4", true, true));
    SongBrief usualProse;
    usualProse.prompt = "A pop song at 120 BPM in 4/4.";
    CHECK(asStated(planDraftFromBrief(usualProse), real, 120, "4/4", true, true));

    // A structured tempo and a different prose tempo: the structured field is the one sent.
    SongBrief both;
    both.prompt = "A song at 140 BPM.";
    both.tempo = 100.0;
    CHECK(asStated(planDraftFromBrief(both), real, 100, "4/4", true, false));

    // Nothing stated: no Tempo, Metre or Key line, no mark.
    SongBrief none;
    none.prompt = "A bright pop song with a warm piano.";
    const orch::PlanDraft noneDraft = planDraftFromBrief(none);
    CHECK(asStated(noneDraft, real, 120, "4/4", false, false));
    CHECK(orch::planStatedValues(noneDraft) == orch::PlanStatedValues{});
    CHECK(!has(requestText(noneDraft), "Key:"));

    // A tempo word only is not a stated tempo; the word stays in the prose.
    SongBrief word;
    word.prompt = "A slow ballad.";
    const orch::PlanDraft wordDraft = planDraftFromBrief(word);
    CHECK(asStated(wordDraft, real, 120, "4/4", false, false));
    CHECK(has(requestText(wordDraft), "A slow ballad."));

    // A key in the prose: sent unchanged in the prose, marked stated, no Key line invented.
    SongBrief keyed;
    keyed.prompt = "A sad song in D minor.";
    const orch::PlanDraft keyedDraft = planDraftFromBrief(keyed);
    const std::string keyedReq = requestText(keyedDraft);
    CHECK(has(keyedReq, "A sad song in D minor.") && !has(keyedReq, "Key:"));
    CHECK(orch::planStatedValues(keyedDraft).key && !orch::planStatedValues(keyedDraft).tempo);
    // A draft that carries a key (plan editor) sends its Key line and marks it.
    orch::PlanDraft edited = orch::defaultPlanDraft();
    edited.brief.key = "E minor";
    CHECK(has(requestText(edited), "Key: E minor") && orch::planStatedValues(edited).key);

    // The plan never overrides what was stated: a mock reply with 120 BPM in 4/4 leaves 96 in 7/8 and shows the difference.
    const std::string reply =
        "MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
        "HARMONY main { Am | F | C | G }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
    const auto checked = orch::checkLlmPlanReply(reply, oddDraft);
    CHECK(checked.draft.brief.tempoBpm == 96);
    CHECK(checked.draft.brief.meterNumerator == 7 && checked.draft.brief.meterDenominator == 8);
    CHECK(checked.divergences.size() == 2);

    // Planted: an omission rule that drops a stated tempo equal to the old default (120) fails the acceptance.
    const BriefText planted = [](const orch::PlanDraft& d) {
        std::string t = orch::planBriefText(d);
        const std::string line = "\nTempo: 120 BPM";
        if (const auto at = t.find(line); at != std::string::npos) t.erase(at, line.size());
        return t;
    };
    CHECK(!asStated(usualDraft, planted, 120, "4/4", true, true));
    CHECK(asStated(oddDraft, planted, 96, "7/8", true, true));  // the fault only bites on 120

    std::printf("plan_stated_values_check: OK\n");
    return 0;
}
