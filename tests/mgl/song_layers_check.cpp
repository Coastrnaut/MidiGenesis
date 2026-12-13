// MG-3538: the person chooses how many layers an AI song has. The plans are made up for this test; nothing is sent.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/orchestration/plan_report.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/song_layers.h"
#include "midigenesis/theory/low_tuning.h"

using namespace mg;

#define SL_CHECK(x) do { if (!(x)) { std::printf("song_layers_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

bool holds(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

ai::StructuredRequest requestFor(const composer::SongBrief& brief) {
    return orch::llmPlanRequest(composer::planDraftFromBrief(brief), "made-up-model", 0, {}, orch::PlanPromptOptions{});
}

const std::string kHead =
    "MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\n"
    "SECTION VERSE1 8 BARS { TYPE VERSE; HARMONY main }\nSECTION CHORUS1 8 BARS { TYPE CHORUS; HARMONY main }\n"
    "HARMONY main { Am | F | C | G }\n"
    "TRACK BASS_MAIN { ENGINE tresillo_bass; ROLE BASS; REGISTER E1..G2 }\n";
const std::string kPadQuietVerse = "TRACK PAD_HIGH { ENGINE pad_voice_led; ROLE PAD; REGISTER C4..C6; IN VERSE1 { MUTE } }\n";
const std::string kLead = "TRACK LEAD_MAIN { ENGINE contour_flat; ROLE LEAD; REGISTER D5..D6 }\n";

std::vector<std::string> adviceCodes(const std::string& plan, int layers) {
    composer::SongBrief brief;
    brief.prompt = "A wide night piece.";
    if (layers != 0) brief.layers = layers;
    const auto check = orch::checkLlmPlanReply(plan, composer::planDraftFromBrief(brief));
    std::vector<std::string> codes;
    for (const auto& a : check.advisories)
        if (a.code.rfind("plan.layers.", 0) == 0) codes.push_back(a.code);
    return codes;
}

// ---- low tunings ----

const std::string kLowSong = "MGL 1\nCOMPOSITION \"Low\"\nKEY D_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 4 BARS { HARMONY main }\nHARMONY main { C | Dm | C | Dm }\n";
std::string bassFrom(const std::string& lowest, const std::string& more) {
    return kLowSong + "TRACK BASS_MAIN { ENGINE bass_root_fifth; ROLE BASS; REGISTER " + lowest + "..D2" + more + " }\n";
}

int lowNotesFound(const std::string& plan) {
    int findings = 0;
    for (const auto& f : mgl::lintPlan(*mgl::checkPlan(plan).document).findings) findings += f.rule == "lint.range.role_gate" ? 1 : 0;
    return findings;
}

int lowestNote(const Composition& song) {
    int lowest = 127;
    for (const auto& n : song.tracks.at(0).notes) lowest = std::min(lowest, n.pitch);
    return lowest;
}

int lowTuning() {
    // The floor is the lowest string of the tuning, not lower; PROGRAM does not change that.
    SL_CHECK(lowNotesFound(bassFrom("D1", "")) == 1);
    SL_CHECK(lowNotesFound(bassFrom("D1", "; INSTRUMENT drop_d_bass")) == 0 && lowNotesFound(bassFrom("D1", "; INSTRUMENT drop_d_bass; PROGRAM 38")) == 0);
    SL_CHECK(lowNotesFound(bassFrom("C1", "; INSTRUMENT drop_d_bass")) == 1 && lowNotesFound(bassFrom("C1", "; INSTRUMENT drop_c_bass")) == 0);
    SL_CHECK(lowNotesFound(bassFrom("C1", "; INSTRUMENT drop_c_sharp_bass")) == 1);

    // Plan, compile, gate and one edit. The bass goes from C down to the open D (26).
    for (const std::string& more : {std::string("; INSTRUMENT drop_d_bass"), std::string("; INSTRUMENT drop_d_bass; PROGRAM 38")}) {
        const auto compiled = mgl::compile(*mgl::checkPlan(bassFrom("D1", more)).document);
        SL_CHECK(compiled.ok() && compiled.composition->metadata.at(theory::kLowTunedMetadata) == "drop_d");
        Composition song = *compiled.composition;
        SL_CHECK(lowestNote(song) == 26);
        SL_CHECK(analysis::hardGate(song, {}).passed);
        edit::RegenSpec bars;
        bars.tracks = {song.tracks[0].id};
        bars.startBar = 0;
        bars.endBar = 4;
        bars.seed = 5;
        SL_CHECK(edit::regenerateRegion(song, bars).ok());
        SL_CHECK(lowestNote(song) == 26 && analysis::hardGate(song, {}).passed);

        song.tracks[0].notes.front().pitch = 25;  // one semitone below the lowest string
        SL_CHECK(!analysis::hardGate(song, {}).passed);
        song.tracks[0].notes.front().pitch = 26;
        song.metadata.erase(theory::kLowTunedMetadata);  // the same notes without a tuning
        SL_CHECK(!analysis::hardGate(song, {}).passed);
    }

    // A plan without a bass is told where the bass of this tuning may start; without a tuning the hint stays.
    const auto bassHint = [](const std::string& tuning) {
        composer::SongBrief brief;
        brief.prompt = "A wide night piece.";
        if (!tuning.empty()) brief.tuning = tuning;
        for (const auto& a : orch::checkLlmPlanReply(kLowSong + kLead, composer::planDraftFromBrief(brief)).advisories)
            if (a.code == "plan.kit.no_bass") return a.hint;
        return std::string("no hint");
    };
    SL_CHECK(bassHint("") == "add a TRACK with ROLE BASS and a REGISTER at or above E1");
    SL_CHECK(holds(bassHint("drop_c"), "INSTRUMENT drop_c_bass") && holds(bassHint("drop_c"), "at or above C1"));

    for (const auto& listed : theory::instruments()) SL_CHECK(!theory::tuningOfInstrument(listed.name));
    return 0;
}

// ---- more than 15 melodic tracks (MG-3546) ----

std::string planOf(int melodic, const std::string& line) {
    std::string plan = "MGL 1\nCOMPOSITION \"Wide\"\n" + line + kHead.substr(kHead.find("KEY"));
    for (int i = 1; i < melodic; ++i)
        plan += "TRACK LAYER_" + std::string(1, static_cast<char>('A' + i)) + " { ENGINE contour_flat; ROLE " + (i == 1 ? "LEAD" : "PAD") + "; REGISTER C4..C6 }\n";
    return plan + "TRACK KIT { ENGINE drums_rock; ROLE DRUMS }\n";
}

int moreThanFifteenMelodicTracks() {
    // The line is asked for only when more than 15 layers are chosen.
    SL_CHECK(!holds(orch::songLayersPrompt(15), "CHANNELS REPEAT") && holds(orch::songLayersPrompt(16), "CHANNELS REPEAT"));
    composer::SongBrief brief;
    brief.prompt = "A wide night piece.";
    brief.layers = 24;
    const auto draft = composer::planDraftFromBrief(brief);
    const auto wide = orch::checkLlmPlanReply(planOf(23, "CHANNELS REPEAT\n"), draft);
    SL_CHECK(wide.ok && wide.lintErrors == 0);
    SL_CHECK(!holds(orch::planTranslationText(wide.translation), "layers changed"));
    // Without the line the one repair turn names it.
    const auto refused = orch::checkLlmPlanReply(planOf(23, ""), draft);
    SL_CHECK(!refused.ok);
    bool named = false;
    for (const auto& r : refused.reasons) named = named || holds(r.hint, "CHANNELS REPEAT");
    SL_CHECK(named);
    return 0;
}

}  // namespace

MG_TEST_MAIN(song_layers_check) {
    composer::SongBrief plain;
    plain.prompt = "A wide night piece.";

    // Without a number nothing changes: the plan prompt is the catalogue text alone, 4096 tokens, and no new field is stored.
    const auto usual = requestFor(plain);
    SL_CHECK(usual.system == orch::composedPlanSystemPrompt(orch::PlanPromptOptions{}.version));
    SL_CHECK(usual.maxTokens == orch::kDefaultLlmPlanMaxTokens);
    SL_CHECK(!holds(composer::canonicalBriefText(plain), "layers"));
    SL_CHECK(!holds(orch::planDraftToJson(composer::planDraftFromBrief(plain)).dump(), "layers"));
    SL_CHECK(orch::songLayersPrompt(0).empty() && orch::songLayersLimitText(0, 4096).empty());

    // With a number the rest of the request stays, and the number and its rules are added.
    int tokensBefore = 0;
    for (int layers : {2, 16, 32}) {
        composer::SongBrief large = plain;
        large.layers = layers;
        const auto request = requestFor(large);
        SL_CHECK(request.system == usual.system + "\n\n" + orch::songLayersPrompt(layers));
        SL_CHECK(request.turns.size() == usual.turns.size() && request.turns.front().text == usual.turns.front().text);
        SL_CHECK(holds(request.system, "exactly " + std::to_string(layers) + " TRACK statements"));
        SL_CHECK(request.maxTokens >= orch::kDefaultLlmPlanMaxTokens && request.maxTokens >= tokensBefore);
        tokensBefore = request.maxTokens;
        SL_CHECK(orch::llmPlanRequestDigest(request) != orch::llmPlanRequestDigest(usual));
        // Brief and draft keep the number when they are stored and read again.
        const auto again = composer::parseBrief(composer::canonicalBriefText(large));
        SL_CHECK(again.ok() && again.value() == large);
        const orch::PlanDraft draft = composer::planDraftFromBrief(large);
        const auto readDraft = orch::planDraftFromJson(orch::planDraftToJson(draft));
        SL_CHECK(readDraft.ok() && readDraft.value() == draft && readDraft.value().brief.layers == layers);
    }
    SL_CHECK(orch::planTokensForLayers(32) > orch::planTokensForLayers(16));

    // The connection's own limit is used as it is, and the person is told when it is too small.
    composer::SongBrief large = plain;
    large.layers = 24;
    SL_CHECK(orch::llmPlanRequest(composer::planDraftFromBrief(large), "m", 2000, {}, orch::PlanPromptOptions{}).maxTokens == 2000);
    SL_CHECK(holds(orch::songLayersLimitText(24, 4096), "may be cut off"));
    SL_CHECK(!holds(orch::songLayersLimitText(24, 64000), "may be cut off"));

    // Wrong numbers are refused; 32 instrument names need a chosen number.
    for (int wrong : {0, 1, 33, -4}) {
        composer::SongBrief bad = plain;
        bad.layers = wrong;
        SL_CHECK(!composer::validateBrief(bad).ok());
        const auto read = composer::parseBrief(composer::canonicalBriefText(bad));
        SL_CHECK(!read.ok() && read.error().code == "composer.brief.layers");
    }
    for (int i = 0; i < 20; ++i) large.instruments.push_back("lane " + std::string(1, static_cast<char>('a' + i)));
    SL_CHECK(composer::validateBrief(large).ok());
    SL_CHECK(composer::parseBrief(composer::canonicalBriefText(large)).ok());
    large.layers.reset();
    SL_CHECK(!composer::validateBrief(large).ok());

    // The review compares the number with the plan's tracks.
    const std::string sound = kHead + kPadQuietVerse + kLead;
    composer::SongBrief four = plain;
    four.layers = 4;
    const auto check = orch::checkLlmPlanReply(sound, composer::planDraftFromBrief(four));
    SL_CHECK(check.ok);
    SL_CHECK(holds(orch::planTranslationText(check.translation), "layers changed (4 to 3)"));

    // Advice: none for the sound plan, exactly one for each planted fault, and none when nobody chose a number.
    using Codes = std::vector<std::string>;
    SL_CHECK(adviceCodes(sound, 3).empty());
    const std::string fullVerse = kHead + "TRACK PAD_HIGH { ENGINE pad_voice_led; ROLE PAD; REGISTER C4..C6 }\n" + kLead;
    SL_CHECK(adviceCodes(fullVerse, 3) == Codes{"plan.layers.verse_full"});
    const std::string twoLow = kHead + "TRACK PAD_LOW { ENGINE pad_voice_led; ROLE PAD; REGISTER A1..C4; IN VERSE1 { MUTE } }\n" + kLead;
    SL_CHECK(adviceCodes(twoLow, 3) == Codes{"plan.layers.low_held"});
    const std::string numbered = sound + "TRACK LEAD_MAIN_2 { ENGINE contour_flat; ROLE LEAD; REGISTER D4..D5 }\n";
    SL_CHECK(adviceCodes(numbered, 4) == Codes{"plan.layers.names"});
    SL_CHECK(adviceCodes(fullVerse, 0).empty());

    // Low tunings: the prompt names the lowest notes, the check of the plan and of the finished song accept them, and a song
    // without such an instrument keeps the floor E1.
    for (const char* id : {"drop_d", "drop_c_sharp", "drop_c"}) {
        composer::SongBrief low = plain;
        low.tuning = id;
        const auto request = requestFor(low);
        const std::string note = theory::midiPitchName(theory::findLowTuning(id)->bass.low);
        SL_CHECK(request.system == usual.system + "\n\n" + orch::songTuningPrompt(id) && holds(request.system, "REGISTER " + note + "..C3"));
        const auto again = composer::parseBrief(composer::canonicalBriefText(low));
        SL_CHECK(again.ok() && again.value() == low);
        const orch::PlanDraft draft = composer::planDraftFromBrief(low);
        SL_CHECK(orch::planDraftFromJson(orch::planDraftToJson(draft)).value() == draft);
        SL_CHECK(holds(request.system, "INSTRUMENT " + std::string(id) + "_bass") && holds(request.system, "INSTRUMENT " + std::string(id) + "_guitar"));
    }
    composer::SongBrief unknown = plain;
    unknown.tuning = "drop_z";
    SL_CHECK(!composer::validateBrief(unknown).ok());

    if (lowTuning() != 0 || moreThanFifteenMelodicTracks() != 0) return 1;

    std::printf("song_layers_check: OK\n");
    return 0;
}
